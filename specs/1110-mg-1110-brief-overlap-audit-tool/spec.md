# Feature Specification: Brief overlap-audit tool, counts only (MG-1110)

**Feature Branch**: `round8/mg-1042-1110-expkit` (group G10; spec folder bound by `mg_ledger bind MG-1110`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: User description: "MG-1110 FB-076 Brief overlap-audit tool: a small Qt-free, deterministic, offline
`mg_evidence` command family that a study custodian runs before sealing 400 USD study briefs. It reads an audit rules
file by sha256 and reports counts only, never brief text, for the text measures over A1 and A10 and the motif measure
of A9. Corpus input from MusicXML, MIDI or a plain note list with one canonical token string; keyed fingerprints with a
custodian-only key read from outside the repository; no network. Acceptance FB-076: OA-1..OA-7, three planted motif
pairs, the report names the rules sha256 and the tool version, no brief text in the output."

Sources (all on `origin/research/paper`; agents copy cases verbatim and never derive values from a run):
- FB = `docs/lab/paper/findings-backlog.md` FB-076 at 88ef63c85 (sha256
  9ef4680528627cd850911ed38291fa065f3007374d5cf65d07b710ee0e3f57ed): finding, change and acceptance.
- KIT = `docs/lab/research-review-audit/r14-brief-authoring.md` at 88ef63c85: section 3 (the overlap audit), 3.2
  (goldens OA-1..OA-7), 3.6 (tool) and D9.
- RULES = `docs/lab/research-review-audit/r14-audit-rules.md` rev 2026-12-09b at c9160a445: sections 1 (common
  rules), 2.1 (T1-T5 and the mask), 2.3 (M2), 3 (exemptions E1-E3), 5 (threshold summary), 6.3 (record), 7 (public
  corpora), 8 (tool goldens).
- CORPUS = `docs/lab/research-review-audit/r14-corpus-procedure.md` at effb7789e (sha256
  afe2ff2df17c6d290a4eb1a39f0b8de8e7be96a512b5416de6a96e15f43c7afb): sections 5-7 and research ruling D2, folded into
  this feature by the fold register (round8/integ `docs/lab/engineering/rounds/round8/planning/fold-register.md`,
  "MG-1110 scope additions").

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The custodian audits brief texts and gets counts only (Priority: P1)

The study custodian holds a set of briefs (each with a slot number, an A1 description and an A10 edit request) and the
comparison sources of KIT 3.1 (pilot briefs, RC1 tuning prompts, paper briefs, prompt-kit texts). The custodian runs
the overlap audit with the frozen rules file. The tool compares every brief with every other brief and every source on
the text measures T1-T5 for A1, A10 and A1 + A10, and writes a report that research and engineering may read: briefs
audited, pairs compared per source class, flags per code and tier, the maximum per measure and source class as an
exact fraction, the rules-file sha256 and the tool version. The report never holds brief text.

**Why this priority**: FB-076: until the tool exists the custodian lints briefs but seals nothing, and the 400 USD study
needs at least 130 sealed briefs (T5). The text measures are the first acceptance item (OA-1..OA-7).

**Independent Test**: run the audit on a planted brief set made of the published golden pairs; compare the per-pair
values with the written goldens and scan the report for any word of the brief texts.

**Acceptance Scenarios**:

1. **Given** the OA-1 pair (the KIT 3.2 base text twice), **When** the pair is measured, **Then** T1 is 26/26, T2 is
   152/152, T4 holds, and the pair is a hard flag.
2. **Given** the OA-7 pair (the jig formula with new key, tempo and length), **When** the pair is measured under the
   rev 2026-12-09b rules, **Then** T1 is 1/21, T2 is 38/88, masked T1 / T2 are 9/9 / 63/63, T5 is 4/13, and the pair
   is a review flag (T3 under the 20-word floor), exactly as RULES 2.1 writes.
3. **Given** a planted set of briefs, **When** the overlap report is written, **Then** it names the rules-file sha256
   and the tool version, and no 4-word run of any brief text and no brief field value appears in it.

---

### User Story 2 - The custodian audits brief melodies (Priority: P1)

Each brief's themes are given as expanded note lists (pitch and duration, rests marked, the brief's metre). The tool
forms chains (rests up to one bar of the brief's metre are bridged), builds M2a and M2b tokens, skips windows exempt
under E1-E3, and raises M2a-8 (hard), M2a-7, M2b-10 and M2c-12 (review) between briefs. Chains under 6 notes and
chains with no live window go to the read list; only their count is reported.

**Why this priority**: FB-076's second acceptance item: three planted motif pairs give the stated verdicts.

**Independent Test**: measure the planted motif pairs built from the RULES 2.3 HOOK theme and compare the verdicts with
the written ones.

**Acceptance Scenarios**:

1. **Given** HOOK (E5 D5 B4 R G4 A4 B4; 1/4 1/8 3/8 1/8 1/8 1/4 3/4) and the same theme transposed +5, **When** the pair
   is measured, **Then** M2a-7 and M2b-10 flag (review), M2a-8 and M2c-12 do not (AR-M2a): the transposed copy is
   flagged.
2. **Given** HOOK and HOOK with one note changed, **When** the pair is measured, **Then** no M2 measure flags (AR-M2g,
   the kit's golden), whichever single note is changed by one semitone.
3. **Given** two briefs that share a 6-note scale run, **When** the pair is measured, **Then** no M2 measure flags
   (E1 exempt) and each brief puts the chain on the read list.

---

### User Story 3 - Corpus fingerprints match brief fingerprints (Priority: P2)

Research fetches the two owner-approved corpora by hand (OpenEWLD MusicXML lead sheets, Mutopia MIDI). The custodian
gives the tool the melodies as MusicXML, MIDI or a plain note list (pitch, onset, duration in ticks at 480 PPQ). The
tool turns every input into the same canonical note list and token string, so a corpus melody and a brief theme with
the same notes give the same keyed fingerprint. It writes keyed fingerprint files and a manifest with counts and
hashes only. The overlap audit then reports corpus matches (M2-corpus, review) per corpus class.

**Why this priority**: fold register "MG-1110 scope additions" and CORPUS research ruling D2: otherwise the hashes never
match. Corpus matches are review only, so this ranks after the brief-brief measures.

**Independent Test**: the same melody written as a note list, a MusicXML part and a MIDI track gives identical
fingerprint files; a brief theme copying a planted corpus melody gives one M2-corpus review flag.

**Acceptance Scenarios**:

1. **Given** one melody in the three input forms, **When** each is fingerprinted with the same key, **Then** the three
   `m2a.txt` files are byte-identical and the keyed item hashes in `map.tsv` are equal (only the source-file sha256 column differs).
2. **Given** a planted corpus folder and a brief whose theme contains a 16-note run of a corpus melody, **When** the
   audit runs with that folder, **Then** the report counts one `M2-corpus` review flag for that corpus id.

---

### User Story 4 - The key never leaks (Priority: P1)

The custodian's 32-byte key lives in a file outside the repository. The tool reads it at run time, uses it only for
keyed hashes, and never writes it, echoes it or logs it. A key file inside a repository tree is refused.

**Why this priority**: RULES 6.3 (plain sha256 of a short contour is recoverable in seconds) and the fold register's
planted test.

**Independent Test**: run every audit command with a planted key; scan stdout, stderr and every written file for the
key bytes and the key's hex form.

**Acceptance Scenarios**:

1. **Given** a planted key outside any repository, **When** every command runs, **Then** neither the key's raw bytes
   nor its hex form appear in any output, file or log.
2. **Given** a key file inside a git working tree, **When** a command reads it, **Then** the command refuses with
   `evidence.refused.key_in_tree` before reading the key's bytes, and writes nothing.

---

### User Story 5 - The rules file is the one frozen by sha256 (Priority: P1)

The custodian names the rules file and its expected sha256. A different file, or the right file with one byte changed,
is refused before any brief is read.

**Why this priority**: KIT 3.3: the thresholds are fixed in the rules file before the first tranche and never changed;
FB-076: the report names the rules sha256.

**Independent Test**: run with the wrong expected sha256 and with a tampered rules file.

**Acceptance Scenarios**:

1. **Given** a rules file whose sha256 differs from `--rules-sha256`, **When** any audit command runs, **Then** it
   refuses with `evidence.refused.rules_sha256` (exit 7) and reads no brief.
2. **Given** a rules file with an unknown schema or a missing threshold, **When** it is loaded, **Then** the command
   refuses with `evidence.validation.rules` (exit 5) naming the field.

### Edge Cases

- A text under 5 words: T1 is `n/a` for that pair (never 0, never a flag); T2, T3 and T5 still run.
- An empty set on either side of any measure: the value is `n/a`, never 0 and never a flag (RULES 1).
- A value exactly at a line flags (2 x i >= u, integer test; RULES 1).
- A repeat inside one brief counts once (n-grams and fingerprints are sets).
- A brief compared with itself: never.
- Non-ASCII text: NFKC and lower case before replacing every character outside a-z and 0-9 by a space.
- A rest longer than one bar breaks a chain; a rest of exactly one bar does not.
- MusicXML: chord tones on one onset keep the highest; grace notes dropped; tied notes merged; only part 1, voice 1.
- A compressed `.mxl` file: refused with a typed code (the custodian extracts it by hand; the tool opens no archives).
- MIDI with a percussion-only first track: the first track with note events not on channel 10 is the melody.
- Two briefs with the same slot number: refused (`evidence.validation.briefs`).
- A source item with no slot: allowed; source items never act, the brief does (RULES 1).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The tool MUST offer the commands `mg_evidence audit measure` (one pair, per-measure values),
  `mg_evidence audit overlap` (a brief set against itself and the sources, counts report and custodian flag log) and
  `mg_evidence audit fingerprint` (corpus melodies to keyed fingerprint files and a manifest), Qt-free, offline and
  deterministic (the same inputs give the same bytes).
- **FR-002**: Every audit command MUST take `--rules FILE` and `--rules-sha256 HEX`, refuse a mismatch with
  `evidence.refused.rules_sha256` (exit 7) before reading any other input, and validate the rules file
  (`mg.audit.rules/1`: lines as integer fractions, T3 word floor, mask steps, M2 run lengths, rest bridge, exemption
  chord list, corpus run length) with `evidence.validation.rules` (exit 5) naming the first bad field.
- **FR-003**: Text normalisation MUST follow RULES 2.1: NFKC, lower case, every character outside a-z and 0-9 replaced
  by a space, spaces collapsed. The T3 mask MUST apply the mask steps named by the rules file in the order RULES 2.1
  gives (key-of phrase, key with quality, note with octave, digit runs, number words, repeat-until-stable collapse).
- **FR-004**: T1 (word 5-gram Jaccard), T2 (character 8-gram Jaccard, spaces included), T3 (T1 and T2 on masked texts;
  hard when both normalised texts have at least the floor's word count, review otherwise), T4 (normalised A1 + A10
  equal) and T5 (word 3-gram containment over the smaller set) MUST be computed for A1, A10 and A1 + A10 separately,
  as exact integer fractions, with the tier and line of the rules file and `n/a` rules of RULES 1. T1, T2 and T3 are
  Jaccard (shared / union of the two sets); T5 is shared / size of the smaller word 3-gram set. A1 + A10 is A1, one
  space and A10 before normalising. Flag codes are the measure plus the field (`T1-A1`, `T3-A10`, `T5-A1A10`; `T4`
  has no field) and carry the tier of RULES 5 (T1, T2, T4 hard; T3 hard or review by the word floor; T5 review). An
  item without a field gives `n/a` for that field's measures.
- **FR-005**: Melody input MUST become one canonical note list (pitch, onset, duration in ticks at 480 PPQ) whatever
  the source form; chains, M2a tokens (interval, reduced duration ratio) and M2b tokens (interval) MUST be built from
  that list only, with rests up to the bridge length bridged and never part of a token.
- **FR-006**: The exemption test MUST follow RULES 3 (E1 stepwise line, E2 at most two pitch classes, E3 one-way
  arpeggio inside one chord of the closed list); a run is live when at least one of its 6-note windows is not exempt.
- **FR-007**: Between two briefs the tool MUST raise M2a-8 (shared live M2a run of at least 8 notes, hard), M2a-7
  (shared live 7-note M2a run, or a live 6-note chain of one occurring whole in the other, review), M2b-10 (shared live
  10-note M2b run, or a live 6-9 note chain of one occurring whole as an M2b run in the other, review) and M2c-12 (the
  tolerant 12-note fingerprint of RULES 2.3, review), with run lengths read from the rules file. Flag codes are
  `M2a-8`, `M2a-7`, `M2b-10`, `M2c-12` and `M2-corpus`; an item without themes gives `n/a` (no flag).
- **FR-007a**: Pairs compared: every brief with every other brief (once per unordered pair) and every brief with every
  source item; sources are never compared with each other and no item with itself. The brief with the higher slot
  number acts on a brief-brief flag; the brief acts on a source flag (RULES 1).
- **FR-008**: The tool MUST count the read list (chains under 6 notes, and chains of 6 or more notes with no live
  window) per brief and report only the count.
- **FR-009**: The overlap report MUST hold only: briefs audited, pairs compared per source class, flags per code and
  tier, the maximum per measure and source class as an exact fraction or count, the read-list count, the rules-file
  sha256 and the tool version (`mg_evidence/1 (MG-906) audit/1 (MG-1110)`); it MUST hold no brief text, no theme, no token string, no slot-to-match link and no
  per-brief overlap field.
- **FR-010**: The custodian flag log (`--log FILE`, optional) MUST write one canonical JSON line per flag with the
  RULES 6.3 fields the tool can know (`flag_id`, `rules_sha256`, `tool_version`, `code`, `value`, `slot`,
  `brief_sha256_before`, `match_class`, `match_hmac`, `fingerprint_hmac` for M2), never text, and only when a key is
  given; the custodian fills the disposition fields.
- **FR-011**: Keyed hashes MUST be HMAC-SHA256 with a 32-byte key read from `--key-file` (32 raw bytes or 64 hex
  characters). A key file inside a git working tree MUST be refused with `evidence.refused.key_in_tree` before its
  bytes are read. The key MUST never appear in any output, file or log.
- **FR-012**: `audit fingerprint` MUST read MusicXML (`.xml`/`.musicxml`; part 1, voice 1, highest chord tone, grace
  notes dropped, ties merged, rests kept, durations rescaled to 480 PPQ), MIDI (first track with notes not on channel
  10, or for format 0 the lowest channel other than 10; top voice at each onset; a note ends at its note-off or the next
  top-voice onset; ticks rescaled to 480 PPQ) or a plain note list, refuse `.mxl` with
  `evidence.validation.input_format`, and write `m2a.txt` (sorted unique keyed fingerprints, one per line), `map.tsv`
  (fingerprint, source-file sha256, keyed item hash) and `manifest.json` (input count, melody count, melodies under 6
  notes after bridging, window and exempt-window counts, sha256 of each output file, rules sha256, tool version).
- **FR-013**: `audit overlap --corpus DIR` MUST read such a folder (checking the manifest's sha256 of `m2a.txt` and its
  rules sha256; `--corpus` without `--key-file` is a usage error, exit 2, because corpus fingerprints are keyed) and
  raise `M2-corpus` (review) for a brief sharing a live M2a run of at least the rules file's corpus
  length with a corpus item, counted per corpus id.
- **FR-014**: The tool MUST make no network connection and start no process; it reads only the files named on its
  command line.
- **FR-015**: The goldens MUST be pinned fixtures copied from the sources: OA-1, OA-2, OA-5 and OA-7 (texts given or
  fixed by the published base text and the described edit), the RULES 2.1 mask example, the planted motif pairs of US2,
  and OA-3, OA-4 and OA-6 as `text_pending_research` rows until research supplies their texts (see Clarifications).
- **FR-016**: The rules file MUST also carry `corpus_run_notes` and `corpus_rest_bridge_ticks`; a second dev rules
  fixture with the 88ef63c85 mask steps (key names, digit runs; no word floor) MUST reproduce KIT 3.2's OA-7 masked
  values 10/10 / 68/68.
- **FR-017**: Text input MUST be valid UTF-8 (else `evidence.validation.briefs`); NFKC is applied through the fixed
  compatibility table of the Clarifications.

### Key Entities

- **Rules file** (`mg.audit.rules/1`): lines, tiers, mask steps, run lengths, bridge, exemption chords, corpus length,
  plus the sha256 of the research rules document it encodes.
- **Brief set** (`mg.audit.briefs/1`): briefs (slot, A1, A10, metre, themes as note lists) and source items (class,
  texts and themes).
- **Canonical note list**: pitch, onset and duration in ticks at 480 PPQ; one canonical token string per window.
- **Overlap report** (`mg.audit.report/1`): counts, maxima, rules sha256, tool version; no text.
- **Flag log line**: RULES 6.3 fields with keyed hashes; custodian-only.
- **Fingerprint folder**: `m2a.txt`, `map.tsv`, `manifest.json`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Every pinned text golden (OA-1, OA-2, OA-5, OA-7, the mask example) gives exactly the written fractions
  and tier: 100% of rows, 0 accepted differences (RULES 8).
- **SC-002**: The three FB-076 motif pairs give the stated verdicts (transposed copy flagged, one-note change not
  flagged in all 6 positions, scale run exempt), 3 of 3.
- **SC-003**: The same melody in three input forms gives byte-identical `m2a.txt` files and equal keyed item hashes, 3 of 3.
- **SC-004**: A planted key appears 0 times in all outputs, files and logs of every command; a key inside a repository
  is refused 1 of 1.
- **SC-005**: A rules sha256 mismatch and a tampered rules file are refused 2 of 2 before any brief is read.
- **SC-006**: The overlap report of the planted set contains 0 brief-text runs of 4 or more words and names the rules
  sha256 and the tool version.

## Clarifications

### Session 2026-12-09

Autonomous run (lead rule: no blocking questions); each answer is the recommended option, recorded as a reversible
default and reported to the lead.

- Q: Three goldens (OA-3 one word changed, OA-4 four words changed, OA-6 the brass-band text) publish values but not
  their texts (research kept the scratch script out of the repository); how are they pinned? → A: OA-1, OA-2, OA-5
  and OA-7 are pinned now (texts given, or fixed by the published base text and the described edit: upper case with
  ";" for ","; the two sentences swapped). OA-3, OA-4 and OA-6 stay in the goldens file as rows marked
  `text_pending_research` with their written values; the test lists them as pending and runs them as soon as research
  adds the texts. Recording MG-1110 pass needs those three texts (parked, not blocked); the values are never derived.
- Q: OA-7's masked values differ between KIT at 88ef63c85 (T3 10/10 / 68/68, flag) and RULES rev 2026-12-09b (9/9 /
  63/63, review: the number collapse step and the 20-word floor are new); which does the tool give? → A: The tool
  follows the rules file it is given. The dev rules fixture encodes rev 2026-12-09b and gives 9/9 / 63/63 (review). A
  second rules fixture with only the 88ef63c85 mask (key names and digit runs, no floor) reproduces 10/10 / 68/68 and
  a flag, so both published pins are tested; the rev b values are the operative ones (RULES 8).
- Q: The corpus procedure fingerprints 6-note windows with plain sha256 and bridges rests up to 1/2, while RULES 7
  matches live runs of at least L_c = 16 notes and the fold register requires keyed hashes; which wins? → A: The rules
  file carries `corpus_run_notes` (16 in the rev b fixture) and `corpus_rest_bridge_ticks` (960 = 1/2); fingerprints
  are HMAC-SHA256 (fold register); the manifest records both values, so a rules change needs no code change.
- Q: NFKC needs Unicode tables the Qt-free core does not carry; how is it applied? → A: A fixed compatibility table:
  fullwidth ASCII forms map to ASCII, the Latin compatibility ligatures (ff, fi, fl, ffi, ffl, st) expand, every Unicode
  space maps to a space, and a combining mark after a letter makes that letter a non-a-z character (as NFKC
  composition would). Every other non-ASCII code point is outside a-z and 0-9 after NFKC and becomes a space. Planted
  cases cover fullwidth text and a decomposed accent. Invalid UTF-8 is refused (`evidence.validation.briefs`).
- Q: Do M1 plan text, M3 harmony, M4 structure and M5 names belong in this feature? → A: No. FB-076's acceptance names
  only the text goldens and the motif pairs, and the plan measures need the MGL plan reader (about 6-8 h more, over the
  3-4 h estimate). They are proposed to the lead as one successor id (cycle-time rule 7); the report layout reserves
  their codes.

## Assumptions

- The custodian expands MGL themes (FROM, TRANSFORM, repeats, PHRASEs) to note lists before the audit; reading MGL
  plans is part of the plan measures (M1, M3-M5), outside this feature (see Out of scope).
- Research supplies the final rules file content at B4 after calibration (RULES 2.7); the repository holds a dev rules
  fixture encoding rev 2026-12-09b's provisional lines.
- Getting a corpus is research's manual act; the tool never fetches.
- Dev fixtures only; no RC1 entry reads the tool (Start PRE).

## Out of scope

- M1 plan text, M3 harmony, M4 structure signature and M5 names (RULES 2.2, 2.4-2.6): proposed as a successor id for
  the lead to allocate (cycle-time rule 7); this feature's command and report layout leave room for their codes.
- Calibration runs (RULES 2.7) and any download.
