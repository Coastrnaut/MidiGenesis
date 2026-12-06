# Research: MG-741 critique fact matcher

## R1 Construct
- Decision: label support of atomic statements by measured facts (FActScore-style atomic support, Min et al. 2023,
  doi:10.18653/v1/2023.emnlp-main.741), not faithfulness to model internals (Jacovi and Goldberg 2020,
  doi:10.18653/v1/2020.acl-main.386) and not musical judgement.
- Rationale: the facts are deterministic analyzer outputs; support is checkable, quality is not.
- Alternatives: an LLM judge (rejected: offline, 0 USD, and circular for E48).

## R2 Number tolerance
- Decision: |stated - measured| <= stated precision + 1e-9 (precision 0.5 x 10^-decimals; percent /100; integers 0.5).
- Rationale: a stated 0.54 is true for any value that rounds to it; matches the MG-701 construction.
- Alternatives: a fixed relative tolerance (rejected: rewards vague numbers).

## R3 Order of checks
- Decision: locator, then direction, then number.
- Rationale: a wrong locator makes the number refer to another place; the MG-701 wrong_bar items carry a true number
  with a wrong section and are constructed `contradicted`.

## R4 rises/falls
- Decision: no fact kind exists, so `unsupported/no_fact`.
- Alternatives: map rises to above (rejected: different claim; would guess).

## R5 Statement source in validation
- Decision: split from the text with MG-723, never from the construction fields.
- Rationale: an end-to-end measurement; reading construction fields would make the check circular.

## R6 Tuning freeze
- Decision: first scored report committed once; `--write` refuses to overwrite; later matcher changes take a new MG id.
