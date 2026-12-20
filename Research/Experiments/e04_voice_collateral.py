"""E04 - Where does the engine act on a clean synthetic voice, and how well does it single out a resonance?
Per-ERB-band level change on vowel segments and on fricative segments (level-aligned output)."""
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "Python"))
from zsp import signals as S  # noqa: E402
from zsp.evaluate import compare  # noqa: E402
from zsp.render import render  # noqa: E402

FS = 48000.0


def run(settings, label):
    c = S.voice_like(10.0, FS, seed=5)
    cres = S.Corpus(FS, S.add_resonance(c.audio, FS, 3500, 10, 12), c.segments)
    yc = render(c.audio, FS, settings).aligned()[0]
    yr = render(cres.audio, FS, settings).aligned()[0]
    clean = compare(c, yc)
    withr = compare(cres, yr, resonance_hz=3500)
    v = clean["vowel"]
    print(f"{label:38s} clean vowels: median {np.median(v):+.2f}, worst band {v.min():+.2f} dB @ {clean['centres'][np.argmin(v)]:.0f} Hz;"
          f" fricatives median {np.median(clean.get('fricative', np.zeros(1))):+.2f} |"
          f" res: at {withr['at_resonance']:+.2f}, elsewhere {withr['vowel_median_elsewhere']:+.2f} dB")


if __name__ == "__main__":
    base = {"depth": 1.0, "mode": "control"}
    for extra, label in (({}, "defaults (sens .5 sel .5 char .5 sib .5)"),
                         ({"sibilance": 0.0}, "sibilance protection 0"),
                         ({"sibilance": 0.0, "character": 1.0}, "sib 0, character 1"),
                         ({"sibilance": 0.0, "selectivity": 0.9}, "sib 0, selectivity .9"),
                         ({"sibilance": 0.0, "selectivity": 0.9, "character": 1.0}, "sib 0, sel .9, char 1"),
                         ({"sibilance": 0.0, "sensitivity": 0.3}, "sib 0, sensitivity .3")):
        run(dict(base, **extra), label)
