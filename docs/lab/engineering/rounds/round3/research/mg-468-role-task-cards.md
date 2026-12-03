# Research notes: MG-468 Role task cards

Sources: S841, S842 (new) (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S841 NN/g, Cards: UI-component definition (definition; when cards are useful; conclusion) | Cards group a few facts about one item; good for browsing heterogeneous items, weaker for scanning and comparison | One card per task, the same seven lines in the same order on every card, plus a role filter for comparison | A wide table (many empty cells) | `core.agentviz_task_cards`, `test_role_task_cards_panel` |
| S842 Microsoft HAX Guideline 11 (description; patterns 11A, 11C) | Explain individual outputs locally by their properties; explanations can raise over-reliance | State how each result was produced as recorded (offline, mock, model label, not recorded) and the last recorded reason; no model reasoning | Free-text model reasoning (not stored, unreliable) | `core.agentviz_task_cards` (mock and unrecorded model wording) |

Design notes (project decisions):

- Every card field comes from a stored record: task row and moves (MG-357/359), assignment (MG-360), attempts and their
  journal links to the provider ledger (MG-339..341, MG-485), candidates (MG-363).
- Model label: newest linked ledger attempt, else the newest non-mock candidate; a mock candidate never supplies a model.
- Usage: summed only where reported; the rest counted as "usage unknown"; no remaining-budget or cost estimate.
- Reads: one snapshot for session, attempts, journal, ledger and budget rows, released before the candidate reads.

## Limits

- Provider profile display names (MG-483) are not resolved; the opaque profile id is shown.
- A candidate record that fails verification makes the session's cards fail with its code (no per-card fallback yet).
- The panel is not docked in the Studio 2.0 shell (seam, as MG-444/467).

## Evidence status

No statement in this note is observed MidiGenesis user evidence. The tests show the behaviour exists, not that it is
usable or musically good.
