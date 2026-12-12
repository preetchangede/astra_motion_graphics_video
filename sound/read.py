"""Record one line per take with a blended synthetic narrator. Run with the ONNX models in build/tts."""

from pathlib import Path
import sys
import numpy as np
import soundfile as sf


def script():
    rows = []
    for l in Path("sound/lines.txt").read_text().splitlines():
        if l.strip() and not l.startswith("#"):
            t, v, s = l.strip().split("|")
            rows.append((float(t), float(v), s))
    return rows


def record():
    rows = script()
    if any(
        not (Path("art/voice") / f"{i:02}.flac").exists() or "all" in sys.argv or str(i) in sys.argv
        for i in range(len(rows))
    ):
        import onnxruntime as ort
        from kokoro_onnx import Kokoro

        opts = ort.SessionOptions()
        opts.intra_op_num_threads = 3
        opts.inter_op_num_threads = 1
        opts.add_session_config_entry("session.intra_op.allow_spinning", "0")
        sess = ort.InferenceSession("build/tts/kokoro-v1.0.onnx", opts, providers=["CPUExecutionProvider"])
        k = Kokoro.from_session(sess, "build/tts/voices-v1.0.bin")
        style = k.voices["af_heart"] * 0.56 + k.voices["af_nicole"] * 0.34 + k.voices["af_bella"] * 0.10
    takes = Path("art/voice")
    takes.mkdir(parents=True, exist_ok=True)
    guide = np.zeros(24000 * 156, np.float32)
    for i, (t, v, s) in enumerate(rows):
        p = takes / f"{i:02}.flac"
        if not p.exists() or "all" in sys.argv or str(i) in sys.argv:
            y, sr = k.create(s, voice=style, speed=v, lang="en-us")
            a = np.nonzero(abs(y) > 0.003)[0]
            y = y[max(0, a[0] - 1000) : a[-1] + 3000]
            y = y * (0.78 / np.max(abs(y)))
            sf.write(p, y, sr, subtype="PCM_24")
        y, sr = sf.read(p)
        at = round(t * sr)
        guide[at : at + len(y)] += y
        stop = t + len(y) / sr
        gap = (rows + [(149.0, 0, "")])[i + 1][0] - stop
        print(f"{i:2}  {t:6.2f} -> {stop:6.2f}   {gap:4.2f}  {s}", flush=True)
    sf.write("build/talk.wav", guide, 24000)


if __name__ == "__main__":
    record()
