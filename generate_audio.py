
import math
import os
import random
import struct
import wave

ROOT = os.path.join("assets", "audio")

SAMPLE_RATE = 44100
CHANNELS = 2


def save_wav(filename, samples):
    os.makedirs(os.path.dirname(filename), exist_ok=True)

    with wave.open(filename, "wb") as wav:
        wav.setnchannels(CHANNELS)
        wav.setsampwidth(2)
        wav.setframerate(SAMPLE_RATE)

        frames = bytearray()

        for sample in samples:
            sample = max(-1.0, min(1.0, sample))
            value = int(sample * 32767)
            frames.extend(struct.pack("<hh", value, value))

        wav.writeframes(frames)


def generate_room_hum():
    duration = 15
    samples = []

    for i in range(SAMPLE_RATE * duration):
        t = i / SAMPLE_RATE

        hum = (
            0.045 * math.sin(2 * math.pi * 55 * t) +
            0.020 * math.sin(2 * math.pi * 110 * t) +
            0.008 * math.sin(2 * math.pi * 165 * t)
        )

        noise = random.uniform(-0.008, 0.008)
        samples.append(hum + noise)

    save_wav(os.path.join(ROOT, "ambience", "room_hum.wav"), samples)


def generate_fluorescent_buzz():
    duration = 12
    samples = []

    for i in range(SAMPLE_RATE * duration):
        t = i / SAMPLE_RATE

        buzz = (
            0.10 * math.sin(2 * math.pi * 120 * t) +
            0.025 * math.sin(2 * math.pi * 240 * t) +
            0.012 * math.sin(2 * math.pi * 360 * t)
        )

        modulation = 0.75 + 0.25 * math.sin(2 * math.pi * 0.35 * t)
        samples.append(buzz * modulation)

    save_wav(os.path.join(ROOT, "ambience", "fluorescent_buzz.wav"), samples)


def generate_footsteps():
    duration = 10
    samples = [0.0] * (SAMPLE_RATE * duration)

    for step_time in [1.0, 2.0, 3.0, 4.0, 6.0, 7.0, 8.0]:
        start = int(step_time * SAMPLE_RATE)

        for j in range(int(0.28 * SAMPLE_RATE)):
            index = start + j

            if index >= len(samples):
                break

            t = j / SAMPLE_RATE
            envelope = math.exp(-t * 17)

            thump = math.sin(2 * math.pi * 65 * t)
            scrape = random.uniform(-1, 1) * math.exp(-t * 35)

            samples[index] += 0.38 * envelope * (0.7 * thump + 0.3 * scrape)

    save_wav(os.path.join(ROOT, "sfx", "distant_footsteps.wav"), samples)


def generate_player_footstep():
    duration = 0.32
    samples = []

    for i in range(int(SAMPLE_RATE * duration)):
        t = i / SAMPLE_RATE

        # A short, heavy shoe impact.
        envelope = math.exp(-t * 19.0)

        low_thump = math.sin(2 * math.pi * 72.0 * t)
        body_thump = math.sin(2 * math.pi * 115.0 * t)

        # Brief surface friction for a more natural step.
        scrape_envelope = math.exp(-t * 38.0)
        scrape = random.uniform(-1.0, 1.0) * scrape_envelope

        impact = (
            0.62 * low_thump +
            0.23 * body_thump +
            0.15 * scrape
        )

        samples.append(0.48 * envelope * impact)

    output_path = os.path.join(
        ROOT,
        "sfx",
        "player_footstep.wav"
    )

    save_wav(output_path, samples)

    print("[AUDIO] Player footstep generated:", output_path)


def generate_player_breathing():
    duration = 8.0
    samples = []

    for i in range(int(SAMPLE_RATE * duration)):
        t = i / SAMPLE_RATE

        # Repeating inhale/exhale breathing cycle.
        cycle = t % 4.0

        if cycle < 1.5:
            phase = cycle / 1.5
            envelope = math.sin(math.pi * phase) ** 2
        elif cycle < 2.0:
            envelope = 0.0
        elif cycle < 3.5:
            phase = (cycle - 2.0) / 1.5
            envelope = math.sin(math.pi * phase) ** 2
        else:
            envelope = 0.0

        # Soft filtered-noise-like breathing texture.
        noise = random.uniform(-1.0, 1.0)

        lowTone = math.sin(2 * math.pi * 85.0 * t)
        airTone = math.sin(2 * math.pi * 170.0 * t)

        breath = (
            noise * 0.55 +
            lowTone * 0.25 +
            airTone * 0.20
        )

        samples.append(0.22 * envelope * breath)

    output_path = os.path.join(
        ROOT,
        "sfx",
        "player_breathing.wav"
    )

    save_wav(output_path, samples)

    print("[AUDIO] Player breathing generated:", output_path)


def generate_distant_noise():
    duration = 12
    samples = [0.0] * (SAMPLE_RATE * duration)

    for event_time in [2.0, 7.5, 10.0]:
        start = int(event_time * SAMPLE_RATE)
        event_duration = 0.8

        for j in range(int(event_duration * SAMPLE_RATE)):
            index = start + j

            if index >= len(samples):
                break

            t = j / SAMPLE_RATE
            envelope = math.exp(-t * 4)

            noise = random.uniform(-1, 1)
            metallic = math.sin(2 * math.pi * (180 + 500 * t) * t)

            samples[index] += 0.32 * envelope * \
                (0.65 * noise + 0.35 * metallic)

    save_wav(os.path.join(ROOT, "sfx", "distant_noise.wav"), samples)


if __name__ == "__main__":
    random.seed()

    print("Generating BACKROOMS audio assets...")

    generate_room_hum()
    generate_fluorescent_buzz()
    generate_footsteps()
    generate_distant_noise()

    print("All four WAV files generated successfully!")
