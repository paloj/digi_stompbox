"""Host checks: python -m unittest discover -s .../audio_latency/tests -v"""
import contextlib
import hashlib
import importlib.util
import io
import math
import re
import struct
import tempfile
import unittest
import wave
from pathlib import Path

PROJECT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("sample_builder", PROJECT / "scripts/sample.py")
builder = importlib.util.module_from_spec(spec)
spec.loader.exec_module(builder)


class Samples(unittest.TestCase):
    def generate(self, project, output):
        with contextlib.redirect_stdout(io.StringIO()):
            builder.generate(project, output)

    def test_all_five_embedded_arrays_match_actual_48k_sources(self):
        sources = [PROJECT.parent.parent / "audiofiles" / (name + ".wav")
                   for name in builder.SAMPLE_NAMES]
        before = [hashlib.sha256(p.read_bytes()).hexdigest() for p in sources]
        with tempfile.TemporaryDirectory() as temporary:
            output = Path(temporary)
            self.generate(PROJECT, output)
            header = (output / "sample.h").read_text()
            for source, digest in zip(sources, before):
                with wave.open(str(source), "rb") as w:
                    expected_frames = 24000 if source.stem == "hihat1" else 96000
                    self.assertEqual((w.getnchannels(), w.getsampwidth(), w.getframerate(), w.getnframes()),
                                     (1, 2, 48000, expected_frames))
                    original = w.readframes(expected_frames)
                with wave.open(str(output / (source.stem + "_48k_mono.wav")), "rb") as w:
                    self.assertEqual(w.getnframes(), expected_frames)
                    self.assertEqual(w.readframes(expected_frames), original)
                array = re.search(r"audio_" + source.stem + r"\[\] = \{(.*?)\};", header, re.S).group(1)
                values = list(map(int, re.findall(r"-?\d+", array)))
                self.assertEqual(struct.pack("<%dh" % len(values), *values), original)
                self.assertIn('{audio_%s, %d, "%s", "%s"' % (source.stem, expected_frames, source.name, digest), header)
            self.assertEqual(before, [hashlib.sha256(p.read_bytes()).hexdigest() for p in sources])

    def bad_source(self, channels=1, frames=96000, rate=48000):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        repo = Path(temporary.name)
        project = repo / "prototype" / "audio_latency"
        project.mkdir(parents=True)
        (repo / "audiofiles").mkdir()
        with wave.open(str(repo / "audiofiles/kick1.wav"), "wb") as w:
            w.setparams((channels, 2, rate, frames, "NONE", "not compressed"))
            w.writeframes(bytes(channels * 2 * frames))
        return project, repo / "out"

    def test_stereo_rejected(self):
        with self.assertRaisesRegex(ValueError, "mono PCM16"):
            self.generate(*self.bad_source(channels=2))

    def test_empty_sample_rejected(self):
        with self.assertRaisesRegex(ValueError, "must not be empty"):
            self.generate(*self.bad_source(frames=0))

    def test_flash_budget_rejected(self):
        with self.assertRaisesRegex(ValueError, "flash budget"):
            self.generate(*self.bad_source(frames=500000))

    def test_unsupported_rate_rejected(self):
        with self.assertRaisesRegex(ValueError, "Supported rates"):
            self.generate(*self.bad_source(rate=32000))

    def test_44k1_conversion_preserves_pitch_and_time(self):
        original = [round(10000 * math.sin(2 * math.pi * 1000 * i / 44100)) for i in range(4410)]
        converted, gain = builder.resample(original, 44100)
        self.assertEqual(len(converted), 4800)
        error = math.sqrt(sum((converted[i] - 10000 * math.sin(2 * math.pi * 1000 * i / 48000)) ** 2
                              for i in range(64, 4736)) / 4672)
        self.assertLess(error, 2)
        self.assertEqual(gain, 1)


if __name__ == "__main__":
    unittest.main()
