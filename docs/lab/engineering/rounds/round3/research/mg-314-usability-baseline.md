# MG-314 research note: usability baseline

Sources: S430..S434. The full records are in [register/sources.jsonl](../../../../../../tools/repo_check/data/research/register/sources.jsonl) and the
[source register](../../../../../../tools/repo_check/data/research/source-register.md). The baseline itself is
[usability-baseline.md](../../../../../../tests/resources/generated/engineering/rounds/round3/ux/usability-baseline.md). It is an automated measurement, not user research.

| Source | Section | Paraphrase | Design hypothesis | Alternative considered | Test |
|---|---|---|---|---|---|
| S430 Card, Moran and Newell (1980), "The Keystroke-Level Model for User Performance Time with Interactive Systems", CACM 23(7) | Abstract; Section 1 | Expert, error-free task time can be predicted by counting keystrokes and other low-level operations, adding mental preparation and system response. Across 10 systems the prediction error was about 21% for single tasks. | A labelled model prediction next to the measured software time lets later Round 3 designs be compared without claiming human data. | Raw counts only, with no time estimate. | `ux.usability_baseline` recomputes the prediction from the recorded gestures through `verify`. |
| S431 Kieras (1993), "Using the Keystroke-Level Model to Estimate Execution Times" | Operators and Times | Operator values: K 0.28 s (Shift and Control count as keystrokes), P 1.1 s, B 0.1 s per press or release, H 0.4 s, M about 1.2 s. Placing the M operators is the hardest part. | Fixed constants with one M before each primary step give a stable, explained estimate. | Card et al. M = 1.35 s, which is mentioned in the report. | The constants and their sources are printed in the report and checked by the negative suite. |
| S432 Qt Test, QTest namespace | mouseClick, mouseDClick, keyClick, keyClicks | These functions simulate clicks, double-clicks, keys with modifiers and typed strings on widgets. | Driving the real menus, shortcuts and dialogs counts the clicks and keystrokes of the actual UI paths. | Triggering actions directly, rejected because it bypasses menus and dialogs. | The rerun must reproduce every count exactly. |
| S433 Qt, QElapsedTimer | Reference Clocks | A monotonic clock that is unaffected by wall-clock changes. Values are comparable only on the same machine. | Timing each run, then reporting min, median, max and standard deviation over 10 runs, gives an honest software-time baseline. | A single run, rejected because it shows no variance. | The statistics are recomputed from the samples. A single run is only checked against a 30 s ceiling. |
| S434 Budiu, Nielsen Norman Group (2017), "Quantitative vs. Qualitative Usability Testing" | Definitions, goals, metrics | Quantitative studies with participants benchmark task success, time, errors and satisfaction. Qualitative studies explain why problems occur. Numbers need a reference point. | Labelling the replay as automated measurement and listing what it cannot show keeps it from being read as a usability study. It is still useful as the reference point for later versions. | None. A participant study is out of scope by owner decision. | The checker fails if the label is missing from the JSON or the Markdown. |

Limitations. A scripted replay knows every step, never hesitates, never makes mistakes, and moves the pointer
instantly. Its times are software response times. Its error count is zero by construction, apart from the replayed MG-303
failure points. The model prediction covers expert, error-free execution only. Nothing here says how people
learn, search or feel. MG-315 plans optional owner walkthroughs. Human evidence, if any is ever gathered, stays separate from
this baseline.
