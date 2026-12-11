# Handoff: RP-212

## To engineering

- E1 (proposal, Round 8 placement suggested): an offline command that runs the S5a first-pass critic on one song file
  with `local:qwen` (loopback LM Studio), writing the prompt and reply with hashes, with consent and cost limits as for
  any provider. Acceptance: same system text as `kS5aSystem`; refuses non-loopback endpoints; exit codes in the
  catalog. If not released by T6, research uses path B.
- E2: a released command that prints, for one song file, the fact lines the S5a stage gives the critic (ids, values,
  "!" for out-of-band) byte-for-byte; without it path B is not used.
- E3: confirmation of whether a released command writes the faulted song for one class and size (the six
  `critique_faults` classes) to a file, and with which seed; otherwise research plants by the same rules by hand
  (amendment).
- E4: the S5a stage's maximum output tokens in the released runner settings.
- E5 (finding): the studio CLI refuses `local:qwen` (exit 7, studio.provider.unavailable_in_cli) and `critique run
  --critic role` runs only on mock or replay, so no released studio path measures a local-model critique today.

## To the research lead

- L1: commit `docs/lab/research-review-audit/rp212-qwen-critique-calibration.md` and record its sha256 before T6
  (acceptance: statistic committed before the run).
- L2: the runner path, final family membership and fixtures go in record §9 and §7 as dated amendments before the
  first send.
