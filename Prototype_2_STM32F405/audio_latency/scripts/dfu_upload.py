"""PlatformIO pre-upload: identify this firmware over CDC, request ROM DFU.

Does not flash anything itself; the existing dfu-util upload action does that.
Import-safe functions allow host tests without USB/serial side effects.
"""
import re
import subprocess
import sys
import time
from pathlib import Path

IDENTITY = b"DIGI_STOMPBOX_F405 BOOT_API=1"


def dfu_present(executable):
    result = subprocess.run([str(executable), "-l"], capture_output=True, text=True,
                            timeout=4, check=False)
    return bool(re.search(r"Found DFU:\s*\[0483:df11\]", result.stdout + result.stderr, re.I))


def request_dfu(port, baud=115200, identity_timeout=5):
    import serial  # Already bundled with PlatformIO Core.
    try:
        with serial.Serial(port, baudrate=baud, timeout=0.1, write_timeout=1) as connection:
            connection.dtr = True
            connection.reset_input_buffer()
            connection.write(b"?\n")
            connection.flush()
            deadline = time.monotonic() + identity_timeout
            received = b""
            while time.monotonic() < deadline:
                received = (received + connection.read(256))[-4096:]
                if IDENTITY in received:
                    connection.write(b"b\n")
                    connection.flush()
                    return
    except serial.SerialException as error:
        raise RuntimeError("Cannot open/use %s: close its serial monitor first. %s" % (port, error)) from error
    raise RuntimeError("%s did not identify as this project's boot-capable firmware. "
                       "No boot command sent. For the first v12 install use BOOT0+RESET, "
                       "then upload again." % port)


def ensure_dfu(port, executable, baud=115200, wait_seconds=15):
    if dfu_present(executable):
        print("STM32 ROM DFU already present; serial command not needed.")
        return
    print("Requesting STM32 ROM DFU from %s (verified firmware identity)..." % port)
    request_dfu(port, baud)
    deadline = time.monotonic() + wait_seconds
    while time.monotonic() < deadline:
        if dfu_present(executable):
            print("STM32 ROM DFU ready; continuing normal dfu-util upload.")
            return
        time.sleep(0.25)
    raise RuntimeError("ROM DFU did not enumerate. Check USB/WinUSB driver. "
                       "Recover with BOOT0+RESET; the serial command requires running firmware.")


def before_upload(source, target, env):
    if env.subst("$UPLOAD_PROTOCOL") != "dfu":
        return  # ST-Link should never open a serial port or request DFU.
    if env.GetProjectOption("custom_boot_auto", "yes").lower() not in ("1", "yes", "true"):
        print("Automatic boot request disabled; enter DFU manually.")
        return
    package = env.PioPlatform().get_package_dir("tool-dfuutil")
    executable = Path(package) / "bin" / ("dfu-util.exe" if sys.platform == "win32" else "dfu-util")
    port = env.get("UPLOAD_PORT") or env.GetProjectOption("custom_boot_port", "COM4")
    ensure_dfu(port, executable,
               int(env.GetProjectOption("custom_boot_baud", "115200")),
               float(env.GetProjectOption("custom_dfu_wait", "15")))


if "Import" in globals():
    Import("env")
    env.AddPreAction("upload", before_upload)
