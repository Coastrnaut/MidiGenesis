# MG-855 (R6-279) parity record

Result: 71 cases, all equal.

Old: the Python check (`python -I scripts/<file> [--root DIR] [args]`; scripts without `--root` run as a copy in `<root>/scripts/`). New: `mg_repo_check <subcommand> --root DIR [args]`. Executable: `mg_repo_check.exe`. Defect lines (every output line except the summary and pass lines; usage and missing-input lines are compared too) are compared sorted, with planted roots scrubbed to `<root>`. For the two generators the sha256 of the generated document after the run is part of the compared lines. Planted fixtures: `mg_repo_check <subcommand> --plant DIR` (the cases of the former self-tests and of the panel reference harness); each planted case runs on its own copy per side. Extra cases: `--write` on a copy of the current inputs (the written bytes must equal the committed blob), and the self-test exit codes.

## panel-reference (replaces scripts/panel_reference.py, tests/scripts/test_panel_reference.py)

| Case | Old exit | New exit | Old defects | New defects | Equal |
|---|---|---|---|---|---|
| current-tree | 0 | 0 | 0 | 0 | yes |
| clean | 0 | 0 | 1 | 1 | yes |
| duplicate_anchor_catalogue | 1 | 1 | 3 | 3 | yes |
| duplicate_anchor_document | 1 | 1 | 3 | 3 | yes |
| extra | 1 | 1 | 12 | 12 | yes |
| field | 1 | 1 | 3 | 3 | yes |
| input_bad_json | 1 | 1 | 2 | 2 | yes |
| input_empty_field | 1 | 1 | 2 | 2 | yes |
| input_missing | 1 | 1 | 2 | 2 | yes |
| input_unknown_frequency | 1 | 1 | 2 | 2 | yes |
| input_unknown_group | 1 | 1 | 2 | 2 | yes |
| input_unknown_page | 1 | 1 | 2 | 2 | yes |
| missing_reference | 1 | 1 | 10 | 10 | yes |
| stale | 1 | 1 | 2 | 2 | yes |
| stale_crlf | 1 | 1 | 2 | 2 | yes |
| undocumented | 1 | 1 | 3 | 3 | yes |
| write_refused_on_input_defect | 1 | 1 | 2 | 2 | yes |
| write-current-inputs | 0 | 0 | 1 | 1 | yes |

`--write` on a copy of the current inputs: old sha256 `8afe6e30d138c5c7bfd177fed938cd241ada7d53cdb3d2d07f43618422c151eb`, new sha256 `8afe6e30d138c5c7bfd177fed938cd241ada7d53cdb3d2d07f43618422c151eb`, committed `8afe6e30d138c5c7bfd177fed938cd241ada7d53cdb3d2d07f43618422c151eb` (identical).

Self-test: old exit 0 (`OK`), new exit 0 (`panel reference selftest: all 15 defects detected / panel-reference self-test: OK (20 cases)`).

### panel-reference / current-tree

```text
(no defect lines)
```

### panel-reference / clean

```text
[document sha256 cc1c7a1df6ee0d5a3022ce2a75b951a9929907f23cbf8c17301784cb0866964a]
```

### panel-reference / duplicate_anchor_catalogue

```text
DEFECT duplicate_anchor ref-dock-docktracks: dock:dockTracks and dock:docktracks
DEFECT stale docs/lab/engineering/rounds/round4/panel-reference.md: differs from the catalogue render at line 88; run with --write
[document sha256 cc1c7a1df6ee0d5a3022ce2a75b951a9929907f23cbf8c17301784cb0866964a]
```

### panel-reference / duplicate_anchor_document

```text
DEFECT duplicate_anchor ref-dock-docktracks: appears 2 times in docs/lab/engineering/rounds/round4/panel-reference.md
DEFECT stale docs/lab/engineering/rounds/round4/panel-reference.md: differs from the catalogue render at line 160; run with --write
[document sha256 47d4197cce14a1cf186bb13583e8edbf02cec96dc2b46ef2e31a29ec8f809dfa]
```

### panel-reference / extra

```text
DEFECT extra ref-dock-gone: no catalogue item renders to this anchor
DEFECT field ref-dock-gone: missing 'Help line'
DEFECT field ref-dock-gone: missing 'Id'
DEFECT field ref-dock-gone: missing 'In the Panels tab'
DEFECT field ref-dock-gone: missing 'Keys'
DEFECT field ref-dock-gone: missing 'Moved by'
DEFECT field ref-dock-gone: missing 'On the Studio tab'
DEFECT field ref-dock-gone: missing 'Today'
DEFECT field ref-dock-gone: missing 'What it does'
DEFECT field ref-dock-gone: missing 'When you need it'
DEFECT stale docs/lab/engineering/rounds/round4/panel-reference.md: differs from the catalogue render at line 160; run with --write
[document sha256 cf49e0d7fdb5a25e49ddeb450e8e58058937a71f95f9c875f7b2cd42374b2f45]
```

### panel-reference / field

```text
DEFECT field ref-dialog-start: missing 'Keys'
DEFECT stale docs/lab/engineering/rounds/round4/panel-reference.md: differs from the catalogue render at line 38; run with --write
[document sha256 5fed8a8ddd9fff8d1f1530963b8ecd52f6f480bca7501b8d526c9e27ae82c0d9]
```

### panel-reference / input_bad_json

```text
DEFECT input catalogue: docs/lab/engineering/rounds/round4/ux/ia-catalogue.json cannot be read (Expecting property name enclosed in double quotes: line 1 column 2 (char 1))
[document sha256 cc1c7a1df6ee0d5a3022ce2a75b951a9929907f23cbf8c17301784cb0866964a]
```

### panel-reference / input_empty_field

```text
DEFECT input dock:dockTracks: field 'help' must be non-empty text
[document sha256 cc1c7a1df6ee0d5a3022ce2a75b951a9929907f23cbf8c17301784cb0866964a]
```

### panel-reference / input_missing

```text
DEFECT input catalogue: docs/lab/engineering/rounds/round4/ux/ia-catalogue.json is missing
[document sha256 cc1c7a1df6ee0d5a3022ce2a75b951a9929907f23cbf8c17301784cb0866964a]
```

### panel-reference / input_unknown_frequency

```text
DEFECT input dock:dockTracks: unknown frequency 'often'
[document sha256 cc1c7a1df6ee0d5a3022ce2a75b951a9929907f23cbf8c17301784cb0866964a]
```

### panel-reference / input_unknown_group

```text
DEFECT input dock:dockTracks: unknown panels group 'nowhere'
[document sha256 cc1c7a1df6ee0d5a3022ce2a75b951a9929907f23cbf8c17301784cb0866964a]
```

### panel-reference / input_unknown_page

```text
DEFECT input page:edit: unknown studio page 'mix'
[document sha256 cc1c7a1df6ee0d5a3022ce2a75b951a9929907f23cbf8c17301784cb0866964a]
```

### panel-reference / missing_reference

```text
DEFECT stale docs/lab/engineering/rounds/round4/panel-reference.md: missing; run with --write
DEFECT undocumented area:header: no entry with anchor ref-area-header
DEFECT undocumented dialog:About: no entry with anchor ref-dialog-about
DEFECT undocumented dialog:Start: no entry with anchor ref-dialog-start
DEFECT undocumented dock:dockTracks: no entry with anchor ref-dock-docktracks
DEFECT undocumented page:edit: no entry with anchor ref-page-edit
DEFECT undocumented panel:RegionLockPanel: no entry with anchor ref-panel-regionlockpanel
DEFECT undocumented tab:dockProviders/setup: no entry with anchor ref-tab-dockproviders-setup
DEFECT undocumented tab:dockRoles/catalog: no entry with anchor ref-tab-dockroles-catalog
[document sha256 absent]
```

### panel-reference / stale

```text
DEFECT stale docs/lab/engineering/rounds/round4/panel-reference.md: differs from the catalogue render at line 39; run with --write
[document sha256 a70617d391597daacdfb099d721d51d5c4b72b953732de23f422207daf08514c]
```

### panel-reference / stale_crlf

```text
DEFECT stale docs/lab/engineering/rounds/round4/panel-reference.md: differs from the catalogue render at line 1; run with --write
[document sha256 d0c0566b7519fb05509f5ec73a729403f3f11ec95a9251678ea1bf8100527605]
```

### panel-reference / undocumented

```text
DEFECT stale docs/lab/engineering/rounds/round4/panel-reference.md: differs from the catalogue render at line 25; run with --write
DEFECT undocumented dock:dockNew: no entry with anchor ref-dock-docknew
[document sha256 cc1c7a1df6ee0d5a3022ce2a75b951a9929907f23cbf8c17301784cb0866964a]
```

### panel-reference / write_refused_on_input_defect

```text
DEFECT input dock:dockTracks: unknown frequency 'often'
[document sha256 cc1c7a1df6ee0d5a3022ce2a75b951a9929907f23cbf8c17301784cb0866964a]
```

### panel-reference / write-current-inputs

```text
[document sha256 8afe6e30d138c5c7bfd177fed938cd241ada7d53cdb3d2d07f43618422c151eb]
```

## prompt-kit-ab (replaces scripts/prompt_kit_ab_check.py)

| Case | Old exit | New exit | Old defects | New defects | Equal |
|---|---|---|---|---|---|
| current-tree | 0 | 0 | 0 | 0 | yes |
| artist_imitation | 1 | 1 | 1 | 1 | yes |
| claims_benefit | 1 | 1 | 1 | 1 | yes |
| drop_a_brief | 1 | 1 | 1 | 1 | yes |
| drop_arm_v1 | 1 | 1 | 1 | 1 | yes |
| drop_Qwen | 1 | 1 | 1 | 1 | yes |
| drop_seed_3 | 1 | 1 | 1 | 1 | yes |
| few_metrics | 1 | 1 | 1 | 1 | yes |
| hash_drift | 1 | 1 | 1 | 1 | yes |
| missing_protocol | 1 | 1 | 1 | 1 | yes |
| no_no-claim | 1 | 1 | 1 | 1 | yes |
| no_stop_rules | 1 | 1 | 1 | 1 | yes |
| results_added | 1 | 1 | 1 | 1 | yes |
| status_changed | 1 | 1 | 1 | 1 | yes |
| unmutated | 0 | 0 | 0 | 0 | yes |

Self-test: old exit 0 (`self-test: 12/12 mutations detected`), new exit 0 (`self-test: 12/12 mutations detected / prompt-kit-ab self-test: OK (12 cases)`).

### prompt-kit-ab / current-tree

```text
(no defect lines)
```

### prompt-kit-ab / artist_imitation

```text
defect: brief B1 asks for imitation
```

### prompt-kit-ab / claims_benefit

```text
defect: the protocol states a benefit: improves
```

### prompt-kit-ab / drop_a_brief

```text
defect: briefs must be B1..B6 in order, found ['B1', 'B2', 'B3', 'B4', 'B5']
```

### prompt-kit-ab / drop_arm_v1

```text
defect: arms must name plan.system v1 and plan.system v2
```

### prompt-kit-ab / drop_Qwen

```text
defect: arms must cover Claude and local Qwen
```

### prompt-kit-ab / drop_seed_3

```text
defect: seeds 1, 2 and 3 must be fixed
```

### prompt-kit-ab / few_metrics

```text
defect: at least 8 metrics needed, found 1
```

### prompt-kit-ab / hash_drift

```text
defect: pinned hash of plan.system v2 differs from the test pin
```

### prompt-kit-ab / missing_protocol

```text
prompt kit A/B MG-625: protocol missing (specs/625-mg-625-prompt-kit-in-the-product/contracts/ab-protocol.md)
```

### prompt-kit-ab / no_no-claim

```text
defect: the no-claim statement is missing
```

### prompt-kit-ab / no_stop_rules

```text
defect: stop rules missing
```

### prompt-kit-ab / results_added

```text
defect: a protocol defined before the run has no results section
```

### prompt-kit-ab / status_changed

```text
defect: status line 'defined, not run' missing
```

### prompt-kit-ab / unmutated

```text
(no defect lines)
```

## songwriter-guide-ab (replaces scripts/songwriter_guide_ab_check.py)

| Case | Old exit | New exit | Old defects | New defects | Equal |
|---|---|---|---|---|---|
| current-tree | 0 | 0 | 0 | 0 | yes |
| artist_imitation | 1 | 1 | 1 | 1 | yes |
| benefit_claim | 1 | 1 | 1 | 1 | yes |
| capped_run_approved | 1 | 1 | 1 | 1 | yes |
| capped_section_removed | 1 | 1 | 1 | 1 | yes |
| Claude_cap_need_removed | 1 | 1 | 1 | 1 | yes |
| drop_a_brief | 1 | 1 | 1 | 1 | yes |
| drop_a_guide_metric | 1 | 1 | 1 | 1 | yes |
| drop_arm_B | 1 | 1 | 1 | 1 | yes |
| drop_Qwen | 1 | 1 | 1 | 1 | yes |
| drop_seed_3 | 1 | 1 | 1 | 1 | yes |
| no-claim_removed | 1 | 1 | 1 | 1 | yes |
| pin_changed | 1 | 1 | 1 | 1 | yes |
| pin_row_removed | 1 | 1 | 1 | 1 | yes |
| results_section | 1 | 1 | 1 | 1 | yes |
| status_run | 1 | 1 | 1 | 1 | yes |
| stop_rules_removed | 1 | 1 | 1 | 1 | yes |
| unmutated | 0 | 0 | 0 | 0 | yes |

Self-test: old exit 0 (`self-test: 16/16 mutations detected`), new exit 0 (`self-test: 16/16 mutations detected / songwriter-guide-ab self-test: OK (16 cases)`).

### songwriter-guide-ab / current-tree

```text
(no defect lines)
```

### songwriter-guide-ab / artist_imitation

```text
defect: brief B1 asks for imitation
```

### songwriter-guide-ab / benefit_claim

```text
defect: the protocol states a benefit: improves
```

### songwriter-guide-ab / capped_run_approved

```text
defect: capped run R1 must stay 'not approved' until the owner approves a cap
```

### songwriter-guide-ab / capped_section_removed

```text
defect: owner-capped real runs must be listed in their own section
```

### songwriter-guide-ab / Claude_cap_need_removed

```text
defect: the Claude arm must be listed as needing an owner cap
```

### songwriter-guide-ab / drop_a_brief

```text
defect: briefs must be B1..B6 in order, found ['B1', 'B2', 'B3', 'B4', 'B5']
```

### songwriter-guide-ab / drop_a_guide_metric

```text
defect: guide guard metrics missing: ['theme_loop_match']
```

### songwriter-guide-ab / drop_arm_B

```text
defect: arms must name plan.system v2 (control) and plan.system v3 (guide)
```

### songwriter-guide-ab / drop_Qwen

```text
defect: arms must cover Claude and local Qwen
```

### songwriter-guide-ab / drop_seed_3

```text
defect: seeds 1, 2 and 3 must be fixed
```

### songwriter-guide-ab / no-claim_removed

```text
defect: the no-claim statement is missing
```

### songwriter-guide-ab / pin_changed

```text
defect: pinned hash of plan.system v2 differs from the test pin
```

### songwriter-guide-ab / pin_row_removed

```text
defect: pinned prompts missing: [('songwriter.guide', 1)]
```

### songwriter-guide-ab / results_section

```text
defect: a protocol defined before the run has no results section
```

### songwriter-guide-ab / status_run

```text
defect: status line 'defined, not run' missing
```

### songwriter-guide-ab / stop_rules_removed

```text
defect: stop rules missing
```

### songwriter-guide-ab / unmutated

```text
(no defect lines)
```

## round4-journeys (replaces scripts/round4_journeys_report.py)

| Case | Old exit | New exit | Old defects | New defects | Equal |
|---|---|---|---|---|---|
| current-tree | 0 | 0 | 0 | 0 | yes |
| bad_json_record | 2 | 2 | 2 | 2 | yes |
| claim | 1 | 1 | 3 | 3 | yes |
| incomplete | 1 | 1 | 9 | 9 | yes |
| journey | 1 | 1 | 2 | 2 | yes |
| label | 1 | 1 | 2 | 2 | yes |
| missing_doc | 1 | 1 | 2 | 2 | yes |
| missing_record | 2 | 2 | 2 | 2 | yes |
| stale | 1 | 1 | 2 | 2 | yes |
| valid | 0 | 0 | 1 | 1 | yes |
| write-current-inputs | 0 | 0 | 1 | 1 | yes |

`--write` on a copy of the current inputs: old sha256 `9a8178db04f444540af051930d806d0b661957fd7e9a3d6f23d691689bb3969b`, new sha256 `9a8178db04f444540af051930d806d0b661957fd7e9a3d6f23d691689bb3969b`, committed `9a8178db04f444540af051930d806d0b661957fd7e9a3d6f23d691689bb3969b` (identical).

Self-test: old exit 0 (`round4 scripted journeys selftest: all 5 defects detected`), new exit 0 (`round4 scripted journeys selftest: all 5 defects detected / round4-journeys self-test: OK (7 cases)`).

### round4-journeys / current-tree

```text
(no defect lines)
```

### round4-journeys / bad_json_record

```text
round4 scripted journeys: cannot read the record (JSONDecodeError)
[document sha256 9a8178db04f444540af051930d806d0b661957fd7e9a3d6f23d691689bb3969b]
```

### round4-journeys / claim

```text
DEFECT claim 'Participants' outside the disclaimer
DEFECT stale the summary differs from a fresh rendering (run with --write)
[document sha256 dcd3761d0279216c11ed733f1e9e40c67c87aa038304d864e8a7d7bf00697e42]
```

### round4-journeys / incomplete

```text
DEFECT incomplete r4_ai_song: completed 0/3, error steps 0
DEFECT incomplete r4_claude_connect: completed 0/3, error steps 0
DEFECT incomplete r4_fallback: completed 0/3, error steps 0
DEFECT incomplete r4_local_detect: completed 0/3, error steps 0
DEFECT incomplete r4_review: completed 0/3, error steps 0
DEFECT incomplete r4_start_offline: completed 0/3, error steps 0
DEFECT incomplete r4_tabs: completed 0/3, error steps 0
DEFECT incomplete r4_tool_loop: completed 0/3, error steps 0
[document sha256 9a8178db04f444540af051930d806d0b661957fd7e9a3d6f23d691689bb3969b]
```

### round4-journeys / journey

```text
DEFECT journey r4_review missing from the record
[document sha256 6dc53fbb1c3fdd2b8a10f943e90ecb525af81cb7e74436c9533a805fefee10c5]
```

### round4-journeys / label

```text
DEFECT label record label or scripted flag missing
[document sha256 9a8178db04f444540af051930d806d0b661957fd7e9a3d6f23d691689bb3969b]
```

### round4-journeys / missing_doc

```text
DEFECT stale the summary document does not exist
[document sha256 absent]
```

### round4-journeys / missing_record

```text
round4 scripted journeys: cannot read the record (FileNotFoundError)
[document sha256 9a8178db04f444540af051930d806d0b661957fd7e9a3d6f23d691689bb3969b]
```

### round4-journeys / stale

```text
DEFECT stale the summary differs from a fresh rendering (run with --write)
[document sha256 1e9bd01024b6fe3a9a7c99991bd668589d981b7c932230441955180b2a19e089]
```

### round4-journeys / valid

```text
[document sha256 9a8178db04f444540af051930d806d0b661957fd7e9a3d6f23d691689bb3969b]
```

### round4-journeys / write-current-inputs

```text
[document sha256 9a8178db04f444540af051930d806d0b661957fd7e9a3d6f23d691689bb3969b]
```

## round4-accessibility-gate (replaces scripts/round4_accessibility_gate_check.py)

| Case | Old exit | New exit | Old defects | New defects | Equal |
|---|---|---|---|---|---|
| current-tree | 0 | 0 | 0 | 0 | yes |
| claim | 1 | 1 | 1 | 1 | yes |
| missing_report | 1 | 1 | 1 | 1 | yes |
| owner_row_missing | 1 | 1 | 1 | 1 | yes |
| owner_row_not_pending | 1 | 1 | 1 | 1 | yes |
| result_not_pass | 1 | 1 | 1 | 1 | yes |
| surface_extra | 1 | 1 | 2 | 2 | yes |
| surface_missing | 1 | 1 | 1 | 1 | yes |
| unmutated | 0 | 0 | 0 | 0 | yes |

Self-test: old exit 0 (`round4 accessibility gate selftest: all 6 defects detected`), new exit 0 (`round4 accessibility gate selftest: all 6 defects detected / round4-accessibility-gate self-test: OK (6 cases)`).

### round4-accessibility-gate / current-tree

```text
(no defect lines)
```

### round4-accessibility-gate / claim

```text
ERROR claim: The studio is fully accessible.
```

### round4-accessibility-gate / missing_report

```text
ERROR docs\lab\engineering\rounds\round4\accessibility-gate.md: missing
```

### round4-accessibility-gate / owner_row_missing

```text
ERROR owner row missing: AX-R4
```

### round4-accessibility-gate / owner_row_not_pending

```text
ERROR owner row not pending: NR-R4
```

### round4-accessibility-gate / result_not_pass

```text
ERROR result not pass: level_switch
```

### round4-accessibility-gate / surface_extra

```text
ERROR surface extra: start_screen_x
ERROR surface missing: start_screen
```

### round4-accessibility-gate / surface_missing

```text
ERROR surface missing: guided_tour
```

### round4-accessibility-gate / unmutated

```text
(no defect lines)
```

