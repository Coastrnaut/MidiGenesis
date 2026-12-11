# T-crit C: measurements quarantined in the CLI pairs (c1/c2 and the paired design)

Written 2026-12-11 (EST) by a read-only research agent. This list implements paired-rerun-protocol-v5.md §9. A
measurement listed here is reported, if at all, only with its quarantine tag until its release condition is met.
Sources: `truncation.md` (A) and `dminor-fsharp.md` (B) in this folder.

Status of A and B: both are written (2026-12-11). Each item below is **quarantined until** its release condition is
done, not merely until A and B exist. A and B found specific defects that each item must absorb first.

## Q-A: measurements that depend on truncation (Task A)

| # | Measurement | Where | Why it depends on A | Release condition |
|---|---|---|---|---|
| A1 | `max_tokens` column and "max_tokens cells [rows]" | paired/cell-inventory.tsv, paired/line-table.md | Undercounts 3 rows / 3 cells: T1 `claude-tools\|P019\|s2`, T1b-L5 `claude-tools\|P023\|s4`, P42@6 `claude-tools\|P010\|s42`. Each is an ok=true result at 8,192/8,192 that the checkpoint records as `failed` `response.tool_input` (truncation.md §2). Total 1,518 -> 1,521. | Inventory and line table corrected from truncation-join.tsv. |
| A2 | `difficult` flag, failure-enriched weights, `inclusion_probability` | paired/sample-rule.md §2, §5, §7.5; sample-80-failure.tsv | `difficult` includes `max_tokens` > 0. The 3 missed cells are already `failed`, so no flag changes. Confirm this after A1 before the failure-enriched sample runs. | A1 done and a check that no `difficult` value changed. |
| A3 | `failure_stage` and `other_first_event` | paired/offline-extract.tsv, sample-rule.md §8 | The mapping sends `response.truncated` and aisong plan `provider_failed` to "plan". It does not see truncation behind `response.tool_input` (all 1,126 role runs with that label, and the 3 bench cells of A1), behind `provider.max_tokens`, or behind "no MGL document found" (RR-4 P010 s30). §8 says aisong role-level request indexes are not archived; truncation-join.tsv now gives an inferred index (role, call number). | Re-derive these two columns with a truncation flag per cell from truncation-join.tsv. |
| A4 | Outcome class and "finished or not" of the API side, for cells whose failure is a truncation | protocol v5 §10, v1 §4; c1-report API comparator column | **Plan.** 130 of 130 truncated plan answers failed their song: O 15, P2 57, P1-a 25, M1c 7, M2 7, M3 9, M4 9, T2 1. **Bench.** 6 of 6 truncated requests ended a failed cell. The CLI cannot set max_tokens (`not-matched:max_tokens`), so a pair where the API side failed by truncation compares output limits, not backends. | Tag each such pair `api-failure:truncation`. Report those pairs apart from the backend comparison. |
| A5 | Metric deltas and "model-written" comparisons on aisong API songs with truncated role answers | protocol v5 §10 metric deltas; uniform-sample aisong strata | 318 of 670 kept aisong songs hold at least one truncated role answer. That role's model contribution (commentary, critic diff, proposal) was discarded and the role fell back to Offline without notice (register item 56, corrected 2026-12-11). Notes are compiled from the plan before any role runs and were not replaced. Affected: all kept songs on RR-3, RR-5, R-6, RP031 arms c/c2 and the M lines; 28/29 on R-3, 32/49 on R-4, 15/23 on T2, 2/93 on P2. | **Released 2026-12-11 for note-level metrics** (score metrics computed from the exported notes), per the lead's code trace. **Still quarantined:** role and critique measures (role commentary, critic diffs, proposals accepted, "all roles model-written"). Those keep the per-pair flag `api-roles-truncated:<n>` and are reported separately, never as model vs model. |
| A6 | Loop-limit and tool-error counts on the API side | protocol v5 §6, §10 (tool calls, tool errors and loop limits); line-table "Loop-limit" | 139 aisong role runs carry both `tool.loop_limit` and `response.tool_input` with a truncated call. In 6 runs a truncation came before a `tool.loop_limit`. | Count tool-loop failures with and without a truncated call, and name the split. |
| A7 | Stop reasons per pair | protocol v1 §4, v5 §6 stop stage | The API side's stop_reason mix is set by the role limit (T2: 25.5% at 400 vs 1.4% at 1,500) and by the arm (R-4 C-high 22.3% vs C-low 0.5% of role calls). It is not a backend trait. | Report only with the line's limit and arm. Never pool across limits. |
| A8 | Truncation counts quoted from records | closeouts, register item 10, RP-031 report | Two definitions are in use. The closeouts count all `stop_reason` max_tokens rows (1,521 here). Item 10 and the RP-031 ruling count only ok=false `response.truncated` rows (225 here). | Every paired table names its definition. P1-a and P1-b never pooled. |
| A9 | Loop-ablation subset success/failure split | paired/ablation-subset.tsv (sample-rule.md §7.6) | Success and failure are taken from `status`. A failure caused by truncation stops at the output limit, not the loop budget the ablation varies. | Tag the subset's cells with the A4 flag and keep or replace them by a rule written before the run. |

## Q-B: measurements that depend on pitch-in-scale reading (Task B)

| # | Measurement | Why it depends on B | Release condition |
|---|---|---|---|
| B1 | `harmony.scale_alignment`, `harmony.chromaticism`, `song.melody_in_scale_time` (score metrics of the C1/C2 evaluate set; Q-e still open) | They count notes outside the declared key's scale. In the 5 CLI D-minor songs (c1 cells 3 and 4, c2 cells 4-6), 0 F# sound. All off-scale notes there are planned chord tones: C# in A/A7 bars and Eb in a planned Eb bar. The one exception is a leading-tone C#5 into the final D. These metrics score them the same as the E57 engine defect. | Report off-scale notes split by whether they are a tone of the bar's planned chord. Descriptive only, not an error rate. |
| B2 | Key reports and the E57 mode-miss count: `key_report.declared/stored/notes_only`, `mode_agrees`, `tonic_agrees` | The notes-only estimate (MG-736) picks D major on third-poor D-minor material (A0 P001, margin 0.066, FB-029). It also read D major on A1/A2 because of the engine defect. | Use only with a stated third-degree share. A mode disagreement is advisory, never a failure (b85 T13 ruling). |
| B3 | `tension.key_distance` and other measures keyed to the declared key | Same scale reading as B1. | As B1. |
| B4 | Any pitch metric on songs whose MGL uses the `ambient_texture` engine in a minor key or over minor chords, built before MG-1108 (`9c14817f0`) | That engine stacks a fixed major tenth: F# over D minor. All recorded API binaries predate the fix: frozen 3190b5597, reserve 8555d5e46, v2 65bcd68d7, p1 0a05f7f21, x38 6d4cc7969 and 17c4a82bd. The CLI's 69bdf1c16 copy has the fix. `ambient_texture` appears in 73 recorded run folders (grep of MidiGenesis-out, holdout pruned); no c1/c2 song uses it. | Same-binary pairs (protocol v5 §3) are not affected between their own sides. Comparisons of c1/c2 (69bdf1c16) with recorded API songs are cross-build: flag every pair whose API song uses `ambient_texture` in a minor context, and exclude it from pitch metrics or recompute both sides on one build. |

## Not quarantined

- MIDI sha256 on both sides, the CLI cost estimate, turns, requests and tool calls (subject to v5 §5 unit
  calibration). Completion of pairs whose API failure is not a truncation, and non-pitch metrics outside A5.
- C1 and C2 as written: they report completion, turns, time, estimate and MIDI size, and make no scale or truncation
  claim (c1-report.md:32, c2-report.md). The C1 comparator column (R-1 claude-tools seeds 2-4) failed by
  `tool.loop_limit` with 0 truncated rows (line-table R-1: 0 [0]), so it is unaffected.
