# Do the code places in the papers show what the sentence says?

RP-735. Group R103, 2026-12-23. The commit that adds this section was made before any place was read.

## Plan (fixed before the results)

1. `small-remainders-1223/code_lines.py` is run from the top folder of the repository on the manuscript and the technical report.
   Every place it marks "look" is read: the lines at the commit the text names, and the sentence of the paper.
2. **Commit.** The one the sentence, row or section names; without one, the pin `f30c9b8d` for the system and X1 to X8, and
   `3190b5597` for RC1. For scripts of the experiments, the commit the section names. Main is not used to judge.
3. **Verdicts.** *Confirmed*: the lines show what the sentence says, or stand at most 5 lines away from it. *Wrong line*: the
   thing is true, but stands elsewhere; the right line is given. *Wrong statement*: the code shows something else. *Cannot
   tell*: what was read does not settle it.
4. `paper-code-statements.md` is compared first. A place it already corrected or read is marked as such, and is opened again
   only for the line number.
5. **Sample.** 10 of the places marked "ok" are drawn with Python's `random.Random(1223).sample` from the list in paper order
   (manuscript, then report). If two or more fail, all "ok" places are read. "Fail" is any verdict other than confirmed.
6. **Method check.** Ten statements on a scratch copy, three made wrong by a script that also shuffles them. The key goes to a
   file that is opened only after the ten verdicts are written down. The same person plants and judges, so this is a weak check.
7. Corrections are proposed as pairs, tried on scratch copies. Papers are not edited.

## Result in short

All of this was read, not run, except where "ran" is written. "T" is `technical-report.md`, "M" is `manuscript.md`.

- **The 70 places a reader was asked for: 67 confirmed, 2 wrong lines, 1 wrong statement, 0 "cannot tell".** Three of the 67
  (`integrate.py`) are right only in the version of the frozen build, and the text does not name it. Three others are a few lines
  off at an edge.
- **Sample of the 50 "confirmed by a name": 9 of 10 hold, 1 fails** (`analysis.h:34`). The rule for reading all 50 (two failures)
  was not met. I read the other 40 as well, which the plan did not ask for: all 40 hold.
- **One more wrong sentence** was found beside a right place (T449, on resending after a rate limit).
- No measured number changes. Ten pairs are proposed below.

## What is wrong

Commit: the pin `f30c9b8d`, unless named.

| No. | Where | What the paper says | What the code shows | Kind |
|---|---|---|---|---|
| P1 | T377, `analysis.h:34` (in the sample); same words in Figure 2, M569 | Unknown values are "never scored as zero" | Line 34 is a comment that states this as a rule. The composite follows it and leaves unknown values out (`analysis.cpp:625`). The diversity search does not: there an unknown metric counts as 0, as T511-512 says since today | wrong statement |
| P2 | T2371, `full_song_workflow.cpp:431` | `DurableCritiqueLoop::run` "is called only from" there | In the product, yes. A test also calls it directly (`tests/core_standalone/durable_critique_check.cpp:219`, `:227`, `:234`) | wrong statement |
| P3 | T2766, `ranking.cpp:1` | Place of the Pareto ranking; the table promises "the entry function or the guarding check" (T2745) | Line 1 is the comment at the head of the file. The function `rankCandidates` starts at `:57` | wrong line |
| P4 | T2771, `diversity.cpp:32` | Place of the diversity fingerprints | Line 32 is a helper that compares two fingerprints. `invariantFingerprint` starts at `:45` | wrong line |
| P5 | T449 (beside `ai.cpp:266`) | Automatic resend "does not follow a rate-limit refusal" | The provider layer does not (`provider_factory.cpp:185`). But Generate > Compose with a local model asks again after any failure (`ai.cpp:260-266`, called with 2 attempts at `mainwindow.cpp:1412`), and nothing there makes an exception for a rate limit (inferred from the code; not tried) | wrong statement, not one of the 70 |
| P6 | T2157, T2158, T2166, `integrate.py:364`, `:482`, `:364` (and T2156, `:278-284`, `:346-349`) | The counting rule of the literature links | Right at `3190b5597` and in the version of 2026-12-07, which was current when the text was written. The file does not exist at the pin, and in today's file the same rules stand at 283-289, 399-402, 417 and 541. The text names no commit | right, build not named |

The manuscript says of resending only that an *uncertain* request is not resent, with Compose as the one exception (M360-362). That
holds.

## All 70 places

| Paper lines | Places | Verdict |
|---|---|---|
| M370, M1828, M1829, T1942 | `role.cpp:400` (three times), `theorist.cpp:444-462` (twice), `specialist_util.cpp:162-164` | confirmed |
| M781, T373, T1206 | `llm_song_plan.cpp:161-165` (three times) | confirmed: codes and places only |
| T370 | `plan_editing.h:35`, `plan_editing.cpp:438-439`, `ai.cpp:347-354` | confirmed |
| T371 | `ai_connection.cpp:350-352`, `llm_song_plan.h:50`, `llm_song_plan.cpp:344-356` | confirmed |
| T373 | `exit_codes.cpp:8-16`, `llm_song_plan.cpp:376-380` | confirmed; the numbers 4 and 5 themselves are in `exit_codes.h:12` |
| T375 | `time.h:13`, `mgl_cli.cpp:294-299`, `ws_cli.cpp:34` | confirmed |
| T376 | `smf.h:27-31` | confirmed |
| T378 | `x8_run.py:62-65`, `:95`, `:41-44` at `f35e7e9c5` | confirmed |
| T451 | `keyfile.cpp:373-392`, `provider_factory.cpp:258`, `mainwindow.cpp:1344` | confirmed; the second is at `:257` |
| T452 | `ai.cpp:266` | confirmed; see P5 for the sentence before it |
| T454 | `retry_policy.cpp:60-76` | confirmed; the unresolved host name is at `:54-59` |
| T469, T470 | `provider.cpp:184-187`, `claude_connect.cpp:175`, `model_parameters.cpp:94-123` | confirmed |
| T479 | `role_tools.cpp:14-28` | confirmed |
| T509 | `ranking.cpp:142-157` | confirmed; 5 and 0.05 are the defaults in `ranking.h:42-43` |
| T512 | `analysis.cpp:107`, `diversity_search.cpp:187` | confirmed |
| T899, T900 | `stats.py:30-53`, `:56-63` | confirmed (the file has one version) |
| T901, T909, T910 | `x12_analyze.py:68-69`, `:53-67`, `:70-73` | confirmed (one version) |
| T1359, T1360 | `revision_specialist.cpp:192-214`, `localization.cpp:136-147` | confirmed |
| T1597 | `posthoc_genre.py:22-39` | confirmed (one version) |
| T1947-1949 | `role.cpp:265-276`, `coordinator.cpp:312-321`, `:518-535` at `3190b5597` | confirmed |
| T2157, T2158, T2166 | `integrate.py:364`, `:482`, `:364` | confirmed at `3190b5597`, build not named (P6) |
| T2371 | `coordinator.cpp:629-646`, `real_validation.cpp:1446` | confirmed |
| T2371 | `full_song_workflow.cpp:431` | wrong statement (P2) |
| T2751, T2769 | `full_song_workflow.cpp:287` (twice) | confirmed; the 8 bars are in `full_song_workflow.h:38` |
| T2753, T2755 | `patch.cpp:95`, `role.cpp:92`, `coordinator.cpp:29-36` | confirmed |
| T2756, T2758 | `tool_registry.cpp:263`, `durable_critique.cpp:222` | confirmed |
| T2760 | `decompiler.cpp:136`, `package.cpp:189` | confirmed |
| T2762 | `netpolicy.cpp:122` | confirmed: start of the check for remote hosts; the function starts at `:92` |
| T2764 | `budget.cpp:237`, `provider_budget.cpp:195`, `real_validation.cpp:115` | confirmed; `preflight` starts at `:232` |
| T2766 | `ranking.cpp:1` | wrong line (P3) |
| T2771 | `analysis.cpp:530-565` | confirmed |
| T2771 | `diversity.cpp:32` | wrong line (P4) |
| T2772 | `package.cpp:456` | confirmed: the comparison and its message; the function starts at `:440` |

**Compared with `paper-code-statements.md`.** Seven of these numbers come from its corrections of today (`theorist.cpp:444-462` twice,
`role_tools.cpp:14-28`, `analysis.cpp:107`, `diversity_search.cpp:187`, `durable_critique.cpp:222`, `real_validation.cpp:115`). I opened
the lines again; all seven are right. P1 and P2 are statements that page did not list; its first list (`runs-53/checked.tsv`) was
no longer there to compare.

## The 50 places "confirmed by a name"

Drawn (ran): `analysis.cpp:86`, `semantic.cpp:403`, `main.cpp:187`, `main.cpp:189`, `model_parameters.cpp:242-246`, `analysis.h:34`,
`ast.h:238-254`, `score.h:115`, `x12_run.py:52`, `compiler.h:30-35`. Only `analysis.h:34` fails. In the other 40 the lines show what
the sentence says; `integrate.py:278-284` has the missing build name of P6, and `transaction.cpp:92` is the comment 3 lines above
the function.

## Method check

Ran: a script chose three of ten short statements, put in their wrong form, shuffled all ten and wrote the key to a file. I wrote
down "wrong: 6, 7, 10" and then opened the key: **3 of 3 wrong ones found, 7 of 7 right ones accepted.** This is a weak check. I had
written both forms of every statement myself, the wrong forms were plain, and the lines were short.

## The checking script

- `code_lines.py` calls every place WRONG when it is started in a subfolder, because `git ls-tree` then lists that folder only (ran,
  in `docs/lab`: 120 of 120). Proposed: add `"--full-tree"` to the `ls-tree` call, or say "from the top folder" in its header.
- It does not see a second place written without a file name. I found 10 such code places (`plan_editing.h` 45-54, `provider.h`
  104-117, `llm_song_plan.h` 63-68, `ws_cli.cpp` 976, `decompiler.cpp` 382 and 470, `integrate.py` 346-349, `retry_policy.cpp` 94,
  `role.cpp` 260, `service.cpp` 508) and read them: all hold.
- "ok" means that a word is near. It passed the one wrong statement of the sample because `unknown` stands on the cited line.

## Pairs for the papers

**1. P1, report, `technical-report.md`**

```text
OLD: Unknown values are flagged and never scored as zero (`analysis.h:34`).
NEW: Unknown values are flagged and left out of the composite score (`analysis.cpp:625`); the header says never to score them as zero (`analysis.h:34`), but the diversity search counts them as 0 (Section 2.7).
```

**2. P1, Figure 2, `manuscript.md`**

```text
OLD: "unknown" flag (never scored as zero)   [metric x perturbation]
NEW: "unknown" flag (not in the composite)   [metric x perturbation]
```

**3. P2, `technical-report.md`**

```text
OLD: DurableCritiqueLoop::run is called only from full_song_workflow.cpp:431
NEW: in the product DurableCritiqueLoop::run is called only from full_song_workflow.cpp:431
```

**4. P3, `technical-report.md`**

```text
OLD: `src/analysis/ranking.cpp:1`;
NEW: `src/analysis/ranking.cpp:57`;
```

**5. P4, `technical-report.md`**

```text
OLD: `src/analysis/diversity.cpp:32`
NEW: `src/analysis/diversity.cpp:45`
```

**6. P5, `technical-report.md`**

```text
OLD: On the shipped paths, automatic resend after a provider failure does not follow a rate-limit refusal (the studio sets those retries to 0), but it happens in two other cases.
NEW: On the shipped paths, the provider layer does not resend after a rate-limit refusal (the studio sets those retries to 0), but an automatic resend happens in two cases.
```

**7. P5, `technical-report.md`**

```text
OLD: after any failed call, a timeout included (
NEW: after any failed call, with no exception for a timeout or a rate limit (
```

**8. P6, `technical-report.md`**

```text
OLD: register, not of the works cited in this report.
NEW: register, not of the works cited in this report. Line numbers of `integrate.py` are those at 3190b5597.
```

**9. Exact line, `technical-report.md`**

```text
OLD: `src/qt/provider_factory.cpp:258`
NEW: `src/qt/provider_factory.cpp:257`
```

**10. Exact lines, `technical-report.md`**

```text
OLD: (`src/workspace/retry_policy.cpp:60-76`,
NEW: (`src/workspace/retry_policy.cpp:54-76`,
```

None of these sentences stands under "Consequences fixed before the runs".

## Second reading by the research lead (2026-12-23, 09:10 EST)

All 10 pairs are applied. I read the code at f30c9b8d for pairs 1 to 5, 9 and 10 (unknown values are left out of the composite; a test calls `DurableCritiqueLoop::run`; the four corrected lines). Pairs 6 to 8 rest on the helper's reading. That a local model is asked again after a rate limit is inferred from code, not tried.
