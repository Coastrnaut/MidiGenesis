# Data model: Argument node C14

Base: `specs/rp-002-argument-nodes/data-model.md`.

- **Node C14** (`docs/lab/paper/argument-nodes/C14.md`):
  - `final_wording`: 1-2 sentences, conditional, with the X7 statement.
  - `warrant`: how R1-R4 jointly entail the wording, naming counted or newly merged links.
  - `qualifiers`: few objectives; weighted sum only; analogy outside music for R2-R4; R3 author overlap; unreviewed
    merged links.
  - `counterargument`: text from `counterarguments.md` C14 + response type (concession | rebuttal | both).
  - `experiments`: list of {id: X7, result, bearing: against | limited}.
  - `edges`: list of {claim_id, relation}; expected C13, C06, C05.
- **Source records**: `lit/C14.json` reasons (links with revision/merged_from), matrix rows (counted), X7 section.

Validation: <= 275 words; 6 fields in order; each cited work traceable; "(unreviewed)" after revision-3 works.
State: pending -> drafted (Phase B) -> adversarially checked by lead -> merged into `argument-map.md` by lead.
