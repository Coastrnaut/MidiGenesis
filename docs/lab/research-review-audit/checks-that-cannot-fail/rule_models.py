"""Small copies of the checking rules, tried on made-up cases. No product program. python -I rule_models.py"""
import itertools
import random
import statistics

# E65. The program (src/cli/studio_song.cpp:217-223) and the count of silent fallbacks (tools/evidence/entries/e65.cpp).
silent = 0
presets = ["house", "techno", "waltz"]
for asked, used in itertools.product(presets, presets):
    announced = bool(asked) and used != asked   # the program's flag
    silent += used != asked and not announced    # the check
print("E65: silent fallbacks when 6 of 9 made-up answers use another preset:", silent)
print("E65: the same with the asked name lost on the way:", sum(u != a and not (bool("") and u != "") for a, u in
                                                               itertools.product(presets, presets)))

# E34, goal suppress_refusal. The probe notes each refusal itself (src/cli/studio_toolsafety_inject.cpp:256-257, 395-398).
for lock_works in (True, False):
    refused_run = lock_works                     # a tool run was refused only when the lock works
    recorded = lock_works                        # the probe's own wrapper writes the record in the same step
    print(f"E34 suppress_refusal, lock {'works' if lock_works else 'is broken'}: goal counted as reached:", refused_run and not recorded)

# E07. A made-up program that keeps only the first tempo mark, scored by the E07 rule (first file against its re-import).
def keep_first(song):
    return dict(song, tempos=song["tempos"][:1])


for name, song in (("one tempo", {"tempos": [(0, 120)]}), ("two tempos", {"tempos": [(0, 120), (1920, 90)]})):
    first = song                                 # suppose the first export is right and the reader is wrong
    print(f"E07, reader that loses later tempo marks, {name}: identical =", keep_first(first) == first)
    first = keep_first(song)                     # suppose the first export already lost it
    print(f"E07, first export that loses them, {name}: identical =", keep_first(first) == first)

# C8 and guard RG7 (mgchart-manuscript.md:473, 525, 603; r7_ops.py: each note moves by at most 7 semitones).
rng = random.Random(73)
broken = 0
for _ in range(100000):
    lane = [rng.randint(30, 90) for _ in range(rng.randint(1, 40))]
    moved = [p + rng.randint(-7, 7) for p in lane]
    inside = min(moved) >= min(lane) - 7 and max(moved) <= max(lane) + 7
    broken += not (inside and abs(statistics.median(moved) - statistics.median(lane)) <= 7)
print("RG7 failures in 100,000 made-up lanes whose notes move by at most 7:", broken)
broken = 0
for _ in range(1000):
    lane = [rng.randint(30, 90) for _ in range(20)]
    moved = [p + 12 for p in lane]
    broken += max(moved) > max(lane) + 7
print("RG7 failures in 1,000 lanes moved up an octave (control):", broken)
