# Research: `studio lab control` and `studio lab perturb` (MG-919)

- **D1 Control draws.** Decision: the core RandomStream (xoshiro256**) is the generator E59 uses through
  stats.RandomStream; `below(n)` is reproduced as the core gives it. Rationale: E59 was written against the core stream.
- **D2 Python random port.** Decision: MT19937 with init_by_array of the seed's 32-bit words, getrandbits(k) as CPython
  (k <= 32: one word shifted; up to 64: two words little-end first), _randbelow_with_getrandbits (k = n.bit_length(),
  rejection), sample with CPython's set-size rule (pool when n <= setsize, else set rejection), choice as
  seq[_randbelow(len)], randint(a, b) = a + _randbelow(b - a + 1). A draw test pins outputs for several seeds.
- **D3 Shape arithmetic.** Decision: E59's `math.ceil(max_end / ppq / bar_q) * bar_q` in IEEE doubles in the same order;
  total = int(quarters * 480); beat = 1920 // den; bar = beat * num; eighth = 240.
- **D4 Swap pair.** Decision: MG-918's planSections (E02 sections with start bars), first pair (i < j) with equal bars and
  different TYPE; bar ticks = ppq * 4 * num // den of the song's first metre (4/4 when none).
- **D5 Names.** constant = chord, transpose-top = transpose; strengths by level 1..3.
- **D6 Oracle.** A scratch script imports e59/e64/e02 analysis.py from the unchanged tree, realises nothing itself (the
  songs are MG-917's committed real-studio fixtures plus synthetic songs) and writes expected sha256 values.
