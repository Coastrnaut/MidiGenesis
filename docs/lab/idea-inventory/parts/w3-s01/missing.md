# W3 slice 01: missing and partly-done ideas

Pin f91f77541. Rows come from ideas.tsv in this folder. Each line says why the idea counts as missing or only partly done.

## Import and export (what a musician can bring in and take out)

- R-IDEA-10103 (missing): a format-0 MIDI file imports as one merged track, so track names and roles are lost and role-based edits cannot work on it.
- R-IDEA-10113 (missing): no import for ABC notation or a plain JSON note list. Musicians with sketches in those forms have no route in.
- R-IDEA-10129 (missing): no format-0 export for hardware and hosts that need a single track.
- R-IDEA-10149 (missing): no SMF-track-to-composition-track import map. Findings on imported files can only give the SMF track number.
- R-IDEA-10132 (partly done): album export writes an export report, but plain `studio export --format mid` does not, so a single-file export gives no loss summary.
- R-IDEA-10101 (partly done): the `export_drop:` lines mix key approximations with real MusicXML drops. The summary does not show what was really lost for each target.
- R-IDEA-10100 (missing): `smf diff --drop-report` matches coverage per track row for any .mid target, so an export-report item can hide unrelated differences.

## Generation and editing controls

- R-IDEA-10114 (partly done): the studio CLI refuses the local provider, so a custom prompt cannot be sent to the loopback LM Studio model through a released command.
- R-IDEA-10116 (partly done): album seams check continuity, but no plan field declares the key relation from a closed list, and no label marks an undeclared relation.
- R-IDEA-10118 (partly done): range, lock and scale fields exist in pieces. There is no single declared plan field for leap limit and scale-only roles.
- R-IDEA-10153 (partly done): recipe texts now name their differences. The gap where three shipped genre presets fail the role-pairing check has no ledger row.
- R-IDEA-10144 and R-IDEA-10145 (partly done): lock and scope scoring still needs the R14 alignment (MG-1132) and the remaining P2 control notes (MG-1103).
- R-IDEA-10150 (missing): repeated CLI options are not handled the same way. `--findings` refuses a repeat, but `--brief` and `--prompt` silently keep the last value.

## Analysis of generated songs

- R-IDEA-10102 (missing): the key estimator returns only major or minor, so modal songs are misread by the key checks.
- R-IDEA-10130 (partly done): the validity metamorphic relations run on built-in cases and not on a song the musician gives.

## Recovery and failure reporting

- R-IDEA-10131 (partly done): failed AI generations have classes, but there is no closed list with a spend-refusal code, so a refused request is not named as such.
- R-IDEA-10146 (partly done): the native SQLite workspace oracle exists, but the Python one has not been retired under the three stated conditions.

## Reproduction and study method

- R-IDEA-10126 (partly done): the reproduction labels have no `failed` outcome (MG-1162 lists three labels).
- R-IDEA-10125 (partly done): selecting inputs by a rule from the closing manifest is described but not enforced by a tool.

## Statistics oracle and product parity

- R-IDEA-10141 (missing): `studio stats paired` reports no rank-biserial effect size, although the product computes it elsewhere.
- R-IDEA-10136 (partly done): the oracle defines the resample-index format, but the product exports no indices, so bootstrap bounds cannot be checked on the product's own draws.
- R-IDEA-10138 (partly done): the TOST conventions are written down, but TOST and the exact HL interval have no oracle coverage yet.
- R-IDEA-10156 (partly done): `hlExactInterval` still defaults to 0.90, and no planted test catches a call left at that default.
- R-IDEA-10137 (partly done): the 1e-6 accuracy limit of the generated t reference values is not confirmed as stated in the oracle protocol.
