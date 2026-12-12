# Research: MG-3447

Counted on 2026-12-12 at db4cb7b6b with a throw-away read-only script.

- **R1 Proposals.** 94 entries with `replace` and `with` in eight review files; keys besides them: `field` or `path`,
  sometimes `id`, `issue`, `also`. All have a place, non-empty and different texts, and a target file that exists. Four
  more entries in `review-round5-C19.json` have `field` and `with` only; their places say "append" or "after ...".
- **R2 Old texts.** 76 are still in the target, 18 are not (4 of these already show the new text). Hence no text lookup
  on the gate.
- **R3 Place.** Forms in use: `reasons[C05-R2].argument_note`, `lit/C02.json reasons[...]`, `argument-nodes/C05.md
  Warrant`, `gaps`. The check reads only the claim id and the `argument-nodes` form; the rest is for people.
- **R4 Home.** Ask E4 names "the C++ evidence tool" (`mg_evidence`). Decision: `mg_repo_check`, because the
  check shares its paths, id form and report with the other research record checks (MG-3444), and `mg_evidence` belongs
  to the frozen experiment pipeline. Reversible: moving it later changes only the caller.
