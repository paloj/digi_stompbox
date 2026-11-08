"""Use the installed ARM compiler to execute constexpr mixer assertions."""
import os
from pathlib import Path
import shutil
import subprocess
import unittest


class Mixer(unittest.TestCase):
    def compile_assertions(self, filename):
        project = Path(__file__).resolve().parents[1]
        compiler = shutil.which("arm-none-eabi-g++")
        if not compiler:
            executable = "arm-none-eabi-g++.exe" if os.name == "nt" else "arm-none-eabi-g++"
            candidate = Path.home() / ".platformio/packages/toolchain-gccarmnoneeabi/bin" / executable
            if candidate.exists():
                compiler = str(candidate)
        if not compiler:
            self.skipTest("Install the project's PlatformIO ARM toolchain first")
        result = subprocess.run([compiler, "-std=c++14", "-Wall", "-Wextra", "-Werror", "-fsyntax-only",
                                 "-I" + str(project / "src"),
                                 str(project / "tests" / filename)],
                                capture_output=True, text=True, timeout=30)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)

    def test_real_mixer_overlap_retrigger_and_pcm_limits(self):
        self.compile_assertions("test_voice_mixer.cpp")

    def test_play_modes_and_encoder_button_filters(self):
        self.compile_assertions("test_panel_logic.cpp")

    def test_leading_edge_gate_and_long_play_patterns(self):
        self.compile_assertions("test_hit_gate.cpp")

    def test_grooves_cymbal_choice_and_crash_intervals(self):
        self.compile_assertions("test_grooves.cpp")

    def test_foot_clock_modes_tempo_rates_and_wrap(self):
        self.compile_assertions("test_groove_clock.cpp")

    def test_persistent_settings_validation_and_torn_writes(self):
        self.compile_assertions("test_settings.cpp")

    def test_oled_cold_start_delayed_ack_and_missing_module(self):
        self.compile_assertions("test_panel_startup.cpp")
