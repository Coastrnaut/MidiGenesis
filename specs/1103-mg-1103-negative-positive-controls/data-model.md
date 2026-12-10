# Data model: MG-1103

## Control manifest `mg.kit.controls/1`
`seed`, `derangement {permutation[], tries}`, `source_operation {id, version}`, `rows[{brief_id, control (N1|N2|N3|N4|P1|P2|P3), k?, paired_brief?, output_path, output_sha256, changed_notes[]?, expectation_sha256, expectation_commit, status (ok|not_run), reason?}]`.

## Expectation `mg.kit.control_expect/1`
`brief_id`, `author`, `date`, `controls[{control, k?, paired_brief?, P_num?, P_den?, D_lock?, E?, checks_failed?}]`.

## Compare `mg.kit.control_compare/1`
`rows[{brief_id, control, k?, field, expected, product, oracle, verdict (match|product_differs|oracle_differs|both_differ)}]`, `p1_defects[]`.
