"""Upload hook tests: mock serial/USB so tests never reset or flash a device."""
import importlib.util
from pathlib import Path
from types import SimpleNamespace
import unittest
from unittest.mock import MagicMock, patch
import serial

spec = importlib.util.spec_from_file_location("dfu_hook", Path(__file__).resolve().parents[1] / "scripts/dfu_upload.py")
hook = importlib.util.module_from_spec(spec)
spec.loader.exec_module(hook)


class DfuUpload(unittest.TestCase):
    def test_serial_identity_before_boot_and_fragmented_response(self):
        port = MagicMock()
        port.read.side_effect = [b"startup\nDIGI_STOMP", b"BOX_F405 BOOT_API=1\n"]
        factory = MagicMock()
        factory.return_value.__enter__.return_value = port
        with patch.object(serial, "Serial", factory):
            hook.request_dfu("COM4")
        self.assertEqual([call.args[0] for call in port.write.call_args_list], [b"?\n", b"b\n"])
        self.assertTrue(port.dtr)
        factory.return_value.__exit__.assert_called_once()

    def test_unrecognized_serial_device_never_gets_boot_command(self):
        port = MagicMock()
        port.read.return_value = b"different device\n"
        factory = MagicMock()
        factory.return_value.__enter__.return_value = port
        with patch.object(serial, "Serial", factory), \
                patch.object(hook.time, "monotonic", side_effect=[0, 0.1, 0.2, 0.4]):
            with self.assertRaisesRegex(RuntimeError, "No boot command sent"):
                hook.request_dfu("COM4", identity_timeout=0.3)
        self.assertEqual([call.args[0] for call in port.write.call_args_list], [b"?\n"])

    def test_busy_monitor_reports_actionable_error(self):
        with patch.object(serial, "Serial", side_effect=serial.SerialException("busy")):
            with self.assertRaisesRegex(RuntimeError, "close its serial monitor"):
                hook.request_dfu("COM4")

    def test_already_dfu_supports_first_manual_install_without_serial(self):
        with patch.object(hook, "dfu_present", return_value=True), patch.object(hook, "request_dfu") as request:
            hook.ensure_dfu("COM4", "dfu-util")
        request.assert_not_called()

    def test_waits_for_rom_enumeration_after_serial_request(self):
        with patch.object(hook, "dfu_present", side_effect=[False, False, True]), \
                patch.object(hook, "request_dfu") as request, patch.object(hook.time, "sleep"):
            hook.ensure_dfu("COM4", "dfu-util")
        request.assert_called_once_with("COM4", 115200)

    def test_enumeration_timeout_gives_recovery_instructions(self):
        with patch.object(hook, "dfu_present", return_value=False), patch.object(hook, "request_dfu"):
            with self.assertRaisesRegex(RuntimeError, "BOOT0\\+RESET"):
                hook.ensure_dfu("COM4", "dfu-util", wait_seconds=0)

    def test_only_actual_rom_dfu_is_accepted(self):
        for text, expected in [("Found DFU: [0483:df11] ver=2200", True),
                               ("Found Runtime: [0483:5740]", False),
                               ("Cannot open DFU device 0483:df11", False)]:
            with self.subTest(text=text), patch.object(hook.subprocess, "run", return_value=SimpleNamespace(stdout=text, stderr="")):
                self.assertEqual(hook.dfu_present("dfu-util"), expected)

    def test_stlink_bypasses_serial_and_usb_probe(self):
        env = MagicMock()
        env.subst.return_value = "stlink"
        with patch.object(hook, "ensure_dfu") as ensure:
            hook.before_upload([], [], env)
        ensure.assert_not_called()
        env.GetProjectOption.assert_not_called()

    def test_configured_manual_mode_bypasses_automation(self):
        env = MagicMock()
        env.subst.return_value = "dfu"
        env.GetProjectOption.return_value = "no"
        with patch.object(hook, "ensure_dfu") as ensure:
            hook.before_upload([], [], env)
        ensure.assert_not_called()


if __name__ == "__main__":
    unittest.main()
