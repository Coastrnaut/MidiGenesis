# Feature Specification: Studio theory CLI

**Feature Branch**: `feat/mg-745-876-theory-followons`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-757 (R6-218), preamble S1. Studio theory CLI."

**Ledger**: MG-757 (Round 6 research id R6-218, theme T29 music-theory checker validation; informs paper reasons C20-R2,
C15-R4 and C01-R4 without moving any claim reason). Kind: build. Cost: offline, 0 USD. Predecessors: MG-662 (R6-061
studio command table), MG-736 (key module), MG-742 (located voice-leading checkers), MG-753 (harmony and cadence
checkers), MG-651, MG-652.

## Why

Experiments E51 and E52 must measure the theory checkers and the key modes through the one studio command table that
every research command uses, never through a side door. Today the located checkers and the key module exist only as
library functions: nothing headless reaches them, and the plain note list the clean-room reference checkers read can
only be written by the fixture generator.

**Who**: people and agents using the MidiGenesis studio CLI (`midigenesis_ws studio ...`) and its batch mode, and
experiment runners.

## Terms

- **Theory command group**: three studio commands, `studio theory check`, `studio theory key` and `studio theory
  export-notes`, run on a song given as SMF, MGL or project (`--input`) or on a workspace (`--project`).
- **Check report**: for each selected rule family, exactly the report the product checker returns for the song (the
  definitions reading of the voice-leading rules, the metric reading, and the cadence checker), or that checker's
  refusal (code and message) when it does not apply to the song.
- **Note list**: the plain JSON note list (`mg.theory.notes/1`) that the reference checkers read.
- **Exit classes**: the R6-061 table only: 0 ok, 2 usage, 3 io, 4 parse, 5 validation, 7 refused, 8 consent, 9 budget,
  10 provider failure without fallback. Verdicts (findings present or not) are the JSON field `outcome`, never an exit
  code.

## Clarifications

### Session 2026-12-06

- Q: Why not a `midigenesis theory check` command? → A: Owner requirement 4 and the review: one command table (R6-061)
  for every research command; `midigenesis` keeps its legacy commands only (FR-009).
- Q: Where does the handler live? → A: In one new studio handler file collected with the other studio command files,
  so no build-file edit is needed.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD (FR-008).

### Session 2026-12-06 (blind red team, research out/mg757-redteam/findings.md)

- Q: Which voice order and ranges does export-notes write? → A: The product adapter's (voicedPassageFromComposition:
  median pitch, highest first; instrument ranges), recorded as `voice_order` (B1, B2). L2 (full MIDI range) is withdrawn.
- Q: What does the export do with input the reference cannot take? → A: It names it in `not_carried`, and
  `reference.outcome` is `refused` with the reasons (non-4/4 metre, a key change, a non-monophonic voice, PPQ other
  than 480, zero-length notes); a mode other than major or minor gives key null and `key_mode_not_major_minor` (B2).
- Q: How does a runner check the declared ranges of a fixture? → A: `theory check --notes FILE` reads a
  mg.theory.notes/1 list (B3); the metric reading and the cadence checker read songs and are not_applicable.
- Q: How are refusals and inapplicable rules reported? → A: per-family and per-rule outcomes, and the overall outcome
  findings > refused > classified (cadence) > clean > not_applicable; a cadence classification is not a finding (M2).
- Q: How do check and export prove they read the same notes? → A: both report `notes_sha256` (same function) and the
  realisation (seed, humanize, groove); `--humanize off` is accepted only for an MGL plan, which the compiler never
  humanises, and refused (7) for a recorded song (M1).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Run the theory checkers headless (Priority: P1)

An experiment runner checks a song with `studio theory check --rules all --json` (or a list of rule ids) and gets each
checker's report unchanged, plus an outcome (`findings` or `clean`).

**Independent Test**: `cli.r6_theory_check`.

**Acceptance Scenarios**:

1. **Given** an R6-004 song, **When** `studio theory check --rules all --json` runs, **Then** exit 0 and every family
   report equals the golden report written from the product checkers for that song.
2. **Given** `--rules vl.parallel_fifths,cad.type`, **When** it runs, **Then** only those rules appear in the reports.
3. **Given** an unknown rule id, **When** it runs, **Then** exit 2 with `studio.usage.rules` naming the id, and nothing
   is computed.
4. **Given** a song on which a checker refuses (for example a voice that is not monophonic), **When** it runs, **Then**
   that family carries the refusal code and message, its family outcome is `refused`, and the other families still
   report (exit 0); the overall outcome is never `clean` when a family refused or every family is not applicable.
5. **Given** a dev-split note list of a range positive or a range hard negative, **When** `studio theory check --notes
   FILE --rules vl.range --json` runs, **Then** the positive gives exactly its constructed finding and the hard negative
   gives none.
6. **Given** an R6-004 song, **When** check and export-notes run with the same seed, **Then** both report the same
   `notes_sha256`; another `--seed` gives another hash; `--humanize off` on a recorded SMF exits 7 with
   `studio.theory.realisation_unknown`.

### User Story 2 - Estimate the key with a chosen mode and profile (Priority: P1)

A runner selects `--mode shipped|notes_only`, `--profile kk|temperley` and `--bass-weight <w>` and gets the key
module's result for the song.

**Independent Test**: `cli.r6_theory_key`.

**Acceptance Scenarios**:

1. **Given** an R6-004 song and each mode and profile, **When** `studio theory key ... --json` runs, **Then** exit 0 and
   the result equals the key module's result (golden).
2. **Given** `--profile as`, **When** it runs, **Then** exit 2 with `key.unknown_option` (the profile is not verified,
   MG-876) and nothing is computed.
3. **Given** `--bass-weight 0` or a non-number, **When** it runs, **Then** exit 2 with `key.invalid_option`.

### User Story 3 - Export the note list the reference reads (Priority: P1)

A runner writes a song's plain note list with `studio theory export-notes --json` (optionally `--out FILE`) to feed the
reference checkers.

**Independent Test**: `cli.r6_theory_export_notes`.

**Acceptance Scenarios**:

1. **Given** a fixture SMF of the constructed passages, **When** `studio theory export-notes --passage-id <id> --json`
   runs, **Then** the voices (names, order, ranks, notes), resolution, meter, bar count and passage id equal the
   fixture's note-list file; the fields the SMF does not carry (chord map, key, phrase ends, range profiles) are
   empty or null by rule and stated in the output.
2. **Given** the fixture's MGL form, **When** export-notes runs, **Then** the voices equal the fixture's note list and
   the chord map carries the chord symbols, roots and pitch classes of the MGL.
3. **Given** each R6-004 song, **When** export-notes runs, **Then** the voices (names, order, ranges) equal the product
   adapter's, the reference either runs or refuses for reasons listed in `not_carried`, every phrase end is a chord
   onset and the chords carry recomputed romans.

### Edge Cases

- A drum track never becomes a voice.
- A song without notes gives an empty voice list (export) and the checkers' own not-applicable entries (check).
- `--out` follows the shared output rules (refused inside the project, existing file without `--overwrite`).
- Batch mode (`studio run --script`) runs the three commands like any other studio command.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio command table MUST hold `theory check`, `theory key` and `theory export-notes`, each with a
  catalog record (parameters, output, side effect read, examples) and listed in the command catalog and the studio
  action audit coverage map.
- **FR-002**: `theory check` MUST accept `--rules all` (default) or a comma-separated list of rule ids from the three
  families (the eight definitions-reading `vl.*` ids, the six `metric.voice.*` ids, `cad.type`); unknown ids are
  refused with `studio.usage.rules` (exit 2).
- **FR-003**: Each family report MUST equal the product checker's report for the song as a JSON value (the CLI envelope
  re-serialises it, so the test compares parsed values), filtered to the selected rules; the committed goldens equal
  the product's canonical bytes (line endings and trailing whitespace aside); a checker refusal is reported in that
  family as `{code, message}`.
- **FR-004**: `theory check` MUST report `family_outcomes` (findings, clean, refused, not_applicable; cadence:
  classified or not_applicable), `rule_outcomes` per selected rule, and `outcome` = findings if any family has
  findings, else refused if any family refused, else classified, else clean, else not_applicable; it MUST also accept
  `--notes FILE` (a mg.theory.notes/1 list, instead of a song; vl.* rules run on its declared voices, ranges, key,
  chords and phrase ends, metric.voice.* and cad.type are not_applicable; with a song: studio.usage.input; unreadable:
  studio.io.notes; not JSON: studio.parse.notes).
- **FR-005**: `theory key` MUST pass `--mode`, `--profile` and `--bass-weight` to the key module unchanged and return
  its canonical result; option errors keep the module's codes (`key.unknown_option`, `key.invalid_option`) and map to
  exit 2; `as` stays refused until MG-876 passes.
- **FR-006**: `theory export-notes` MUST write `mg.theory.notes/1` from what the product adapter scores
  (`voicedPassageFromComposition`): its voices in its order (median pitch, highest first; drum and percussion roles
  excluded) with rank, instrument profile name, range and track index, notes sorted; ppq; meter of bar 1; bar count from
  the time map; passage id (`--passage-id`, default the song title); the adapter's chord spans (recomputed romans,
  sevenths) with the chord symbol and bass; the single key (null with `key_change` refused, or
  `key_mode_not_major_minor`, or `key` when undeclared); phrase ends = the chord-map cadence checker's section-derived
  phrase ends that are chord onsets; `voice_order`, `not_carried`, `reference` {outcome runs | refused,
  refused_because}, `product_voice_scope`, `notes_sha256`, `realisation` and `checker_version`; with `--out FILE` the
  bytes go to the file through the shared output rules.
- **FR-011**: Both `theory check` (song input) and `theory export-notes` MUST report `notes_sha256` (one shared
  function over every track's notes) and `realisation` (source, seed, humanize, groove); `--humanize off` is accepted
  only for an MGL plan input and refused with `studio.theory.realisation_unknown` (exit 7) for a recorded song.
- **FR-007**: Every outcome maps to an R6-061 exit class; no new exit code.
- **FR-008**: The commands MUST be read-only (write nothing to the workspace), deterministic and offline (no outbound
  connection, 0 USD).
- **FR-009**: The handler MUST call the product library only; the legacy `midigenesis` program gains no command.
  Product code and the tests of this feature never read the Python reference checkers or their outputs
  (independence rule B5); goldens are written from the product functions.
- **FR-010**: Output holds musical data only: no credentials, user home paths or provider payloads.

### Key Entities

- **Theory check result**: schema `mg.studio.theory_check/1`, rules, families {voice, metric, cadence}, outcome.
- **Key result**: schema `mg.studio.theory_key/1`, options, the key module result.
- **Note list**: `mg.theory.notes/1` plus `not_carried` (the fields the song does not carry, left empty or null).

## Success Criteria *(mandatory)*

- **SC-001**: On the R6-004 songs, 100% of check and key outputs equal the golden product results, and 100% of check
  outcomes equal the independent reading of the family reports; the mutant self-tests are caught.
- **SC-005**: With `--notes`, 12 of 12 dev range positives give exactly their finding and 12 of 12 range hard
  negatives give none; on 24 of 24 songs the exported voices equal the adapter's.
- **SC-002**: The note list exported from a fixture SMF equals the fixture's note-list file on every carried field.
- **SC-003**: Every documented error case exits with its R6-061 class; 0 new exit codes.
- **SC-004**: The three named tests pass: `cli.r6_theory_check`, `cli.r6_theory_key`, `cli.r6_theory_export_notes`.

## Assumptions

- The R6-004 songs are the 24 songs under tests/fixtures/r6/main/songs.
- SMF files carry no chord map, key (fixtures write no key signature), phrase ends or range profiles; the export states
  this instead of inventing values (reversible lead decision L1).
- Range profiles of exported voices are the product's instrument ranges (red-team B2; supersedes L2, full MIDI range).
