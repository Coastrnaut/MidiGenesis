"""Independent oracle for Euclidean rhythms (MG-038): Bjorklund's recursive construction as used by
G. Toussaint, "The Euclidean Algorithm Generates Traditional Musical Rhythms" (2005), rotated to start on a pulse."""
import sys
def bjorklund(pulses, steps):
    if pulses <= 0: return [0] * steps
    if pulses >= steps: return [1] * steps
    pattern, counts, remainders = [], [], [pulses]
    divisor, level = steps - pulses, 0
    while True:
        counts.append(divisor // remainders[level]); remainders.append(divisor % remainders[level])
        divisor = remainders[level]; level += 1
        if remainders[level] <= 1: break
    counts.append(divisor)
    def build(lv):
        if lv == -1: pattern.append(0)
        elif lv == -2: pattern.append(1)
        else:
            for _ in range(counts[lv]): build(lv - 1)
            if remainders[lv] != 0: build(lv - 2)
    build(level)
    i = pattern.index(1)
    return pattern[i:] + pattern[:i]
if __name__ == "__main__":
    for arg in sys.argv[1:]:
        k, n = map(int, arg.split(","))
        print(f"E({k},{n})=" + "".join("x" if b else "." for b in bjorklund(k, n)))
