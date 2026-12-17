import array
import argparse
import math
from pathlib import Path
import subprocess
import tempfile
import wave
from zipfile import ZipFile

import imageio_ffmpeg

ROOT = Path(__file__).resolve().parents[2]
TARGET = ROOT / "resources/assets/audio"
RATE = 44100
INTERFACE = "interface-sounds"
JINGLES = "music-jingles"
RPG = "rpg-audio"
SOUNDS = {
    "ui_click": (INTERFACE, "click_001.ogg", .30),
    "pickup": (INTERFACE, "pluck_002.ogg", .30),
    "cook_start": (RPG, "chop.ogg", .40),
    "ready_chime": (INTERFACE, "confirmation_002.ogg", .55),
    "serve": (JINGLES, "Pizzicato jingles/jingles_PIZZI03.ogg", 1.25),
    "error_soft": (INTERFACE, "error_004.ogg", .30),
    "expired": (INTERFACE, "minimize_004.ogg", .48),
    "rush": (INTERFACE, "maximize_005.ogg", .50),
    "burn_warning": (INTERFACE, "bong_001.ogg", .47),
    "burn": (INTERFACE, "close_004.ogg", .46),
    "success": (JINGLES, "Steel jingles/jingles_STEEL03.ogg", 4.0),
    "victory_3star": (JINGLES, "Steel jingles/jingles_STEEL07.ogg", 4.0),
    "fail": (JINGLES, "Steel jingles/jingles_STEEL12.ogg", 3.0),
}


def convert(source, target, limit, ceiling):
    samples = array.array("h")
    samples.frombytes(subprocess.check_output([imageio_ffmpeg.get_ffmpeg_exe(), "-loglevel", "error",
        "-i", str(source), "-ac", "1", "-ar", str(RATE), "-f", "s16le", "-"]))
    inside = [i for i, value in enumerate(samples) if abs(value) > 90]
    start = max(0, inside[0] - RATE // 200)
    tail = min(inside[-1] + RATE // 100, start + round(RATE * limit))
    output = samples[start:tail]
    peak = max(map(abs, output))
    gain = min(1.0, ceiling / peak)
    fade_in, fade_out = round(.004 * RATE), min(len(output)//4, round(.055 * RATE))
    for i, value in enumerate(output):
        envelope = min(1.0, i / fade_in, (len(output) - i - 1) / fade_out)
        output[i] = round(value * envelope * gain)
    with wave.open(str(target), "wb") as dst:
        dst.setparams((1, 2, RATE, 0, "NONE", "not compressed"))
        dst.writeframes(output.tobytes())
    print(f"{target.name} | {source.name} | {len(samples)/RATE:.3f} -> {len(output)/RATE:.3f}s"
          f" | {20*math.log10(gain):.1f} dB | peak {max(map(abs, output))}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--candidates", type=Path, default=ROOT / "audio_candidates")
    parser.add_argument("--victory", action="store_true")
    args = parser.parse_args()
    licenses = TARGET / "licenses"
    licenses.mkdir(exist_ok=True)
    packs = (JINGLES,) if args.victory else (INTERFACE, JINGLES, RPG)
    for pack in packs:
        with ZipFile(args.candidates / f"kenney_{pack}.zip") as archive:
            license_text = archive.read("License.txt")
            if b"CC0" not in license_text:
                raise ValueError(f"Missing CC0 indication: {pack}")
            (licenses / f"kenney_{pack}.txt").write_bytes(license_text)
            with tempfile.TemporaryDirectory(dir=ROOT / "build") as temp:
                for target, (source_pack, track, limit) in SOUNDS.items():
                    if source_pack != pack or (args.victory and target not in {"serve","success","victory_3star"}):
                        continue
                    source = Path(temp) / Path(track).name
                    source.write_bytes(archive.read(f"Audio/{track}"))
                    ceiling = 13000 if target == "burn_warning" else 8500
                    convert(source, TARGET / "sfx" / f"{target}.wav", limit, ceiling)
                if args.victory:
                    preview = ROOT / "build/b4-audio-audition"
                    preview.mkdir(exist_ok=True)
                    for track in ("Steel jingles/jingles_STEEL03.ogg", "Steel jingles/jingles_STEEL07.ogg",
                                  "Pizzicato jingles/jingles_PIZZI07.ogg"):
                        source = Path(temp) / Path(track).name
                        source.write_bytes(archive.read(f"Audio/{track}"))
                        convert(source, preview / source.with_suffix(".wav").name, 4.0, 8500)
