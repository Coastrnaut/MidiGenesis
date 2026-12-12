# Research: Offline S5a local-Qwen critic command

## R1 - One source for the S5a text and facts

- Decision: move `kS5aSystem`, `factsFromS4` and `factsText` from `tests/tools/real_validation.cpp` into
  `prompt_kit` (orchestration). The runner calls them; its output stays byte-identical (proved on dev fixtures).
- Rationale: two copies can drift and break the byte-for-byte promise to research.
- Alternative: copy the text into the CLI. Rejected (drift).

## R2 - Where the commands live

- Decision: `studio critique facts` and `studio critique s5a` beside `critique run|list|show` (MG-731).
- Alternative: a new `mg_evidence` command. Rejected: the provider, consent and limits live in the studio CLI.

## R3 - Allowing local:qwen for one command

- Decision: the refusal `studio.provider.unavailable_in_cli` stays for every command except `critique s5a`, which uses
  the local provider directly with a loopback check before connecting.
- Alternative: lift the refusal everywhere. Rejected: out of scope and changes other commands.

## R4 - Loopback check

- Decision: parse the configured base URL; the host must be `127.0.0.1`, `::1` or `localhost`, and after name
  resolution every address must be loopback; redirects are refused. Otherwise exit with `studio.provider.not_loopback`
  (refused class) before any connection.

## R5 - What research asked (E3, E4)

- E3: no released faulted-song writer; research plants by hand under its own amendment.
- E4: S5a maximum output tokens 4096 (default song stages).

## Research ruling §165 part 2 (2026-12-11)

- Source: `docs/lab/research-review-audit/rulings-2026-12-10.md` §165 on `research/paper` (`1f1cf7887`).
- Decision: reference commit `3190b5597` for S5a system text and facts output (FR-011); request-body byte capture of
  real_validation's S5a call before and after (FR-012); build identity in `hashes.json` and a new-segment rule
  (FR-013); loopback-only `local:qwen`, other providers refused (FR-014).
- Alternative rejected: comparing only against the branch base (would not prove equality with the freeze candidate).
