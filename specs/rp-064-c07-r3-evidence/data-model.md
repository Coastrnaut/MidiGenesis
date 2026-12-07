# Data model: Evidence C07-R3

Schema base: `docs/lab/paper/evidence/literature/WORKER-BRIEF.md` and `specs/rp-001-evidence-round2/data-model.md`.

- **Reason C07-R3** (`reasons[2]` in `lit/C07.json`): id, text, revised_text, status (`narrowed`), links[] (5, all
  counted: Gray 1976, Greenberg-Marwood, Ellis-Gibbs indirect; MOODS, SeraEdit direct), contrary[], note (revised),
  argument_note (<= 4 sentences).
- **note**: original sentence + "Revision 3 (2026-12-03): ..." clause.
- **Search-log line** (file check): {date, source: "file", query: "C07-R3 argument_note vs review-round2 comment",
  filters: "", returned, examined, notes: "C07-R3 ..."}.

State: argument_note checked -> kept | minimally edited; note revised; links unchanged.
