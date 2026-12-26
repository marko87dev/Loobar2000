#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later

"""Compare loobar2000 playback against generated PCM through snd-aloop."""

import argparse
import os
from pathlib import Path
import random
import subprocess
import sys
import tempfile
import time
import wave


FORMATS = {"S16_LE": (16, 2), "S24_LE": (24, 4), "S24_3LE": (24, 3), "S32_LE": (32, 4)}
RATES = (44100, 48000, 88200, 96000, 176400, 192000)
TRANSPORTS = (
    (16, "S16_LE"), (16, "S24_LE"), (16, "S32_LE"), (24, "S24_LE"),
    (24, "S24_3LE"), (24, "S32_LE"), (32, "S32_LE"),
)


def pcm_bytes(samples, width, shift=0):
    return b"".join((value << shift).to_bytes(width, "little", signed=True) for value in samples)


def generate_samples(bits, frames, channels):
    generator = random.Random(2026)
    limit = 1 << (bits - 1)
    edges = [-limit, limit - 1, -1, 0, 1, 2, -2]
    return edges + [generator.randrange(-limit, limit) for _ in range(frames * channels - len(edges))]


def write_wave(path, samples, rate, bits, channels, encoding):
    width = bits // 8
    raw = bytes(value + 128 for value in samples) if bits == 8 else pcm_bytes(samples, width)
    with wave.open(str(path), "wb") as stream:
        stream.setparams((channels, width, rate, 0, "NONE", "not compressed"))
        stream.writeframes(raw)
    if encoding == "flac":
        target = path.with_suffix(".flac")
        subprocess.run(["flac", "--silent", "--force", "-o", target, path], check=True)
        return target
    return path


def stop(process):
    if process.poll() is None:
        process.terminate()
        try:
            process.wait(timeout=3)
        except subprocess.TimeoutExpired:
            process.kill()
            process.wait()


def check_case(command, card, rate, channels, bits, transport, encoding, duration_ms=400, playback_device=0):
    target_bits, target_width = FORMATS[transport]
    frames = rate * duration_ms // 1000
    samples = generate_samples(bits, frames, channels)
    expected = pcm_bytes(samples, target_width, target_bits - bits) if target_bits >= bits else None
    frame_width = target_width * channels
    capture_device = 1 - playback_device
    with tempfile.TemporaryDirectory(prefix="loobar-pcm-") as directory:
        base = Path(directory)
        settings = base / "config" / "loobar2000" / "fooyin.conf"
        settings.parent.mkdir(parents=True)
        # A quoted Qt INI string keeps the pipe-separated device identifier intact.
        settings.write_text(
            '[Engine]\n'
            f'AudioOutput="ALSA|hw:{card},{playback_device}|exclusive"\n'
            'OutputVolume=1\nOutputDither=false\nFading=false\nReplayGainMode=0\n',
            encoding="utf-8",
        )
        audio = write_wave(base / "input.wav", samples, rate, bits, channels, encoding)
        environment = dict(os.environ, QT_QPA_PLATFORM="offscreen", APPIMAGE_EXTRACT_AND_RUN="1",
                           LC_ALL="C.UTF-8", QT_LOGGING_RULES="fy.alsa.debug=true;fy.pipeline.debug=true")
        for kind in ("CONFIG", "DATA", "CACHE", "STATE"):
            environment[f"XDG_{kind}_HOME"] = str(base / kind.lower())

        recording = base / "capture.raw"
        capture_log = base / "capture.log"
        app_log = base / "loobar.log"
        proc_status = Path(f"/proc/asound/card{card}/pcm{capture_device}c/sub0/status")
        with capture_log.open("wb") as alsa_log, app_log.open("wb") as logs:
            capture = subprocess.Popen(
                ["arecord", "-q", "-D", f"hw:{card},{capture_device},0", "-r", str(rate), "-c", str(channels),
                 "-t", "raw", "-f", transport, "--period-size=1024", "--buffer-size=8192", recording],
                stderr=alsa_log,
            )
            player = None
            try:
                for _ in range(100):
                    if capture.poll() is not None:
                        raise RuntimeError(f"capture exited: {capture_log.read_text()}")
                    if "RUNNING" in proc_status.read_text():
                        break
                    time.sleep(0.02)
                else:
                    raise RuntimeError("capture did not start")

                player = subprocess.Popen([*command, "--play", audio], env=environment, stdout=logs, stderr=logs)
                deadline = time.monotonic() + 6 + duration_ms / 1000
                data = b""
                while time.monotonic() < deadline:
                    log = app_log.read_text(errors="replace")
                    if expected is None:
                        if "cannot use the required PCM format" in log:
                            return f"rejected lossy format, {frames} input frames"
                    elif recording.exists() and recording.stat().st_size >= len(expected):
                        data = recording.read_bytes()
                        if (position := data.find(expected)) >= 0 and position % frame_width == 0:
                            if f"sampleFormat= {transport}" not in log:
                                raise RuntimeError("the player log did not confirm the requested ALSA transport")
                            return f"{frames} frames, {len(expected)} byte-identical bytes"
                    if player.poll() is not None or capture.poll() is not None:
                        break
                    time.sleep(0.1)

                if expected is not None and (position := data.find(expected[: 8 * frame_width])) >= 0:
                    offset = next((index for index, (ref, observed) in enumerate(zip(expected, data[position:]))
                                   if ref != observed), min(len(expected), len(data) - position))
                    offset -= offset % frame_width
                    reference = expected[offset:offset + 2 * frame_width].hex()
                    observed = data[position + offset:position + offset + 2 * frame_width].hex()
                    print(f"first differing frame: {offset // frame_width} of {frames}; "
                          f"expected {reference}, captured {observed}", file=sys.stderr)
                raise RuntimeError(f"PCM check did not pass\n{log}\n{capture_log.read_text()}")
            finally:
                try:
                    if player is not None:
                        try:
                            subprocess.run([*command, "--command", "File.Exit"], env=environment, timeout=4,
                                           stdout=logs, stderr=logs)
                            player.wait(timeout=3)
                        except subprocess.TimeoutExpired:
                            pass
                        finally:
                            stop(player)
                finally:
                    stop(capture)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--card", type=int, required=True, help="numeric card index of snd-aloop")
    parser.add_argument("--playback-device", type=int, choices=(0, 1), default=0,
                        help="snd-aloop playback device, paired with capture on the other device")
    parser.add_argument("--quick", action="store_true", help="test 44.1 kHz and 96 kHz on each transport")
    parser.add_argument("command", nargs=argparse.REMAINDER, help="loobar2000 binary and optional launcher arguments")
    args = parser.parse_args()
    command = args.command[1:] if args.command[:1] == ["--"] else args.command
    if not command:
        parser.error("specify the player after --")
    # Refuse to send arbitrary samples to a physical device.
    card_name = Path(f"/proc/asound/card{args.card}/id").read_text().strip()
    if card_name != "Loopback":
        parser.error(f"card {args.card} is {card_name}, expected the snd-aloop Loopback card")
    rates = (44100, 96000) if args.quick else RATES
    cases = [(rate, 2, bits, transport, "wav", 400) for rate in rates for bits, transport in TRANSPORTS]
    cases.extend([(48000, 1, 24, "S32_LE", "wav", 400), (96000, 6, 24, "S32_LE", "wav", 400),
                  (48000, 2, 24, "S32_LE", "flac", 400), (96000, 2, 24, "S16_LE", "wav", 400),
                  (44100, 2, 8, "S16_LE", "wav", 400), (48000, 2, 8, "S32_LE", "wav", 400)])
    if not args.quick:
        cases.extend([(44100, 2, 16, "S16_LE", "wav", 3000), (192000, 2, 24, "S32_LE", "wav", 3000),
                      (48000, 2, 32, "S32_LE", "wav", 3000)])
    failed = 0
    for rate, channels, bits, transport, encoding, duration_ms in cases:
        label = f"{encoding} {bits}-bit {rate} Hz {channels}ch {duration_ms}ms -> {transport}"
        try:
            result = check_case(command, args.card, rate, channels, bits, transport, encoding, duration_ms,
                                args.playback_device)
            print(f"PASS {label}: {result}", flush=True)
        except (OSError, RuntimeError, subprocess.SubprocessError) as error:
            failed += 1
            print(f"FAIL {label}: {error}", flush=True)
    print(f"PCM_RESULT passed={len(cases) - failed} failed={failed}", flush=True)
    return int(failed != 0)


if __name__ == "__main__":
    sys.exit(main())
