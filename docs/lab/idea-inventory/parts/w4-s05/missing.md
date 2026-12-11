# Missing and partly done ideas: part w4-s05

Pin: f91f77541. Source: docs/lab/paper/evidence/literature/C05.json (read in full, lines 1-2791).

## Workflow: edit

- R-IDEA-20504 (partly done, dup of R-IDEA-7021): scoped engine regeneration exists (MG-1059 pending), but AI roles
  still cannot commit a typed edit addressed to a track and bar range; the tested commit path replaces the whole score.
- R-IDEA-20505 (partly done, dup of R-IDEA-7501): changes outside the target are refused only in locked regions or
  scoped engine regeneration; unlocked model-written edits get no outside-target report.
- R-IDEA-20507 (missing): no guard flags an edit that passes the request check but strips the music (note-count or
  role loss in the target).
- R-IDEA-20502 (ledgered MG-809, modal part missing): key estimates are major/minor only; no modal-aware comparison,
  no alternatives with confidence, no estimate label on findings.
- R-IDEA-20513 (partly done): brief fields become hard constraints, but a musician cannot add a new checkable
  criterion after hearing candidates.
- R-IDEA-20516 (partly done): range, bar and leap-recovery checks exist; no located out-of-key-note or large-leap finding.

## Workflow: recover

- R-IDEA-20508 (partly done, dup of R-IDEA-7797): the product repair turn sends diagnostics with hints but not the
  rejected plan text the harness kept.
- R-IDEA-20510 (partly done, dup of R-IDEA-7426): failed attempts keep code and position; the rejected text and a
  default typed category are not kept, and classification must not rest on reasoning text.
- R-IDEA-20511 (partly done): recorded sessions can be replayed for verification, but not reset at a chosen step,
  edited and resumed.

## Workflow: generate

- R-IDEA-20501 (ledgered MG-1196, dup of R-IDEA-7495): harness-computed short facts for small local models exist only
  as a pending critic command.
- R-IDEA-20515 (partly done): part-level generation exists, but no guided one-part-at-a-time mode names the step a
  clash came from.

## Other: AI role results, evaluation and study design

- R-IDEA-20509 (partly done, dup of R-IDEA-7748): completion and re-check gates exist; no per-claim measurement
  contract labels unmeasured role claims as unverified.
- R-IDEA-20500 (ledgered MG-804, parts missing): no pass^k repeatability, per-role rejection rate or per-category
  tool effect for tool-using roles.
- R-IDEA-20503 (missing, dup of R-IDEA-11245): no tool-grounding protocol fixes derivation depth per arm or includes
  wrong-fact cells.
- R-IDEA-20512 (partly done): the MGL diagnostic census plants variants, but no assertion that each variant raises
  only its own code and no false-rejection count per rule.
- R-IDEA-20514 (partly done): failure taxonomy exists (MG-763); no labelled agreement study on musical tool traces.
