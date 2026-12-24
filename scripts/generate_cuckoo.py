#!/usr/bin/env python3
"""
Synthesize an original, copyright-free two-tone wooden-flute cuckoo chime
directly into the harbour-chime project (sounds/cuckoo.wav, and optionally
sounds/cuckoo.ogg when oggenc or ffmpeg is installed).

Pure Python standard library (math, struct, wave) - no third-party deps required.
"""

import argparse
import math
import os
import shutil
import struct
import subprocess
import sys
import wave


SAMPLE_RATE = 44100


def _envelope(t: float, duration: float, attack: float, release: float) -> float:
    """Smooth cosine-shaped ADSR-like wooden pipe envelope."""
    if t < 0.0 or t > duration:
        return 0.0
    if t < attack:
        return 0.5 * (1.0 - math.cos(math.pi * (t / attack)))
    if t > duration - release:
        rem = max(0.0, duration - t)
        return 0.5 * (1.0 - math.cos(math.pi * (rem / release)))
    # Subtle natural breath decay across sustain
    sustain_t = (t - attack) / max(1e-6, duration - attack - release)
    return 1.0 - 0.14 * sustain_t


def _render_note(
    freq_hz: float,
    duration_s: float,
    attack_s: float,
    release_s: float,
    amplitude: float,
    pitch_drop_hz: float = 0.0,
) -> list:
    """Render a warm wooden-flute cuckoo syllable using additive synthesis."""
    num_samples = int(round(duration_s * SAMPLE_RATE))
    samples = []
    phase1 = 0.0
    phase2 = 0.0
    phase3 = 0.0
    two_pi = 2.0 * math.pi

    for i in range(num_samples):
        t = i / SAMPLE_RATE
        env = _envelope(t, duration_s, attack_s, release_s)

        # Gentle pitch scoop on onset + slight downward inflection at release
        progress = t / max(1e-6, duration_s)
        onset_scoop = -14.0 * math.exp(-t / 0.018)
        vibrato = 1.6 * math.sin(two_pi * 5.2 * t) * min(1.0, t / 0.06)
        inst_freq = freq_hz + onset_scoop - (pitch_drop_hz * progress * progress) + vibrato

        phase1 += two_pi * inst_freq / SAMPLE_RATE
        phase2 += two_pi * (2.0 * inst_freq) / SAMPLE_RATE
        phase3 += two_pi * (3.0 * inst_freq) / SAMPLE_RATE

        # Stopped wooden flue pipe timbre: strong fundamental, gentle 2nd, soft 3rd
        tone = (
            1.00 * math.sin(phase1)
            + 0.14 * math.sin(phase2 + 0.3)
            + 0.06 * math.sin(phase3 + 0.7)
        )
        # Subtle airy chiff during the attack transient
        chiff = 0.04 * math.exp(-t / 0.015) * math.sin(phase3 * 1.41)

        samples.append(amplitude * env * (tone + chiff) / 1.22)

    return samples


def _render_silence(duration_s: float) -> list:
    return [0.0] * int(round(duration_s * SAMPLE_RATE))


def _apply_soft_room_echo(samples: list, delay_s: float = 0.085, decay: float = 0.16) -> list:
    """Add a very subtle warm wooden-box resonance tail."""
    delay_samples = int(round(delay_s * SAMPLE_RATE))
    out = list(samples) + [0.0] * (delay_samples + int(0.12 * SAMPLE_RATE))
    for i in range(len(samples)):
        out[i + delay_samples] += samples[i] * decay
    return out


def synthesize_cuckoo() -> list:
    """
    Build a classic two-tone cuckoo call:
      "Cuck-" : G5 (~784 Hz), crisp & bright, 145 ms
      pause   : 105 ms
      "-oo"   : E5 (~659.25 Hz, descending minor third), warm & slightly longer, 235 ms
    """
    lead_in = _render_silence(0.025)
    note1 = _render_note(
        freq_hz=783.99,  # G5
        duration_s=0.145,
        attack_s=0.020,
        release_s=0.045,
        amplitude=0.82,
        pitch_drop_hz=8.0,
    )
    gap = _render_silence(0.105)
    note2 = _render_note(
        freq_hz=659.25,  # E5 (minor third below G5)
        duration_s=0.235,
        attack_s=0.024,
        release_s=0.085,
        amplitude=0.88,
        pitch_drop_hz=12.0,
    )
    tail_pad = _render_silence(0.060)

    raw = lead_in + note1 + gap + note2 + tail_pad
    wet = _apply_soft_room_echo(raw, delay_s=0.072, decay=0.14)

    # Normalize cleanly to -1.5 dBFS peak (~0.84) to prevent clipping on small phone speakers
    peak = max((abs(s) for s in wet), default=1.0)
    scale = 0.84 / peak if peak > 0.0 else 1.0
    return [max(-1.0, min(1.0, s * scale)) for s in wet]


def write_wav(path: str, samples: list) -> None:
    os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True)
    with wave.open(path, "wb") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)  # 16-bit signed PCM
        wf.setframerate(SAMPLE_RATE)
        frames = bytearray()
        for s in samples:
            val = int(round(s * 32767.0))
            val = max(-32768, min(32767, val))
            frames.extend(struct.pack("<h", val))
        wf.writeframes(bytes(frames))


def maybe_encode_ogg(wav_path: str, ogg_path: str) -> bool:
    """Optionally transcode WAV to Ogg Vorbis if oggenc or ffmpeg is installed."""
    oggenc = shutil.which("oggenc")
    if oggenc:
        res = subprocess.run(
            [oggenc, "-q", "5", "-o", ogg_path, wav_path],
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
        )
        return res.returncode == 0

    ffmpeg = shutil.which("ffmpeg")
    if ffmpeg:
        res = subprocess.run(
            [ffmpeg, "-y", "-i", wav_path, "-c:a", "libvorbis", "-q:a", "5", ogg_path],
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
        )
        return res.returncode == 0

    return False


def main() -> int:
    script_dir = os.path.dirname(os.path.abspath(__file__))
    default_out = os.path.normpath(os.path.join(script_dir, "..", "sounds", "cuckoo.wav"))

    parser = argparse.ArgumentParser(
        description="Generate the bundled original two-tone cuckoo chime for harbour-chime."
    )
    parser.add_argument(
        "-o",
        "--output",
        default=default_out,
        help="Output WAV path (default: sounds/cuckoo.wav)",
    )
    parser.add_argument(
        "--ogg",
        action="store_true",
        help="Also encode a sibling .ogg file if oggenc or ffmpeg is available.",
    )
    args = parser.parse_args()

    samples = synthesize_cuckoo()
    write_wav(args.output, samples)
    duration_ms = int(round(1000.0 * len(samples) / SAMPLE_RATE))
    print(f"Generated {args.output} ({len(samples)} samples, {duration_ms} ms, {SAMPLE_RATE} Hz mono 16-bit)")

    if args.ogg:
        ogg_path = os.path.splitext(args.output)[0] + ".ogg"
        if maybe_encode_ogg(args.output, ogg_path):
            print(f"Encoded {ogg_path}")
        else:
            print("Note: neither oggenc nor ffmpeg found; skipped .ogg transcode (WAV is ready).")

    return 0


if __name__ == "__main__":
    sys.exit(main())
