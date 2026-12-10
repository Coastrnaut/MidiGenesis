# SMF oracle contract fixtures (MG-1037)

Hand-built byte fixtures for the independent SMF oracle (`mg_oracle_smf`, standard C++ only). Every byte in
`hex/*.hex` was typed by hand from the SMF 1.0 structure; comments give each event's delta and absolute tick so a
reviewer can recount it. The S-6 cases (G09, G10a-c, G14) follow `docs/lab/research-review-audit/s6-golden-cases.md`
at research/paper 41942816c (sha256 9fad50fa81aa470d30534d5d94f85d395de802cd299e9d40206251d6fb65ff6c); T1-T8 follow
`docs/lab/research-review-audit/rev10-round8-handoff.md` section 2. G17 reuses `../planted/corrupt_*.mid` unchanged.
No byte here was written by product code, and the product SMF reader and writer were not read.

- `mid/*.mid` were produced once from `hex/` with `mg_oracle_smf --hex2mid`; `manifest.sha256` pins them and the nine
  corrupt files. The check `oracle.smf_contract` (SmfContract.cmake) re-derives each `.mid` from its hex listing and
  refuses a digest mismatch.
- `expected/` holds hand-written outputs (written before the code); `planted/` holds wrong expectations that the check
  must reject; `cases.txt` lists cases, planted rows and mutation runs.
- To add a case: write `hex/<name>.hex`, run `--hex2mid`, add the sha256 line, write the expected output by hand, add
  a `case` row and a `mutate` row.
