# Research: MG-875

Sources read: theory-definitions.md (v1, sections 2, 6-11, 15, 16), theory-definitions-v2.md (all), MG-728 contract
reference-cli.md, the protocol, MG-728 redteam-dispositions.md, MG-874 spec.md (FR list and assumptions), the v2
manifest and a sample of v2 labels and note lists. No product C++ (src/, include/, tests/r6/theory/*.cpp) opened.

## R1 Default definitions version
- Decision: `--definitions` default 1.
- Rationale: tests/core/CMakeLists.txt passes the reference path to the MG-742 oracle test, which calls `check`
  without options and compares with v1 C++ output; E51's pre-registered result is v1 agreement (FR-011 of MG-728).
- Alternatives: default 2 (breaks the oracle test silently); a second file (owner rule: no new Python file).

## R2 Which passages version 2 scores
- Decision: the 158 v2 passages with v2, the 415 v1 passages with v1.
- Rationale: v2 V2 "the other version 1 rule passages stay version 1 fixtures and are scored with version 1".

## R3 How `..` escapes are detected
- Decision: refuse the reference prefix followed by a path with a `..` segment; reported as "names a path escaping
  the reference folder".
- Rationale: the existing allowance is the negative look-ahead `(?!theory_reference/)`; a path that enters the folder
  and leaves by `..` passes it. Normalising every path is overkill; any `..` after the prefix is refused (the
  reference has no reason to write one).
- Alternatives: `os.path.normpath` of every matched path (more code, same result for the planted case).

## R4 Pop detection and sep/1
- Decision: a passage is pop when its first voice is named `M` (TD 2 role order M > C1 > C2 > C3 > Bs); sep/1 lines
  named `<voice>.<k>`, tracks = source track index (TD 15 "the index in the plain note list").
- Rationale: the note-list schema has no texture field; voice names are the role order the passage states.

## R5 pre/1 scope
- Decision: only under `--performed` (V13 "Before the definitions apply to performed or humanised MIDI"; TD 2 input
  scope is quantised input). Fixtures are quantised, so dev never applies it.

## R6 Label/text conflicts
- Decision: text decides, recorded in KNOWN_LABEL_DEFECTS (version 2) with an adjudication row; the defect goes to
  the definitions follow-up of MG-874. Found during implement; listed in the protocol section 12.
