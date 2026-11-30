"""Independent test oracle for mg::RandomStream (MG-019): SplitMix64 seeding + xoshiro256**.
Reference: https://prng.di.unimi.it/ (public domain algorithms by Blackman & Vigna)."""
import sys
M = (1 << 64) - 1
def splitmix(state):
    state = (state + 0x9E3779B97F4A7C15) & M
    z = state
    z = ((z ^ (z >> 30)) * 0xBF58476D1CE4E5B9) & M
    z = ((z ^ (z >> 27)) * 0x94D049BB133111EB) & M
    return state, z ^ (z >> 31)
def rotl(x, k): return ((x << k) | (x >> (64 - k))) & M
def stream(seed):
    s = []
    st = seed
    for _ in range(4):
        st, v = splitmix(st); s.append(v)
    while True:
        r = (rotl((s[1] * 5) & M, 7) * 9) & M
        t = (s[1] << 17) & M
        s[2] ^= s[0]; s[3] ^= s[1]; s[1] ^= s[2]; s[0] ^= s[3]; s[2] ^= t; s[3] = rotl(s[3], 45)
        yield r
if __name__ == "__main__":
    seed = int(sys.argv[1]) if len(sys.argv) > 1 else 0
    g = stream(seed)
    print(" ".join(hex(next(g)) for _ in range(3)))
