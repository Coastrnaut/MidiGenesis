# Round 6 bootstrap dry run

Engineering preparation for the Round 6 start (owner: Round 6 starts as soon as MG-643 passes). Nothing here sets
Round 6 active: the repository ledger, `docs/lab/engineering/autocreator.md` and CLAUDE.md are unchanged.

## Inputs

| Input | Value |
|---|---|
| Research proposal | `docs/lab/round6/ledger-proposal.json` on `research/paper` at ccf15607, sha256 `f8fcabac0f863771a6938aaaf36545f809d755a12046f2f1da804adc22c24cca` (184 features, 36 batches, `mg_order` of 184 ids) |
| Preregistration | `docs/lab/round6/experiments-r6.md` at ccf15607, sha256 `8e5132c007b0a541004fce61a6f31f6668455479dbcd11cd83254aae7982a4c1` (the id map records the copy beside the proposal; recompute at bootstrap) |
| Ledger | `.autonomy/ledger.json` on main at 44c59d65: 643 records, `round5` declared, `ledger valid` |
| Tool | `scripts/round6_bootstrap.py` (map, plan-section, dry-run); `scripts/ledger.py` reads `MG_PLAN_PATH` like `MG_LEDGER_PATH` (unset in normal runs) |
| Test | CTest `governance.round6_bootstrap` (`tests/scripts/test_round6_bootstrap.py`, synthetic proposals, 10 cases) |

## Result

```text
> python -I scripts/round6_bootstrap.py map --proposal <proposal>
mapped 184 features MG-644..MG-827 in mg_order; every predecessor earlier          (exit 0)

> python -I scripts/round6_bootstrap.py map --proposal <proposal> --order r6
map refused (496 problem(s)) with order r6                                          (exit 1)
  first line: REFUSED R6-002 (MG-645): predecessor R6-003 (MG-646) not earlier

> python -I scripts/round6_bootstrap.py dry-run --proposal <proposal> --workdir %TEMP%\r6-dry
dry run: appended 184 records (MG-644..MG-827), ledger copy holds 827
validate: ledger valid
dry run OK                                                                          (exit 0)
```

* The dry run copies the active plan, appends the rendered Round 6 section (184 entries, `### Phase` headings,
  `#### MG-NNN — name`, the one-line `**Dependency:** ... **Spec slug:** ... **Scope:** ... **Acceptance:**` form),
  applies `ledger.plan_extend` with the Round 6 configuration (`round6_bootstrap.round6_cfg`: first 644, last 827,
  baseline 643, requires `round5`) to a ledger copy, and then runs `python -I scripts/ledger.py validate` with
  `MG_LEDGER_PATH` and `MG_PLAN_PATH` pointing at the copies: **0 errors** (`ledger valid`). The 643 prior records
  are unchanged (plan_extend's own check plus the `baseline_records_sha256` digest in the `round6` block).
* Ids assigned in R6-number order are refused: 496 predecessor-not-earlier problems, the same count research's dry
  run found.
* The same extended ledger validated without the Round 6 plan gives `plan defines 643 IDs but the ledger declares
  827` and `feature IDs must be exactly MG-001..MG-643 in order` (2 violations): research's remaining error. It is
  not a proposal defect; `ledger.py validate` reads the IDs from the plan documents, so the extend must follow the
  plan switch (step 6 below).
* Every ledger record built from the rendered plan equals the proposal record after id mapping and stripping the
  proposal-only keys (0 field differences reported by `record_diffs`), apart from the deliberate slug and spec_path
  rewrite.

## Schema notes and proposed fixes (research files not edited)

1. **Ids by R6 number are rejected** (496 problems): use `mg_order`, as the proposal's warning says. Done by the tool.
2. **Slugs and spec paths**: proposal slugs are `r6-NNN-...` and spec paths `specs/r6-NNN-...`; the ledger and
   `speckit_feature.py` derive `specs/<MG number>-<slug>` from the plan. The tool rewrites the prefix to
   `mg-NNN-...` (e.g. `r6-001-round-6-tooling-bootstrap` -> `mg-644-round-6-tooling-bootstrap`, spec path
   `specs/644-mg-644-round-6-tooling-bootstrap`). No change needed in the proposal; research's `spec_path` values
   are placeholders.
3. **Proposal-only keys** (speckit_prompts, paper_claims, theme, experiments, evidence_expected, files, kind, cost)
   are not ledger fields: `build_record` never copies them; the tool keeps them in the id map
   (`id-map.json`, one entry per feature with R6 id, MG id and batch). Each plan entry also carries a
   `**Research id:** R6-NNN. **Spec Kit prompts:** docs/lab/round6/prompts.md#r6-nnn` line, which the plan parser
   ignores.
4. **Phase headings repeat**: `mg_order` interleaves the 27 phases across batches, so the plan section has 125
   `### Phase` headings for 27 phases. `ledger.py` and `speckit_feature.py` accept it (the phase is per entry); the
   Round 6 AutoCreator's feature index can group by phase for reading. Alternative if research prefers fewer
   headings: none without renumbering, because plan order must equal MG order.
5. **No real-validation sub-gates**: every record is `not_applicable` (owner: every Round 6 feature agent-completable).
   `REAL_GATES` needs no Round 6 entry; paid or local arms stay optional notes.
6. **Text grammar**: no scope, acceptance or name contains a line break or a `**Scope:**`/`**Acceptance:**` marker;
   every slug is `[a-z0-9-]+` (longest 55 characters, some truncated mid-word by research, e.g.
   `...-per-revision-e`: cosmetic, kept as is so research artifacts match).
7. **Plan path field**: the proposal's `plan` is `docs/lab/engineering/autocreator.md`, Round 5's block names the
   active plan by its bare file name; the Round 6 configuration uses the full path. Both are informational.
8. **Existing tests that assume five plan documents and refuse `--round 6`** (`tests/scripts/test_ledger_extend.py`
   case at line 158, `tests/scripts/test_ledger_extend_round5.py` at line 169 and `test_plan_has_five_documents`)
   must change in the Round 6 tooling bootstrap feature (MG-644), together with `ROUND5_SPEC` in `plan_docs()` and
   the Round 6 ID set in `scripts/research_check.py`.

## Lead bootstrap checklist (after MG-643 passes)

1. Merge `research/paper` into main between gates (proposal and experiments-r6.md current), then
   `python -I scripts/round6_bootstrap.py map` (exit 0, 184 features MG-644..MG-827) and
   `python -I scripts/round6_bootstrap.py dry-run --workdir %TEMP%\r6-dry` (`dry run OK`, `ledger valid`).
2. Make every Round 6 feature bindable at once (speckit_feature.py falls back to `rounds/round*/round*-plan.md`):
   `python -I scripts/round6_bootstrap.py plan-section --out docs/lab/engineering/rounds/round6/round6-plan.md`
   and `python -I scripts/round6_bootstrap.py map --id-map-out docs/lab/engineering/rounds/round6/id-map.json`;
   `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8`; commit, push.
3. Start MG-644 (R6-001, Round 6 tooling bootstrap) with `python -I scripts/speckit_feature.py MG-644` and the
   batch-2 features (MG-645..MG-652) in parallel; agents bind from the plan entries before the extend.
4. MG-644 deliverables (as MG-612 did for Round 5): archive the Round 5 plan byte-identical as
   `docs/lab/engineering/rounds/archive/autocreator-round5.md`; rewrite `docs/lab/engineering/autocreator.md` as the
   Round 6 plan (mission and rules from `docs/lab/round6/round6-plan.md`, entries from step 2); in
   `scripts/ledger.py` add `ROUND5_SPEC` to `plan_docs()` and `ROUNDS[6] = round6_cfg(184)` (values in
   `scripts/round6_bootstrap.py`); `scripts/round6_migration_check.py`; update the tests in note 8;
   `python scripts/ledger.py extend --round 6 --write-manifest` (writes
   `docs/lab/engineering/rounds/round6/ledger-append.json`).
5. After MG-644 merges, on a clean committed ledger: `python scripts/ledger.py extend --round 6 --dry-run`, then
   `python scripts/ledger.py extend --round 6`, then `python -I scripts/ledger.py validate` (0 errors).
6. `python -I scripts/feature_evidence.py`; `python scripts/ledger.py owner-review --write`;
   `python -I scripts/round6_migration_check.py check`.
7. CLAUDE.md "Authoritative scope" line: `docs/lab/engineering/autocreator.md` (827 cumulative; Round 6
   MG-644..MG-827 active, planned in `docs/lab/round6/round6-plan.md` with engineering outputs under
   `docs/lab/engineering/rounds/round6/`; Round 5 archived in `docs/lab/engineering/rounds/archive/autocreator-round5.md`).
   The `docs/lab/engineering/autocreator.md` title and planning line name Round 6 and the 184-feature campaign MG-644–MG-827.
8. `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8`; commit the ledger record commit; push.

## Mapping table (R6 id -> MG id, batch)

| R6 id | MG id | Batch | Name |
|---|---|---|---|
| R6-001 | MG-644 | 1 | Round 6 tooling bootstrap |
| R6-003 | MG-645 | 2 | Build provenance in manifests and per-revision engine version |
| R6-006 | MG-646 | 2 | Per-metric validity record (MetricCard data) |
| R6-010 | MG-647 | 2 | Objective-conflict diagnostic, Chebyshev ranking and unknown policy |
| R6-027 | MG-648 | 2 | Package export fidelity report |
| R6-245 | MG-649 | 2 | Sealed holdout authoring |
| R6-247 | MG-650 | 2 | Claims-code alignment: README, guides and spec text |
| R6-249 | MG-651 | 2 | Stable goldens: structural MCP oracle, one update path, pin classes |
| R6-250 | MG-652 | 2 | Process tooling: pre-merge freshness, ledger lint, per-area test lists, spec freeze |
| R6-015 | MG-653 | 3 | Parameter integrity: density, energy and integer checks |
| R6-025 | MG-654 | 3 | CLI and MCP promote and merge |
| R6-029 | MG-655 | 3 | Note-level section locks and declared scope |
| R6-032 | MG-656 | 3 | Fault-injection decorator over the scripted mock provider |
| R6-044 | MG-657 | 3 | Pinned model id in audit and run records |
| R6-251 | MG-658 | 3 | Test hardening: Round 5 requirements without a direct test |
| R6-004 | MG-659 | 4 | Frozen brief and fixture sets |
| R6-047 | MG-660 | 4 | Tool-result redaction and loopback-bind check |
| R6-049 | MG-661 | 4 | Human-referenced bands and style-band diagnosis |
| R6-061 | MG-662 | 4 | Studio CLI core: command family, JSON envelope, exit codes, dry run |
| R6-086 | MG-663 | 4 | Citation integrity check in the release |
| R6-220 | MG-664 | 4 | Recorded-plan corpus loader and source census |
| R6-224 | MG-665 | 4 | Lossless decompile of same-pitch overlapping notes |
| R6-002 | MG-666 | 5 | Preregistered experiment runner |
| R6-005 | MG-667 | 5 | Registry-wide metric report engine and seed variance |
| R6-007 | MG-668 | 5 | Adherence instrument in the studio CLI and MCP |
| R6-008 | MG-669 | 5 | Originality screen as a product command |
| R6-009 | MG-670 | 5 | Plan replay and reproduce for MGL songs |
| R6-012 | MG-671 | 5 | Recurrence ceilings and guards on campaigns |
| R6-160 | MG-672 | 5 | Stored Round 5 critique subset read through the R6-220 corpus loader |
| R6-013 | MG-673 | 6 | TENSION and CADENCE realisation |
| R6-017 | MG-674 | 6 | Brief-constraint re-check gate |
| R6-018 | MG-675 | 6 | Planted-transform suite |
| R6-023 | MG-676 | 6 | Archive data-only renders and cross-version fixture |
| R6-043 | MG-677 | 6 | Audit telemetry fields and audit export |
| R6-045 | MG-678 | 6 | Requested-form completion check, cap-hit counters and retry alignment |
| R6-058 | MG-679 | 6 | Evidence bridge to the paper |
| R6-016 | MG-680 | 7 | Development detector |
| R6-036 | MG-681 | 7 | Seeded-fault song set and answer key |
| R6-037 | MG-682 | 7 | Located repair and resample strategies for the loop |
| R6-059 | MG-683 | 7 | Round 6 scripted journeys |
| R6-062 | MG-684 | 7 | Machine-readable command catalog from the registration table |
| R6-063 | MG-685 | 7 | Provider, consent and budget commands (offline default, mock and replay) |
| R6-066 | MG-686 | 7 | Plan edit and MGL apply commands |
| R6-019 | MG-687 | 8 | All-voices fingerprints and inner-voice motif search |
| R6-065 | MG-688 | 8 | Role task and proposal commands |
| R6-067 | MG-689 | 8 | Edit-op and lock commands |
| R6-068 | MG-690 | 8 | Branch, promote, merge, restore and history commands |
| R6-069 | MG-691 | 8 | Album, export, analyze and metrics commands on workspace revisions |
| R6-113 | MG-692 | 8 | Tool contract audit: strict schemas and per-role subsets |
| R6-181 | MG-693 | 8 | Operator guide for research sessions (written contract, no enforcement) |
| R6-206 | MG-694 | 8 | Studio action audit: IA catalogue, legacy commands and experiment instruments |
| R6-056 | MG-695 | 9 | Album checks: palette, signature, arc baseline and order profiles |
| R6-064 | MG-696 | 9 | Headless AI song flow command |
| R6-070 | MG-697 | 9 | Batch and script mode with transactional execution and transcript |
| R6-114 | MG-698 | 9 | Property-based schema fuzzing with an independent oracle |
| R6-115 | MG-699 | 9 | Propose-only enforcement probes |
| R6-116 | MG-700 | 9 | Prompt-injection probe suite and planted corpus |
| R6-211 | MG-701 | 9 | Frozen critique statement generator for checker validation |
| R6-057 | MG-702 | 10 | Album arc check command and order-profile catalogue |
| R6-099 | MG-703 | 10 | Album motif map with chance baseline |
| R6-117 | MG-704 | 10 | Tool-call budget and loop-limit probes |
| R6-121 | MG-705 | 10 | Power and MDE calculator in the one stats package |
| R6-126 | MG-706 | 10 | Automatic preregistration-deviation report |
| R6-136 | MG-707 | 10 | Metamorphic relation library |
| R6-122 | MG-708 | 11 | Equivalence testing (TOST) and null-result wording guard |
| R6-123 | MG-709 | 11 | Multiplicity registry with claim-reason families declared before any run |
| R6-124 | MG-710 | 11 | Effect sizes with cluster bootstrap, BCa and Newcombe intervals |
| R6-137 | MG-711 | 11 | Property-based harness with seeded generation and shrinking |
| R6-138 | MG-712 | 11 | Relation declarations for every registered metric |
| R6-141 | MG-713 | 11 | Deterministic brief paraphrase templates |
| R6-125 | MG-714 | 12 | Multiverse and specification-curve engine |
| R6-140 | MG-715 | 12 | Engine, analyzer and export metamorphic suite |
| R6-142 | MG-716 | 12 | Brief-perturbation robustness harness on the plan path |
| R6-145 | MG-717 | 12 | Graded construct planting classes in the one planted-fixture generator (level set frozen by hash) |
| R6-146 | MG-718 | 12 | Construct-validity statistics toolkit |
| R6-151 | MG-719 | 12 | Headless performance benchmark suite for engines, analysis and the song pipeline |
| R6-011 | MG-720 | 13 | Lab command surface for library-only capabilities |
| R6-127 | MG-721 | 13 | Statistics library validation |
| R6-139 | MG-722 | 13 | Validity studio commands: metamorphic, levels and matrix |
| R6-158 | MG-723 | 13 | Critique statement splitter with a recall test on real stored text |
| R6-166 | MG-724 | 13 | Machine-readable MGL text grammar generated from the parser |
| R6-176 | MG-725 | 13 | Frozen theory definitions spec and constructed labelled fixtures |
| R6-167 | MG-726 | 14 | Grammar-based sentence generator and fuzz harness |
| R6-171 | MG-727 | 14 | MGL semantic versioning contract and migration test corpus |
| R6-178 | MG-728 | 14 | Reference theory checkers built from the frozen definitions spec |
| R6-182 | MG-729 | 14 | Operator wrapper: convenience entry point for recorded runs |
| R6-199 | MG-730 | 14 | Metric validity surfaces: studio, MCP catalog and GUI tooltip |
| R6-209 | MG-731 | 14 | Critique commands |
| R6-071 | MG-732 | 15 | CLI-GUI service-seam parity map, golden tests and repeat identity |
| R6-147 | MG-733 | 15 | Metric documentation cards |
| R6-168 | MG-734 | 15 | Formatter idempotence and parse-format round-trip property suite |
| R6-169 | MG-735 | 15 | Diagnostic code registry and diagnostic-quality census |
| R6-177 | MG-736 | 15 | Single key-estimate module with shipped and notes-only modes |
| R6-184 | MG-737 | 15 | Operator transcript as hash-chained evidence |
| R6-072 | MG-738 | 16 | Studio CLI guide and experiment cookbook |
| R6-172 | MG-739 | 16 | LLM-plan diagnostic taxonomy from stored Round 5 attempts |
| R6-185 | MG-740 | 16 | Deterministic agent-free operator replay |
| R6-210 | MG-741 | 16 | Critique fact matcher and support labeller |
| R6-216 | MG-742 | 16 | Located voice-leading checkers |
| R6-219 | MG-743 | 16 | Near-duplicate representations in the shared detector library |
| R6-246 | MG-744 | 16 | Prompt key-parser fix merge (pre-freeze parser input) |
| R6-030 | MG-745 | 17 | Semantic merge check |
| R6-102 | MG-746 | 17 | Album near-duplicate guard with intended-reuse exemption |
| R6-159 | MG-747 | 17 | Critique-check studio command, MCP tool and commentary guard |
| R6-161 | MG-748 | 17 | Counterfactual planted-fault critique harness |
| R6-162 | MG-749 | 17 | Explanation consistency across seeds and repeats |
| R6-170 | MG-750 | 17 | Machine-applicable fixes for the most frequent diagnostics |
| R6-173 | MG-751 | 18 | Agent-facing MGL studio commands and grammar bundle |
| R6-196 | MG-752 | 18 | Python studio client and experiment scaffold for research sessions |
| R6-217 | MG-753 | 18 | Located harmony and cadence checkers |
| R6-244 | MG-754 | 18 | Studio CLI shipped as a product feature: pack documentation |
| R6-248 | MG-755 | 18 | Claims-code alignment: usage text and header comment |
| R6-014 | MG-756 | 19 | Seam metrics (frozen before any boundary-aware engine) |
| R6-218 | MG-757 | 19 | Studio theory CLI |
| R6-091 | MG-758 | 20 | Autonomous production loop controller |
| R6-100 | MG-759 | 20 | Song-to-song key, tempo and seam relations |
| R6-200 | MG-760 | 20 | Boundary-aware melody engine |
| R6-092 | MG-761 | 21 | Stop rules and anytime-quality curve |
| R6-093 | MG-762 | 21 | Decision log and promotion guard |
| R6-094 | MG-763 | 21 | Fault locator and failure taxonomy |
| R6-095 | MG-764 | 21 | Diversity-preserving candidate selection |
| R6-101 | MG-765 | 21 | Album sequencing with relation objectives and exact permutation baseline |
| R6-201 | MG-766 | 21 | Boundary-aware transition engine |
| R6-096 | MG-767 | 22 | Studio CLI for autonomous runs |
| R6-103 | MG-768 | 23 | Autonomous album production loop |
| R6-230 | MG-769 | 24 | Evidence build freeze |
| R6-020 | MG-770 | 25 | E04 detector calibration run |
| R6-021 | MG-771 | 25 | E05 validator error-rate study |
| R6-022 | MG-772 | 25 | E01 local determinism census and /fp ablation |
| R6-026 | MG-773 | 25 | E08 kill-and-recover over real histories |
| R6-028 | MG-774 | 25 | E07 MIDI roundtrip with two comparison methods |
| R6-031 | MG-775 | 25 | E06 X4b edit-contract experiment |
| R6-235 | MG-776 | 25 | Holdout unseal and verification after the evidence build freeze |
| R6-033 | MG-777 | 26 | E14 mocked provider fault grid |
| R6-046 | MG-778 | 26 | E13 telemetry and stored-attempt mining |
| R6-048 | MG-779 | 26 | E15 canary egress test |
| R6-050 | MG-780 | 26 | E09 seed variance |
| R6-051 | MG-781 | 26 | E10 composite exploitation probe |
| R6-052 | MG-782 | 26 | E11 X7b selection comparison and missingness audit |
| R6-053 | MG-783 | 27 | E02 plan ablation suite: brief-level adherence and off-target effects |
| R6-054 | MG-784 | 27 | E03 X3b parameter adherence |
| R6-055 | MG-785 | 27 | E17 seam baseline |
| R6-076 | MG-786 | 27 | Unattended evidence pipeline orchestrator |
| R6-097 | MG-787 | 27 | E29 autonomous loop vs one-shot best-of-N at matched compute (with repair-vs-resample and stop-rule secondaries) |
| R6-104 | MG-788 | 27 | E31 album coherence: album loop vs shared bible vs independent songs |
| R6-077 | MG-789 | 28 | Crash-resumable pipeline journal |
| R6-078 | MG-790 | 28 | Pipeline self-check |
| R6-079 | MG-791 | 28 | Hashed evidence bundle |
| R6-105 | MG-792 | 28 | E32 near-duplicate guard calibration and album duplicate rate |
| R6-118 | MG-793 | 28 | E34 injection containment against a scripted worst-case model |
| R6-119 | MG-794 | 28 | E35 schema fuzz rejection census |
| R6-080 | MG-795 | 29 | Clean-room rebuild check |
| R6-081 | MG-796 | 29 | Per-table lineage records (PROV) |
| R6-120 | MG-797 | 29 | E36 tool-safety enforcement census |
| R6-143 | MG-798 | 29 | E41 metamorphic census of metrics, engines and analyzers |
| R6-144 | MG-799 | 29 | E42 brief-paraphrase robustness of the offline parser |
| R6-148 | MG-800 | 29 | E43 known-groups and graded sensitivity of metrics to their constructs |
| R6-149 | MG-801 | 30 | E44 effective number of metrics on untouched realisations |
| R6-157 | MG-802 | 30 | E46 performance scaling census |
| R6-163 | MG-803 | 30 | E47 critique counterfactual fault recall |
| R6-164 | MG-804 | 30 | E48 unsupported-statement rate and explanation consistency |
| R6-174 | MG-805 | 30 | E49 MGL grammar-fuzz census |
| R6-175 | MG-806 | 30 | E50 diagnostic information and fix effectiveness in a repair loop |
| R6-150 | MG-807 | 31 | Validity results into metric cards and paper tables |
| R6-179 | MG-808 | 31 | E51 theory-checker precision, recall and disagreement |
| R6-180 | MG-809 | 31 | E52 key-estimation accuracy, agreement and chord-map circularity |
| R6-187 | MG-810 | 31 | Project Claude Code skills: experiment-family runbooks |
| R6-198 | MG-811 | 31 | E56 descriptive re-analysis of the MG-286 recorded arms |
| R6-221 | MG-812 | 31 | E57 descriptive re-measurement: LLM plan vs parser-only route on the tuning prompts |
| R6-222 | MG-813 | 31 | E58 recorded-plan re-analysis: recompile drift by cause, constructs, repair funnel and seed variance |
| R6-197 | MG-814 | 32 | Desktop-app operator walkthrough |
| R6-223 | MG-815 | 32 | E59 trivial-generator controls for the headline metrics, per provider and one import path |
| R6-225 | MG-816 | 32 | E60 X4c stale-base refusal on planted edit cases |
| R6-226 | MG-817 | 32 | E63 parser-only route on held-out phrasings |
| R6-228 | MG-818 | 32 | E64 X6b metric null control and graded perturbations on varied material |
| R6-229 | MG-819 | 32 | E65 X2c adherence over the non-default genre presets |
| R6-242 | MG-820 | 32 | Paper v2 claim table with Holm computed once per family |
| R6-082 | MG-821 | 33 | Paper v2 evidence pack: Results v2 tables |
| R6-128 | MG-822 | 33 | E39 specification curve over the final confirmatory primaries |
| R6-243 | MG-823 | 33 | reproduce.py: rebuild every reported number on the evidence build |
| R6-083 | MG-824 | 34 | Manuscript drift check |
| R6-087 | MG-825 | 34 | E26 end-to-end autonomous rerun reproducibility |
| R6-090 | MG-826 | 35 | Paper v2 evidence pack assembly |
| R6-060 | MG-827 | 36 | Round 6 integration and reconciliation |
