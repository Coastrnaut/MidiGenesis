"""E17: are the songs of the two arms the same files? Compares each boundary-aware MIDI file with its default twin."""
import os, sys, hashlib
from collections import defaultdict
base = sys.argv[1] + "/realised/"
for part in ("original", "variant"):
    same, all_, songs = 0, 0, defaultdict(lambda: [0, 0])
    for f in sorted(os.listdir(base + part)):
        if "_boundary-aware_" not in f or not f.endswith(".mid"): continue
        twin = f.replace("_boundary-aware_", "_default_")
        eq = open(f"{base}{part}/{f}", "rb").read() == open(f"{base}{part}/{twin}", "rb").read()
        s = f.split("_")[0]; all_ += 1; same += eq; songs[s][0] += eq; songs[s][1] += 1
    print(part, "pairs", all_, "byte-identical", same, "; songs with any different file:", [s for s, (a, b) in songs.items() if a < b])
