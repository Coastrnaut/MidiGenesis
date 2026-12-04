# MG-442 Arrangement templates: research notes

Round 3 research note. One new source (S620) and two registered sources (S322, S481) inform MG-442; all are recorded in
docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S620 | Apple, Logic Pro X 10.4 User Guide: Edit arrangement markers | Move, copy, replace and delete arrangement markers; locked tracks | Moving or copying a section marker moves or copies everything in that section (regions, markers on every track, automation); locked tracks should be unlocked before editing markers. | Section-level rearrangement must carry every track's material, and locks must stop it rather than be bypassed. | Notes-only rearrangement (harmony and controllers desynchronise); skipping locked tracks silently (hidden partial result). | `core.arrangement_templates` per-bar oracle and lock refusals |
| S322 | Apple, Logic Pro User Guide: Use project alternatives and backups | Article lgcpa158ef77 | Named alternatives keep different states of a project without losing the original. | A template result is a new alternative (branch or new file), never an overwrite. | Applying the template as an undoable edit of the open song (violates the acceptance gate). | `core.arrangement_templates` workspace and file sections; `test_arrangement_template_panel` |
| S481 | Ableton, Live 12 Reference Manual, Arrangement View | 6.11 Using the ...Time Commands | Time commands (duplicate, delete, insert time) act on all tracks at once. | Template adaptation works on whole-song time spans across all tracks. | Per-track rearrangement (already MG-437's per-section policy). | `core.arrangement_templates` per-bar oracle |

Decisions without an external source:

- Source matching (same type, cycling; otherwise closest energy, earliest on ties; whole song without sections) is a
  documented, deterministic default that uses only stored plan data.
- The song's starting tempo and metre are kept; later tempo changes are dropped with a notice.

Limitations:

- Adaptation re-arranges existing material; it does not generate or judge music. No listening or user evidence is claimed.
- S620 describes an older product version's behaviour; it is a convention, not a usability result.
- The current support.apple.com version of the S620 article returned only navigation to an automated fetch.
