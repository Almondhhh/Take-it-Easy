import array
import math
from pathlib import Path
import subprocess
import wave
import imageio_ffmpeg
from statistics import median

root = Path(__file__).resolve().parents[2]
candidates = root / "audio_candidates"
resources = root / "resources/assets/audio"
ffmpeg = imageio_ffmpeg.get_ffmpeg_exe()
rate = 44100

def rms(samples):
    return math.sqrt(sum(sample * sample for sample in samples) / len(samples))


def import_music(source, target, reference_rms=None):
    channels = 2
    raw = subprocess.check_output([ffmpeg, "-loglevel", "error", "-i", str(source),
                                   "-vn", "-ac", str(channels), "-ar", str(rate),
                                   "-f", "s16le", "-"])
    samples = array.array("h")
    samples.frombytes(raw)
    block = rate * channels // 100
    begin, end = 0, len(samples)
    while end-begin > block and max(map(abs,samples[begin:begin+block])) < 46:
        begin += block
    while end-begin > block and max(map(abs,samples[end-block:end])) < 46:
        end -= block
    data = samples[begin:end]
    frames = len(data) // channels
    cross = round(rate * .07)
    for frame in range(cross):
        mix = (frame + 1) / cross
        for ch in range(channels):
            head = frame * channels + ch
            tail = (frames - cross + frame) * channels + ch
            data[tail] = round(data[tail] * (1 - mix) + data[head] * mix)
    data = data[cross * channels:]
    # 在最后约 1 ms 内消除剩余边界阶跃，不产生静音间隙。
    smooth = round(rate * .001)
    for ch in range(channels):
        correction = data[ch] - data[-channels + ch]
        for i in range(smooth):
            index = len(data) - (smooth - i) * channels + ch
            data[index] = max(-32768,min(32767,data[index] + round(correction * (i + 1) / smooth)))
    peak = max(map(abs,data))
    gain = min(1,11000 / max(1,peak))
    if reference_rms is not None:
        gain = min(reference_rms / rms(data), 14000 / peak)
    if gain != 1:
        data = array.array("h",(round(sample * gain) for sample in data))
    with wave.open(str(target),"wb") as output:
        output.setparams((channels,2,rate,0,"NONE","not compressed"))
        output.writeframes(data.tobytes())
    seam = max(abs(data[-channels+i] - data[i]) for i in range(channels))
    print(f"{source.name} -> {target.name}: {len(data)/channels/rate:.2f}s, "
          f"trim {begin/channels/rate:.2f}/{(len(samples)-end)/channels/rate:.2f}s, "
          f"gain {20*math.log10(gain):.1f}dB, peak {max(map(abs,data))}, RMS {rms(data):.0f}, seam {seam}")

def convert_music():
    for original,target in [("menu_bgm.mp3","menu.wav"),("game_bgm1.mp3","kitchen.wav"),
                            ("game_bgm2.mp3","kitchen_level2.wav")]:
        import_music(candidates / original,resources / "bgm" / target)

if __name__ == "__main__":
    from argparse import ArgumentParser
    parser = ArgumentParser()
    parser.add_argument("--expansion", type=Path)
    args = parser.parse_args()
    if args.expansion is None:
        convert_music()
    else:
        bgm = resources / "bgm"
        reference = []
        for name in ("menu.wav", "kitchen.wav", "kitchen_level2.wav"):
            with wave.open(str(bgm / name), "rb") as track:
                samples = array.array("h")
                samples.frombytes(track.readframes(track.getnframes()))
                reference.append(rms(samples))
        print("Reference RMS:", [round(value) for value in reference])
        for short, original, target in (
            ("game_bgm3.mp3", "alex-morgan-coffee-jazz-coffee-shop-music-564274.mp3", "kitchen_level3.wav"),
            ("game_bgm45.mp3", "chill-music-smeraldelion-still-smells-like-summer-504782.mp3", "kitchen_level45.wav"),
        ):
            source = args.expansion / short
            import_music(source if source.is_file() else args.expansion / original, bgm / target, median(reference))
