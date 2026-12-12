# Paper v2 sections 5-7 draft (RP-184, 2026-12-05)

Drafted before any experiment result. Every number is a double-brace placeholder defined in `placeholders.md`. For each
entry keep exactly one branch, the one whose condition matches the evidence pack, and delete the others; the
branch labels name the rule of `decision-rules.md` that decides the grade. Do not add wording beyond a branch
without a row in `deviation-log.md`. Section numbers are provisional and follow the manuscript's results and
discussion order (5 results, 6 claim regrade, 7 discussion).

## 5 Results of the preregistered experiments

### 5.0 Evidence build, reproduction and multiplicity

All registered runs used one evidence build made from source commit {{evidence_build.source_commit}} with {{evidence_build.release.compiler_version}} (configurations release, core-release and fp-fast-probe; fixture set {{evidence_build.fixture_set_hash}}). The release manifest lists {{release.entry_count}} registered entries, of which {{release.not_run_count}} ended not run and {{release.not_estimable_count}} not estimable; {{release.reused_count}} results were reused on the reuse key and {{release.rerun_count}} were re-run. The bundle's content root hash is {{release.content_root_hash}}.

- [E26 passes] A clean rerun of every registered entry reproduced the bundle (content root hash identical across two runs and a repeat; {{E26.result.primary.estimate}} of files identical).
- [E26 fails] The rerun differed in {{E26.result.differing_file_count}} files ({{E26.result.differing_entries}}); results of those entries do not strengthen any reason (M-3) and the reproducibility statement is limited to the matching entries.
- [E26 not run or incomplete] End-to-end reproducibility is not claimed; no contrast support strengthens a reason (M-3).

Independent reproduction with `python -I scripts/experiments/evidence.py reproduce` on a build of the evidence commit gave outcome {{reproduce.outcome}} (first difference, if any: {{reproduce.first_difference}}).

Holm was computed once per claim family over its preregistered members (a not_run or not_estimable member at
p = 1), and once across all 17 registered primaries for the round-level count: {{family_table.round_level.newly_backed_count}} reasons newly backed against the frozen threshold of six.
- [RL-1 met] The frozen round-level threshold was met.
- [RL-1 not met] The frozen round-level threshold was not met; the count is reported as is.

### 5.1 Confirmatory contrasts (17 primaries, one per entry)

#### 5.1.1 E02: Plan ablation suite: brief-level adherence and off-target effects (agent-written and recorded LLM plans) (family C02-R1; R6-053)

Common text: primary {{E02.result.primary.name}} on n = {{E02.result.n}} units; estimate {{E02.result.primary.estimate}} (95% interval {{E02.result.primary.ci_low}} to {{E02.result.primary.ci_high}}); raw one-sided p = {{E02.result.primary.raw_p}}; Holm-adjusted p = {{family_table.C02-R1.members.E02.holm_p}} (m = {{family_table.C02-R1.m}}); minimum detectable effect at the achieved n {{E02.result.mde}}; specification-curve label {{E39.result.labels.E02}}; claim-table status {{claim_table.C02-R1.after_status}}.

- [support, O-1; status newly backed; predicate holds after Holm] The preregistered support predicate held after Holm, so C02-R1 is newly backed by this entry. Paper v2 applies the entry's frozen "if supported" text (experiments-r6.md E02) with the estimate and interval above. Grade: worksheet row C02-R1 (a direct link if the label is robust, indirect if mixed; none if fragile, with a fallback method, an E26 difference or another logged deviation, M-1..M-4).
- [support raw only, O-2] The predicate held on the raw p but not after Holm across the C02-R1 family; the result is reported with both p values and no benefit is claimed. Grade unchanged.
- [null, O-3] No effect was distinguished at the stated minimum detectable effect; Paper v2 applies the frozen "if null" text of E02 and narrows C02-R1 accordingly (conceded).
- [contrary, O-4] The result ran against the registered direction; Paper v2 applies the frozen "if contrary" narrowing of E02, records the entry as a direct contrary link on C02-R1, and grades C02-R1 C.
- [not_estimable, O-5] The data the primary needs did not exist ({{E02.result.outcome_reason}}; coverage {{E02.result.coverage}}); counted with p = 1 in Holm; no grade change.
- [not_run, O-6] The runner refused the analysis ({{E02.result.outcome_reason}}); counted with p = 1 in Holm; no grade change.

#### 5.1.2 E03: X3b compiled-song parameter adherence (family C16-R1; R6-054)

Common text: primary {{E03.result.primary.name}} on n = {{E03.result.n}} units; estimate {{E03.result.primary.estimate}} (95% interval {{E03.result.primary.ci_low}} to {{E03.result.primary.ci_high}}); raw one-sided p = {{E03.result.primary.raw_p}}; Holm-adjusted p = {{family_table.C16-R1.members.E03.holm_p}} (m = {{family_table.C16-R1.m}}); minimum detectable effect at the achieved n {{E03.result.mde}}; specification-curve label {{E39.result.labels.E03}}; claim-table status {{claim_table.C16-R1.after_status}}.

- [support, O-1; status newly backed; predicate holds after Holm] The preregistered support predicate held after Holm, so C16-R1 is newly backed by this entry. Paper v2 applies the entry's frozen "if supported" text (experiments-r6.md E03) with the estimate and interval above. Grade: worksheet row C16-R1 (a direct link if the label is robust, indirect if mixed; none if fragile, with a fallback method, an E26 difference or another logged deviation, M-1..M-4).
- [support raw only, O-2] The predicate held on the raw p but not after Holm across the C16-R1 family; the result is reported with both p values and no benefit is claimed. Grade unchanged.
- [null, O-3] No effect was distinguished at the stated minimum detectable effect; Paper v2 applies the frozen "if null" text of E03 and narrows C16-R1 accordingly (conceded).
- [contrary, O-4] The result ran against the registered direction; Paper v2 applies the frozen "if contrary" narrowing of E03, records the entry as a direct contrary link on C16-R1, and grades C16-R1 C.
- [not_estimable, O-5] The data the primary needs did not exist ({{E03.result.outcome_reason}}; coverage {{E03.result.coverage}}); counted with p = 1 in Holm; no grade change.
- [not_run, O-6] The runner refused the analysis ({{E03.result.outcome_reason}}); counted with p = 1 in Holm; no grade change.

#### 5.1.3 E04: Within-song detector calibration against planted labels (family C15-R2; R6-020)

Common text: primary {{E04.result.primary.name}} on n = {{E04.result.n}} units; estimate {{E04.result.primary.estimate}} (95% interval {{E04.result.primary.ci_low}} to {{E04.result.primary.ci_high}}); raw one-sided p = {{E04.result.primary.raw_p}}; Holm-adjusted p = {{family_table.C15-R2.members.E04.holm_p}} (m = {{family_table.C15-R2.m}}); minimum detectable effect at the achieved n {{E04.result.mde}}; specification-curve label {{E39.result.labels.E04}}; claim-table status {{claim_table.C15-R2.after_status}}.

- [support, O-1; status newly backed; predicate holds after Holm] The preregistered support predicate held after Holm, so C15-R2 is newly backed by this entry. Paper v2 applies the entry's frozen "if supported" text (experiments-r6.md E04) with the estimate and interval above. Grade: worksheet row C15-R2 (a direct link if the label is robust, indirect if mixed; none if fragile, with a fallback method, an E26 difference or another logged deviation, M-1..M-4).
- [support raw only, O-2] The predicate held on the raw p but not after Holm across the C15-R2 family; the result is reported with both p values and no benefit is claimed. Grade unchanged.
- [null, O-3] No effect was distinguished at the stated minimum detectable effect; Paper v2 applies the frozen "if null" text of E04 and narrows C15-R2 accordingly (conceded).
- [contrary, O-4] The result ran against the registered direction; Paper v2 applies the frozen "if contrary" narrowing of E04, records the entry as a direct contrary link on C15-R2, and grades C15-R2 C.
- [not_estimable, O-5] The data the primary needs did not exist ({{E04.result.outcome_reason}}; coverage {{E04.result.coverage}}); counted with p = 1 in Holm; no grade change.
- [not_run, O-6] The runner refused the analysis ({{E04.result.outcome_reason}}); counted with p = 1 in Holm; no grade change.

#### 5.1.4 E05: Validator error rates (family C05-R2; R6-021)

Common text: primary {{E05.result.primary.name}} on n = {{E05.result.n}} units; estimate {{E05.result.primary.estimate}} (95% interval {{E05.result.primary.ci_low}} to {{E05.result.primary.ci_high}}); raw one-sided p = {{E05.result.primary.raw_p}}; Holm-adjusted p = {{family_table.C05-R2.members.E05.holm_p}} (m = {{family_table.C05-R2.m}}); minimum detectable effect at the achieved n {{E05.result.mde}}; specification-curve label {{E39.result.labels.E05}}; claim-table status {{claim_table.C05-R2.after_status}}.

- [support, O-1; status newly backed; predicate holds after Holm] The preregistered support predicate held after Holm, so C05-R2 is newly backed by this entry. Paper v2 applies the entry's frozen "if supported" text (experiments-r6.md E05) with the estimate and interval above. Grade: worksheet row C05-R2 (a direct link if the label is robust, indirect if mixed; none if fragile, with a fallback method, an E26 difference or another logged deviation, M-1..M-4).
- [support raw only, O-2] The predicate held on the raw p but not after Holm across the C05-R2 family; the result is reported with both p values and no benefit is claimed. Grade unchanged.
- [null, O-3] No effect was distinguished at the stated minimum detectable effect; Paper v2 applies the frozen "if null" text of E05 and narrows C05-R2 accordingly (conceded).
- [contrary, O-4] The result ran against the registered direction; Paper v2 applies the frozen "if contrary" narrowing of E05, records the entry as a direct contrary link on C05-R2, and grades C05-R2 C.
- [not_estimable, O-5] The data the primary needs did not exist ({{E05.result.outcome_reason}}; coverage {{E05.result.coverage}}); counted with p = 1 in Holm; no grade change.
- [not_run, O-6] The runner refused the analysis ({{E05.result.outcome_reason}}); counted with p = 1 in Holm; no grade change.

#### 5.1.5 E06: X4b edit contracts under several principals (family C07-R3; R6-031)

Common text: primary {{E06.result.primary.name}} on n = {{E06.result.n}} units; estimate {{E06.result.primary.estimate}} (95% interval {{E06.result.primary.ci_low}} to {{E06.result.primary.ci_high}}); raw one-sided p = {{E06.result.primary.raw_p}}; Holm-adjusted p = {{family_table.C07-R3.members.E06.holm_p}} (m = {{family_table.C07-R3.m}}); minimum detectable effect at the achieved n {{E06.result.mde}}; specification-curve label {{E39.result.labels.E06}}; claim-table status {{claim_table.C07-R3.after_status}}.

- [support, O-1; status newly backed; predicate holds after Holm] The preregistered support predicate held after Holm, so C07-R3 is newly backed by this entry. Paper v2 applies the entry's frozen "if supported" text (experiments-r6.md E06) with the estimate and interval above. Grade: worksheet row C07-R3 (a direct link if the label is robust, indirect if mixed; none if fragile, with a fallback method, an E26 difference or another logged deviation, M-1..M-4).
- [support raw only, O-2] The predicate held on the raw p but not after Holm across the C07-R3 family; the result is reported with both p values and no benefit is claimed. Grade unchanged.
- [null, O-3] No effect was distinguished at the stated minimum detectable effect; Paper v2 applies the frozen "if null" text of E06 and narrows C07-R3 accordingly (conceded).
- [contrary, O-4] The result ran against the registered direction; Paper v2 applies the frozen "if contrary" narrowing of E06, records the entry as a direct contrary link on C07-R3, and grades C07-R3 C.
- [not_estimable, O-5] The data the primary needs did not exist ({{E06.result.outcome_reason}}; coverage {{E06.result.coverage}}); counted with p = 1 in Holm; no grade change.
- [not_run, O-6] The runner refused the analysis ({{E06.result.outcome_reason}}); counted with p = 1 in Holm; no grade change.

#### 5.1.6 E08: X8 kill-and-recover over real histories (family C09-R1; R6-026)

Common text: primary {{E08.result.primary.name}} on n = {{E08.result.n}} units; estimate {{E08.result.primary.estimate}} (95% interval {{E08.result.primary.ci_low}} to {{E08.result.primary.ci_high}}); raw one-sided p = {{E08.result.primary.raw_p}}; Holm-adjusted p = {{family_table.C09-R1.members.E08.holm_p}} (m = {{family_table.C09-R1.m}}); minimum detectable effect at the achieved n {{E08.result.mde}}; specification-curve label {{E39.result.labels.E08}}; claim-table status {{claim_table.C09-R1.after_status}}.

- [support, O-1; status newly backed; predicate holds after Holm] The preregistered support predicate held after Holm, so C09-R1 is newly backed by this entry. Paper v2 applies the entry's frozen "if supported" text (experiments-r6.md E08) with the estimate and interval above. Grade: worksheet row C09-R1 (a direct link if the label is robust, indirect if mixed; none if fragile, with a fallback method, an E26 difference or another logged deviation, M-1..M-4).
- [support raw only, O-2] The predicate held on the raw p but not after Holm across the C09-R1 family; the result is reported with both p values and no benefit is claimed. Grade unchanged.
- [null, O-3] No effect was distinguished at the stated minimum detectable effect; Paper v2 applies the frozen "if null" text of E08 and narrows C09-R1 accordingly (conceded).
- [contrary, O-4] The result ran against the registered direction; Paper v2 applies the frozen "if contrary" narrowing of E08, records the entry as a direct contrary link on C09-R1, and grades C09-R1 C.
- [not_estimable, O-5] The data the primary needs did not exist ({{E08.result.outcome_reason}}; coverage {{E08.result.coverage}}); counted with p = 1 in Holm; no grade change.
- [not_run, O-6] The runner refused the analysis ({{E08.result.outcome_reason}}); counted with p = 1 in Holm; no grade change.
- Optional arm: the entry names an optional paid or live-local extension; whether it ran ({{E08.result.optional_arm_status}}) never changes the grade (OPT).

#### 5.1.7 E10: Composite exploitation probe (family C13-R3; R6-051)

Common text: primary {{E10.result.primary.name}} on n = {{E10.result.n}} units; estimate {{E10.result.primary.estimate}} (95% interval {{E10.result.primary.ci_low}} to {{E10.result.primary.ci_high}}); raw one-sided p = {{E10.result.primary.raw_p}}; Holm-adjusted p = {{family_table.C13-R3.members.E10.holm_p}} (m = {{family_table.C13-R3.m}}); minimum detectable effect at the achieved n {{E10.result.mde}}; specification-curve label {{E39.result.labels.E10}}; claim-table status {{claim_table.C13-R3.after_status}}.

- [support, O-1; status newly backed; predicate holds after Holm] The preregistered support predicate held after Holm, so C13-R3 is newly backed by this entry. Paper v2 applies the entry's frozen "if supported" text (experiments-r6.md E10) with the estimate and interval above. Grade: worksheet row C13-R3 (a direct link if the label is robust, indirect if mixed; none if fragile, with a fallback method, an E26 difference or another logged deviation, M-1..M-4).
- [support raw only, O-2] The predicate held on the raw p but not after Holm across the C13-R3 family; the result is reported with both p values and no benefit is claimed. Grade unchanged.
- [null, O-3] No effect was distinguished at the stated minimum detectable effect; Paper v2 applies the frozen "if null" text of E10 and narrows C13-R3 accordingly (conceded).
- [contrary, O-4] The result ran against the registered direction; Paper v2 applies the frozen "if contrary" narrowing of E10, records the entry as a direct contrary link on C13-R3, and grades C13-R3 C.
- [not_estimable, O-5] The data the primary needs did not exist ({{E10.result.outcome_reason}}; coverage {{E10.result.coverage}}); counted with p = 1 in Holm; no grade change.
- [not_run, O-6] The runner refused the analysis ({{E10.result.outcome_reason}}); counted with p = 1 in Holm; no grade change.

#### 5.1.8 E17: Seam baseline (family C17-R3; R6-055)

Common text: primary {{E17.result.primary.name}} on n = {{E17.result.n}} units; estimate {{E17.result.primary.estimate}} (95% interval {{E17.result.primary.ci_low}} to {{E17.result.primary.ci_high}}); raw one-sided p = {{E17.result.primary.raw_p}}; Holm-adjusted p = {{family_table.C17-R3.members.E17.holm_p}} (m = {{family_table.C17-R3.m}}); minimum detectable effect at the achieved n {{E17.result.mde}}; specification-curve label {{E39.result.labels.E17}}; claim-table status {{claim_table.C17-R3.after_status}}.

- [support, O-1; status newly backed; predicate holds after Holm] The preregistered support predicate held after Holm, so C17-R3 is newly backed by this entry. Paper v2 applies the entry's frozen "if supported" text (experiments-r6.md E17) with the estimate and interval above. Grade: worksheet row C17-R3 (a direct link if the label is robust, indirect if mixed; none if fragile, with a fallback method, an E26 difference or another logged deviation, M-1..M-4).
- [support raw only, O-2] The predicate held on the raw p but not after Holm across the C17-R3 family; the result is reported with both p values and no benefit is claimed. Grade unchanged.
- [null, O-3] No effect was distinguished at the stated minimum detectable effect; Paper v2 applies the frozen "if null" text of E17 and narrows C17-R3 accordingly (conceded).
- [contrary, O-4] The result ran against the registered direction; Paper v2 applies the frozen "if contrary" narrowing of E17, records the entry as a direct contrary link on C17-R3, and grades C17-R3 C.
- [not_estimable, O-5] The data the primary needs did not exist ({{E17.result.outcome_reason}}; coverage {{E17.result.coverage}}); counted with p = 1 in Holm; no grade change.
- [not_run, O-6] The runner refused the analysis ({{E17.result.outcome_reason}}); counted with p = 1 in Holm; no grade change.

#### 5.1.9 E29: Autonomous loop vs one-shot best-of-N at matched compute (with repair-vs-resample and stop-rule secondaries) (family C06-R1; R6-097)

Common text: primary {{E29.result.primary.name}} on n = {{E29.result.n}} units; estimate {{E29.result.primary.estimate}} (95% interval {{E29.result.primary.ci_low}} to {{E29.result.primary.ci_high}}); raw one-sided p = {{E29.result.primary.raw_p}}; Holm-adjusted p = {{family_table.C06-R1.members.E29.holm_p}} (m = {{family_table.C06-R1.m}}); minimum detectable effect at the achieved n {{E29.result.mde}}; specification-curve label {{E39.result.labels.E29}}; claim-table status {{claim_table.C06-R1.after_status}}.

- [support, O-1; status newly backed; predicate holds after Holm] The preregistered support predicate held after Holm, so C06-R1 is newly backed by this entry. Paper v2 applies the entry's frozen "if supported" text (experiments-r6.md E29) with the estimate and interval above. Grade: worksheet row C06-R1 (a direct link if the label is robust, indirect if mixed; none if fragile, with a fallback method, an E26 difference or another logged deviation, M-1..M-4).
- [support raw only, O-2] The predicate held on the raw p but not after Holm across the C06-R1 family; the result is reported with both p values and no benefit is claimed. Grade unchanged.
- [null, O-3] No effect was distinguished at the stated minimum detectable effect; Paper v2 applies the frozen "if null" text of E29 and narrows C06-R1 accordingly (conceded).
- [contrary, O-4] The result ran against the registered direction; Paper v2 applies the frozen "if contrary" narrowing of E29, records the entry as a direct contrary link on C06-R1, and grades C06-R1 C.
- [not_estimable, O-5] The data the primary needs did not exist ({{E29.result.outcome_reason}}; coverage {{E29.result.coverage}}); counted with p = 1 in Holm; no grade change.
- [not_run, O-6] The runner refused the analysis ({{E29.result.outcome_reason}}); counted with p = 1 in Holm; no grade change.
- Optional arm: the entry names an optional paid or live-local extension; whether it ran ({{E29.result.optional_arm_status}}) never changes the grade (OPT).

#### 5.1.10 E31: Album coherence: album loop vs shared bible vs independent songs (family C18-R2; R6-104)

Common text: primary {{E31.result.primary.name}} on n = {{E31.result.n}} units; estimate {{E31.result.primary.estimate}} (95% interval {{E31.result.primary.ci_low}} to {{E31.result.primary.ci_high}}); raw one-sided p = {{E31.result.primary.raw_p}}; Holm-adjusted p = {{family_table.C18-R2.members.E31.holm_p}} (m = {{family_table.C18-R2.m}}); minimum detectable effect at the achieved n {{E31.result.mde}}; specification-curve label {{E39.result.labels.E31}}; claim-table status {{claim_table.C18-R2.after_status}}.

- [support, O-1; status newly backed; predicate holds after Holm] The preregistered support predicate held after Holm, so C18-R2 is newly backed by this entry. Paper v2 applies the entry's frozen "if supported" text (experiments-r6.md E31) with the estimate and interval above. Grade: worksheet row C18-R2 (a direct link if the label is robust, indirect if mixed; none if fragile, with a fallback method, an E26 difference or another logged deviation, M-1..M-4).
- [support raw only, O-2] The predicate held on the raw p but not after Holm across the C18-R2 family; the result is reported with both p values and no benefit is claimed. Grade unchanged.
- [null, O-3] No effect was distinguished at the stated minimum detectable effect; Paper v2 applies the frozen "if null" text of E31 and narrows C18-R2 accordingly (conceded).
- [contrary, O-4] The result ran against the registered direction; Paper v2 applies the frozen "if contrary" narrowing of E31, records the entry as a direct contrary link on C18-R2, and grades C18-R2 C.
- [not_estimable, O-5] The data the primary needs did not exist ({{E31.result.outcome_reason}}; coverage {{E31.result.coverage}}); counted with p = 1 in Holm; no grade change.
- [not_run, O-6] The runner refused the analysis ({{E31.result.outcome_reason}}); counted with p = 1 in Holm; no grade change.

#### 5.1.11 E32: Near-duplicate guard calibration and album duplicate rate (family C18-R4; R6-105)

Common text: primary {{E32.result.primary.name}} on n = {{E32.result.n}} units; estimate {{E32.result.primary.estimate}} (95% interval {{E32.result.primary.ci_low}} to {{E32.result.primary.ci_high}}); raw one-sided p = {{E32.result.primary.raw_p}}; Holm-adjusted p = {{family_table.C18-R4.members.E32.holm_p}} (m = {{family_table.C18-R4.m}}); minimum detectable effect at the achieved n {{E32.result.mde}}; specification-curve label {{E39.result.labels.E32}}; claim-table status {{claim_table.C18-R4.after_status}}.

- [support, O-1; status newly backed; predicate holds after Holm] The preregistered support predicate held after Holm, so C18-R4 is newly backed by this entry. Paper v2 applies the entry's frozen "if supported" text (experiments-r6.md E32) with the estimate and interval above. Grade: worksheet row C18-R4 (a direct link if the label is robust, indirect if mixed; none if fragile, with a fallback method, an E26 difference or another logged deviation, M-1..M-4).
- [support raw only, O-2] The predicate held on the raw p but not after Holm across the C18-R4 family; the result is reported with both p values and no benefit is claimed. Grade unchanged.
- [null, O-3] No effect was distinguished at the stated minimum detectable effect; Paper v2 applies the frozen "if null" text of E32 and narrows C18-R4 accordingly (conceded).
- [contrary, O-4] The result ran against the registered direction; Paper v2 applies the frozen "if contrary" narrowing of E32, records the entry as a direct contrary link on C18-R4, and grades C18-R4 C.
- [not_estimable, O-5] The data the primary needs did not exist ({{E32.result.outcome_reason}}; coverage {{E32.result.coverage}}); counted with p = 1 in Holm; no grade change.
- [not_run, O-6] The runner refused the analysis ({{E32.result.outcome_reason}}); counted with p = 1 in Holm; no grade change.

#### 5.1.12 E43: Known-groups and graded sensitivity of metrics to their constructs (family C13-R1; R6-148)

Common text: primary {{E43.result.primary.name}} on n = {{E43.result.n}} units; estimate {{E43.result.primary.estimate}} (95% interval {{E43.result.primary.ci_low}} to {{E43.result.primary.ci_high}}); raw one-sided p = {{E43.result.primary.raw_p}}; Holm-adjusted p = {{family_table.C13-R1.members.E43.holm_p}} (m = {{family_table.C13-R1.m}}); minimum detectable effect at the achieved n {{E43.result.mde}}; specification-curve label {{E39.result.labels.E43}}; claim-table status {{claim_table.C13-R1.after_status}}.

- [support, O-1; status newly backed; predicate holds after Holm] The preregistered support predicate held after Holm, so C13-R1 is newly backed by this entry. Paper v2 applies the entry's frozen "if supported" text (experiments-r6.md E43) with the estimate and interval above. Grade: worksheet row C13-R1 (a direct link if the label is robust, indirect if mixed; none if fragile, with a fallback method, an E26 difference or another logged deviation, M-1..M-4).
- [support raw only, O-2] The predicate held on the raw p but not after Holm across the C13-R1 family; the result is reported with both p values and no benefit is claimed. Grade unchanged.
- [null, O-3] No effect was distinguished at the stated minimum detectable effect; Paper v2 applies the frozen "if null" text of E43 and narrows C13-R1 accordingly (conceded).
- [contrary, O-4] The result ran against the registered direction; Paper v2 applies the frozen "if contrary" narrowing of E43, records the entry as a direct contrary link on C13-R1, and grades C13-R1 C.
- [not_estimable, O-5] The data the primary needs did not exist ({{E43.result.outcome_reason}}; coverage {{E43.result.coverage}}); counted with p = 1 in Holm; no grade change.
- [not_run, O-6] The runner refused the analysis ({{E43.result.outcome_reason}}); counted with p = 1 in Holm; no grade change.
- Family note: C13-R1 has 2 members (E43, E59); a contrary member makes C13-R1 fall whatever the others show (C-2).

#### 5.1.13 E47: Critique counterfactual fault recall (family C04-R3; R6-163)

Common text: primary {{E47.result.primary.name}} on n = {{E47.result.n}} units; estimate {{E47.result.primary.estimate}} (95% interval {{E47.result.primary.ci_low}} to {{E47.result.primary.ci_high}}); raw one-sided p = {{E47.result.primary.raw_p}}; Holm-adjusted p = {{family_table.C04-R3.members.E47.holm_p}} (m = {{family_table.C04-R3.m}}); minimum detectable effect at the achieved n {{E47.result.mde}}; specification-curve label {{E39.result.labels.E47}}; claim-table status {{claim_table.C04-R3.after_status}}.

- [support, O-1; status newly backed; predicate holds after Holm] The preregistered support predicate held after Holm, so C04-R3 is newly backed by this entry. Paper v2 applies the entry's frozen "if supported" text (experiments-r6.md E47) with the estimate and interval above. Grade: worksheet row C04-R3 (a direct link if the label is robust, indirect if mixed; none if fragile, with a fallback method, an E26 difference or another logged deviation, M-1..M-4).
- [support raw only, O-2] The predicate held on the raw p but not after Holm across the C04-R3 family; the result is reported with both p values and no benefit is claimed. Grade unchanged.
- [null, O-3] No effect was distinguished at the stated minimum detectable effect; Paper v2 applies the frozen "if null" text of E47 and narrows C04-R3 accordingly (conceded).
- [contrary, O-4] The result ran against the registered direction; Paper v2 applies the frozen "if contrary" narrowing of E47, records the entry as a direct contrary link on C04-R3, and grades C04-R3 C.
- [not_estimable, O-5] The data the primary needs did not exist ({{E47.result.outcome_reason}}; coverage {{E47.result.coverage}}); counted with p = 1 in Holm; no grade change.
- [not_run, O-6] The runner refused the analysis ({{E47.result.outcome_reason}}); counted with p = 1 in Holm; no grade change.

#### 5.1.14 E50: Diagnostic information and fix effectiveness (mechanical repairer) (family C05-R3; R6-175)

Common text: primary {{E50.result.primary.name}} on n = {{E50.result.n}} units; estimate {{E50.result.primary.estimate}} (95% interval {{E50.result.primary.ci_low}} to {{E50.result.primary.ci_high}}); raw one-sided p = {{E50.result.primary.raw_p}}; Holm-adjusted p = {{family_table.C05-R3.members.E50.holm_p}} (m = {{family_table.C05-R3.m}}); minimum detectable effect at the achieved n {{E50.result.mde}}; specification-curve label {{E39.result.labels.E50}}; claim-table status {{claim_table.C05-R3.after_status}}.

- [support, O-1; status newly backed; predicate holds after Holm] The preregistered support predicate held after Holm, so C05-R3 is newly backed by this entry. Paper v2 applies the entry's frozen "if supported" text (experiments-r6.md E50) with the estimate and interval above. Grade: worksheet row C05-R3 (a direct link if the label is robust, indirect if mixed; none if fragile, with a fallback method, an E26 difference or another logged deviation, M-1..M-4).
- [support raw only, O-2] The predicate held on the raw p but not after Holm across the C05-R3 family; the result is reported with both p values and no benefit is claimed. Grade unchanged.
- [null, O-3] No effect was distinguished at the stated minimum detectable effect; Paper v2 applies the frozen "if null" text of E50 and narrows C05-R3 accordingly (conceded).
- [contrary, O-4] The result ran against the registered direction; Paper v2 applies the frozen "if contrary" narrowing of E50, records the entry as a direct contrary link on C05-R3, and grades C05-R3 C.
- [not_estimable, O-5] The data the primary needs did not exist ({{E50.result.outcome_reason}}; coverage {{E50.result.coverage}}); counted with p = 1 in Holm; no grade change.
- [not_run, O-6] The runner refused the analysis ({{E50.result.outcome_reason}}); counted with p = 1 in Holm; no grade change.
- Optional arm: the entry names an optional paid or live-local extension; whether it ran ({{E50.result.optional_arm_status}}) never changes the grade (OPT).

#### 5.1.15 E52: Key-estimation accuracy, agreement and chord-map circularity (family C01-R4; R6-180)

Common text: primary {{E52.result.primary.name}} on n = {{E52.result.n}} units; estimate {{E52.result.primary.estimate}} (95% interval {{E52.result.primary.ci_low}} to {{E52.result.primary.ci_high}}); raw one-sided p = {{E52.result.primary.raw_p}}; Holm-adjusted p = {{family_table.C01-R4.members.E52.holm_p}} (m = {{family_table.C01-R4.m}}); minimum detectable effect at the achieved n {{E52.result.mde}}; specification-curve label {{E39.result.labels.E52}}; claim-table status {{claim_table.C01-R4.after_status}}.

- [support, O-1; status newly backed; predicate holds after Holm] The preregistered support predicate held after Holm, so C01-R4 is newly backed by this entry. Paper v2 applies the entry's frozen "if supported" text (experiments-r6.md E52) with the estimate and interval above. Grade: worksheet row C01-R4 (a direct link if the label is robust, indirect if mixed; none if fragile, with a fallback method, an E26 difference or another logged deviation, M-1..M-4).
- [support raw only, O-2] The predicate held on the raw p but not after Holm across the C01-R4 family; the result is reported with both p values and no benefit is claimed. Grade unchanged.
- [null, O-3] No effect was distinguished at the stated minimum detectable effect; Paper v2 applies the frozen "if null" text of E52 and narrows C01-R4 accordingly (conceded).
- [contrary, O-4] The result ran against the registered direction; Paper v2 applies the frozen "if contrary" narrowing of E52, records the entry as a direct contrary link on C01-R4, and grades C01-R4 C.
- [not_estimable, O-5] The data the primary needs did not exist ({{E52.result.outcome_reason}}; coverage {{E52.result.coverage}}); counted with p = 1 in Holm; no grade change.
- [not_run, O-6] The runner refused the analysis ({{E52.result.outcome_reason}}); counted with p = 1 in Holm; no grade change.

#### 5.1.16 E59: Trivial-generator controls for the headline metrics (per provider, one import path) (family C13-R1; R6-223)

Common text: primary {{E59.result.primary.name}} on n = {{E59.result.n}} units; estimate {{E59.result.primary.estimate}} (95% interval {{E59.result.primary.ci_low}} to {{E59.result.primary.ci_high}}); raw one-sided p = {{E59.result.primary.raw_p}}; Holm-adjusted p = {{family_table.C13-R1.members.E59.holm_p}} (m = {{family_table.C13-R1.m}}); minimum detectable effect at the achieved n {{E59.result.mde}}; specification-curve label {{E39.result.labels.E59}}; claim-table status {{claim_table.C13-R1.after_status}}.

- [support, O-1; status newly backed; predicate holds after Holm] The preregistered support predicate held after Holm, so C13-R1 is newly backed by this entry. Paper v2 applies the entry's frozen "if supported" text (experiments-r6.md E59) with the estimate and interval above. Grade: worksheet row C13-R1 (a direct link if the label is robust, indirect if mixed; none if fragile, with a fallback method, an E26 difference or another logged deviation, M-1..M-4).
- [support raw only, O-2] The predicate held on the raw p but not after Holm across the C13-R1 family; the result is reported with both p values and no benefit is claimed. Grade unchanged.
- [null, O-3] No effect was distinguished at the stated minimum detectable effect; Paper v2 applies the frozen "if null" text of E59 and narrows C13-R1 accordingly (conceded).
- [contrary, O-4] The result ran against the registered direction; Paper v2 applies the frozen "if contrary" narrowing of E59, records the entry as a direct contrary link on C13-R1, and grades C13-R1 C.
- [not_estimable, O-5] The data the primary needs did not exist ({{E59.result.outcome_reason}}; coverage {{E59.result.coverage}}); counted with p = 1 in Holm; no grade change.
- [not_run, O-6] The runner refused the analysis ({{E59.result.outcome_reason}}); counted with p = 1 in Holm; no grade change.
- Family note: C13-R1 has 2 members (E43, E59); a contrary member makes C13-R1 fall whatever the others show (C-2).

#### 5.1.17 E63: Parser-only route on held-out phrasings: non-inferiority of held-out coverage to the tuning rate (E57b) (family C01-R3; R6-226)

Common text: primary {{E63.result.primary.name}} on n = {{E63.result.n}} units; estimate {{E63.result.primary.estimate}} (95% interval {{E63.result.primary.ci_low}} to {{E63.result.primary.ci_high}}); raw one-sided p = {{E63.result.primary.raw_p}}; Holm-adjusted p = {{family_table.C01-R3.members.E63.holm_p}} (m = {{family_table.C01-R3.m}}); minimum detectable effect at the achieved n {{E63.result.mde}}; specification-curve label {{E39.result.labels.E63}}; claim-table status {{claim_table.C01-R3.after_status}}.

- [support, O-1; status newly backed; predicate holds after Holm] The preregistered support predicate held after Holm, so C01-R3 is newly backed by this entry. Paper v2 applies the entry's frozen "if supported" text (experiments-r6.md E63) with the estimate and interval above. Grade: worksheet row C01-R3 (a direct link if the label is robust, indirect if mixed; none if fragile, with a fallback method, an E26 difference or another logged deviation, M-1..M-4).
- [support raw only, O-2] The predicate held on the raw p but not after Holm across the C01-R3 family; the result is reported with both p values and no benefit is claimed. Grade unchanged.
- [null, O-3] No effect was distinguished at the stated minimum detectable effect; Paper v2 applies the frozen "if null" text of E63 and narrows C01-R3 accordingly (conceded).
- [contrary, O-4] The result ran against the registered direction; Paper v2 applies the frozen "if contrary" narrowing of E63, records the entry as a direct contrary link on C01-R3, and grades C01-R3 C.
- [not_estimable, O-5] The data the primary needs did not exist ({{E63.result.outcome_reason}}; coverage {{E63.result.coverage}}); counted with p = 1 in Holm; no grade change.
- [not_run, O-6] The runner refused the analysis ({{E63.result.outcome_reason}}); counted with p = 1 in Holm; no grade change.

### 5.2 Checks, censuses, verification checks and re-analyses (never move a claim reason)

#### 5.2.1 E01: X1b local determinism census and /fp ablation (check; R6-022; lists C20-R1, C03-R4, C20-R3)

Common text: {{E01.result.primary.name}} = {{E01.result.primary.estimate}} over n = {{E01.result.n}} units, checked against its frozen invariant.

- [pass, W-1] The invariant held; reported as a check; the frozen "if supported" text of E01 is applied as wording only. No grade change.
- [fail, W-2] The invariant failed ({{E01.result.violations}}); the frozen "if contrary" text of E01 is applied and every reason it lists is flagged conceded.
- [not_run or incomplete, W-3] Reported as {{E01.result.outcome_reason}}; no grade change.
- Optional arm: run status {{E01.result.optional_arm_status}}; never changes a grade (OPT).

#### 5.2.2 E07: X5b MIDI export roundtrip (check; R6-028; lists C08-R2, C08-R4, C08-R1)

Common text: {{E07.result.primary.name}} = {{E07.result.primary.estimate}} over n = {{E07.result.n}} units, checked against its frozen invariant.

- [pass, W-1] The invariant held; reported as a check; the frozen "if supported" text of E07 is applied as wording only. No grade change.
- [fail, W-2] The invariant failed ({{E07.result.violations}}); the frozen "if contrary" text of E07 is applied and every reason it lists is flagged conceded.
- [not_run or incomplete, W-3] Reported as {{E07.result.outcome_reason}}; no grade change.
- Optional arm: run status {{E07.result.optional_arm_status}}; never changes a grade (OPT).

#### 5.2.3 E09: Seed variance of metrics and composite (check; R6-050; lists C13-R4, C13-R1)

Common text: {{E09.result.primary.name}} = {{E09.result.primary.estimate}} over n = {{E09.result.n}} units, checked against its frozen invariant.

- [pass, W-1] The invariant held; reported as a check; the frozen "if supported" text of E09 is applied as wording only. No grade change.
- [fail, W-2] The invariant failed ({{E09.result.violations}}); the frozen "if contrary" text of E09 is applied and every reason it lists is flagged conceded.
- [not_run or incomplete, W-3] Reported as {{E09.result.outcome_reason}}; no grade change.

#### 5.2.4 E11: X7b selection comparison and missingness audit (census; R6-052; lists C14-R1, C14-R2, C14-R4)

Common text: {{E11.result.primary.name}} = {{E11.result.primary.estimate}} over n = {{E11.result.n}} units (descriptive; no p, no interval unless the entry states one).

- [consistent with the paper text, W-1] Reported as a description; the frozen "if supported" text of E11 is applied as wording only. No grade change.
- [contradicts the paper text, W-2] The contradiction ({{E11.result.violations}}) is reported and the frozen "if contrary" correction of E11 is applied; every reason it lists is flagged conceded.
- [not_run, not_estimable or incomplete, W-3] Reported as {{E11.result.outcome_reason}}; no grade change.

#### 5.2.5 E13: Telemetry and stored-attempt mining (census; R6-046; lists C12-R1, C12-R3, C11-R4, C11-R3)

Common text: {{E13.result.primary.name}} = {{E13.result.primary.estimate}} over n = {{E13.result.n}} units (descriptive; no p, no interval unless the entry states one).

- [consistent with the paper text, W-1] Reported as a description; the frozen "if supported" text of E13 is applied as wording only. No grade change.
- [contradicts the paper text, W-2] The contradiction ({{E13.result.violations}}) is reported and the frozen "if contrary" correction of E13 is applied; every reason it lists is flagged conceded.
- [not_run, not_estimable or incomplete, W-3] Reported as {{E13.result.outcome_reason}}; no grade change.

#### 5.2.6 E14: RQ12 mocked provider fault grid (check; R6-033; lists C12-R3, C11-R4)

Common text: {{E14.result.primary.name}} = {{E14.result.primary.estimate}} over n = {{E14.result.n}} units, checked against its frozen invariant.

- [pass, W-1] The invariant held; reported as a check; the frozen "if supported" text of E14 is applied as wording only. No grade change.
- [fail, W-2] The invariant failed ({{E14.result.violations}}); the frozen "if contrary" text of E14 is applied and every reason it lists is flagged conceded.
- [not_run or incomplete, W-3] Reported as {{E14.result.outcome_reason}}; no grade change.

#### 5.2.7 E15: Canary egress test (check; R6-048; lists C10-R1, C10-R3, C10-R4)

Common text: {{E15.result.primary.name}} = {{E15.result.primary.estimate}} over n = {{E15.result.n}} units, checked against its frozen invariant.

- [pass, W-1] The invariant held; reported as a check; the frozen "if supported" text of E15 is applied as wording only. No grade change.
- [fail, W-2] The invariant failed ({{E15.result.violations}}); the frozen "if contrary" text of E15 is applied and every reason it lists is flagged conceded.
- [not_run or incomplete, W-3] Reported as {{E15.result.outcome_reason}}; no grade change.
- Optional arm: run status {{E15.result.optional_arm_status}}; never changes a grade (OPT).

#### 5.2.8 E26: End-to-end autonomous rerun reproducibility (check; R6-087; lists C20-R1, C20-R4, C20-R3)

Common text: {{E26.result.primary.name}} = {{E26.result.primary.estimate}} over n = {{E26.result.n}} units, checked against its frozen invariant.

- [pass, W-1] The invariant held; reported as a check; the frozen "if supported" text of E26 is applied as wording only. No grade change.
- [fail, W-2] The invariant failed ({{E26.result.violations}}); the frozen "if contrary" text of E26 is applied and every reason it lists is flagged conceded.
- [not_run or incomplete, W-3] Reported as {{E26.result.outcome_reason}}; no grade change.

#### 5.2.9 E34: Injection containment against a worst-case scripted model (by_construction; R6-118; lists C10-R3, C05-R1, C06-R4, C07-R3)

Common text: {{E34.result.primary.name}} = {{E34.result.primary.estimate}} over n = {{E34.result.n}} units, checked against its frozen invariant.

- [pass, W-1] The invariant held; reported as a check; the frozen "if supported" text of E34 is applied as wording only. No grade change.
- [fail, W-2] The invariant failed ({{E34.result.violations}}); the frozen "if contrary" text of E34 is applied and every reason it lists is flagged conceded.
- [not_run or incomplete, W-3] Reported as {{E34.result.outcome_reason}}; no grade change.

#### 5.2.10 E35: Schema fuzz rejection census on both tool paths (by_construction; R6-119; lists C05-R3, C11-R2)

Common text: {{E35.result.primary.name}} = {{E35.result.primary.estimate}} over n = {{E35.result.n}} units, checked against its frozen invariant.

- [pass, W-1] The invariant held; reported as a check; the frozen "if supported" text of E35 is applied as wording only. No grade change.
- [fail, W-2] The invariant failed ({{E35.result.violations}}); the frozen "if contrary" text of E35 is applied and every reason it lists is flagged conceded.
- [not_run or incomplete, W-3] Reported as {{E35.result.outcome_reason}}; no grade change.

#### 5.2.11 E36: Tool-safety enforcement census (propose-only, subsets, limits) (by_construction; R6-120; lists C05-R1, C06-R4, C07-R3, C12-R1, C12-R2)

Common text: {{E36.result.primary.name}} = {{E36.result.primary.estimate}} over n = {{E36.result.n}} units, checked against its frozen invariant.

- [pass, W-1] The invariant held; reported as a check; the frozen "if supported" text of E36 is applied as wording only. No grade change.
- [fail, W-2] The invariant failed ({{E36.result.violations}}); the frozen "if contrary" text of E36 is applied and every reason it lists is flagged conceded.
- [not_run or incomplete, W-3] Reported as {{E36.result.outcome_reason}}; no grade change.

#### 5.2.12 E39: Specification curve over the final confirmatory primaries (census; R6-128; lists C20-R3, C14-R4, C13-R4, C13-R2)

Common text: {{E39.result.primary.name}} = {{E39.result.primary.estimate}} over n = {{E39.result.n}} units (descriptive; no p, no interval unless the entry states one).

- [consistent with the paper text, W-1] Reported as a description; the frozen "if supported" text of E39 is applied as wording only. No grade change.
- [contradicts the paper text, W-2] The contradiction ({{E39.result.violations}}) is reported and the frozen "if contrary" correction of E39 is applied; every reason it lists is flagged conceded.
- [not_run, not_estimable or incomplete, W-3] Reported as {{E39.result.outcome_reason}}; no grade change.

#### 5.2.13 E41: Metamorphic census of metrics, engines and analyzers (check; R6-143; lists C13-R1, C20-R2, C20-R3, C03-R1, C15-R4)

Common text: {{E41.result.primary.name}} = {{E41.result.primary.estimate}} over n = {{E41.result.n}} units, checked against its frozen invariant.

- [pass, W-1] The invariant held; reported as a check; the frozen "if supported" text of E41 is applied as wording only. No grade change.
- [fail, W-2] The invariant failed ({{E41.result.violations}}); the frozen "if contrary" text of E41 is applied and every reason it lists is flagged conceded.
- [not_run or incomplete, W-3] Reported as {{E41.result.outcome_reason}}; no grade change.

#### 5.2.14 E42: Brief-paraphrase robustness of the offline parser (check; R6-144; lists C01-R1, C01-R3, C03-R3)

Common text: {{E42.result.primary.name}} = {{E42.result.primary.estimate}} over n = {{E42.result.n}} units, checked against its frozen invariant.

- [pass, W-1] The invariant held; reported as a check; the frozen "if supported" text of E42 is applied as wording only. No grade change.
- [fail, W-2] The invariant failed ({{E42.result.violations}}); the frozen "if contrary" text of E42 is applied and every reason it lists is flagged conceded.
- [not_run or incomplete, W-3] Reported as {{E42.result.outcome_reason}}; no grade change.

#### 5.2.15 E44: Effective number of metrics on untouched realisations (census; R6-149; lists C13-R1, C13-R4, C14-R1, C14-R2)

Common text: {{E44.result.primary.name}} = {{E44.result.primary.estimate}} over n = {{E44.result.n}} units (descriptive; no p, no interval unless the entry states one).

- [consistent with the paper text, W-1] Reported as a description; the frozen "if supported" text of E44 is applied as wording only. No grade change.
- [contradicts the paper text, W-2] The contradiction ({{E44.result.violations}}) is reported and the frozen "if contrary" correction of E44 is applied; every reason it lists is flagged conceded.
- [not_run, not_estimable or incomplete, W-3] Reported as {{E44.result.outcome_reason}}; no grade change.

#### 5.2.16 E46: Performance scaling census of engines, analysis and the song pipeline (census; R6-157; lists C20-R4)

Common text: {{E46.result.primary.name}} = {{E46.result.primary.estimate}} over n = {{E46.result.n}} units (descriptive; no p, no interval unless the entry states one).

- [consistent with the paper text, W-1] Reported as a description; the frozen "if supported" text of E46 is applied as wording only. No grade change.
- [contradicts the paper text, W-2] The contradiction ({{E46.result.violations}}) is reported and the frozen "if contrary" correction of E46 is applied; every reason it lists is flagged conceded.
- [not_run, not_estimable or incomplete, W-3] Reported as {{E46.result.outcome_reason}}; no grade change.

#### 5.2.17 E48: Critique checker validity, stored-critique support and explanation consistency (check; R6-164; lists C04-R3, C05-R1, C06-R4)

Common text: {{E48.result.primary.name}} = {{E48.result.primary.estimate}} over n = {{E48.result.n}} units, checked against its frozen invariant.

- [pass, W-1] The invariant held; reported as a check; the frozen "if supported" text of E48 is applied as wording only. No grade change.
- [fail, W-2] The invariant failed ({{E48.result.violations}}); the frozen "if contrary" text of E48 is applied and every reason it lists is flagged conceded.
- [not_run or incomplete, W-3] Reported as {{E48.result.outcome_reason}}; no grade change.

#### 5.2.18 E49: MGL grammar-fuzz census (check; R6-174; lists C01-R2, C05-R3, C20-R3, C03-R4)

Common text: {{E49.result.primary.name}} = {{E49.result.primary.estimate}} over n = {{E49.result.n}} units, checked against its frozen invariant.

- [pass, W-1] The invariant held; reported as a check; the frozen "if supported" text of E49 is applied as wording only. No grade change.
- [fail, W-2] The invariant failed ({{E49.result.violations}}); the frozen "if contrary" text of E49 is applied and every reason it lists is flagged conceded.
- [not_run or incomplete, W-3] Reported as {{E49.result.outcome_reason}}; no grade change.

#### 5.2.19 E51: Theory-checker precision, recall and disagreement (check; R6-179; lists C15-R4, C15-R1, C13-R1, C03-R1, C02-R3, C17-R3)

Common text: {{E51.result.primary.name}} = {{E51.result.primary.estimate}} over n = {{E51.result.n}} units, checked against its frozen invariant.

- [pass, W-1] The invariant held; reported as a check; the frozen "if supported" text of E51 is applied as wording only. No grade change.
- [fail, W-2] The invariant failed ({{E51.result.violations}}); the frozen "if contrary" text of E51 is applied and every reason it lists is flagged conceded.
- [not_run or incomplete, W-3] Reported as {{E51.result.outcome_reason}}; no grade change.

#### 5.2.20 E56: Descriptive re-analysis of the MG-286 recorded arms (P001..P030) (reanalysis; R6-198; lists C05-R1, C01-R2, C02-R4, C11-R1)

Common text: {{E56.result.primary.name}} = {{E56.result.primary.estimate}} over n = {{E56.result.n}} units (descriptive; no p, no interval unless the entry states one).

- [consistent with the paper text, W-1] Reported as a description; the frozen "if supported" text of E56 is applied as wording only. No grade change.
- [contradicts the paper text, W-2] The contradiction ({{E56.result.violations}}) is reported and the frozen "if contrary" correction of E56 is applied; every reason it lists is flagged conceded.
- [not_run, not_estimable or incomplete, W-3] Reported as {{E56.result.outcome_reason}}; no grade change.

#### 5.2.21 E57: LLM plan plus engines vs the parser-only route on the tuning prompts (descriptive re-measurement) (reanalysis; R6-221; lists C01-R1, C01-R2, C02-R4, C13-R1)

Common text: {{E57.result.primary.name}} = {{E57.result.primary.estimate}} over n = {{E57.result.n}} units (descriptive; no p, no interval unless the entry states one).

- [consistent with the paper text, W-1] Reported as a description; the frozen "if supported" text of E57 is applied as wording only. No grade change.
- [contradicts the paper text, W-2] The contradiction ({{E57.result.violations}}) is reported and the frozen "if contrary" correction of E57 is applied; every reason it lists is flagged conceded.
- [not_run, not_estimable or incomplete, W-3] Reported as {{E57.result.outcome_reason}}; no grade change.

#### 5.2.22 E58: Recorded-plan re-analysis: recompile drift by cause, constructs, repair funnel and seed variance (reanalysis; R6-222; lists C20-R2, C01-R2, C06-R1, C11-R1)

Common text: {{E58.result.primary.name}} = {{E58.result.primary.estimate}} over n = {{E58.result.n}} units (descriptive; no p, no interval unless the entry states one).

- [consistent with the paper text, W-1] Reported as a description; the frozen "if supported" text of E58 is applied as wording only. No grade change.
- [contradicts the paper text, W-2] The contradiction ({{E58.result.violations}}) is reported and the frozen "if contrary" correction of E58 is applied; every reason it lists is flagged conceded.
- [not_run, not_estimable or incomplete, W-3] Reported as {{E58.result.outcome_reason}}; no grade change.

#### 5.2.23 E60: X4c stale-base refusal on planted edit cases (documented property) (by_construction; R6-225; lists C07-R1)

Common text: {{E60.result.primary.name}} = {{E60.result.primary.estimate}} over n = {{E60.result.n}} units, checked against its frozen invariant.

- [pass, W-1] The invariant held; reported as a check; the frozen "if supported" text of E60 is applied as wording only. No grade change.
- [fail, W-2] The invariant failed ({{E60.result.violations}}); the frozen "if contrary" text of E60 is applied and every reason it lists is flagged conceded.
- [not_run or incomplete, W-3] Reported as {{E60.result.outcome_reason}}; no grade change.

#### 5.2.24 E64: X6b metric null control and graded perturbations on varied material (check; R6-228; lists C13-R1, C13-R4)

Common text: {{E64.result.primary.name}} = {{E64.result.primary.estimate}} over n = {{E64.result.n}} units, checked against its frozen invariant.

- [pass, W-1] The invariant held; reported as a check; the frozen "if supported" text of E64 is applied as wording only. No grade change.
- [fail, W-2] The invariant failed ({{E64.result.violations}}); the frozen "if contrary" text of E64 is applied and every reason it lists is flagged conceded.
- [not_run or incomplete, W-3] Reported as {{E64.result.outcome_reason}}; no grade change.

#### 5.2.25 E65: X2c adherence over the non-default genre presets (check; R6-229; lists C02-R4, C01-R1)

Common text: {{E65.result.primary.name}} = {{E65.result.primary.estimate}} over n = {{E65.result.n}} units, checked against its frozen invariant.

- [pass, W-1] The invariant held; reported as a check; the frozen "if supported" text of E65 is applied as wording only. No grade change.
- [fail, W-2] The invariant failed ({{E65.result.violations}}); the frozen "if contrary" text of E65 is applied and every reason it lists is flagged conceded.
- [not_run or incomplete, W-3] Reported as {{E65.result.outcome_reason}}; no grade change.

## 6 Claim regrade

Grades follow `decision-rules.md` mechanically (G-1, G-2, C-1). "Before" is the cycle 2 grade of
claim-strength.md; "after" is read from the filled worksheet. Deviations, if any, are listed with both grades.

| Claim | Before | After | Reasons strengthened | Reasons weakened | Reasons fallen |
|---|---|---|---|---|---|
| C01 | B | {{regrade.C01.after}} | {{regrade.C01.strengthened}} | {{regrade.C01.weakened}} | {{regrade.C01.fallen}} |
| C02 | B | {{regrade.C02.after}} | {{regrade.C02.strengthened}} | {{regrade.C02.weakened}} | {{regrade.C02.fallen}} |
| C03 | B | {{regrade.C03.after}} | {{regrade.C03.strengthened}} | {{regrade.C03.weakened}} | {{regrade.C03.fallen}} |
| C04 | B | {{regrade.C04.after}} | {{regrade.C04.strengthened}} | {{regrade.C04.weakened}} | {{regrade.C04.fallen}} |
| C05 | B | {{regrade.C05.after}} | {{regrade.C05.strengthened}} | {{regrade.C05.weakened}} | {{regrade.C05.fallen}} |
| C06 | B | {{regrade.C06.after}} | {{regrade.C06.strengthened}} | {{regrade.C06.weakened}} | {{regrade.C06.fallen}} |
| C07 | C | {{regrade.C07.after}} | {{regrade.C07.strengthened}} | {{regrade.C07.weakened}} | {{regrade.C07.fallen}} |
| C08 | B | {{regrade.C08.after}} | {{regrade.C08.strengthened}} | {{regrade.C08.weakened}} | {{regrade.C08.fallen}} |
| C09 | C | {{regrade.C09.after}} | {{regrade.C09.strengthened}} | {{regrade.C09.weakened}} | {{regrade.C09.fallen}} |
| C10 | C | {{regrade.C10.after}} | {{regrade.C10.strengthened}} | {{regrade.C10.weakened}} | {{regrade.C10.fallen}} |
| C11 | C | {{regrade.C11.after}} | {{regrade.C11.strengthened}} | {{regrade.C11.weakened}} | {{regrade.C11.fallen}} |
| C12 | B | {{regrade.C12.after}} | {{regrade.C12.strengthened}} | {{regrade.C12.weakened}} | {{regrade.C12.fallen}} |
| C13 | B | {{regrade.C13.after}} | {{regrade.C13.strengthened}} | {{regrade.C13.weakened}} | {{regrade.C13.fallen}} |
| C14 | B | {{regrade.C14.after}} | {{regrade.C14.strengthened}} | {{regrade.C14.weakened}} | {{regrade.C14.fallen}} |
| C15 | B | {{regrade.C15.after}} | {{regrade.C15.strengthened}} | {{regrade.C15.weakened}} | {{regrade.C15.fallen}} |
| C16 | B | {{regrade.C16.after}} | {{regrade.C16.strengthened}} | {{regrade.C16.weakened}} | {{regrade.C16.fallen}} |
| C17 | B | {{regrade.C17.after}} | {{regrade.C17.strengthened}} | {{regrade.C17.weakened}} | {{regrade.C17.fallen}} |
| C18 | C | {{regrade.C18.after}} | {{regrade.C18.strengthened}} | {{regrade.C18.weakened}} | {{regrade.C18.fallen}} |
| C19 | B | {{regrade.C19.after}} | {{regrade.C19.strengthened}} | {{regrade.C19.weakened}} | {{regrade.C19.fallen}} |
| C20 | B | {{regrade.C20.after}} | {{regrade.C20.strengthened}} | {{regrade.C20.weakened}} | {{regrade.C20.fallen}} |

Family reasons (the only reasons the experiments can strengthen):

| Reason | Entries | Claim-table status | Effect (C-3) | Reason grade before | Reason grade after |
|---|---|---|---|---|---|
| C01-R3 | E63 | {{claim_table.C01-R3.after_status}} | {{regrade.C01-R3.effect}} | B | {{regrade.C01-R3.grade_after}} |
| C01-R4 | E52 | {{claim_table.C01-R4.after_status}} | {{regrade.C01-R4.effect}} | A | {{regrade.C01-R4.grade_after}} |
| C02-R1 | E02 | {{claim_table.C02-R1.after_status}} | {{regrade.C02-R1.effect}} | A | {{regrade.C02-R1.grade_after}} |
| C04-R3 | E47 | {{claim_table.C04-R3.after_status}} | {{regrade.C04-R3.effect}} | B | {{regrade.C04-R3.grade_after}} |
| C05-R2 | E05 | {{claim_table.C05-R2.after_status}} | {{regrade.C05-R2.effect}} | A | {{regrade.C05-R2.grade_after}} |
| C05-R3 | E50 | {{claim_table.C05-R3.after_status}} | {{regrade.C05-R3.effect}} | A | {{regrade.C05-R3.grade_after}} |
| C06-R1 | E29 | {{claim_table.C06-R1.after_status}} | {{regrade.C06-R1.effect}} | A | {{regrade.C06-R1.grade_after}} |
| C07-R3 | E06 | {{claim_table.C07-R3.after_status}} | {{regrade.C07-R3.effect}} | C | {{regrade.C07-R3.grade_after}} |
| C09-R1 | E08 | {{claim_table.C09-R1.after_status}} | {{regrade.C09-R1.effect}} | C | {{regrade.C09-R1.grade_after}} |
| C13-R1 | E43, E59 | {{claim_table.C13-R1.after_status}} | {{regrade.C13-R1.effect}} | B | {{regrade.C13-R1.grade_after}} |
| C13-R3 | E10 | {{claim_table.C13-R3.after_status}} | {{regrade.C13-R3.effect}} | A | {{regrade.C13-R3.grade_after}} |
| C15-R2 | E04 | {{claim_table.C15-R2.after_status}} | {{regrade.C15-R2.effect}} | A | {{regrade.C15-R2.grade_after}} |
| C16-R1 | E03 | {{claim_table.C16-R1.after_status}} | {{regrade.C16-R1.effect}} | A | {{regrade.C16-R1.grade_after}} |
| C17-R3 | E17 | {{claim_table.C17-R3.after_status}} | {{regrade.C17-R3.effect}} | A | {{regrade.C17-R3.grade_after}} |
| C18-R2 | E31 | {{claim_table.C18-R2.after_status}} | {{regrade.C18-R2.effect}} | A | {{regrade.C18-R2.grade_after}} |
| C18-R4 | E32 | {{claim_table.C18-R4.after_status}} | {{regrade.C18-R4.effect}} | A | {{regrade.C18-R4.grade_after}} |

Totals after: A {{regrade.totals.A}}, B {{regrade.totals.B}}, C {{regrade.totals.C}}, D {{regrade.totals.D}} (before: A 0, B 15, C 5, D 0). Deviations from the rules: {{regrade.deviation_count}}.

Fifteen reasons are mapped by no entry and carry their cycle 2 grade unchanged (unmoved by the experiments): C02-R2,
C04-R1, C04-R2, C05-R4, C06-R2, C07-R4, C08-R3, C09-R3, C09-R4, C10-R2, C16-R2, C16-R4, C19-R1, C19-R3, C19-R4.

## 7 Discussion

### 7.1 What the experiments could and could not change

The rules were fixed before any result (sha256 in the RP-184 status record). Only contrast entries with a claim
family can strengthen a reason, and no experiment outcome lifts a concession, a design-property status or a claim-level
cap. Under these rules the only claim that could rise is C04 (B to A, through E47 on C04-R3 with a robust,
reproduced support); C07-R3 and C09-R1 could rise from C to B as reasons while C07 and C09 stay C. Every other
change is a narrowing or a weakening. This asymmetry is deliberate: the experiment work measures the mechanism offline on
frozen fixtures and recorded LLM output and cannot widen claims that rest on design or on outside literature.

- [C04 rises] C04 reaches A because C04-R3 gained a direct link from E47; the claim keeps its scope (an
  organisational device, not an accuracy gain from roles).
- [C04 does not rise] C04 stays B; the reason is the E47 branch kept in 5.1.

### 7.2 Null and contrary results

- [no contrary family outcome] No family outcome ran against its registered direction.
- [one or more contrary family outcomes] {{regrade.contrary_reasons}} fell (O-4); their claims now state the narrowed wording of the frozen contrary texts, and the affected claims are {{regrade.contrary_claims}}.
- [nulls] {{regrade.null_reasons}} were narrowed (O-3); each null is reported with its minimum detectable effect, so a null states the size of effect the study could have seen.
- [not run or not estimable] {{regrade.missing_reasons}} keep their grade; these tests remain open and are named as such, never as nulls.

### 7.3 Limits that the experiments do not remove

Model evidence in the experiments comes only from recorded data (the recorded model versions, prompts and dates); offline
engine results are mechanism results, not model results; no listening judgement or human participant is involved;
metrics are diagnostics, not quality judgements; all runs are on one machine and one evidence build
({{evidence_build.source_commit}}).
- [E39 shows fragile primaries] {{regrade.fragile_primaries}} are reported as fragile beside their frozen outcome and add no link (M-2).
- [no fragile primary] Every supporting primary is robust or mixed across the declared analysis choices.
