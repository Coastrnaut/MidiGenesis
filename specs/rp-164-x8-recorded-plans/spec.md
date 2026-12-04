# Feature Specification: RP-164 (X8) Offline replay of recorded LLM-written MGL plans on the pinned build

**Feature Branch**: `research/paper` (research ledger feature RP-164; no new branch)

**Created**: 2026-12-03

**Status**: Draft

**Input**: Lead request 2026-12-03: "the paper claims LLM-planned composition but no experiment includes a model. Replay
the recorded, accepted LLM-written MGL plans of MG-286 offline through the PINNED build", with measures (1) validator
acceptance, (2) X1-style determinism, (3) X5-style roundtrip, (4) recorded vs pinned MIDI identity census, (5) plan +
engines vs parser-only arms on the same prompts scored on stated attributes, (6) construct usage; 0 USD, no network.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (research lead brief: answer clarify questions yourself).

- Q: Which project scale names count as the stated mode? → A: minor matches minor or aeolian; major matches major or ionian; any other stated mode (mixolydian) must match exactly; a prompt with no stated mode scores tonic only.
- Q: Which tempo is scored when a plan declares tempo changes? → A: the first tempo of the realised project, against the prompt's tempo hint, satisfied within ±1 BPM (X2 scorer); tempo changes are only counted in construct usage.
- Q: Which cells enter the paired comparison? → A: seeds 2026 (primary, 30 prompts) and 7 (sensitivity, prompts with a cell at that seed); the four extra Qwen seed-7/99 cells of P001-P004 from the first pass are realised and counted in measures 1-4 and 6 but kept out of the paired tables except where their seed is 7 and the prompt has no other seed-7 cell (none expected; checked at run time).
- Q: What statistic accompanies the paired counts? → A: discordant counts b (LLM only) and c (parser only), with an exact two-sided McNemar p labelled exploratory, no multiplicity correction and no intervals; deterministic measures 1-4 are counts only.
- Q: When is a version-1 re-encoding of a pinned realisation trusted for the census? → A: only if the same re-encoder, run in version-2 mode, reproduces the pinned CLI MIDI bytes for every realisation (a 100% self-check); otherwise rows whose two versions can differ (same-pitch overlaps in a track) are not comparable.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Paper author reports what the recorded LLM plans do on the pinned build (Priority: P1)

The paper author needs an experiment in which language-model output actually enters the pipeline. They read
x8-results.md and see, per provider and arm, how many recorded accepted plans the pinned build still accepts, whether
each realises identically twice, whether it survives compile, decompile and recompile, and whether its pinned
realisation equals the MIDI hash recorded when the plan was accepted.

**Why this priority**: It closes the gap "no X experiment includes a model" without spending or new model calls.

**Independent Test**: open x8-results.json; every one of the 183 recorded plan files has a row with acceptance,
determinism, roundtrip and census fields, and the per-arm counts in x8-results.md equal the counts recomputed from
those rows.

**Acceptance Scenarios**:

1. **Given** the 183 recorded plan files, **When** the run finishes, **Then** each has a validation outcome and, if
   accepted, two realisations whose byte identity is recorded.
2. **Given** an accepted plan, **When** it is decompiled and recompiled at its cell seed, **Then** the row records
   identity of canonical note events and the preserved fraction, and decompiler warnings are captured in full.
3. **Given** a realisation, **When** compared with the recorded midi hash, **Then** the row says identical, differs
   (drift) or not comparable with the reason, and drift is reported, never hidden.

---

### User Story 2 - Reader sees plan + engines next to parser-only output on the same prompts (Priority: P1)

A reader wants to know whether letting a model write the plan changes adherence to what the prompt states (tempo
hint, stated key, stated metre). They see paired counts within prompt and within provider, for intention-to-treat
(failed or rejected LLM cells count as not adherent) and per-protocol (realised cells only) separately.

**Why this priority**: It is the only within-prompt comparison of LLM plans against the offline parser the paper can
make at 0 USD.

**Independent Test**: for each provider and attribute the results list n, both-adherent, LLM-only, parser-only and
neither counts for seed 2026 (primary) and seed 7 (sensitivity), under both analysis sets.

**Acceptance Scenarios**:

1. **Given** a prompt whose text states a key, **When** scored, **Then** the declared project key (not an estimate)
   is compared with the stated tonic and, if stated, mode.
2. **Given** the recorded parser-only arms A0-A3, **When** their realisations are not available, **Then** stated
   attribute scores for them are reported as not_estimable with the reason, and pinned-build parser-only proxies
   (named and described) are used instead.
3. **Given** Claude cells and Qwen cells, **When** compared, **Then** no Claude-versus-Qwen contrast is reported.

---

### User Story 3 - Reader sees which MGL constructs each provider used (Priority: P2)

A reader sees per provider and arm the share of plans using each MGL construct (sections, harmony, themes,
transforms, phrases, patches, explicit engines, per-section overrides, energy ramps, tempo changes, metres).

**Why this priority**: It describes what the models actually wrote; descriptive only.

**Independent Test**: the construct table has one row per construct and one column per arm, with counts over the
arm's plan files.

**Acceptance Scenarios**:

1. **Given** the plan files of an arm, **When** counted, **Then** each construct has a plan count and a share.

### Edge Cases

- A recorded plan the pinned validator now rejects: counted as rejected, still reported; excluded from per-protocol.
- A cell with status failed (no plan file): counted in intention-to-treat as not adherent; no realisation.
- A prompt with no stated mode ("in F"): tonic only is scored; mode is "unstated". minor ≡ aeolian, major ≡ ionian; other modes exact.
- A prompt with no stated metre: metre not scored (only P021 6/8 and P028 7/8 state one; "waltz" is not a stated
  metre).
- Recorded hash written with MIDI export version 1 while the pinned CLI writes version 2: compared directly only when
  the two versions are provably identical for that realisation, otherwise through a version-1 re-encoding that passed a 100% version-2 self-check against the pinned CLI bytes,
  otherwise not comparable.
- Census categories: identical = the recorded hash equals the pinned realisation's version-1 bytes (directly, when the
  realisation has no same-pitch overlap, or via the self-checked re-encoder); drift = a comparable pair that differs;
  not comparable = no pinned realisation, or overlaps present and the re-encoder self-check failed.
- A4 (Claude plan followed by critique refinement): not realisable through the pinned CLI; reported as not_estimable.
- Genre: MGL has no genre field, so genre adherence of LLM plans is not_estimable.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The analysis plan `docs/lab/paper/exp/x8-plan.md` MUST be committed before any measurement run and MUST
  state the design (descriptive; one LLM sample per cell; plans generated on an earlier build; tuning prompts), the
  measures, analysis sets, scoring rules and the not_estimable rules.
- **FR-002**: The run MUST verify the sha256 of both pinned binaries and of every input file before running and MUST
  stop if a binary hash differs; it MUST never rebuild.
- **FR-003**: The run MUST make zero outbound connections, use no provider and spend 0 USD; it MUST NOT read the API
  key file.
- **FR-004**: For each of the 183 recorded plan files the run MUST record validator acceptance (`mgl validate`) and
  compile acceptance at the cell seed.
- **FR-005**: For each accepted plan the run MUST realise the plan twice in separate processes and record byte
  identity of the MIDI and identity of canonical note events.
- **FR-006**: For each realisation the run MUST decompile the project, recompile at the cell seed and record identity
  of canonical note events, preserved fraction and the full decompiler warning text.
- **FR-007**: For each realisation the run MUST compare the recorded midi_sha256 with the pinned realisation
  (export-version aware, see Edge Cases) and classify identical / drift / not comparable.
- **FR-008**: The analysis MUST score tempo (first tempo, hint ±1 BPM, X2 scorer), declared key against the stated key and stated
  metre for every LLM cell and every parser-only proxy cell, paired within prompt and seed and within provider,
  reported for intention-to-treat and per-protocol separately, seed 2026 primary and seed 7 sensitivity.
- **FR-009**: The analysis MUST report recorded A0-A3 stated-attribute adherence as not_estimable (no realisations
  recorded, no pinned binary exposes those arms) and MUST describe the parser-only proxies used instead.
- **FR-010**: The analysis MUST count MGL construct usage per provider and arm.
- **FR-011**: Deterministic outcomes (acceptance, determinism, roundtrip, census) MUST be reported as counts without
  Bernoulli intervals; nulls and not_estimable values MUST be stated plainly.
- **FR-012**: Outputs MUST include `x8_run.py`, `x8_analyze.py`, `x8-results.md` and `x8-results.json` with input,
  script and binary hashes; bulky outputs go to the gitignored `out/paper-exp/x8/`.
- **FR-013**: The feature MUST NOT edit the manuscript, argument nodes, the research ledger, docs/lab/round6 or product
  files.

### Key Entities

- **Recorded cell**: one MG-286 row (arm, prompt, seed, status, mgl_sha256, midi_sha256, model).
- **Plan file**: `mgl/<arm>_<prompt>_<seed>.mgl` for each accepted LLM cell.
- **Realisation**: pinned-build MIDI and project of a plan at the cell seed.
- **Prompt attributes**: tempo hint, stated tonic and mode, stated metre of one tuning prompt.
- **Parser-only proxy cell**: pinned-build offline generation of the same prompt and seed without a model.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 183 of 183 plan files have a result row; every per-arm count in the summary matches the rows.
- **SC-002**: The analysis plan commit precedes the first run (commit time earlier than the first logged command).
- **SC-003**: Zero provider calls and 0 USD, stated in the results with the binary hashes.
- **SC-004**: Every measure (1)-(6) has a reported value or an explicit not_estimable with a reason.
- **SC-005**: The census reports the number of identical, drift and not comparable realisations, with drift listed.

## Assumptions

- Pinned build 6e97dd06 binaries in the research worktree are the reference; MG-286 plans were generated earlier
  (2026-12-01/02) on a different build.
- The CLI compile path is the reference realiser; its engine fallback default may differ from the benchmark's
  (fallbacks are counted from compiler output).
- The 30 tuning prompts are not held out; results are descriptive and exploratory, not confirmatory.
- Parser-only proxies: P-text = `generate --prompt TEXT --seed S`; P-hint = the same plus `--tempo HINT` and
  `--preset HINT` when the hint names a preset.
