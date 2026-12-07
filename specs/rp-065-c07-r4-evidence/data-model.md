# Data model: Evidence C07-R4

Schema base: `docs/lab/paper/evidence/literature/WORKER-BRIEF.md` and `specs/rp-001-evidence-round2/data-model.md`.

- **Reason C07-R4** (`reasons[3]` in `lit/C07.json`): id, text, revised_text, status (`narrowed`), links[] (6: Kung-
  Robinson, Bernstein et al. counted indirect; SeraEdit, IteraSong counted direct; Haerder-Reuter, Berenson partial),
  contrary[] (4: Gray p. 2, SeraEdit cost, Gray pp. 9-10, Agrawal et al.), note (+ clause on the Gray entries),
  argument_note (<= 4 sentences).
- **Duplicate rule**: two contrary entries are duplicates iff work_key and locator and finding coincide.
- **Search-log line** (file check): source "file", notes start with "C07-R4".

State: checked -> kept | minimally edited.
