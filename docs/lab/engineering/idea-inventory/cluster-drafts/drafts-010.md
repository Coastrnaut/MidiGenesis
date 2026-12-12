# Cluster drafts 010 (E4): codex-wave-018/020/023/029 child-b rows

Drafts for the child-b rows of reader-receipts/claude-ledger-crosswalk-codex-018.tsv and -020.tsv (-023 and -029 have
none). Every source row is a record kept as `r pending (record; research RP id awaited)`; each draft is a separate
inference whose gap was verified in code on origin/main a83bbcbd9. No ids are allocated and there are no ledger edits;
the owner has decided nothing on any draft.

Grouping follows steer.md 11.7.97 item 2: rows share a draft only when the action, preconditions, artifact and
acceptance all match; a shared subsystem is only a label. Each AC row is one behaviour that can fail on its own, with a
planted wrong implementation that must fail. All rows run offline on synthetic fixtures and touch no holdout.

| draft | source row | kind | nearest item | AC rows |
|---|---|---|---|---|
| DRAFT-ROLE-RUN-CATALOG-OUTCOMES | codex-wave-018:12 | new id (MG-684 passed) | MG-684 (pass) | 2 |
| DRAFT-HYPERV-CLEAN-PREDICATE | codex-wave-018:15 | new id (MG-123, MG-299 passed) | MG-123, MG-299 (pass) | 3 |
| DRAFT-HYPERV-ZERO-ACK-VERDICT | codex-wave-018:15 | new id (MG-351 passed) | MG-351 (pass) | 3 |
| DRAFT-STUDIO-ALBUM-LINKS | codex-wave-018:43 | new id | MG-788, MG-1137, MG-1138, MG-1111 (pending) | 5 |
| DRAFT-EQUIV-COMPARE-REPORT | codex-wave-018:110 | new id (MG-907, MG-954 passed) | MG-907, MG-954 (pass) | 3 |
| DRAFT-EQUIV-RUN-INPUTS | codex-wave-018:111 | new id (MG-907, MG-954 passed) | MG-907, MG-954 (pass) | 1 |
| DRAFT-FULLSONG-CLI-STUDY-WINDOW-TEXT | codex-wave-020:87 | amendment to MG-1133 (pending) | MG-1133 (pending) | 4 |

## DRAFT-ROLE-RUN-CATALOG-OUTCOMES: the `studio role run` catalog outcomes list leaves out `failed`, which its own output schema allows
- Source: codex-wave-018:12, docs/lab/reference/cli/command-catalog.md:2325 (outcomes) vs 2408-2413 (schema enum).
- Verified gap (origin/main a83bbcbd9):
  - src/mcp/studio/studio_roles.cpp:302 has the output enum `["staged", "no_proposal", "would_run", "failed"]`.
  - src/mcp/studio/studio_roles.cpp:303 has the catalog outcomes `{"staged", "no_proposal", "would_run"}`.
  - src/mcp/studio/studio_roles.cpp:222-230 really sets `outcome = "failed"` on a failed tool loop, returned with a non-zero exit.
  - The outcomes list feeds src/cli/studio/studio_catalog.cpp:104-106 and 292-294.
  - No check compares the outcomes list with the enum: studio_catalog.cpp:193-194 only rejects empty entries, and tests/cli/studio/catalog/catalog_check.cpp:240 only checks the type.
- AC rows:
  - AC-1: the catalog line and the `outcomes` array for `studio role run` list every value the command can write to result.outcome, including `failed`. Alternatively, the generator states in the catalog that outcomes lists name exit-0 verdicts only, and `failed` is documented beside the non-zero exit codes. Planted failure that must fail: remove `failed` from the list while the code still writes it, and the catalog check fails.
  - AC-2: a catalog check compares, for every command, the declared outcomes with the output schema's `outcome` enum and fails on a value that is in one but not the other, unless the value is marked as non-zero-exit. Planted failure that must fail: add an enum value `bogus` to one command's schema without listing it, and the check fails.
- Nearest MG: MG-684 (pass, machine-readable command catalog). It cannot be amended, because it has passed (cycle-time rule 8: a change to a passed feature becomes a new MG id).

## DRAFT-HYPERV-CLEAN-PREDICATE: the clean-install PASS verdict ignores the Python and VC++ runtime checks it records
- Source: codex-wave-018:15, docs/lab/engineering/owner-tools/hyperv-clean-vm.ps1:18 (header promises no Python or VC++ redistributable), 405-406 (recorded), 446-448 (predicate).
- Verified gap (origin/main a83bbcbd9, same blob 842a44c9):
  - Lines 446-448 use zip hash, CLI exits, studio exits, qt_present, visual_studio_present and network_adapters.
  - The predicate does not use python_on_path (405) or vcredist_registered (406). installer_exit and app_errors (433-436) are recorded but also unused.
- AC rows:
  - AC-1: a guest with a non-WindowsApps python.exe on PATH gives "clean install: FAIL". Planted failure that must fail: an install record with python_on_path=true and all else clean must not print PASS.
  - AC-2: a guest with the VC++ x64 runtime registry key present gives FAIL, or the run is marked not-clean, so an app-local runtime gap cannot hide. Planted failure that must fail: vcredist_registered=true with all else clean must not print PASS.
  - AC-3 (separate behaviour): a non-zero installer_exit, or a non-empty app_errors, gives FAIL. Planted failure that must fail: installer_exit=1 with all else clean must not print PASS.
- Nearest MG: MG-123 (pass, Windows deployment) and MG-299 (pass, packaging). Both have passed, so they are not amendable and this needs a new id. The predicate logic can be tested on a JSON record without Hyper-V, if it is factored out.

## DRAFT-HYPERV-ZERO-ACK-VERDICT: a power-cut cycle passes when no acknowledged save reached the host
- Source: codex-wave-018:15, hyperv-clean-vm.ps1:477 (wait loop ends on cutAfter ACKs, DONE or 300 s), 493 (reopen probe with 0 saves), 503 (missingAcks over host-seen ACKs only), 507 (history_exit recorded, unused), 509 (verdict).
- Verified gap (origin/main a83bbcbd9):
  - With zero ACKs and no DONE, missingAcks.Count is 0. If reopen, validate and new save all exit 0, the verdict is 'pass'.
  - tests/tools/workspace_powerloss_child.cpp:3 creates a new workspace on a 0-save run, so those exits can succeed on an empty workspace.
- AC rows:
  - AC-1: a cycle with acks_seen_by_host = 0 and helper_finished_before_cut = false is reported as inconclusive or FAIL, never pass. Planted failure that must fail: a stub helper that never prints ACK makes the cycle verdict not 'pass'.
  - AC-2 (separate behaviour): a non-zero history_exit makes the cycle FAIL, even when no ACK was seen. Planted failure that must fail: a history probe that exits 1 with zero ACKs must not give pass.
  - AC-3: the run summary counts only cycles with at least one tested ACK toward the durability claim. Planted failure that must fail: a run whose every cycle had zero ACKs must not report the durability check as passed.
- Nearest MG: MG-351 (pass, power-loss testing). It has passed, so it is not amendable and this needs a new id. It is kept separate from DRAFT-HYPERV-CLEAN-PREDICATE because the action, preconditions and acceptance differ.

## DRAFT-STUDIO-ALBUM-LINKS: add `studio album links`, cross-track all-voice motif links with a chance baseline

Source: codex-wave-018:43, docs/lab/research-review-audit/agents-1210b/b72-not-run-records.md:121-159 (line 124: E31 needs 216 album-links calls). Proposed new item; owner decision pending; no id allocated.

Verified gap (origin/main a83bbcbd9):
- src/cli/studio has album commands only for arc, duplicates, export, motifs, relations and sequence. There is no `links` subcommand.
- tools/evidence/entries/e31.cpp:35-37 (kBlocker): "the build has no cross-track link command (`studio album links`: R6-019 all-voice links between album tracks with the R6-099 chance baseline); proposed as a new product feature, see the MG-788 plan". e31.cpp:211 emits this blocker.
- No ledger entry or backlog row covers album links, motif link rate or the R6-099 baseline.

AC rows (each with a planted failure that must fail):
- AC-1: `studio album links --project P --json` on a fixture album returns an all-voice motif link rate for each track pair. Planted failure: on a fixture with a known motif shared by two tracks, a rate of 0 makes the test fail.
- AC-2: the R6-099 chance baseline is reported beside each observed rate. Planted failure: the test fails if the baseline is missing, or if it equals the observed rate on a shuffled control album.
- AC-3: a project with no album exits 7 with "without an album there is nothing to compare", like the sibling album commands. Planted failure: an exit code of 0 makes the test fail.
- AC-4: the command is registered in the studio catalog and returns the mg.studio.cli/1 envelope. Planted failure: an unregistered command makes the catalog test fail.
- AC-5: a new E31 entry version reads the command's output, and e31.cpp no longer emits kBlocker. Planted failure: the test fails if the kBlocker text still appears in the E31 plan output.

Nearest MG items:
- MG-788 (pending): runs E31 only.
- MG-1137 (pending): album-aware auto log.
- MG-1138 (pending): new E31 version, which needs this command.
- MG-1111 (pending): album revision.

None of these items can be amended to add a new CLI command.

## DRAFT-EQUIV-COMPARE-REPORT: `equiv compare` reports every difference, excludes by full path and names files absent on both sides

- Source: codex-wave-018:110, docs/lab/research-review-audit/trackA-commands-redteam.md:12-71 (B1 `--exclude` drops a name at every depth; M2 only the first difference per file), a record kept as r pending with this child.
- Verified gap (origin/main a83bbcbd9, `git show origin/main:tools/evidence/equiv_compare.cpp`):
  - :89 stores `fr.first` once per file; the output carries `first_difference` and counts only (:442-444).
  - :108 `if (excluded_.count(k))` inside the recursive walk drops an excluded key name at every depth, not one path.
  - :317 `if (!ha && !hb) return;` (and :421 `continue`) skips a file that is absent on both sides without a row.
- AC rows (each fails on its own planted defect):
  - AC-1: a fixture pair with two differing fields in one file lists both paths in the report. Planted failure that must fail: a comparer that keeps only the first difference.
  - AC-2: `--exclude $.mode` excludes the top-level `mode` only; a nested `mode` that differs is still reported. Planted failure that must fail: exclusion by key name at any depth (today's :108).
  - AC-3: an expected file that is absent on both sides is reported as absent-both, not silently skipped. Planted failure that must fail: a comparer that returns without a row (today's :317).
- Nearest MG: MG-907 and MG-954 (both pass, equivalence tooling). Both have passed, so a change is a new id (cycle-time rule 8).

## DRAFT-EQUIV-RUN-INPUTS: `equiv run --input` files reach the runner, or the command refuses them

- Source: codex-wave-018:111, docs/lab/research-review-audit/trackA-commands-redteam.md:146-236 (G1: `--input` is only checked and hashed, never passed to the runner), a record kept as r pending with this child.
- Verified gap (origin/main a83bbcbd9, `git show origin/main:tools/evidence/equiv_run.cpp`):
  - :101-102 read and refuse-check the `--input` list; :185-189 build the runner argv from fixed arguments, `--seeds` and `--runner-arg` only; :256-262 write each input's path and sha256 into run.json. The list never reaches the runner.
- AC rows:
  - AC-1: with `--input X`, the runner on both sides receives X (or a stated per-input flag) and run.json records the same sha256. Planted failure that must fail: a run whose runner never opens X still reports X in run.json (today's behaviour), and the test detects it with a runner stub that logs its argv.
  - (Alternative under the same row, owner choice) the command refuses `--input` with a named error until forwarding exists. Planted failure that must fail: exit 0 with an unused input.
- Kept apart from DRAFT-EQUIV-COMPARE-REPORT: different action (run vs compare), artifact (runner argv vs comparison report) and acceptance (steer.md 11.7.97).
- Nearest MG: MG-907 and MG-954 (pass); new id.

## DRAFT-FULLSONG-CLI-STUDY-WINDOW-TEXT: in fullsong study mode the CLI tool-use loop must send the brief's window text, not the fixed MG-060 trance text

Source: codex-wave-020:87, docs/lab/research-review-audit/agents-1210b/b87-study400-design-v4.md:274-292 (section 2.6: the shipped route's hard-coded "five-minute, seven-track progressive trance study in D minor at 128 BPM" text; study route item 2 "No reference notes or reference facts in any ... system text"), with E9 at line 970. Child of a record row (child_b=yes); no id allocated.

Verified gap (origin/main a83bbcbd9, `git show origin/main:tests/tools/real_validation.cpp`):
- :3002-3025 `windowSystemText(reference_, w)` always writes "an original five-minute, seven-track progressive trance study in D minor at 128 BPM" (:3012-3014), whatever the song.
- :3027-3080 MG-1133 study mode exists: `studyWindowSystemText(song, brief, w)` writes the brief's bars, track count, preset, key, tempo, meter and quotes the brief prompt; the API path uses it (:3112, :4217).
- :4618-4628 on `--backend cli` with the tool-use variant, the CLI tool-loop runner sets `req.system = windowSystemText(reference, w) + systemSuffix` (:4627) for every window, with no study check, so a study run (`--brief-file ...`, :4489-4527 builds `reference` from the brief) sends the fixed D-minor 128 BPM trance text instead of the brief's text. No refusal of `--backend cli` with a brief was found (:1985-2010 allows fullsong on cli).

AC rows (each fails on its own planted defect):
- AC-1: a mock CLI study run (`fullsong --backend cli --mock yes`, tool-use, brief in C major at 96 BPM, 4 tracks) records for every window a CLI-cell system text byte-equal to the API backend's first request for the same brief and window (`fullsongFirstRequest` with the study brief). Planted failure that must fail: today's :4627 override (text contains "progressive trance study in D minor at 128 BPM").
- AC-2: no system text of a study run on either backend (plan-only and tool-use) contains "D minor", "128 BPM", "seven-track" or "progressive trance" unless the brief itself states them. Planted failure that must fail: a study brief path that calls `windowSystemText` in any one window.
- AC-3: the reference (non-study) fullsong run keeps `windowSystemText` byte-identical on both backends (regression guard). Planted failure that must fail: routing a reference run through `studyWindowSystemText`.
- AC-4: the CLI study system text keeps the matched-sentence suffix (`kFullsongCheckShared`, and `kFullsongCheckToolsOnly` in T only) exactly as on the API backend. Planted failure that must fail: dropping or duplicating the suffix on the CLI path.

Nearest MG items: MG-1133 (pending, FS-B study inputs; acceptance "matched prompts are byte-identical to the aisong arm's for the same brief" on the mock adapter) is amendable: the defect is in its study window text on the CLI loop path, and its acceptance does not test the CLI backend. MG-1215..MG-1219 (pass, CLI backend) are recorded and test backend options, dry run, caps, resume and hash parity, not the window text; a change there would be a new id, not a reopen (cycle-time rule 8). Proposed route: `b proposed: amendment to MG-1133 (pending item); no id allocated (DRAFT-FULLSONG-CLI-STUDY-WINDOW-TEXT)`.
