# Feature Specification: E63 parser-only route on held-out phrasings

**Feature Branch**: `feat/mg-800-824-paper-pipeline`

**Created**: 2026-12-06

**Status**: Draft (pre-built before MG-769 and MG-776)

**Input**: MG-817 (R6-226); kind experiment; cost offline. Runs the preregistered entry E63
(docs/lab/round6/experiments-r6.md#e63, frozen entry sha256
`85ea91ddefbab8fcf81196705743220b8a7e09a78036ec8bf4a79922ba54f0d9` in scripts/experiments/frozen.json) unchanged: the
parser-only stand-in P-text realises the 10 committed held-out prompts P031..P040 and the 30 sealed briefs (unsealed by
MG-776 after the evidence build), and the 30 tuning prompts P001..P030 as the comparator (the E57 tuning rate,
MG-812), three seeds each; every realisation is scored against the attributes its own prompt text states. Evidence
weight contrast, claim family C01-R3; the result records the raw p of the one primary only (Holm runs once in the
evidence pack).

## Divergence note

Pre-built before MG-769 and MG-776 (schedule rule 1). E63 reads the 30 sealed briefs, which enter the repository only
after the evidence build: until then every test uses a synthetic stand-in holdout (the MG-776 stand-in layout) and the
analysis takes the holdout folder as a parameter. The real holdout is never opened, listed or hashed by this feature.
Specify..implement run now; the named test passes on development fixtures (a simulated studio CLI and a planted root
with a synthetic stand-in holdout, run with the slot's Release binaries; dry runs, never of record). The registered run
on the R6-230 evidence build after the MG-776 unseal and its result
docs/lab/engineering/rounds/round6/results/E-63/result.md remain the only open task. MG-812 (E57) is the predecessor
whose tuning-prompt scoring rule E63 reuses; its run of record is also still open, so the E57 equality check is
recorded as not estimable until E57 has a recorded result.

## Preregistration notes (the frozen entry is not edited)

1. The entry names the held-out sidecar at scripts/r6/corpus/holdout_attributes.json; the same R6-220 sidecar now lives
   at scripts/experiments/holdout_attributes.json (folder renamed 2026-12-05).
2. The entry states "the two held-out sources reported separately and together" and a one-sided non-inferiority test
   "(tost method, lower side only)"; the product statistics have no two-sample bootstrap TOST, so the lower side is
   computed in the analysis as the percentile bootstrap of the difference of prompt-level means with prompts resampled
   within each set (the entry's own fallback method), and its one-sided p is the bootstrap share at or below -0.15.
3. The entry's support predicate names the Holm-adjusted p; the entry result carries the raw p and the lower bound, and
   its outcome uses the raw p (Holm runs once in the evidence pack, as for every Round 6 entry).
4. The E57 equality check at seed 2026 needs a P-text run at seed 2026 on the tuning prompts, which is not one of the
   three primary seeds; it runs as an extra check and never enters the primary.

## Clarifications

### Session 2026-12-06

Answered by the feature agent as reversible lead decisions (autonomous run; recommended option taken each time).

- Q: How does the analysis receive the sealed briefs before and after the unseal? → A: As a holdout folder parameter of the analysis function (default none): with none it uses tests/fixtures/r6/holdout only after `corpus.py holdout verify` reports `verified`, otherwise the sealed-brief source is `not_estimable` naming the holdout state; tests pass a synthetic stand-in folder; the runner gets no new option.
- Q: Which attributes make up the text-stated attribute satisfaction of one realisation? → A: Up to four: key tonic, mode, tempo and metre, each only when the prompt text states it (sidecar source `text`, sealed sidecar `stated_in_text: true`); the realisation's value is met attributes over stated attributes; the prompt value is the mean over its seeds.
- Q: How are key tonic and mode judged separately? → A: Mode is judged with the tonic as R6-007 judges a key (`corpus.key_met` with the stated mode); key tonic alone is the tonic pitch class for major, minor and bare tonics, and the scale's pitch-class set for a church mode (a church-mode tonic has no other notes-only reading).
- Q: What happens to a prompt that states no attribute in its text? → A: It has no value, is listed as `no_text_attribute` with its source, and is left out of the n of both the primary and the derangement contrast; it is not a technical exclusion and never repaired.
- Q: How is per-attribute coverage counted for the Wilson intervals? → A: Per prompt: an attribute is met for a prompt when at least 2 of its 3 seeds meet it, so k and n count prompts, never seed realisations.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Held-out non-inferiority (Priority: P1)

The research lead runs E63 through the preregistered runner after the holdout unseal. Each of the 40 held-out prompts
(10 committed, 30 sealed briefs) and each of the 30 tuning prompts is realised by P-text from its text alone with three
seeds of the 20261203 family, and every realisation is scored against the attributes its own text states. The lead
reads the held-out and tuning rates, their difference, the one-sided 95% bootstrap lower bound, the raw one-sided p
against the margin -0.15, n per set, the MDE, the prompt grammar and the outcome.

**Why this priority**: the one primary of the entry.

**Independent Test**: `research.r6_e63`.

**Acceptance Scenarios**:

1. **Given** held-out realisations that meet their stated attributes about as often as the tuning ones, **When** the
   analysis runs, **Then** the difference, the lower bound, the raw p and n are reported and the outcome is `support`
   when the raw p is below 0.05 and the lower bound is above -0.15.
2. **Given** held-out realisations that clearly miss (upper bound of the two-sided 95% interval below -0.15), **When**
   the analysis runs, **Then** the outcome is `contrary` and the held-out misses are listed with their class.
3. **Given** a gap whose interval spans -0.15, **When** the analysis runs, **Then** the outcome is `null` with the gap
   and its interval printed.
4. **Given** the holdout is still sealed (no verified unseal record), **When** E63 runs, **Then** no studio command reads
   a sealed brief, the sealed source is `not_estimable` naming the holdout state, and the entry outcome is
   `not_estimable` because the registered held-out n of 40 cannot be reached.
5. **Given** a P-text call that reports the Round 1 grammar, **When** the analysis runs, **Then** the outcome is
   `not_estimable: round1_grammar`; the recorded grammar is always printed.

### User Story 2 - Secondaries (Priority: P2)

The lead reads the matched minus deranged contrast on the held-out prompts (each realisation scored against the
attributes of a fixed derangement of the 40 held-out prompts, seed 20261203), per-attribute coverage with Wilson
intervals, the two held-out sources separately, the classified key and tempo misses, and the E57 equality check.

**Independent Test**: `research.r6_e63`.

**Acceptance Scenarios**:

1. **Given** matched and deranged values, **When** the analysis runs, **Then** the exact one-sided Wilcoxon p (matched
   above deranged), the Hodges-Lehmann shift with its bootstrap interval and the Holm step-down decision within the entry
   (rejected or not; the runner records raw p only, MG-709) are reported.
2. **Given** held-out key misses, **When** the analysis runs, **Then** each is classed as `hyphenated_accidental`,
   `bare_tonic`, `mode` or `other`, and each tempo miss on a stated tempo is classed `announced_default` when the arm
   reports the tempo as defaulted, else `other`.
3. **Given** a recorded E57 result, **When** the analysis runs, **Then** P-text's key-met count at seed 2026 on the
   tuning prompts is compared with E57's recorded P-text count at seed 2026
   (docs/lab/engineering/rounds/round6/results/E-57/result.json) and the check reports `equal` or `differs`; without a recorded
   E57 result the check is `not_estimable` with that reason and never changes the outcome.

### Edge Cases

- A crash or timeout of a studio call is a pre-declared technical failure: the realisation is excluded and listed in
  attempts.jsonl; a prompt keeps the mean over its remaining seeds; a prompt with no remaining seed leaves the set.
- A studio refusal (a non-zero exit with an envelope, not a crash) is not a technical failure: that seed scores 0 on
  every stated attribute (intention to treat) and the refusal is listed with its exit code.
- A sealed brief whose file hash differs makes the sealed source `not_estimable: holdout_hash_mismatch` (MG-776), never
  repaired.
- A prompt with no text-stated attribute has no value (`no_text_attribute`, listed).
- A deranged partner with no text-stated attribute leaves that prompt out of the derangement contrast.
- The held-out prompts sidecar whose source hash does not match holdout.json (`holdout_hash_ok` false) makes the
  committed held-out source `not_estimable`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: E63 MUST run through the R6-002 runner with the frozen entry hash and reach the product only through
  `studio lab arm --arm P-text --prompt TEXT --prompt-id ID --seed S` (no tempo or genre hint) and `studio adherence`
  (release configuration); the realised key is the notes-only key, the tempo and metre are the realised ones.
- **FR-002**: Units: held-out = P031..P040 (docs/lab/engineering/protocol/prompts/holdout.json, attributes from
  scripts/experiments/holdout_attributes.json) plus the 30 sealed briefs (briefs/ and sidecars/ of the verified holdout
  folder; the folder is a parameter, the default used only when `corpus.py holdout verify` reports `verified`);
  tuning = P001..P030 (tuning.json, scripts/experiments/prompt_attributes.json). Seeds 20261203, 20261204, 20261205.
  Unit = prompt (mean over its seeds).
- **FR-003**: Scoring: only attributes the prompt text states are scored (sidecar source `text`; sealed sidecar
  `stated_in_text: true`); hint-only attributes are excluded; tempo met within the R6-007 tolerance of 0.5 BPM; metre
  by equality; mode with the tonic by `corpus.key_met`; key tonic as in the clarifications. The realisation's value is
  met over stated attributes.
- **FR-004**: Primary: held-out mean minus tuning mean of prompt values; one-sided 95% percentile bootstrap lower bound
  (10,000 resamples, seed 20261203, prompts resampled within each set) and the one-sided bootstrap p of a difference at
  or below -0.15 ((count + 1) / (resamples + 1)); the two-sided 95% interval is also reported; MDE stated for the n.
- **FR-005**: Outcome: `support` when raw p < 0.05 and lower bound > -0.15; `contrary` when the two-sided 95% upper
  bound < -0.15; `null` otherwise; `not_estimable` when a source is not estimable (sealed holdout, hash mismatch,
  sidecar hash mismatch), fewer than 2 prompts remain in either set, or the arm reports the Round 1 grammar. `not_run`
  is a blocker, never a result.
- **FR-006**: Secondaries (exploratory, Holm within the entry): matched minus deranged (exact one-sided Wilcoxon,
  Hodges-Lehmann with bootstrap interval) on held-out prompts with the derangement of the 40 held-out ids by seed
  20261203 (one cycle, no fixed point) over the held-out ids in a fixed order (P031..P040, then the sealed brief ids
  sorted by file name as listed in the committed sealed.sha256); per-attribute coverage on held-out prompts with Wilson 95% intervals; the
  primary rates per held-out source with each source's difference to the tuning rate (two-sided percentile bootstrap
  p, same resampling); key and tempo miss classes; the grammar; the E57 equality check. The Holm family within the
  entry has three members: the derangement Wilcoxon p and the two per-source bootstrap p values; a member that cannot
  be computed enters with p = 1 and is named. Each member is a `secondaries` row with an id (E63.derangement,
  E63.source_committed, E63.source_sealed), its raw p and the step-down decision; no adjusted value is recorded
  (MG-709).
- **FR-007**: Evidence under docs/lab/engineering/rounds/round6/results/E-63/: result.md, prompts.json (per prompt and
  set: source, seeds, per-seed verdicts, prompt value, deranged value, miss classes) and derangement.json (the committed
  derangement map); excluded units in attempts.jsonl through the runner.
- **FR-008**: Exit codes follow the R6-061 table only; the verdict is in result.outcome. Offline only: zero provider
  calls, zero outbound connections, 0 USD; no home-directory path in the evidence. The analysis' own files
  (result.json, prompts.json, derangement.json) name sealed briefs by file id only, never by text; the runner's call
  record attempts.jsonl holds each call's arguments, so it carries the brief text that P-text receives (`lab arm` takes
  the prompt only as `--prompt TEXT`), which is the text committed under tests/fixtures/r6/holdout by the MG-776 unseal
  before the run.

### Key Entities

- **Prompt unit**: set (held-out or tuning), source (committed, sealed, tuning), id, text-stated attributes, per-seed
  verdicts, value.
- **Attribute set**: key tonic (value, pitch class), mode, tempo, metre; each with source `text` or `hint`.
- **Primary row**: rates, difference, two-sided interval, lower bound, raw p, margin, n per set, MDE, grammar.
- **Derangement map**: held-out id -> partner id.

## Success Criteria *(mandatory)*

- **SC-001**: On planted realisations with known verdicts, the rates, difference, lower bound and p equal hand-computed
  values.
- **SC-002**: A sealed holdout gives a `not_estimable` sealed source with zero studio calls on sealed briefs.
- **SC-003**: A hint-only attribute never enters a score in 100% of planted cases.
- **SC-004**: 0 provider or network contacts in every run; `research.r6_e63` passes.

## Assumptions

- The sealed sidecars follow brief_targets.v1 (`tempo_bpm`, `metre`, `key` as "Tonic mode", each with
  `stated_in_text`); synthetic stand-in briefs for tests follow the MG-776 stand-in layout and are never the real
  holdout.
- `studio lab arm` reports `manifest.grammar` (`current` for P-text) and the `defaulted` attributes.
- No product change: mg_core stays Qt-free.
