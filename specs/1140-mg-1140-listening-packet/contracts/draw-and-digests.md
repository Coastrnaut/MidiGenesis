# Contract: draw and digests (b5 Revision 3)

- Generator: xoshiro256** seeded by SplitMix64; `below(n)` rejection with threshold `(2^64 - n) mod n`.
- Full shuffle: for i = len down to 2: j = below(i); swap(v[i-1], v[j]). Partial draw k: for i in 0..min(k,len)-1:
  j = i + below(len - i); swap(v[i], v[j]); keep first k.
- Draw stream calls, in order: below(2) per two-row brief (brief byte order); partial draw 20 if > 20 briefs; partial
  draw 10 lanes if > 10 present; below(size) per present lane; partial draw (10 - picks) over the rest.
- Order stream calls, in order: shuffle(sides = floor(n/2) x O_on_A then ceil(n/2) x O_on_B); shuffle(trials in brief
  order); shuffle(part B picks: stratum then fill); codes A01..An then B01..Bm, 6 x ALPHABET[below(31)], ALPHABET
  `23456789ABCDEFGHJKMNPQRSTUVWXYZ`, whole-code redraw on collision.
- `selection_sha256` = sha256(ASCII `{"part_a": [..], "part_b": [..]}`, Python `json.dumps(sort_keys=True)` bytes:
  `", "` and `": "` separators, strings sorted by code point).
- `mapping_sha256` = sha256(sorted lines `name\tsource_sha256`, LF-joined, final LF) over all 2n + m WAVs.
