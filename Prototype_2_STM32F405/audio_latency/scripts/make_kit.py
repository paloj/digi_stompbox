"""Create a DSB1 or DSB2 pack with optional tom_high, tom_mid and tom_low WAVs."""
import argparse
from pathlib import Path
import struct
import wave
import zlib
from sample import SAMPLE_NAMES, resample

MAX_BYTES = 2 * 1024 * 1024 - 256
RAM_BYTES = 320 * 1024

def encode(folder):
    lengths, data = [], bytearray()
    toms=("tom_high","tom_mid","tom_low")
    extended=any((folder/(name+".wav")).exists() for name in toms)
    for name in list(SAMPLE_NAMES)+(list(toms) if extended else []):
        path = folder / (name + ".wav")
        if name in toms and not path.exists():
            lengths.append(0)
            continue
        with wave.open(str(path), "rb") as wav:
            n = wav.getnframes()
            if (wav.getnchannels(), wav.getsampwidth(), wav.getcomptype()) != (1, 2, "NONE"):
                raise ValueError(f"{path}: expected mono PCM16")
            if not 0 < n <= MAX_BYTES // 2:
                raise ValueError(f"{path}: empty or too long")
            raw = wav.readframes(n)
            if len(raw) != 2*n:
                raise ValueError(f"{path}: truncated data")
            samples, _ = resample(struct.unpack(f"<{n}h", raw), wav.getframerate())
        lengths.append(len(samples))
        data.extend(struct.pack(f"<{len(samples)}h", *samples))
        if len(data) > MAX_BYTES:
            raise ValueError("Kit exceeds the QSPI slot")
    prefix = (b"DSB2"+b"".join(n.to_bytes(3,"little") for n in lengths) if extended
              else struct.pack("<4s6I", b"DSB1", 48000, *lengths))
    return prefix + struct.pack("<I", zlib.crc32(prefix + data)) + data

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    parser.add_argument("output", type=Path, help="new directory for SD card files")
    parser.add_argument("--cache", action="store_true", help="permit storage in U7 upper 4 MiB")
    args = parser.parse_args()
    pack = encode(args.folder)
    if len(pack)-32 > RAM_BYTES and not args.cache:
        parser.error("Over 320 KiB. Shorten samples or add --cache for a dedicated W25Q64.")
    args.output.mkdir(parents=True, exist_ok=False)
    (args.output/"KIT.DSB").write_bytes(pack)
    if args.cache:
        (args.output/"CACHE.OK").write_text("DigiStompBox cache v1", encoding="ascii")
    print(f"{len(pack)-32} PCM bytes. Copy the contents of {args.output} to the FAT32 root.")
