# Data model: MG-1045

## Lock/scope file `mg.kit.locks/1`
`locks[{track, ranges[[start,end)]?}]`, `scope {start, end}`, `N_scope`, `N_base`, `scope_checks[{id, pass}]`.

## Check result `mg.kit.check/1`
`case_id?`, `L_size`, `O_size`, `P_num`, `P_den`, `p_defined`, `D_lock`, `R_scope`, `N_scope`, `N_base`, `E`,
`E_max`, `acceptable`, `round_trip_ok`, `scope_checks[]`, `faults[]` (`tempo_changed`, `metre_changed`,
`track_count_changed`, `program_changed`, `out_of_scope_edit`, `ppq_not_integral`, `unclosed_note`, `import_failed`).

## Compare result `mg.kit.compare/1`
`cases_compared`, `fields_compared`, `mismatches[{case, field, product, oracle}]`, `missing_in_oracle[]`,
`missing_in_product[]`.

## Paired report `mg.kit.paired/1`
`arm_a`, `arm_b`, `outcome`, `units_total`, `non_ok[{unit, arm, status}]`, `both`, `a_only` (b), `b_only` (c),
`neither`, `mcnemar_p_two_sided`, `sign_E {n, positive, negative, zeros, p_two_sided}`, `sign_D_lock {...}`.

## Pairs file `mg.kit.pairs/1`
`[{brief_id, render, a: {attempt_id, arm, file, sha256}, b: {...}}]`.

## Packet
Listener folder: `pair-NN-X.mid`, `pair-NN-Y.mid`, `index.csv` (pair, file, bytes, sha256), `answers.csv` (pair,
choice) with allowed `X|Y|tie|neither|not evaluated`. Key: `mg.kit.packet_key/1` `{seed, pairs[{pair, X: {...},
Y: {...}}]}`.
