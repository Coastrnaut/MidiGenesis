# Data model: MG-1103

## Control manifest `mg.kit.controls/1`
`seed`, `derangement {permutation[], tries}`, `source_operation {id, version}`, `rows[{brief_id, control (N1|N2|N3|N4|P1|P2|P3), k?, paired_brief?, output_path, output_sha256, changed_notes[]?, expectation_sha256, expectation_commit, status (ok|not_run), reason?}]`.

## Expectation `mg.kit.control_expect/1`
`brief_id`, `author`, `date`, `controls[{control, k?, paired_brief?, P_num?, P_den?, D_lock?, E?, checks_failed?}]`.

## Compare `mg.kit.control_compare/1`
`rows[{brief_id, control, k?, field, expected, product, oracle, verdict (match|product_differs|oracle_differs|both_differ)}]`, `p1_defects[]`.

## Brief `mg.kit.control_brief/1` (research-supplied, `--briefs DIR/*.json`)
`schema`, `id` (simple id), `base_notes [[pitch, start, duration], ...]` (480 PPQ; the base song is MG-1043
`null_base/1` of these notes, one track named `base`), `lock [{track?, start?, end?}]` and optional `scope {track,
start, end, checks[]}` in the shape of `mg.oracle.lock.cases/1` (MG-1102), optional `note`.

## P2 notes `mg.kit.control_p2/1` (research-supplied, `DIR/p2/<brief id>.json`)
`schema`, `brief_id`, `author`, `date`, `base_notes` (the hand-edited song's notes, same form as the brief's).

## Generated folder
`<brief>/base.mid`, `<brief>/<control>[-k<k>].mid`, `cases.json` (`mg.oracle.lock.cases/1`, case id
`<brief>.<control>[.k<k>]`, no expect), `controls.json`. Rows also carry `case_id`, `base_path` (the scoring base:
the paired brief's for N2), `p2_sha256` (P2) and `operation` (P1). Extra not_run reasons: `no_scope`,
`p2_notes_missing`. Compare reads `<product>/<case id>.check.json` and `<oracle>/<case id>.result.json`; expectation
fields compared: `P_num`, `P_den`, `D_lock`, `E`, `checks_failed`, `paired_brief`.
