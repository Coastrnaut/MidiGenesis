# Feature Specification: MG-632 Owner preference loop

**Feature Branch**: `feat/mg-632-preference-loop` (spec directory `632-mg-632-owner-preference-loop`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "MG-632 Owner preference loop: Feed blind A/B listening packages with balanced order into Bradley-Terry ratings and variant ranking weights, with repeated pairs for a consistency rate (research EP-11). Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Ratings entered in a listening sheet update the ranking; the consistency rate is shown; the answer key stays outside the listening folder; fixture ratings are synthetic, labelled synthetic and never counted as owner listening. Preserve existing functionality and approved Round 4 decisions."

## Background

The research lead's listening set of 2026-12-02 found that the symbolic metrics agreed with the owner's ears in only
1 of 3 decisive pairs (docs/lab/engineering-plan.md, EP-11; docs/lab/production-strategy.md, L15). EP-11 therefore
proposes an owner preference loop: blind A/B listening packages with balanced order (the MG-284 protocol ideas),
fitted with the existing local Bradley-Terry model (MG-283, register S039; MM estimation S1122) into per-variant
ratings that the variant ranking (MG-506) can weight, and repeated pairs that give a consistency rate. The research
script that produced the set (docs/lab/cookbook/listening_pairs.py) wrote its answer key into the same folder as the
clips and had no repeats, no position balance and no import path; this feature makes the loop a product capability.

The song-craft register row for MG-632 (docs/round5/research/song-craft-register.md) lists the sources: S039, S1122,
S037 (blind randomised presentation), S1114 (people mispredict their own recall), and the limit that no
single-listener reliability figure exists. Predecessor MG-631 (two-order pairwise judge) is merged in main but not yet
recorded in the ledger; this feature does not depend on its code (divergence noted, disjoint files).

## Clarifications

### Session 2026-12-03

Autonomous run (lead rule): documented reversible defaults, not owner approvals. Owner blocker outside this feature:
real owner listening (filling a sheet) is a human-only step; this feature never performs or simulates it.

- Q: What is a "listening package"? → A: A listening folder (the clips copied as `trialNN_A.<ext>` / `trialNN_B.<ext>` and one blank listening sheet `sheet.csv`) plus an answer key file written to a path the caller chooses outside that folder. The folder holds no variant names, engines or ids.
- Q: Which choices may a sheet hold? → A: Per trial `A`, `B`, `=` (no preference) or blank (not rated yet). A sheet header carries the package id and a provenance cell: `owner-run` (filled by the person) or `synthetic-test` (labelled fixture). Ratings with a blank or other provenance are refused.
- Q: How is order balanced? → A: Every unordered pair of variants (or the pairs the caller lists) is oriented so each variant is on side A and side B as equally as possible (difference at most 1, Euler orientation), trial order is a seeded shuffle with no two adjacent trials of the same pair, and each repeated pair is shown again later with sides swapped and at least 2 trials apart.
- Q: How is consistency defined? → A: Over repeated pairs where both presentations are rated, the share where both name the same variant (or both are `=`). Unknown when no repeat is rated; never shown as 0 or 1 in that case.
- Q: How do ratings update the ranking? → A: (a) File ranking: key + filled sheet → Bradley-Terry fit → per-variant strength, chance of being preferred over an average variant (the MG-506 scale) and a normalised weight, labelled with the data label and sufficiency. (b) Workspace: an `owner-run` sheet whose variants are stored candidates of one task is imported as the person's MG-504 pairwise choices, which the existing MG-506 ranking already uses. Synthetic sheets are never imported into a workspace.
- Q: How is the owner-run workspace import tested without fabricating listening? → A: A unit test builds an in-memory sheet text to exercise that code path only; it is never written to disk, never kept as a fixture and never reported as listening. Committed fixtures are synthetic-test only.
- Q: Re-importing the same sheet? → A: Idempotent: a trial already imported (same package id and trial in the choice reason) is skipped and counted as skipped.
- Q: How are clips placed in the listening folder (Q1 of the clarify pass)? → A: Copied byte for byte (never linked or renamed in place) to `trialNN_A<ext>` / `trialNN_B<ext>` keeping each source's lower-case extension; every source must be an existing regular file of 1 byte..512 MiB; a clip whose copy size differs is an error (`pref.loop.clip`) and the package is not reported as built.
- Q: What exactly is a variant's "ranking weight" (Q2)? → A: Two numbers per variant: `preferredOverAverage` = 1 / (1 + e^-strength) (the MG-506 "your choices" scale, 0..1) and `weight` = e^strength / sum of e^strength over the package's variants (sums to 1). Both are computed over the compared variants only; variants never compared have unknown weights (never 0), are marked "not compared" and are listed after compared ones in package order (MG-506 rule: unknown is never zero).
- Q: Does ranking a sheet write anything (Q3)? → A: No. `rank` is read-only (key and sheet are only read); only the workspace import writes, and only the person's MG-504 records. Packages are written once (no overwrite of an existing sheet or key).
- Q: Which rows does the workspace import record (Q4)? → A: Only rated rows (A, B or =); blank rows are skipped and reported as unrated; `=` becomes the MG-504 "no preference" choice; the reason text is `blind listening <package id> trial <n>` so the source stays visible.
- Q: What is an actual owner blocker here (Q5)? → A: Only the listening itself: filling an `owner-run` sheet is a human-only step. Until the owner does it, no owner preference is claimed anywhere; the feature ships with synthetic fixtures only. No approval is assumed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Build a blind, balanced listening package (Priority: P1)

The person (or an agent preparing work for the person) has several rendered variants of a song or section and wants
to compare them blind. They give the variant list with one clip file each; the tool writes a listening folder with
anonymous trial clips and a blank sheet, and the answer key to a separate path outside that folder.

**Why this priority**: Without a blind, balanced package the owner's choices are biased by labels and position.

**Independent Test**: Build a package from fixture clips; check that the folder contains only trial clips and the
sheet, the key is outside, every variant's A/B appearances differ by at most 1, repeats are swapped and not adjacent.

**Acceptance Scenarios**:

1. **Given** 4 variants and 2 repeats, **When** the package is built, **Then** the folder holds 8 trials (6 pairs + 2 repeats) as 16 clips and a blank sheet, and no file in the folder names a variant id.
2. **Given** a key path inside the listening folder, **When** the package is built, **Then** it is refused and nothing is written.
3. **Given** the same inputs and seed, **When** the package is built twice, **Then** the trial order, sides and key are identical.

---

### User Story 2 - Ratings entered in the sheet update the ranking (Priority: P1)

After listening, the person fills the sheet (A, B or = per trial, provenance `owner-run`) in any text editor or
spreadsheet. The rank command joins the sheet with the key and shows the Bradley-Terry ranking with each variant's
weight, the data label, sufficiency, the consistency rate on repeated pairs and the share of A choices.

**Why this priority**: It is the acceptance of EP-11.

**Independent Test**: With the synthetic fixture: a blank sheet gives "no data" and every weight unknown; the filled
synthetic sheet changes the order to the one its choices imply and shows the consistency rate, labelled synthetic.

**Acceptance Scenarios**:

1. **Given** a blank sheet, **When** it is ranked, **Then** every variant is "not compared" (weight unknown, never 0), the order is the package order, the label is "no data" and the consistency rate is unknown.
2. **Given** a filled synthetic sheet, **When** it is ranked, **Then** the order follows the choices, the label says synthetic fixture (not a human preference), the result says owner listening: no, and the consistency rate is shown.
3. **Given** a sheet from another package, an unknown choice, a missing trial row or a bad provenance, **When** it is ranked, **Then** it is refused with a specific error.

---

### User Story 3 - The owner's ratings reach the variant ranking in the song (Priority: P2)

When the variants are stored candidates of one task in the song workspace, the person imports an `owner-run` sheet;
each rated trial becomes one of the person's pairwise choices (MG-504), and the MG-506 variant ranking with "your
choices" weighted reflects them. Synthetic sheets are refused.

**Why this priority**: It connects the loop to the durable song so later selection uses the owner's ears.

**Independent Test**: In-memory workspace with candidates; ranking by "your choices" before import has unknown
preference values; after importing the (in-memory, code-path) sheet the order follows the choices; a second import
adds nothing; a synthetic sheet is refused.

**Acceptance Scenarios**:

1. **Given** a synthetic-test sheet, **When** it is imported into a workspace, **Then** it is refused (`synthetic sheets are never counted as owner listening`) and nothing is written.
2. **Given** an owner-run sheet, **When** it is imported twice, **Then** the second import records 0 choices and reports the skipped trials.

### Edge Cases

- Fewer than 2 or more than 32 variants; duplicate variant ids; missing or unreadable clip; pair list naming an unknown variant or a self pair.
- More repeats than pairs, or repeats that cannot be spaced (fallback: append at the end with the swap; still at least 2 apart when possible, otherwise refused).
- Sheet with extra rows, duplicate trials, CRLF line endings, spaces, lowercase a/b, BOM.
- Partially filled sheet: ranking uses rated trials only and reports rated/total.
- Spreadsheet programs treat a leading `=` as a formula: `same` (any case) is accepted as an alias of `=`.
- All choices `=`: strengths 0, consistency still computed.
- Rated trials that leave the comparison graph disconnected (e.g. explicit pairs in two groups): the ranking is shown with the fit's "insufficient" sufficiency and its reason (not connected); strengths across groups are not comparable and the output says so through that label.
- Listening folder already containing a sheet: refused (no overwrite).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST build a listening package from 2..32 variants (id + clip file) and optional explicit pairs (default: all unordered pairs, at most 200 trials in total).
- **FR-002**: The system MUST orient pairs so every variant's side-A and side-B counts differ by at most 1, shuffle trial order from a seed with no adjacent trials of the same pair, and add the requested repeated pairs with sides swapped at least 2 trials after the original.
- **FR-003**: The listening folder MUST contain only the trial clips and the blank sheet; the answer key MUST be written to a caller-chosen path outside the folder; a key path inside the folder MUST be refused before anything is written.
- **FR-004**: The sheet MUST carry the package id, a provenance cell (`owner-run` | `synthetic-test`), instructions and one row per trial with an empty choice cell.
- **FR-005**: The system MUST parse a filled sheet against the key: choices A/B/= (case-insensitive, trimmed) or blank; refuse a different package id, unknown trials, duplicates, missing trials, invalid choices and ratings without a valid provenance.
- **FR-006**: The system MUST fit the existing Bradley-Terry model on the rated trials (repeats included) and report per variant: strength, standard error, comparisons, chance of being preferred over an average variant (1 / (1 + e^-strength)), and a normalised weight (e^strength / sum, total 1), plus sufficiency, data label and rated/total. Ranking a sheet MUST NOT write any file.
- **FR-007**: The system MUST report the consistency rate over rated repeated pairs (consistent/rated, unknown when none) and the share of decisive choices on side A.
- **FR-008**: Ratings with provenance `synthetic-test` MUST be labelled synthetic in every output and MUST report "owner listening: no"; only `owner-run` sheets report "owner listening: yes".
- **FR-009**: The system MUST import an `owner-run` sheet into the song workspace as the person's MG-504 choices for one task (rated rows only, `=` as no preference, reason `blind listening <package id> trial <n>`, idempotent per package and trial) and MUST refuse synthetic sheets and non-person actors.
- **FR-012**: Clips MUST be copied byte for byte into the listening folder (sources 1 byte..512 MiB, regular files); a size mismatch after copy MUST fail the build.
- **FR-010**: A command-line entry MUST build packages and rank sheets offline (text and JSON output).
- **FR-011**: Existing listening (MG-093, MG-284), preference (MG-283, MG-504) and ranking (MG-506) behaviour MUST stay unchanged.

### Non-functional Requirements

- **NFR-001**: The logic lives in the Qt-free, network-free core; no provider is contacted; no data leaves the machine.
- **NFR-002**: Deterministic: identical inputs and seed give byte-identical sheet and key.
- **NFR-003**: Bounded inputs: files at most 16 MiB, ids at most 128 bytes, at most 32 variants and 200 trials.
- **NFR-004**: Writes are atomic where a file is produced (sheet, key); copied clips are verified by size.
- **NFR-005**: The import never changes music, tracks, locks or the song revision: it only appends the person's MG-504 choice records (which stay resettable); a read-only workspace refuses it; a failure mid-import leaves earlier choices stored and a re-run completes without duplicates.
- **NFR-006**: Human control: only the person fills the sheet and starts the import; no agent or automation may import (actor check), and nothing is ranked, approved or promoted automatically by an import.
- **NFR-007**: Keyboard and accessibility: the sheet is plain CSV text editable with any keyboard-only editor or spreadsheet; choices are single characters or the word `same`; the command output is plain text readable by screen readers (no colour-only cues).
- **NFR-008**: Evidence: tests and demonstrations use synthetic sheets only; logs state "synthetic" and never report owner listening.

### Non-goals

- Performing, simulating or claiming any listening; rendering audio (the caller provides clips; renders stay in the gitignored `out/`).
- A Qt listening dialog (the sheet is edited in any editor or spreadsheet); changes to the MG-506 ranking algorithm.
- Multi-rater statistics or reliability coefficients beyond the single-listener consistency rate.

### Key Entities

- **Listening package**: id, seed, variants, trials (index, variant on A, variant on B, repeat-of), folder and key paths.
- **Answer key**: the private mapping trial → variants; lives outside the listening folder.
- **Listening sheet**: package id, provenance, one choice per trial.
- **Preference loop result**: fit, per-variant weights, consistency, side-A share, labels.

### Error states

| code | triggering condition |
|---|---|
| `pref.loop.variants` | fewer than 2 or more than 32 variants; a variant id that is not 1..128 characters of letters, digits and `. _ : @ -`; a variant without a clip; a variant listed twice; a variants file that is not an object with a `variants` array of `{id, clip}` |
| `pref.loop.pairs` | a pair naming an unknown variant, a variant paired with itself, a pair listed twice, `pairs` not an array of `[a, b]`, or more than 200 trials because too many pairs are listed |
| `pref.loop.repeats` | more repeated pairs than pairs; pairs plus repeats over 200 trials; repeats that cannot be spaced at least 2 trials apart without a pair back to back |
| `pref.loop.io` | listening folder or key path not given; the folder cannot be created; a clip cannot be copied; the key or sheet cannot be written |
| `pref.loop.key_inside` | the key path lies inside the listening folder |
| `pref.loop.exists` | the listening folder already holds a sheet, or the key file already exists |
| `pref.loop.clip` | a clip is missing, not a regular file, empty or over 512 MiB, or its copy differs in size from the source |
| `pref.loop.key` | the answer key is over 16 MiB, not a JSON object, not schema `mg.listening.key/1`, has a malformed package id or seed, or has invalid variants (2..32, unique, with clip) or trials (1..200) |
| `pref.loop.sheet` | the sheet is over 16 MiB, has a wrong first line or header, an unexpected or malformed line, a trial number not in the package, listed twice or missing, a choice other than A, B, = or same (or blank), lacks the package, provenance or trial header, belongs to another package, or has a different number of trials than the key |
| `pref.loop.provenance` | the sheet's provenance is missing or not `owner-run` / `synthetic-test` |
| `orch.listening.actor` | anyone other than the person imports a sheet into the workspace |
| `orch.listening.synthetic` | a sheet that is not `owner-run` is imported (synthetic sheets are never imported) |
| `orch.listening.empty` | the imported sheet has no rated trial |

Workspace import also passes through the MG-504 `orch.preference.*` (not permitted, same candidate, no-op, reason,
record) and `cand.*` errors unchanged; a sheet for another package is refused there as `pref.loop.sheet`.

### Data ownership

Clips and the sheet belong to the listening folder the person chose; the key belongs to its separate path; imported
choices are the person's records in the song workspace (local only, resettable through MG-504). Nothing is uploaded.

## Success Criteria *(mandatory)*

- **SC-001**: For the synthetic fixture, entering ratings changes the ranking from "no data" (every weight unknown) to the order the choices imply, in one command.
- **SC-002**: The consistency rate is shown on every ranking output (a number or "unknown").
- **SC-003**: 100% of built packages keep the key outside the listening folder; a key path inside is refused.
- **SC-004**: 100% of outputs from synthetic sheets are labelled synthetic and report no owner listening; synthetic sheets are never imported into a workspace.
- **SC-005**: Side balance: every variant's A/B difference is at most 1 for all tested sizes (2..32 variants).

## Assumptions

- Clips are rendered beforehand by the existing render command (or any tool) and supplied by path.
- One listener per sheet (the owner); multi-rater studies stay with MG-284.
- Default repeats: 2 (capped at the number of pairs); default seed 20261203.
- The MG-283 fit defaults apply (minimum 20 comparisons for "sufficient"); small packages are reported as insufficient, never hidden.
