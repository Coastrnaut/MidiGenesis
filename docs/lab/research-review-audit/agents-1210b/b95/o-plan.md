# B95 Protocol O analysis plan: frozen F vs optimised O, and the O-min pilot (exploratory)

Prepared 2026-12-10 by a research doc-only agent, outcome-blind: no file under C:/GIT/MidiGenesis-out was opened.
Labels: "optimised build v2 <sha>, MIDI lane exploratory comparison O; not RC1, not evidence of record"; the pilot:
"exploratory tools-off pilot on development briefs; not RC1, not confirmatory".

Sources: midi-frozen-vs-optimised-draft.md sha256 febea772db7773e2b74513e7fb69deaa048ae410841d01011144868ae2998ee9
(Protocol O §5, O1-O8); rulings-2026-12-10.md §47, §61, §62, §63, §64, §70, §73, §77 (by line range); b4 Part 0 (O-a..O-h)
and Part 4 (defaults marked **[b4 default, confirm §34]**; §34 not read here); b81 §2.7; code at 3190b5597
(real_validation.cpp cmdAiSong :2803-3225). Disclosure: protocol O's O1 states F's rc counts (seen there by research
before this plan); nothing below depends on them.

## 1. Arms, rows and pairs

| Arm | Build | Options beyond M3's logged command | Rows |
|---|---|---|---|
| F | frozen 3190b5597 bin-root, M3 as recorded (no new spend) | none | 40 = 20 briefs x seeds 4, 5 |
| O | v2 binary 65bcd68d7 (mg_qt_tests sha256 128b46a9…, §47) | `--role-tool-turns 32`, repairs 5, max tokens at v2's maximum | 40 |
| O-min | same binary (§47) | as O but `--role-tools off` (variant T0, §47) | 40 |

- Order file: 80 rows, 20 per seed x arm cell, data rows sha256 6411c6e3 (§61). O and O-min of one (brief, seed) run
  back to back; which goes first alternates as the order file says (O5 item 2).
- Two separate paired contrasts over (brief, seed): F vs O (registered primary, 40 pairs) and O vs O-min (pilot, 40
  pairs). Never a three-way test, never pooled.
- Briefs: the 20 of m-batch-briefs-v1 (file order), seed labels 4 and 5.

## 2. Input files and fields

aisong writes no cells.jsonl. The analysis therefore first builds one process extract per arm in a cells.jsonl shape
(`o-rows.jsonl`, `f-rows.jsonl`; schema in README.md), from these files:

| File | Use | Fields (class) |
|---|---|---|
| order file (6411c6e3) | row, arm, brief, seed, position | process |
| o-run.sh 480fd08e run log, one line per row | rc, start/end, S, W, C, S2, R, N_O, Cmax, key, other lane's line (§64) | process |
| O / O-min per-row `result.json` | `plan.status`, `plan.real_path`, `plan.failure_code`, `generation.provider_calls`, `generation.tool_calls`, `generation.tool_loops`, `generation.tool_loop_failures`, `wire.charged_usd_this_run` | process |
| same | `final.committed`, `final.song_kept`, `final.score_hash`, `final.metrics`, proposals | **outcome** (completion and guards) |
| per-row `wire.jsonl` (final folder) | truncated sends | process |
| `songs/index.csv` with sha256 | .mid present | outcome-bearing (completion), read in the analysis step |
| F: `midi/M3/` per-song result.json and M3-run.log per-brief lines (not the END line, O1) | rc and the same fields | as above |
| o-cmax.txt, O cap file, O-GO files, key-5 stream seed, main-ledger fence | process facts | process |

The extract holds keys, rc, the missing reason, billed USD and folder paths, plus `complete` filled only in the analysis
step. The structure checker reads it before `complete` is tabulated and prints no completion counts.

## 3. Registered estimand and method (§5, O1, O5-O7)

- **Primary (F vs O):** paired completion over the 40 brief-seed pairs; complete = aisong rc 0 with a committed song
  (completeness also requires `final.committed` true and an indexed .mid with sha256 **[b4 default O-d, confirm
  §34]**). O minus F, 90% paired Newcombe interval, method 10 as O7 defines it (Wilson limits without continuity
  correction; phi numerator max(eh - fg - n/2, 0) when eh > fg, eh - fg otherwise; phi 0 when a margin product is 0);
  method 8 beside it as sensitivity; script checked first against the §36 goldens, including (20,12,2,16) at 95%:
  method 10 0.056156 to 0.329207, method 8 0.061805 to 0.324162. Reported with the four cell counts.
- **Pilot (O vs O-min, T0):** paired completion, same method, labelled as above; tool calls, repairs, cost and guards
  descriptive.
- **Secondary (descriptive):** plan-refusal rate and provider max-tokens rate per arm (O1); repairs used per O song;
  guards: validator pass, form within the brief, lock violations 0, loop-limit and truncated counts, USD per song
  mean and max, wall time. No guard picks a winner; no metric is called quality.
- **O3 items 2-3** (metric profile, process per O song, F failures that O completed) and **O4/O8** (owner listening,
  counts only) are separate descriptive tables, never pooled with the primary.

## 4. Lane rules from the rulings

- **Binary (§47):** O and O-min use the single binary 65bcd68d7; O-min is T0 (`--role-tools off`). The a5e6992e2 copy
  is reference only. Every row's binary and manifest hash is checked before start (§61).
- **Cap priority (§61, §63):** before each O-min row, room - W(O-min) >= N_O x R, R = min(6.00, 1.5 x max(3.00, largest
  O charge S2 - S so far)). On failure the remaining O-min rows are skipped with reason "cap priority for O". Every
  send C <= min(S + W, S0 + 300). An unreadable S2 empties o-cmax.txt and closes O-min (fail-safe): those O-min rows
  are missing with the logged reason. Billed spend = S2 - S, a process field.
- **Parallel (§64):** O runs beside the frozen lines with its own run lock, key-5 only (keys 3-4 only after the
  marker, §61), the joint 800 credit gate and the Sat 22:30 EST stop; never in the quiet window. Contention is a
  disclosed limit, not a deviation; each row's log names the other lane's line.
- **laneproc (§73, §75):** ks.sh excludes the exact path `reserve-build/v2-tools-off-65bcd68d7/`; this is a guard
  fact for the frozen lanes, not an O deviation.
- **Run lock (§77 principle):** a lock collision is operational: retry when free, never a not_run or missing row.
- **Folders (§62 principle):** a resumed row is read from its final folder; copy folders are never added.

## 5. Truncated-role count columns (§70, b81 §2.7)

| Column | Source | Note |
|---|---|---|
| `trunc_sends_upper` | final per-row `wire.jsonl`: distinct `id` of `result` events with `stop_reason` in {max_tokens, length} or `failure_code == "response.truncated"` | upper bound on roles that fell back; includes plan requests |
| `trunc_roles_lower` | `generation.tool_loop_failures` entries ending `: response.truncated` or `: tool.truncated` | tool-loop roles only; context-window cases included |
| O-min (T0) lower bound | no tool loops under `--role-tools off` | write "n/a (no tool loops)", never 0 |
| F | same two sources on M3 folders | |

Wording in every table note: "includes offline fallback parts where roles were truncated" (§70.3). A row whose
`trunc_sends_upper` > 0 is not known to be fully model-written; no row is reclassified (§70.3).

## 6. Missing data and not-run handling

| Event | F | O / O-min |
|---|---|---|
| rc 0, committed, .mid indexed | complete | complete |
| rc 3 plan refused / provider max-tokens stop (O1) | not complete | not complete |
| transport failure after tokens **[b4 default O-b, confirm §34]** | not complete; sensitivity excludes pair | same |
| 0-token billing refusal | operational; pair out of primary, sensitivity F not complete **[b4 O-c]** | key switch, same cell rerun as attempt 2 (standing rule), the final attempt is the row |
| "cap priority for O" skip (§61) | n/a | O-min missing, reason logged; F vs O untouched |
| O-min closed by unreadable S2 (§63) | n/a | O-min missing, reason logged |
| lane-cap stop, 300.00 cap, Sat 22:30 | n/a | missing; complete pairs analysed; O pairs before O-min (O5 item 4) |
| run-lock block | n/a | operational, retry; never missing |
| charge > 6.00 | n/a | counts; pause until `O-GO-<brief>-s<seed>` |

Every intended pair is listed with its missing reason (O5 item 4).

## 7. Pre-analysis structure check

`python -I check_o.py --f f-rows.jsonl --o o-rows.jsonl`: 40 F rows, 80 O/O-min rows; 20 briefs x seeds {4, 5} per arm;
distinct (arm, brief, seed); each pair has O and O-min in opposite positions; ran rows have an integer rc and a folder
without `-copy`; missing rows have an allowed reason (never a lock reason) and no rc; O-min skips only with reasons
allowed for O-min. It prints no completion counts.

## 8. Result-table template (blank)

O-T1. F vs O, complete pairs

| | O complete | O not complete | Total |
|---|---|---|---|
| F complete | | | |
| F not complete | | | |
| Total | | | |

O - F: ___; 90% method 10 ( ___ , ___ ); method 8 ( ___ , ___ ); pairs ___; missing ___. Sensitivity rows: transport
exclusion ___; F billing cells ___.

O-T2. O vs O-min (T0, tools off): same shell; O - O-min ___; ( ___ , ___ ); pairs ___; O-min missing (cap priority
___, S2 close ___, other ___).

O-T3. Per arm (process)

| Arm | Rows | Ran | Missing (reasons) | Plan refused | Provider max-tokens | Repairs mean/max | Tool calls mean/max | Billed USD mean/max/sum | Wall time mean | trunc_sends_upper | trunc_roles_lower |
|---|---|---|---|---|---|---|---|---|---|---|---|
| F | 40 | | | | | | | (M3, not new) | | | |
| O | 40 | | | | | | | | | | |
| O-min | 40 | | | | | | | | | | n/a (no tool loops) |

O-T4. Missing pairs: brief, seed, arm, reason.

O-T5. Guards (validator pass, form within brief, lock violations, loop_limit) per arm, counts.

O-T6. F failures completed by O: brief, seed, F failure code, O setting the record shows (plan tokens > 8192, repair n,
turns).

O-T7. Metric profile (after O ends): metric id, pairs, median paired O - F; header gives the number of metrics looked at.

O-T8. Order position (pilot): completion by first vs second within pair.

O-T9. Listening (O4/O8): pairs played, O preferred, F preferred, none; first ten / second ten; LU flags; part B.

Process facts to list: o-wrap 56c45c59, o-run 22a94a2c -> 480fd08e, o-test 7ba2a832, order 6411c6e3, protocol
febea772 (§63); S0 and spend vs 300.00; R, N_O and Cmax per O-min check; keys used; credit gate lines; O-GO files;
other lane's line per row (§64); the §73 laneproc exclusion.
