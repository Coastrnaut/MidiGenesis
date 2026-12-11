# RR slice 01: missing and partly done ideas, by theme

Pin f91f77541. 64 of 64 files read in full (data files record by record; see receipts.tsv). No file in this slice held
result values, so none was deferred. 50 ideas: 20 missing, 13 partly done, 12 implemented, 5 ledgered. Spend proposals
were read but given no idea row.

## MGL motifs and album writing

- R-IDEA-30100 (missing): diatonic motif transforms. MGL transforms are chromatic only, so album motifs stay in key
  only through hand-picked intervals.
- R-IDEA-30101 (missing): re-meter transform. The lab EP dropped a 3/4 closer because a 4/4 motif cannot be re-fitted.
- R-IDEA-30102 (partly done): songs reference album motifs from the bible. MG-629 stores them, but each song file
  still pastes the THEME text; MG-1071 (pending) is the nearest id.
- R-IDEA-30110 (partly done): plan lint. The theme-loop warning exists; bar-line crossing and short-section notes do not.
- R-IDEA-30138 (partly done): album create without a separate import step. The experiment works around it; the
  product neither creates the project nor names the import step.

## Analysis and guards

- R-IDEA-30107 (missing): motif recurrence per section, not only over the whole song.
- R-IDEA-30108 (partly done): bar-copy share and longest copied-bar run beside the existing longest-repeat metric.
- R-IDEA-30126 (missing): role-level style bands, or a warning when an arrangement-level band is applied to one track.

## Specialists, critique and revision

- R-IDEA-30103 (partly done): located finding for two harmony parts in one register band (only a whole-song
  collision share exists).
- R-IDEA-30104 (partly done): plan-time warning and fitting alternatives when a register or missing harmony makes an
  engine refuse.
- R-IDEA-30111 (partly done): cause-targeted note edits instead of seeded re-rolls of the located range.
- R-IDEA-30112 (partly done): critic and reviser measured against intent constraints, not the song's own median.
- R-IDEA-30113 (missing): transactions that set strategy parameters (multi-bar transition windows).
- R-IDEA-30114 (missing): detectors for thinning, sweep and ramp transitions.
- R-IDEA-30115 (partly done): pedal, controller and tempo shaping proposals. PATCH can write CC; no specialist proposes it.
- R-IDEA-30116 (partly done): fold score edits into the plan so plan revisions are not dropped with "regenerate first".
- R-IDEA-30117 (missing): form return for polyphonic reference parts.
- R-IDEA-30118 (missing): counterpoint review for three or more voices.
- R-IDEA-30119 (missing): section-scoped engine changes. Several specialists change the whole track's engine for a
  one-section proposal.
- R-IDEA-30120 (missing): rewrite the plan's INSTRUMENT name after a recolouring.

## Strategy catalog and genre profiles

- R-IDEA-30121 (missing): the techno drum strategy sounds closed and open hi-hat together; the test accepts it being dropped.
- R-IDEA-30122 (missing): GM percussion table never verified against the official source.
- R-IDEA-30123 (missing): brass, guitar and winds each declare one strategy; profiles borrow others.
- R-IDEA-30125 (missing): review the closest strategy pairs (voice-leading and pad) to merge or differentiate them.

## Listening and owner checks

- R-IDEA-30130 (partly done): listening-sheet import exists as a core API only; there is no CLI or studio route.
- R-IDEA-30145 (missing): Windows installer beside the ZIP.
- R-IDEA-30146 (missing): MIDI timing under full studio load and power-loss with physical drive caches are unproven.
- R-IDEA-30147 (missing): stale link to docs/guides/daw-compatibility.md in the owner validation guide.

## Research method

- R-IDEA-30140 (partly done): cross-host and cross-OS reproduction comparing canonical events; CI exists, no
  comparison record.
- R-IDEA-30141 (partly done): ten mechanism-first follow-up studies are designed but not run.

## Wording and build tooling

- R-IDEA-30133 (missing): ADR rewordings handed to engineering have no ledger id.
- R-IDEA-30134 (missing): round-wording check should catch allow-list rows that the rename map moves and reasons not
  in the README.
- R-IDEA-30135 (missing): shared compiler cache across slots once tests take paths at run time.
