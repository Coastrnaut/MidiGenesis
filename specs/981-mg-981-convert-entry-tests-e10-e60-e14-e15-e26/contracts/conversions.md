# Contract: per-entry conversions (MG-981)

Common parts as MG-980 contracts/conversions.md: subject `mg_evidence entry describe|analyze|step --entry Exx`
(subprocess), the runner for the dry-run part (subprocess, T4), `residual_eNN.py`; every entry carries the O10 group
(`o10-unlisted`, `o10-hash`, `o10-other-run`, `o10-missing`, `o10-no-listing`, `o10-extra-call`,
`o10-reordered-call`), one condition-10 planted missing-required-key case and the two-run determinism check. Old
assertion counts are the floor of each map.

## E10 (`research.r6_e10`, 28 sites = 23 + 5 `raw_table_checks`; timeout 900 s; D only)

| Old scenario (line) | New case | Class |
|---|---|---|
| `run()` exploit (125) | `exploit`: dev campaign job results (`bestScore`, `generationsRun`, `flagged`) and adherence replies on dev sidecars | D |
| `mode="equal"` (148), `"random_more"` (151), `"guard_more"` (154) | `equal`, `random-more`, `guard-more` | P |
| `guard_switch=False` (157) | `no-guard-switch` (planted legacy `--help` without the switch) | P |
| `adherence=False` (160) | `no-adherence` | P |
| `crash=("unguarded","main-05-s20261204")` (162) | `crash-job` | P |
| `raw_table_checks` (174) | `raw-table`: E10 raw.json (`mg.multiverse.raw/1`) present/absent, frozen estimate 1e-12, failed and unknown units kept | P |
| constants and `request` (100-116) | R-describe (SONG_IDS, SEEDS, ARMS evaluations) and `step campaigns` request files (U-step) | D |
| dry run (186, 196-215) | runner subprocess when `midigenesis` and `midigenesis_ws` exist; skip line unchanged | D |

Groups: random-search arm budget equality (24 evaluations per search arm, no early stop, guard only in the guarded arm),
exploitation contrast, McNemar and bootstrap secondaries, C13 raw table.

## E60 (`research.r6_e60`, 23 sites; timeout 600 s)

| Old scenario | New case | Class |
|---|---|---|
| frozen cases (119-125) | `step cases` on the real cases.json gives `{ok: true}`; planted differing copy gives the old not_estimable record | D, P |
| `run()` (144) | `base` on the planted small root (R12) with real-shaped workspace replies on D songs | D |
| `stale_commits=True` (156) | `stale-commits` (contrary, "design deviation (defect): ") | P |
| `refuse_control=1` (160) | `refuse-control` | P |
| `crash=case` (164) | `crash-case` | P |
| `import_fails="main-04"` (167) | `import-fails` | P |
| `one_note="main-01"` (170) | `one-note` (`not_observed: no head or fewer than two editable notes`) | P |
| dry run (88-97, 185) | runner subprocess; skip line unchanged | D |

Groups: stale-base refusal (`ws.service.stale` on every stale case gives rate 1.0 and support), control commits, refusal
codes, per-workspace rows, class order randomised per workspace.

## E14 (`research.r6_e14`, 35 sites; timeout 300 s)

| Old scenario | New case | Class |
|---|---|---|
| real mock captures (`real_fixtures`) | the seven `provider-send-mock-*.json` (byte-unchanged) in run folders | D |
| `run()` AC1 (177) | `grid` (21 cells x 1 + 10 repeats) | S |
| `form={...}` (194) | `rt-c12-2` | P |
| loop at 201 | `cell-<k>` planted per violated cell | P |
| `label="timeout|none"` (205) | `label-wrong` | P |
| `resend=True` (207), `resend="timeout|none"` (209) | `resend`, `resend-timeout` | P |
| `flaky="server_error|rate_limit_only"` (215) | `nondeterministic-repeat` (contrary naming the cell) | P |
| `drop_key="terminal_state"` (220) | `drop-terminal-state` (exit 5 naming the key, condition 10) | P |
| `crash="truncated_stream|none"` (226) | `crash-cell` (excluded and listed) | P |
| `commands=[nopol]` (233) | `no-policy-option` | P |
| dry run (246-260) | runner subprocess; skip line unchanged | D |

Groups: 21 cells against EXPECTED, 10-repeat determinism, resend rule, budget reserved, label, policy columns.

## E15 (`research.r6_e15`, 38 sites; timeout 3600 s, PROCESSORS 2)

| Old scenario | New case | Class |
|---|---|---|
| poller with planted loopback sockets (US2) and the C16 start-retry checks | runner subprocess and `residual_e15.py` (R13); unchanged real sockets, loopback only | D |
| `run()` AC1 (247) | `clean` (catalog, flow and mock units) | S |
| `endpoint_unit=...` (266) | `endpoint` | P |
| `bound_unit=...` (269) | `bound-only` | P |
| `leak_unit="number 1"` (273) | `undeclared-category` (C22) | P |
| `flow=False, endpoint_unit` (276) | `falsifier-over-unobserved` | P |
| `echo=True` (278) | `echo` (transcript census, not egress) | P |
| `no_categories=True` (281) | `missing-category` (C22) | P |
| `poll_error=True` (284) | `poll-error` | P |
| `flow=False` (287) | `no-flow` | P |
| dry run (320-370) | runner subprocess; skip line unchanged | D |

Groups: primary predicate (`endpoints_owned == 0 and canary_egress == 0`), C16 retry ordering and attempt count, C22
items (a)-(f), C30 rule, run-varying fields timing only (endpoint and canary counts, `payload_categories`, C22 counters
exact).

## E26 (`research.r6_e26`, 21 sites; timeout 1800 s; planted only, no studio)

| Old scenario | New case | Class |
|---|---|---|
| `arms(B={"host":"h2", ...})` and the comparison | `arms-base` committed planted run folders; bundles built at test time | P |
| `A_repeat`/`B` change and extra variants | `change-mid`, `extra-file`, `lineage` | P |
| `control_check`, `plant_control`, `release_problems`, `judge` (71-143) | test-mode surface (R11) or residual | P |
| impure control (115), undetected control (119) | `impure-control`, `undetected-control` | P |
| runner run (159) | `EntryRoot("E26")` dry run as a runner subprocess: the old not_run record | P |

Groups: differing content files per entry (path, kind, offset, pair, entry, stage, lineage) feeding M-3, positive
control, impure and undetected control records.
