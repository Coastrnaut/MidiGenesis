# Contract: `lab_tool shortlist-classes [--threshold X]`

Output (stdout, one item per line, deterministic):

```
shortlist classes: threshold 0.200
member anchor class=anchor decision=kept nearest=1.000
member octave_up class=near-copy decision=dropped nearest=0.000
...
class anchor kept=1 dropped=0 keep_rate=1.000 drop_rate=0.000
class near-copy kept=K dropped=D keep_rate=... drop_rate=...
class distinct kept=K dropped=D keep_rate=... drop_rate=...
inversion pair kept: yes
transposed near-copies dropped: all            (or one "filter miss: <member> kept at distance <d>" line each)
shortlist classes: ok                          (or "shortlist classes: FAIL (<reason>)")
```

Exit codes: 0 ok; 1 when the inversion pair is not kept (`inversion pair kept: no (FAIL)`) or no near-copy was dropped;
2 on a bad option (`--threshold` not a number in 0..2).
