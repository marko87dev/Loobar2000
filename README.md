# loobar2000

[English](README.md) · [Français](README.fr.md)

loobar2000 0.4 is a customisable Hi-Fi player created by marko8787dev as a fork of Fooyin for Linux x86-64, Windows x86-64 and Apple Silicon macOS. Foobar2000 is the behavioural reference for migration and feature parity.

[Downloads](https://github.com/marko87dev/Loobar2000/releases) · [Build instructions](BUILD.md) · [Project memory](MEMORY.MD) · [Parity matrix](docs/loobar2000/PARITE.md) · [Development plan](docs/loobar2000/PLAN.md)

## Features

### Playback

- Support for major audio formats and containers, including FLAC, MP3, MP4, Vorbis, Opus, WavPack, WAV, AIFF, MKA, Musepack, and Monkey's Audio
- Native support for VGM and tracker/module formats through optional plugins
- Playback of files directly from archives
- CUE sheet support, including embedded CUE sheets
- Audio CD playback and ripping (Linux-only)
- File integrity checks and AccurateRip verification for complete discs
- Internet radio discovery and remote audio stream playback
- Gapless playback and transparent PCM output on compatible configurations
- Playlist-led and queue-led playback modes
- Configurable fade and crossfade behaviour for pause, stop, seek, manual track changes, and automatic transitions
- Waveform seekbar, spectrum, spectrogram, oscilloscope, VU and peak meters, and projectM visualisations
- Audio output and device configuration
- Command-line playback controls and support for opening files, directories, and remote URLs

### Audio and metadata tools

- ReplayGain playback support and scanning
- DSP chains with an equaliser, resampling, tempo, pitch, rate, and plugin-provided DSPs
- Built-in tag editor and metadata management tools
- Quick Tagger for configurable metadata actions
- MusicBrainz metadata lookup
- Artwork embedding, downloading, viewing, exporting, and extracting
- File renaming, copying, moving, and deletion
- Audio conversion to WAV, FLAC, ALAC, WavPack, MP3, AAC, Vorbis, and Opus with reusable presets

### Library and playlists

- Advanced filtering and search on library and playlist data
- Ratings, play counts, and loved status
- Library statistics and listening history
- Standard playlists plus autoplaylists
- Playback queue
- M3U/M3U8 import and export
- Library tree and directory browser views
- Library Filters with cover flow and inline track expansion

### Widgets, scripting, and customisation

- Fully customisable interface from a blank canvas or preset layouts
- Shared interface colours across the built-in layouts and a global **View → Night mode** toggle
- Custom application style and component theme editor with artwork-derived colours
- Lyrics search, editing, syncing, and display
- FooScript for advanced formatting, display logic, queries, and autoplaylists
- Rich text and script formatting support across most widgets and views
- Configurable application and global keyboard shortcuts

### Plugins and integrations

- MPRIS support for desktop and media key integration
- Desktop track notifications with playback controls
- Sleep and display inhibition during playback
- Scrobbling support for Last.fm, Libre.fm, ListenBrainz, and custom services
- Discord Rich Presence with artwork support
- Run Services for launching external applications

## Installation and documentation

Download the Windows x86-64 installer or portable ZIP, or the Linux x86-64 AppImage, Ubuntu 24.04 DEB or Arch Linux package from [Releases](https://github.com/marko87dev/Loobar2000/releases). See the [validation report](docs/loobar2000/VALIDATION.md) for platform coverage and the [build instructions](BUILD.md) to compile the player.

Choose **English** or **Français** under **Edit → Settings → General → Language**, then restart the player. **System language** uses French on a French system and English on other systems.

## Credits and licence

Created by marko8787dev. loobar2000 includes work by Luke Taylor and the [Fooyin contributors](https://github.com/fooyin/fooyin) and is distributed under the [GNU General Public License, version 3 or later](COPYING).
