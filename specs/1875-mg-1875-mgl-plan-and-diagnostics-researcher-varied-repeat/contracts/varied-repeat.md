# Contract: plantVariedRepeat

`Result<PlantResult> plantVariedRepeat(const Composition& input, const VariedRepeatRequest& request)`

- Refusals: transform.bad_fraction; transform.no_source; transform.no_target (from the transplant).
- Output: the transplant's output with V of the N pitched copied notes moved by a whole step.
- Label: as in data-model.md; `achieved_fraction` = V/N exactly; no band or tolerance field.
- Deterministic in (input, fraction, seed).
