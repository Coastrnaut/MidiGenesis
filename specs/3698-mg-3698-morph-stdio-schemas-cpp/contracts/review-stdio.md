# Contract: `midigenesis review-stdio`

Internal to the review stdio adapter (scripts/experiments/review/morph_stdio.py). Offline: the command opens no
connection, starts no program and writes no file.

## tools

`midigenesis review-stdio tools [--handoff]`

- **stdin**: the `tools` array of the native `tools/list` result, as the adapter parsed and re-dumped it.
- **exit 0**: stdout holds the listing, one JSON array (data-model.md). The adapter loads it with `json.loads`.
- **exit 2**: stdout holds `native tool discovery incomplete`, when any of the five native tools is missing.
- **exit 1**: unreadable input or usage error. The message goes to stderr.

## check

`midigenesis review-stdio check TOOL [--handoff]`

- **TOOL**: morph, morph.opportunities, chart.suggest, chart.review, chart.deliver or chart.experiment.
- **stdin**: `{"arguments": A, "alnum": [...]}`.
- **exit 0**: every moved rule passes. stdout is empty.
- **exit 2**: stdout holds exactly the refusal text, UTF-8, with no newline.
- **exit 1**: an unknown tool, unreadable JSON or a usage error. The message goes to stderr.

The adapter raises `ValueError(text)` on exit 2. On any other non-zero exit it raises
`RuntimeError("review-stdio check failed (exit N)")`.

## Moved rules, in order (texts verbatim)

### morph

1. `Only the declared inline arguments are accepted`: not an object, a key outside PARAMS, or a required key
   missing.
2. `Invalid source size`: the source is not a string, or its UTF-8 size is outside 1..262144. A lone surrogate gives
   the Python UnicodeEncodeError text (research R2).
3. `Invalid selector`: lane, lead, weights or dialect (in that order) is not a string, not in `alnum`, or longer than
   64.
4. `Invalid section`: section or lead_section is present and is not an int of at least 1.
5. `Invalid dialect`: the dialect is not funk or industrial.
6. `Invalid selection`: indices is present and is not an array, or has more than 4096 items.
7. `Use inline protections only`: plan is present and is not an object, or has a key outside locks, all_lanes, stops,
   goal, velocity_limits, lane_ranges and motion.

### morph.opportunities

1. `Expected inline source, SHA, dialect, lead and scopes only`: not an object, or a key outside the catalog fields.

### chart.suggest

1. `Expected inline chart, reference MIDI, both hashes and selectors`: not an object, an unknown key, or a required
   key missing.
2. For each key in argument order, `Invalid KEY`:
   - a string field must be a non-empty string no longer than maxLength (128 when not given);
   - an integer field must be an int in min..max (max 100000 when not given);
   - a number field must be an int or float in min..max.
3. In the same pass, a plan that is not an object gives `Expected inline protections`.

### chart.review and chart.deliver

1. `Supply the listed inline fields only`.
2. `No private delivery root configured`: chart.deliver without `--handoff`.
3. `Only inline bundles and selected existing-note controls are accepted`: edits is not an array of 1..256 objects,
   each with exactly the key bundle or exactly the key morph.
4. `Invalid selector`: weights, dialect, lane or lead (in that order).
5. `Invalid section`.

### chart.experiment

1. `configure --handoff-root to use chart.experiment`: without `--handoff`.
2. `unsupported experiment arguments`: not an object, or a key outside action, run_id, plan, inputs and budget.
3. The action defaults to "run". For run or start, a run_id gives `new run needs no ID`.
4. For resume, status or cancel: a key set other than {action, run_id}, or a string run_id that is not 32 lowercase
   hex digits, gives `supply only action and opaque run_id`.
5. Any other action gives `invalid action`.
