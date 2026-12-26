/*
 * Fooyin
 * Copyright © 2024, Luke Taylor <luket@pm.me>
 *
 * Fooyin is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * Fooyin is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with Fooyin.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "m3uparser.h"

#include "cueparser.h"
#include "playlistparserutils.h"

#include <core/track.h>
#include <utils/timeconstants.h>

#include <QBuffer>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLoggingCategory>
#include <QTextStream>

#include <algorithm>
#include <utility>
#include <vector>

Q_LOGGING_CATEGORY(M3U, "fy.m3u")

using namespace Qt::StringLiterals;

constexpr auto HlsProbeBytes      = 32 * 1024;
constexpr auto SubsongPrefix      = "#foo-subsongs:"_L1;
constexpr int MaxSubsongsPerEntry = 4096;

namespace Fooyin {
namespace {
enum class Type
{
    Standard,
    Extended,
    Dir // TODO
};

struct Metadata
{
    QString title;
    QString artist;
    uint64_t duration{0};
};

std::vector<int> parseSubsongs(QStringView specification)
{
    std::vector<int> subsongs;
    for(const QStringView item : specification.split(u',')) {
        const auto separator = item.indexOf(u'-');
        bool firstOk{false};
        const int first = item.first(separator < 0 ? item.size() : separator).trimmed().toInt(&firstOk);
        bool lastOk{true};
        const int last = separator < 0 ? first : item.sliced(separator + 1).trimmed().toInt(&lastOk);
        if(!firstOk || !lastOk || first < 0 || last < first
           || static_cast<int64_t>(last) - first + 1 > MaxSubsongsPerEntry - static_cast<int>(subsongs.size())) {
            qCWarning(M3U) << "Invalid or oversized subsong selection:" << specification;
            return {};
        }
        for(int64_t index = first; index <= last; ++index) {
            subsongs.push_back(static_cast<int>(index));
        }
    }
    return subsongs;
}

bool processMetadata(const QString& line, Metadata& metadata)
{
    const QString info = line.section(u':', 1);
    const QString dur  = info.section(u',', 0, 0);

    bool isNum{false};
    const int duration = dur.toInt(&isNum);
    if(!isNum) {
        return false;
    }

    metadata.duration = static_cast<uint64_t>(duration) * Time::MsPerSecond;

    const QString trackSection = info.section(u',', 1);
    const QStringList list     = trackSection.split(" - "_L1);

    if(list.size() <= 1) {
        metadata.title = trackSection;
        return true;
    }

    metadata.artist = list[0].trimmed();
    metadata.title  = list[1].trimmed();

    return true;
}

bool looksLikeHlsPlaylist(const QByteArray& data)
{
    const QByteArray probe = data.left(HlsProbeBytes).toUpper();
    return probe.startsWith("#EXTM3U") && probe.contains("#EXT-X-");
}

bool isCuePath(const QString& path)
{
    return QFileInfo{path}.suffix().compare(u"cue"_s, Qt::CaseInsensitive) == 0;
}

TrackList readCuePlaylist(const QString& path, const PlaylistParser::ReadPlaylistEntry& readEntry, bool skipNotFound)
{
    QFile cueFile{path};
    if(!cueFile.open(QIODevice::ReadOnly)) {
        return {};
    }

    QDir cueDir{path};
    cueDir.cdUp();

    CueParser parser;
    return parser.readPlaylist(&cueFile, path, cueDir, readEntry, skipNotFound);
}

TrackList readEmbeddedCueTracks(const Track& track, const PlaylistParser::ReadPlaylistEntry& readEntry)
{
    const auto cueSheet = track.extraTag(u"CUESHEET"_s);
    if(cueSheet.empty()) {
        return {};
    }

    QByteArray bytes{cueSheet.front().toUtf8()};
    QBuffer buffer{&bytes};
    if(!buffer.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return {};
    }

    CueParser parser;
    return parser.readPlaylist(&buffer, track.filepath(), {}, readEntry, false);
}

QString cueExportPath(const Track& track)
{
    return track.hasEmbeddedCue() ? track.filepath() : track.cuePath();
}

void appendCueTracks(TrackList& tracks, const TrackList& cueTracks, const std::vector<int>& requestedSubsongs)
{
    if(requestedSubsongs.empty()) {
        tracks.insert(tracks.end(), cueTracks.cbegin(), cueTracks.cend());
        return;
    }

    for(const int index : requestedSubsongs) {
        const auto cueTrack = std::ranges::find_if(cueTracks, [index](const Track& track) {
            bool isNumber{false};
            const int trackNumber = track.trackNumber().toInt(&isNumber);
            return isNumber && trackNumber == index;
        });
        if(cueTrack != cueTracks.end()) {
            tracks.push_back(*cueTrack);
        }
    }
}
} // namespace

QString M3uParser::name() const
{
    return u"M3U"_s;
}

QStringList M3uParser::supportedExtensions() const
{
    static const QStringList extensions{u"m3u"_s, u"m3u8"_s};
    return extensions;
}

bool M3uParser::saveIsSupported() const
{
    return true;
}

bool M3uParser::canParse(const QByteArray& data, const QString& contentType, const QUrl& url) const
{
    if(looksLikeHlsPlaylist(data)) {
        return false;
    }

    const QString type = contentType.toLower();
    if(type.contains(u"mpegurl"_s) || type.contains(u"application/vnd.apple.mpegurl"_s)) {
        return true;
    }

    const QByteArray trimmed = data.left(HlsProbeBytes).trimmed();
    if(trimmed.startsWith("#EXTM3U")) {
        return true;
    }

    return PlaylistParser::canParse(data, contentType, url);
}

size_t M3uParser::countEntries(QIODevice* device, const QString& /*filepath*/, const QDir& /*dir*/) const
{
    QByteArray m3u = toUtf8(device);
    if(looksLikeHlsPlaylist(m3u)) {
        return 0;
    }

    QBuffer buffer{&m3u};
    if(!buffer.open(QIODevice::ReadOnly)) {
        return 0;
    }

    size_t entries{0};
    size_t pendingSubsongs{0};

    while(!buffer.atEnd()) {
        const QString line = QString::fromUtf8(buffer.readLine()).trimmed();
        if(line.startsWith(SubsongPrefix, Qt::CaseInsensitive)) {
            pendingSubsongs = parseSubsongs(QStringView{line}.sliced(SubsongPrefix.size())).size();
        }
        else if(!line.isEmpty() && !line.startsWith(u'#')) {
            entries += std::max<size_t>(1, std::exchange(pendingSubsongs, 0));
        }
    }

    return entries;
}

TrackList M3uParser::readPlaylist(QIODevice* device, const QString& filepath, const QDir& dir,
                                  const ReadPlaylistEntry& readEntry, bool skipNotFound)
{
    Type type{Type::Standard};
    Metadata metadata;
    std::vector<int> pendingSubsongs;

    QByteArray m3u = toUtf8(device);
    if(looksLikeHlsPlaylist(m3u)) {
        return {};
    }

    QBuffer buffer{&m3u};
    if(!buffer.open(QIODevice::ReadOnly)) {
        return {};
    }

    TrackList tracks;

    while(!buffer.atEnd() && !readEntry.cancel) {
        const QString line = QString::fromUtf8(buffer.readLine()).trimmed();

        if(line.startsWith("#EXTM3U"_L1)) {
            type = Type::Extended;
            continue;
        }

        if(line.startsWith(u'#')) {
            if(line.startsWith(SubsongPrefix, Qt::CaseInsensitive)) {
                pendingSubsongs = parseSubsongs(QStringView{line}.sliced(SubsongPrefix.size()));
            }
            else if(type == Type::Extended && line.startsWith("#EXT"_L1)) {
                if(!processMetadata(line, metadata)) {
                    qCWarning(M3U) << "Failed to process metadata:" << line;
                }
            }
        }
        else if(!line.isEmpty()) {
            QString path{Utils::resolveEntryPath(filepath, line, dir)};

            const int subsong            = Utils::takeSubsongSuffix(path);
            const auto requestedSubsongs = std::exchange(pendingSubsongs, {});
            if(isCuePath(path)) {
                const auto cueTracks = readCuePlaylist(path, readEntry, skipNotFound);
                appendCueTracks(tracks, cueTracks, requestedSubsongs);
                metadata = {};
                continue;
            }

            if(!Track::isArchivePath(path) && !Track::isRemotePath(path) && !Track::isVirtualPath(path)
               && !QFile::exists(path)) {
                // Handle potential windows filepath
                path.replace(u'\\', u'/');
            }

            const std::vector<int> legacySubsong{std::max(subsong, 0)};
            for(const int index : requestedSubsongs.empty() ? legacySubsong : requestedSubsongs) {
                if(readEntry.cancel) {
                    break;
                }
                Track track = readEntry.readTrack(Track{path, index});
                if(track.hasExtraTag(u"CUESHEET"_s)) {
                    if(const auto cueTracks = readEmbeddedCueTracks(track, readEntry); !cueTracks.empty()) {
                        appendCueTracks(tracks, cueTracks, requestedSubsongs);
                        break;
                    }
                }

                if(track.isValid() || !skipNotFound) {
                    if(track.title().isEmpty() && !metadata.title.isEmpty()) {
                        track.setTitle(metadata.title);
                    }
                    if(!track.hasArtists() && !metadata.artist.isEmpty()) {
                        track.setArtists({metadata.artist});
                    }
                    tracks.push_back(track);
                }
            }

            metadata = {};
        }
    }

    buffer.close();

    return tracks;
}

void M3uParser::savePlaylist(QIODevice* device, const QString& extension, const TrackList& tracks, const QDir& dir,
                             PathType type, bool writeMetdata)
{
    QTextStream stream{device};
    if(extension == "m3u"_L1) {
        stream.setEncoding(QStringConverter::System);
    }

    if(writeMetdata) {
        stream << "#EXTM3U\n";
    }

    for(auto iter = tracks.cbegin(); iter != tracks.cend();) {
        const Track& track = *iter++;
        if(track.hasCue()) {
            const QString exportPath = cueExportPath(track);
            QStringList indices;
            bool allHaveTrackNumbers{true};
            const auto collectIndex = [&indices, &allHaveTrackNumbers](const Track& cueTrack) {
                bool ok{false};
                const int number    = cueTrack.trackNumber().toInt(&ok);
                allHaveTrackNumbers = allHaveTrackNumbers && ok && number > 0;
                indices.push_back(QString::number(number));
            };
            collectIndex(track);
            while(iter != tracks.cend() && iter->hasCue() && cueExportPath(*iter) == exportPath
                  && indices.size() < MaxSubsongsPerEntry) {
                collectIndex(*iter++);
            }

            if(allHaveTrackNumbers) {
                stream << SubsongPrefix << indices.join(u',') << '\n';
            }
            stream << PlaylistParser::determineTrackPath(QUrl::fromLocalFile(exportPath), dir, type) << "\n";
            continue;
        }

        if(writeMetdata) {
            stream << u"#EXTINF:%1,%2 - %3\n"_s.arg(track.duration() / Time::MsPerSecond)
                          .arg(track.artist(), track.title());
        }

        QString path = track.filepath();
        if(track.subsong() > 0) {
            path += u"#%1"_s.arg(track.subsong());
        }

        const QUrl trackUrl
            = track.isRemote() || track.isVirtual() ? QUrl{path, QUrl::StrictMode} : QUrl::fromLocalFile(path);
        stream << determineTrackPath(trackUrl, dir, type) << "\n";
    }
}
} // namespace Fooyin
