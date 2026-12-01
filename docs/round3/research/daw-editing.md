# MG-306 DAW editing research: multi-track note editing conventions

Round 3 research note. Access date for every source: 2026-11-30. Validate with
`python -I scripts/round3_research_check.py --feature MG-306` (CTest `research.round3_mg306`).

## Scope and non-goals

Scope: how established DAWs document editing notes of several tracks/clips/parts in one note editor (active or target
layer, context display, edit scope, switching, locks, insertion target, view history versus undo, audition) and how
they document project alternatives and backups, to inform the layered piano roll (MG-407..MG-431) and persistent
versions (MG-377..MG-391).

Non-goals: no claim about which DAW is easier to use; no copying of any vendor asset, text or behaviour detail beyond
naming documented concepts; no implementation in this feature.

## Sources

| ID | DAW | Document | Verification | Exact section |
|---|---|---|---|---|
| S320 | Ableton Live 12 | Reference Manual chapter 10 Editing MIDI | official page (first ~100k of ~158k characters) | 10.8 Multi-Clip Editing, 10.8.1 Focus Mode, 10.4.2 Previewing Notes |
| S321 | Cubase Pro 16 | Operation Manual, Handling Several MIDI Parts | official page (one block not read) | Multiple Part Controls: Show Part Borders, Part Editing Mode, Activate Part for Editing |
| S322 | Logic Pro | User Guide (Logic Pro for Mac 13.0), Use project alternatives and backups | official page (read by the lead in a browser on 2026-11-30; automated fetches returned navigation only) | Use project alternatives and backups |
| S323 | Bitwig Studio | User Guide chapter 11, Layered Editing Mode | official page (guide predates 6.0) | Detail Editor Panel, Layered Editing Mode |
| S324 | Bitwig Studio | 6.0 Release Notes | official page | Detail Editor: layer headers, edit only selected layers, layer list, editor history |
| S325 | FL Studio | Online Manual, Piano roll | official page (no version stated) | Ghost notes, ghost channels, editable ghosts |

## Method

The pages above were fetched read-only on 2026-11-30 and paraphrased. Each convention cell restates what the page
documents; where the pages read do not describe a behaviour the cell says "not documented in pages read" instead of
guessing. Vendor manuals describe intended behaviour, not usability evidence. Third-party forum material was not
used for any decision. The MidiGenesis decision column is our design proposal, aligned with the approved Round 3
layered piano roll description (AutoCreator section 4).

## Convention comparison

| Convention | Ableton Live 12 | Cubase Pro 16 | Bitwig Studio | FL Studio | Logic Pro | MidiGenesis decision | Sources | Features |
|---|---|---|---|---|---|---|---|---|
| Active or target layer | One active clip among up to eight shown; clicking its notes or loop bar makes it active | One active part among the opened parts | One target layer receives new or pasted notes; backed in clip colour (6.0) | The current channel is edited; others appear as ghosts | not documented in pages read (S322 covers alternatives and backups only) | One active track, shown in front with header label, outline and colour; identity follows stable track ID | S320, S321, S323, S324, S325 | MG-409, MG-411, MG-413 |
| Context display | Inactive clips' notes greyed when Focus Mode is on | Other parts greyed when part borders are shown | Non-target headers dimmed; locked layers heavily dimmed | Same-pattern channels solid; overlapping patterns as outlines | not documented in pages read (S322 covers alternatives and backups only) | Ghost layers drawn dimmed with a noncolour cue (outline or hatch), per-track show/hide independent of mute and solo | S320, S321, S323, S325 | MG-412, MG-532 |
| Edit scope control | Focus Mode toggle (button or N, hold N for one edit) | Part Editing Mode: active part or all parts on the active track | Edit only selected layers filter (6.0); otherwise all unlocked visible layers editable | Editable ghosts option, off by default | not documented in pages read (S322 covers alternatives and backups only) | Default edits active track only; explicit multitrack edit mode with visible indicator and temporary hold modifier | S320, S321, S324, S325 | MG-413, MG-414 |
| Switching the active layer | Click a clip's notes or loop bar; no dedicated key found in pages read | Choose a part from a searchable pop-up grouped by track | Click a dimmed header, edit notes in another clip, or use the layer list | Double-right-click a solid ghost note | not documented in pages read (S322 covers alternatives and backups only) | Click track header or use keyboard next/previous track and a searchable track chooser; clicking a ghost note never silently switches | S320, S321, S324, S325 | MG-413, MG-527 |
| Locks | not documented in pages read | not documented in pages read | Per-layer lock: visible but not selectable or editable | not documented in pages read | not documented in pages read (S322 covers alternatives and backups only) | Track, region and note locks shown with lock glyph plus dimming; hit testing skips locked notes and explains refusals | S323 | MG-443, MG-532 |
| Insertion target for new notes | Active clip | Active part | Target layer, separate from editability | Current channel | not documented in pages read (S322 covers alternatives and backups only) | New notes go to the active track only, even in multitrack edit mode | S320, S321, S323, S325 | MG-420 |
| View history versus undo | not documented in pages read | not documented in pages read | Editor remembers last ten view states with back and forward, separate from edits (6.0) | not documented in pages read | not documented in pages read (S322 covers alternatives and backups only) | View and active-track changes are not score revisions; optional view back/forward separate from persistent undo | S324 | MG-379, MG-404 |
| Audition while editing | Preview switch plays a note when clicked, added or moved | not documented in pages read | not documented in pages read | not documented in pages read | not documented in pages read (S322 covers alternatives and backups only) | Optional note audition on click and edit, off by default, honouring the selected instrument preview | S320 | MG-520 |
| Shared or linked copies | not documented in pages read | Editing a shared copy changes every copy | not documented in pages read | not documented in pages read | not documented in pages read (S322 covers alternatives and backups only) | No linked copies in Round 3; duplicates are independent with provenance to their source | S321 | MG-422 |
| Project alternatives and backups | not documented in pages read | not documented in pages read | not documented in pages read | not documented in pages read | Named alternatives saved inside the project and sharing its assets; main alternative cannot be removed; up to ten backups per alternative, newest first, revert with confirmation (S322) | Named versions and branches share the content store; bounded automatic backups per branch listed newest first; restore asks for confirmation and creates a new revision; main line never removed; original never overwritten | S322 | MG-380, MG-381, MG-386 |

## Alternatives

| ID | Option | Description | Benefits | Costs | Decision |
|---|---|---|---|---|---|
| A1 | Active-track-only editing by default | Hit testing and edits limited to the active track; others are context | Prevents accidental edits to context tracks; matches documented focus/active-part defaults | Extra step to edit across tracks | adopt |
| A2 | All visible layers editable | Bitwig-style editing of every unlocked visible layer | Fast cross-track edits | Higher risk of accidental changes, harder accessibility semantics | adopt as option |
| A3 | Separate insertion target from editability | Target layer receives new notes while several layers stay editable | Precise control for experienced users | Two concepts to learn and display | defer |
| A4 | Editable ghosts | Ghost notes editable without switching | Fewer mode switches | Conflicts with read-only ghost layers in the AutoCreator | reject |
| A5 | Colour-only distinction of active and context layers | Rely on colour saturation alone | Visually simple | Fails noncolour-cue requirement (WCAG 1.4.1 via MG-308) | reject |
| A6 | View changes as undo steps | Record active-track and scroll changes in undo | One history | Pollutes undo; contradicts one gesture one edit | reject |

## Assets and copying

No vendor screenshots, icons, artwork, manual text or code are reproduced in this note. DAW and feature names are used
only to identify the documented concepts; all descriptions are paraphrased. MidiGenesis visuals and code are original.

## Limitations

- Manuals document intent, not effectiveness; none of these sources is usability evidence.
- Not every part of the Ableton and Cubase pages was read; undocumented cells may hide behaviour described elsewhere.
- Logic Pro (S322) was read by the lead in a browser, not by an automated fetch, and only the alternatives and
  backups article was read; Logic note-editor conventions remain undocumented here.
- Bitwig guide and 6.0 release notes describe different versions; both are recorded as such.
- REAPER, Studio One and others were not reviewed in this pass.

## Evidence status

No statement in this note is observed MidiGenesis user evidence. Conventions are taken from vendor documentation and
decisions are design hypotheses to be verified by the owning features' automated tests (hit testing, scope, locks,
undo) and an optional owner walkthrough.
