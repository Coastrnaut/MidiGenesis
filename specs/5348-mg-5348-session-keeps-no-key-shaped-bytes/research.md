# Research: MG-5348

- Decision: leave the bytes out. Rationale: `blobs/<hash>` promises the bytes of that hash. Alternative: a copy with the key blacked out; it would
  need a second name and a rule in the replay.
- Decision: the four shapes only. Rationale: read in `secret.cpp`: the rule for named values fires on `"key": "C# minor"`, which every song can
  have. The command catalogue that every session keeps has none of the four shapes (searched).
- Decision: patterns on bytes in Python. Rationale: on text, Python's `\b` and `\s` know more letters and spaces than the C++ test; on bytes they
  are the same.
- Decision: the evidence.r7_op tests stay. Rationale: their older client writes the same files as long as no output holds a key.
