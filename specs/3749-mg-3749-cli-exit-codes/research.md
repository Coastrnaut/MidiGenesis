# Research: MG-3749

## R1. Which code numbers
- Decision: keep 2 = bad argument and 5 = rule refusal, as the file header of the command line already states (2 usage, 5 validation).
- Rationale: unknown options already exit 2 through the option tables; scripts (chart_review.py) already treat 2, 4 and 5 as caller errors.
- Alternatives: new codes such as 64 (EX_USAGE) and 65 (rejected: breaks every existing caller).

## R2. Which core refusals are bad arguments
- Decision: `chart.extract.request`, `chart.extract.lane`, `chart.extract.policy`, `chart.extract.section` (MG-3765), `chart.replace.lane`, and the selector and lane codes of MG-3748 map to 2; every other core code stays 5.
- Rationale: these say a named thing does not exist or an option value has the wrong form; the others judge a well-formed request.

## R3. analyze --weights
- Decision: an explicit `--weights` whose profile does not exist fails with 2 before any output; with no `--weights`, the automatic choice keeps its current behaviour (`compositeError` in JSON).
