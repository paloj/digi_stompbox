"""Embed five mono PCM16 voices at 48 kHz; source files remain unchanged."""
import hashlib
import math
import struct
import wave
from pathlib import Path

TARGET_RATE = 48000
SAMPLE_NAMES = ('kick1', 'snare1', 'hihat1', 'ride1', 'crash1')
PCM_BUDGET_BYTES = 900000  # Leave space for code/fonts in the 1 MiB flash.


def resample(samples, rate):
    if rate == TARGET_RATE:
        return list(samples), 1.0
    if rate != 44100:
        raise ValueError('Supported rates: 44100 or 48000 Hz')
    phases = []
    for phase in range(160):
        weights = []
        for offset in range(-31, 33):
            x = offset - phase / 160
            sinc = math.sin(math.pi * x) / (math.pi * x) if x else 1.0
            window = (0.42 + 0.5 * math.cos(math.pi * x / 32)
                      + 0.08 * math.cos(2 * math.pi * x / 32)) if abs(x) < 32 else 0
            weights.append(sinc * window)
        total = sum(weights)
        phases.append([value / total for value in weights])
    converted = []
    for i in range(round(len(samples) * TARGET_RATE / rate)):
        base, phase = divmod(i * 147, 160)
        converted.append(sum(samples[base + offset] * weight
                             for offset, weight in zip(range(-31, 33), phases[phase])
                             if 0 <= base + offset < len(samples)))
    peak = max(abs(value) for value in converted)
    gain = min(1.0, 32767 / peak) if peak else 1.0
    return [round(value * gain) for value in converted], gain


def generate(root, output):
    output.mkdir(parents=True, exist_ok=True)
    text = '#pragma once\n#include <stdint.h>\n'
    clips = []
    frame_counts = []
    total_bytes = 0
    for name in SAMPLE_NAMES:
        source = root.parent.parent / 'audiofiles' / (name + '.wav')
        digest = hashlib.sha256(source.read_bytes()).hexdigest()
        with wave.open(str(source), 'rb') as stream:
            if (stream.getnchannels(), stream.getsampwidth(), stream.getcomptype()) != (1, 2, 'NONE'):
                raise ValueError(name + '.wav must be uncompressed mono PCM16')
            rate = stream.getframerate()
            data = stream.readframes(stream.getnframes())
        samples = struct.unpack('<%dh' % (len(data) // 2), data)
        samples, gain = resample(samples, rate)
        if not samples:
            raise ValueError(name + '.wav must not be empty')
        total_bytes += len(samples) * 2
        if total_bytes > PCM_BUDGET_BYTES:
            raise ValueError('Combined PCM sample data exceeds the 900000-byte flash budget')
        frame_counts.append(len(samples))
        with wave.open(str(output / (name + '_48k_mono.wav')), 'wb') as stream:
            stream.setparams((1, 2, TARGET_RATE, len(samples), 'NONE', 'not compressed'))
            stream.writeframes(struct.pack('<%dh' % len(samples), *samples))
        text += 'static const int16_t audio_%s[] = {\n' % name
        text += ',\n'.join(','.join(map(str, samples[i:i + 32])) for i in range(0, len(samples), 32))
        text += '\n};\n'
        clips.append('{audio_%s, %d, "%s.wav", "%s", %.9ff}' % (name, len(samples), name, digest, gain))
        print('Audio: %s.wav %d -> %d Hz, %d frames, gain=%.6f, source SHA256=%s' %
              (name, rate, TARGET_RATE, len(samples), gain, digest))
    text += 'struct AudioClip { const int16_t *pcm; uint32_t frames; const char *name; const char *hash; float gain; };\n'
    text += 'static const AudioClip audioClips[] = {\n' + ',\n'.join(clips) + '\n};\n'
    text += 'static constexpr uint32_t audioClipCount = %d;\n' % len(clips)
    text += 'static constexpr uint32_t audioFrames = %d;\n' % max(frame_counts)
    text += 'static const int16_t *const audioPcm[] = {' + ','.join('audio_' + name for name in SAMPLE_NAMES) + '};\n'
    text += 'static constexpr uint32_t audioLengths[] = {' + ','.join(map(str, frame_counts)) + '};\n'
    print('Combined PCM: %d bytes / %d-byte budget' % (total_bytes, PCM_BUDGET_BYTES))
    header = output / 'sample.h'
    if not header.exists() or header.read_text(encoding='ascii') != text:
        header.write_text(text, encoding='ascii')


if __name__ == '__main__':
    import argparse
    parser = argparse.ArgumentParser()
    parser.add_argument('--output', required=True, type=Path)
    args = parser.parse_args()
    generate(Path(__file__).resolve().parent.parent, args.output)
elif 'Import' in globals():
    Import('env')
    root = Path(env.subst('$PROJECT_DIR'))
    output = Path(env.subst('$BUILD_DIR')) / 'generated'
    generate(root, output)
    env.Append(CPPPATH=[str(output)])
