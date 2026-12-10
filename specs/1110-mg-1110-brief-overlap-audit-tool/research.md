# Research: MG-1110 brief overlap-audit tool

Each item: Decision, Rationale, Alternatives considered.

## R1 Rules file format

- **Decision**: a JSON file `mg.audit.rules/1` that encodes the research rules document; it carries
  `rules_doc_sha256` (the sha256 of the research markdown it encodes, LF bytes) and every number the tool uses. The
  command takes `--rules FILE --rules-sha256 HEX` and checks the raw file bytes before reading anything else.
- **Rationale**: KIT 3.3 says thresholds are fixed in "the audit's rules file" before the first tranche; a tool cannot
  parse prose thresholds safely. The JSON's own sha256 is what RULES 6.3 records as `rules_sha256`; the doc sha256 ties
  it to research's text. Research reviews or supplies the final JSON at B4.
- **Alternatives**: parse the markdown tables (fragile, wording changes break it); hard-code rev b numbers (a
  calibrated rev c would need a code change).

## R2 Which mask (OA-7)

- **Decision**: mask steps are a named, ordered list in the rules file: `key_of`, `key_quality`, `note_octave`,
  `digits`, `number_words`, `collapse`. rev b uses all six; the 88ef63c85 fixture uses `key_quality` and `digits`
  with no word floor. Tokens are `keyx`, `notex`, `numx` in both (the published char counts 68 and 63 fit 4-letter
  tokens exactly).
- **Rationale**: reproduces both published pins without branching code.
- **Alternatives**: rev b only (would leave the FB-076-pinned 10/10 / 68/68 untested).

## R3 Exact comparisons

- **Decision**: every value is an integer pair (i, u); a line p/q flags when q x i >= p x u (for 0.50: 2i >= u).
  Maxima compare fractions by cross-multiplication. Output strings `i/u`.
- **Rationale**: RULES 1 "every threshold is a rational test in integers".

## R4 NFKC

- **Decision**: fixed table (spec Clarifications Q4). Decode UTF-8 strictly; map U+FF01-U+FF5E to ASCII, U+00A0,
  U+1680, U+2000-U+200A, U+202F, U+205F, U+3000 to space, ligatures U+FB00-U+FB06 to their letters; a combining mark
  (U+0300-U+036F) turns the preceding a-z letter into a separator; everything else non-ASCII becomes a separator.
- **Rationale**: NFKC of any other code point is outside a-z0-9 for the Latin texts the study writes; the table covers
  the cases that NFKC maps into a-z0-9.
- **Alternatives**: link ICU (third-party dependency, refused by the tooling rule).

## R5 Canonical note list and token string

- **Decision**: every input becomes `NoteList` = notes (pitch 0-127, onset tick, duration tick) at 480 PPQ, sorted by
  onset, plus the bridge length. Chains split where the gap between one note's end and the next onset exceeds the
  bridge. Tokens: M2a `<interval>:<num>/<den>` (duration ratio reduced, positive), M2b `<interval>`; a window's
  canonical token string is `m2a|` + tokens joined by `,` (or `m2b|` ...). Fingerprint = lowercase hex
  HMAC-SHA256(key, canonical string). Briefs give themes as events (pitch + duration, or a rest duration) that are laid
  end to end into the same NoteList.
- **Rationale**: CORPUS D2 (one canonical token string); the prefix keeps M2a and M2b strings apart.

## R6 Rest bridge for briefs

- **Decision**: brief chains bridge rests whose total length is at most one bar of the theme's metre (num x 1920 /
  den ticks); corpus melodies bridge at most `corpus_rest_bridge_ticks` (960 in the rev b fixture).
- **Rationale**: RULES 2.3 and CORPUS 6 (clarification Q3).

## R7 Live runs and the shared-run tests

- **Decision**: for length L, a brief's L-window set = all L-note windows (L-1 tokens) inside one chain that contain at
  least one non-exempt 6-note window. Shared = set intersection. M2a-8 = shared M2a 8-windows (count); M2a-7 =
  shared 7-windows, plus whole live 6-note chains of either side found as an M2a 6-window anywhere in the other;
  M2b-10 likewise with 10-windows and live chains of 6-9 notes as M2b subsequences. A shared live run of at least L
  notes exists exactly when a shared live L-window exists (every live 6-window of a longer run lies in one of its
  L-windows), so window sets are exact.
- **M2c**: join all themes, drop rests, merge consecutive notes of one pitch class, fold intervals to -5..+6; windows of
  12 notes and the 12-note subsequences of each 13-note window that drop one interior note; live judged on the pitches
  rebuilt from the folded intervals (start 60). One shared fingerprint flags.

## R8 Key handling

- **Decision**: `--key-file`; before reading, walk from the file's absolute parent up to the filesystem root and
  refuse (`evidence.refused.key_in_tree`, exit 7) if any directory holds a `.git` entry. Accept exactly 32 raw bytes, or
  64 hex characters with an optional trailing LF/CRLF. HMAC per RFC 2104 over mg_evidence's sha256 (raw digest from
  the hex form). The key's bytes live only in memory and are cleared after use.
- **Rationale**: fold register (custodian-only key read from outside the tree at run time); the argv secret-like
  check already refuses a key on the command line.
- **Test vector**: RFC 4231 test case 2 checked in the test driver (an independent published value).

## R9 MusicXML subset reader

- **Decision**: a small tag scanner (elements, attributes, text, comments, CDATA, processing instructions, the five
  predefined entities and numeric references; DOCTYPE skipped). Reads the first `<part>`: `<divisions>`, `<note>` with
  `<pitch>` (step, alter, octave) or `<rest>`, `<duration>`, `<voice>` (absent = 1), `<chord/>`, `<grace/>`, `<tie
  type>`, and `<backup>`/`<forward>` for the time cursor. Ignores work, movement-title, identification, credit,
  harmony, lyric. `.mxl` refused.
- **Rationale**: CORPUS 5 rules; no third-party XML library.

## R10 MIDI skyline

- **Decision**: `mg::midi::readSmf` with its bounded limits; melody track = first track with a note-on (velocity > 0)
  not on channel 10 (index 9); format 0: lowest channel other than 10 with notes. Notes paired by key; at each onset
  keep the highest pitch; a note ends at its note-off or the next top-voice onset, whichever is earlier; ticks rescaled
  to 480 PPQ by integer rounding (half up).
- **Rationale**: CORPUS 6.

## R11 Report content

- **Decision**: `mg.audit.report/1` holds `tool_version` (`mg_evidence/1 (MG-906)` plus `audit/1 (MG-1110)`),
  `tool_binary_sha256` omitted (the custodian adds it; a binary cannot hash itself portably), `rules_sha256`,
  `rules_doc_sha256`, counts and maxima only. The test scans it for every 4-word run of every brief text and for every
  token string and fingerprint.
