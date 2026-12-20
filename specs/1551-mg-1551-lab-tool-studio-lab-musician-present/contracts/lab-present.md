# Contract: studio lab rank / critique-loop presentation (MG-1551)

## lab rank
New options: `--weight-profile NAME`, `--previous-weights SPEC` (same form as --objectives), `--previous-profile NAME`.
Errors (usage, exit 2): `studio.usage.weight_profile` (unknown name, or given with --objectives),
`studio.usage.previous` (both previous options, or an unknown previous profile or bad spec).
Objectives from a profile: every weight > 0, sense more, sorted by metric id.
Summary lines (profile): `ranked with the genre weight profile "NAME" (developer preference, not a quality score)` then
`weight METRIC = VALUE` per weight. Reversals: `N pair(s) changed order:` then `A and B swapped (was P1, P2; now C1, C2)`,
or `no pair changed order`.

## lab critique-loop --mode a1
`changed_notes` always; with total 0: `regenerate_offer` {`message`: "the refine changed no note; regenerate the song
instead", `command`: "studio lab critique-loop --song FILE --mode a1 --compile-seed N+1 --seed S"} and summary line
`the refine changed no note (accepted proposals: K)`; otherwise `the refine changed T notes (A added, R removed, C changed)`.
