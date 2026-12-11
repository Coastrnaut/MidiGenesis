# Feature Specification: Offline S5a local-Qwen critic command

**Feature Branch**: `specs/r8-1187-1196` (spec folder `specs/1196-mg-1196-offline-s5a-local-qwen-critic-command`)
**Created**: 2026-12-11
**Status**: Draft
**Input**: MG-1196 (Round 8 backlog), from research handoff RP-212 items E1-E5: an offline command that runs the S5a
first-pass critic on one song file with `local:qwen` on the loopback LM Studio server, and a released command that
prints the S5a fact lines for one song file byte for byte.

## Background

The full-song runner (`real_validation`, a test tool, not a released command) has a stage S5a: a local model reads
the song plan and a list of measured facts and names up to three problems. Research (RP-212) wants to measure how well
a local model critiques songs with planted faults, at 0 USD, using released commands only. Today no released path can
do this: the studio command line refuses `local:qwen` (exit 7, `studio.provider.unavailable_in_cli`) and
`critique run --critic role` runs only on mock or replay (E5).

Answers to research's questions, recorded here so research can cite them:

- E3: the six fault classes are built by the `critique_faults` code in the analysis library. No released command
  writes a faulted song to a file today. This feature does not add one (research plants by the same rules by hand,
  under its own amendment). A later id can add it.
- E4: the S5a stage's maximum output tokens in the released runner settings is 4096 (the S5a row of the default song
  stages).

## Clarifications

### Session 2026-12-11

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: What is "one song file"? → A: one MGL plan file (`.mgl`). The facts come from compiling and measuring it offline
  the way the runner's S3 and S4 stages do (seed 1 unless `--seed` is given); the plan text sent is the file's text.
- Q: Where do the commands live? → A: in the studio command line as `studio critique facts` and `studio critique s5a`,
  the existing critique command family; `s5a` is the only studio command that accepts `local:qwen`.
- Q: How is consent given for a loopback call? → A: the existing local-provider consent record; without it the command
  refuses (exit code of `studio.consent.required`); there is no prompt in the command line.
- Q: What are the default limits? → A: 4096 output tokens, 300 seconds, 0 USD cost cap (local), one request per run.
- Q: Which endpoint is used? → A: the configured LM Studio base URL; default `http://127.0.0.1:1234`; host must be
  127.0.0.1, ::1 or localhost after resolution, and redirects are refused.

### Session 2026-12-11 (research ruling §165)

Research ruling §165 part 2 (`docs/lab/research-review-audit/rulings-2026-12-10.md` on `research/paper`, commit
`1f1cf7887`, 2026-12-11 ~12:15 EST): no objection from the measurement side, on four conditions (a-d). Each answer is
a documented reversible default of this autonomous run.

- Q: What is the reference for "S5a bytes unchanged"? → A: Commit `3190b5597` (the freeze candidate fix merge). The
  expected values are the sha256 of the `kS5aSystem` text at `3190b5597` and the sha256 of each facts-helper output on
  each committed dev fixture, produced by a harness built from `3190b5597`'s helper source in an ordinary agent slot
  (never the frozen bin-root, the freeze worktree or the reserve-build binaries). The values are committed in
  `evidence/reference-3190b5597.tsv` and a test compares against them.
- Q: How are real_validation's S5a request bytes checked? → A: The full request body the runner builds for an S5a call
  on one dev fixture is captured by a loopback stand-in server (or the provider's request serializer) before and after
  the move, and the two captures must be byte-identical. It is a byte check only; the stand-in's reply is never a
  model result. `real_validation fullsong --dry-run` is never used as a no-send probe.
- Q: How are runs on an MG-1196 build kept apart from runs of record? → A: `hashes.json` records the build identity
  (product version and commit); the command's help text and `docs/cli/README.md` state that any run on a build with
  MG-1196 is a new segment, never pooled with frozen-build runs. Runs of record are untouched: they used the frozen
  binaries.
- Q: Can `critique s5a` reach Claude? → A: No; this feature accepts `local:qwen` only and refuses every other provider
  with the existing `studio.provider.unavailable_in_cli` code. If a later id adds a Claude path, it goes through the
  normal cloud consent, budget and cap path.

## User Scenarios & Testing

### User Story 1 - Print the S5a facts for one song (Priority: P1)

A researcher gives one song file and gets the exact fact lines S5a would give the critic: one line per fact, id `F1`,
`F2` and so on, a `!` mark for a fact outside its band, then the fact text.

**Why this priority**: without byte-identical facts, research cannot use the critic results (path B is refused).

**Independent Test**: on the committed dev fixtures, the printed text equals, byte for byte, the facts text the runner
builds for the same song.

**Acceptance Scenarios**:

1. **Given** a valid song file, **When** the facts command runs, **Then** it prints the fact lines and exits 0, and the
   printed bytes equal the runner's facts text for that song.
2. **Given** a missing or unreadable song file, **When** the command runs, **Then** it exits with the catalog's input
   error and prints nothing on standard output.
3. **Given** the same file twice, **When** the command runs twice, **Then** both outputs are identical.

### User Story 2 - Run the S5a critic with the local model (Priority: P1)

A researcher runs the S5a critic on one song file with `local:qwen` on the loopback server. The command sends the
same system text as the runner's S5a stage, the plan and the facts, and writes the prompt, the reply and their sha256
hashes to an output folder.

**Why this priority**: it is the measurement RP-212 needs, at 0 USD.

**Independent Test**: with a loopback stand-in server on the test machine, the written prompt's system text equals the
runner's S5a text byte for byte, the hashes match the files, and no other host is contacted.

**Acceptance Scenarios**:

1. **Given** consent recorded and the loopback server running, **When** the critic command runs on one song, **Then**
   it writes `prompt.json`, `reply.txt` and `hashes.json` and exits 0.
2. **Given** an endpoint that is not loopback (any host other than 127.0.0.1, ::1 or localhost), **When** the command
   runs, **Then** it refuses before any connection and exits with the catalog's refusal code.
3. **Given** no recorded consent, **When** the command runs, **Then** it refuses before any connection.
4. **Given** the server is down or times out, **When** the command runs, **Then** it exits with the catalog's provider
   error, writes the prompt and `hashes.json` (reply hash empty) but no reply, never retries on its own and never switches to another provider.

### Edge Cases

- A reply that is not one JSON object: it is still written as received, with its hash; the command reports the parse
  failure in its summary and exits with the catalog's provider-output code.
- A reply cut at the output-token limit: written as received and marked truncated.
- A song file with no measurable facts: the facts command prints nothing and exits 0; the critic command refuses
  (nothing to critique).
- Holdout paths: never read or written.

## Requirements

### Functional Requirements

- **FR-001**: A released facts command (`studio critique facts --song <file.mgl> [--seed N]`) MUST print, for one song file, the S5a fact lines exactly as the runner's facts
  text builds them (id, `!` or three spaces, fact text, newline per fact).
- **FR-002**: The runner and the released commands MUST share one source for the S5a system text and one for the facts
  text, so they cannot drift; the runner's output stays byte-identical.
- **FR-003**: A released critic command (`studio critique s5a --song <file.mgl> --out <folder> [--seed N]`) MUST send the S5a system text, the plan and the facts to `local:qwen` only.
- **FR-004**: The critic command MUST refuse any endpoint that is not loopback before opening a connection: the host
  must be 127.0.0.1, ::1 or localhost and resolve only to loopback addresses, and redirects are refused. Consent is
  checked first, then loopback, then the request is sent.
- **FR-005**: The critic command MUST require the same consent, time, token and cost limits as any provider call; the
  maximum output tokens default to 4096, as in the S5a stage; the time limit defaults to 300 seconds and the cost
  cap is 0 USD.
- **FR-006**: The critic command MUST write the prompt and the reply as files with their sha256 hashes before printing
  a result; the prompt is written before the request is sent.
- **FR-007**: The critic command MUST never resend on its own and never switch to another provider; a failure is
  reported with an exit code.
- **FR-008**: Every new exit code and diagnostic code MUST be in the exit-code catalog: at least
  `studio.provider.not_loopback` (refused), `studio.critique.no_facts` (refused) and `studio.critique.reply_not_json`
  (provider output); `studio.consent.required` is reused.
- **FR-009**: Existing commands keep their behaviour; in particular the studio refusal of `local:qwen` for every
  command other than `critique s5a` is unchanged.
- **FR-010**: Tests MUST use a loopback stand-in server and dev fixtures only; no test contacts a real model.
- **FR-011**: (research ruling §165 2a) A test MUST show that the S5a system text produced by the shared prompt kit is
  sha256-equal to the S5a system text at commit `3190b5597`, and that the facts helpers' output on every committed dev
  fixture is sha256-equal to `3190b5597`'s output on the same fixture (reference values in
  `evidence/reference-3190b5597.tsv`).
- **FR-012**: (research ruling §165 2b) The request body bytes `real_validation` builds for an S5a call on a dev
  fixture MUST be byte-identical before and after the change. This is a byte check only; a mock or stand-in reply
  never counts as a model result.
- **FR-013**: (research ruling §165 2c) `hashes.json` MUST record the build identity (product version and commit), and
  the command's help and `docs/cli/README.md` MUST state that any run on a build containing MG-1196 is a new segment,
  never pooled with runs of record made on the frozen binaries. The feature MUST NOT touch the frozen bin-root, the
  freeze worktree, the reserve-build binaries or the run folders.
- **FR-014**: (research ruling §165 2d) `local:qwen` MUST be reached only on loopback under the offline-default
  consent (FR-004, FR-005), with no silent fallback to a remote provider; `critique s5a` MUST refuse every provider
  other than `local:qwen` (`studio.provider.unavailable_in_cli`); any later Claude path uses the normal consent,
  budget and cap path.

### Key Entities

- **Fact line**: id (`F1`...), out-of-band mark, fact text.
- **Critic record**: `prompt.json` (system text, user text, model, max tokens), `reply.txt`, `hashes.json` (sha256 of
  each file).

## Success Criteria

- **SC-001**: For 100% of the dev fixture songs, the facts command output equals the runner's facts text byte for byte.
- **SC-002**: The system text in every written prompt equals the S5a text byte for byte.
- **SC-003**: 100% of non-loopback endpoints tried in tests are refused with zero connections opened.
- **SC-004**: Spend is 0 USD; no test or run contacts a host other than loopback.
- **SC-005**: The S5a system-text sha256 and 100% of dev-fixture facts sha256 values equal the `3190b5597` reference.
- **SC-006**: The before and after S5a request-body captures of `real_validation` on the dev fixture are
  byte-identical (0 differing bytes).
- **SC-007**: 100% of `hashes.json` files carry the build identity; 0 non-`local:qwen` providers accepted by
  `critique s5a`; 0 remote fallbacks in tests.

## Assumptions

- Research's measurement runs and planting stay with research (RP-212); this feature only provides the commands.
- Mocks and the stand-in server never count as real model results.
- No dependency on other Round 8 ids.
- Runs of record used the frozen binaries and are unaffected by this feature (research ruling §165 2c).
