# Contract: MG-2376 form extensions

## Brief (midigenesis.brief/1), section object
`"theme_return": "<earlier section label>"` (optional). Refusals (exit 5): unknown label, the section itself, a later
section: `[adherence.bad_request] section N theme_return '<x>' must name an earlier section`.

## Adherence item (midigenesis.adherence/1, structure items)
`{"constraint":"section.theme_return","hard":false,"satisfied":<bool>,"requested":"return of <label>",
"actual":"returns on <carrier> (from <source>), similarity <s>[, exact]" | "absent (best <carrier>/<source> <s>)" |
"no pitched notes", region of the target section}`. Met when s >= 0.8.

## Form device `open`
proposeForm(device "open", section S). Errors: `orch.form.bad_request` (last section, no harmony, already open,
reference/track/strategies given), `orch.form.locked` (section locked or a harmony lock covers its last bar),
`orch.form.infeasible` (dry run fails, still tonic, notes outside S changed). Unknown-device message lists
`return, contrast, development, climax, open`.

## Form review JSON
`"metrics_label": "registry estimates (MG-273 metrics), not quality or listening"` beside `"metrics"`.
