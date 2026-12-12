# Data model: MG-1204

- **Shard**: test name (`<check>` for K = 1, `<check>_K` for K = 2..4), K, N = 4, WORK `mg752_cp<K>` (parity) or `mg752_ar<K>` (replay), temporary
  root `<WORK>_tmp` (short names keep the e057 archive export under the Windows 260-character path limit in the gate), PROCESSORS 6, COST, TIMEOUT 900 (unchanged), pass pattern unchanged.
- **Case (parity)**: index i in catalog order (examples of every command, then 5 refusal cases), folder `e<i:03d>`;
  belongs to shard (i mod N) + 1.
- **Unit (replay)**: index u over the deduplicated songs in sorted file order, then the hazards unseeded-random,
  wall-clock, post-processing; belongs to shard (u mod N) + 1.
- **Shard summary**: the last stdout line, JSON with the old keys plus `shard`.
