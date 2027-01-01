"""Run from any directory with Python 3, Zig or g++ and the repository WAVs."""
import csv
import json
from pathlib import Path
import shutil
import subprocess
import wave

tests = Path(__file__).resolve().parent
project = tests.parent
root = project.parents[1]
out = project / ".pio"
out.mkdir(exist_ok=True)
zig = root / "build/host-sdk/ziglang/zig.exe"
compiler = [str(zig), "c++", "-nostdlib++"] if zig.exists() else (
    ["g++"] if shutil.which("g++") else ["zig", "c++", "-nostdlib++"])
exe = out / "show.exe"
subprocess.run(compiler + ["-std=c++17", "-O2", "-UNDEBUG", "-Itests", "-Isrc",
                           "tests/test_show.cpp", "-o", str(exe)], cwd=project, check=True)
pcm = out / "show.pcm"
with pcm.open("wb") as stream:
    for name in ("kick", "snare", "hihat", "ride", "crash"):
        with wave.open(str(root / "audiofiles" / (name + "1.wav")), "rb") as wav:
            size = 24000 if name == "hihat" else 96000
            if wav.getparams()[:4] != (1, 2, 48000, size):
                raise ValueError(name)
            stream.write(wav.readframes(size))

runs = []
for variant, name in [(3, "4 FS · Tap tempo"), (4, "4 FS · A + B"), (2, "2 FS")]:
    result = subprocess.run([str(exe), str(variant), str(pcm)], capture_output=True,
                            encoding="utf-8")
    if result.returncode:
        raise RuntimeError(result.stdout[-500:] + result.stderr)
    stats = list(map(int, result.stderr.split()))
    rows = []
    for line in result.stdout.splitlines():
        frame, key, label, preset, bpm, state, phase, queued, mask = line.split("\t")
        minutes, rest = divmod(int(frame) // 48, 60000)
        time = f"{minutes:02}:{rest//1000:02}.{rest%1000:03}"
        rows.append([time, key, label, preset, "" if state == "Learn" else bpm,
                     state, queued, frame, phase, mask])
    hits = sum((x[1].startswith("FS") or x[1] in ("STOMP", "BACK"))
               and x[2] not in ("Vapautus", "Kaksoisisku") for x in rows)
    print(name, hits, len(rows), stats)
    runs.append(dict(name=name, rows=rows, hits=hits, stats=stats))

docs = root / "docs"
with (docs / "gig-events.csv").open("w", encoding="utf-8-sig", newline="") as stream:
    writer = csv.writer(stream, delimiter=";")
    writer.writerow(["Kokoonpano", "Aika", "Lähde", "Tapahtuma", "Preset", "BPM",
                     "Tila", "Jonossa (0 = ei)", "Äänikehys", "Vaihe", "Äänimaski"])
    for run in runs:
        writer.writerows([run["name"], *row] for row in run["rows"])
template = (tests / "show.html").read_text(encoding="utf-8-sig")
(docs / "gig-test.html").write_text(template.replace("__RUNS__", json.dumps(
    runs, ensure_ascii=False, separators=(",", ":"))), encoding="utf-8")
