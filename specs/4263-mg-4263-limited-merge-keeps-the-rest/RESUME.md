# MG-4263 resume note (2026-12-23, 07:35 EST; builds held by the lead)

State: branch fix/mg-4263-limited-merge, nothing pushed. Everything after ab2722c788 is written but has NEVER been
compiled or run. Last green run: 155/155 at f7bb5c324d, before these commits. Every task and checklist box is open.
Converge table: tasks.md Phase 11. Decisions: plan.md D15 to D21.

## Commits since ab2722c788 (oldest first)

- a124b49ac5 T038: the cleanup protects the rest of older limited merges and partial acceptances; `rest_unknown`
- be9c4f97aa T045, T046: main merged back into its draft keeps the rest; an undone limited merge counts nothing as taken
- db32b17996 T039: the reason ends when nothing is left over
- b0e8ebc5cc T040: removal needs a second yes (`ws.cleanup.left_over`), storage window
- c5b2030ea4 T040: `studio storage cleanup` on the command line
- e67932ca65 T020, T016, T026, T029, T042: leaving out again is remembered; tests
- 5e295ca5fe T025, T018, T023, T041, T043: merge.decided out of project files and export folders; CLI cases ac05, ac06
- 0e81c3f280 T025: missing includes, README, guide
- bcf1e359f9 spec, plan, data model, contract
- f71afb1db9 the answered-question case of ac06 made robust

## Next, when the lead allows one build

1. Configure (CMake files changed), then build `midigenesis_ws mg_core_tests mg_studio_tests mg_qt_tests` through the
   build token (-j 5).
2. Test regex:
   `^core\.(workspace|selective|mg4263|r6_studio|r6_parity)|merge|promot|backlog\.mg4263|backlog\.mg4159|plan_bridge|storage|candidate|note_origin|propose_selection|test_studio_storage|test_storage_use|parity|audit|catalog|package|project`
3. T027: regenerate the command catalog, CLI reference, interface index and parity report (new command
   `studio storage cleanup`). Until then the catalog and reference checks are expected to fail.
4. Planted faults (T044, T047): the old patch in slot1-g147 no longer applies. Use slot1-t2/plants_once.sh with
   slot1-t2/mg4263_plants2.patch in the session's scratch folder (22 runs, one build; the patch applies at f71afb1db9).
5. T048 timing, then tick tasks from named logs, plan.md Results, delete this file (T028). T001 bind: the lead.

Watch in the run: ac02's exact `rest` groups; ac05's exact count of 4 `earlier_partial` items; in main-01 the draft's
"note1" and "note5" are the same note (the drums start in bar 5), so the draft has five changes, not six.

## Merge with integ/round3-small (acc3e44409, and its later tip 04e0c32c4d): three conflicts, keep both sides in each

1. include/midigenesis/workspace/plan_bridge.h, comment of sameMusic. Keep one comment that names both:
   "True when two scores differ only in lock flags (notes, tracks, chords, sections), the plan mirror metadata, the fitted
   words of parts (metadata lyric.track.*, MG-4123; they change no note) and what the song remembers about earlier merges
   (merge.numbers, merge.decided; MG-4263)."
   src/workspace/plan_bridge.cpp merges by itself. Check there that the lyric erase in withoutLocks and the call of
   withoutMergeMemory in sameMusic are both present.
2. src/workspace/document_bridge.cpp, includes. Keep both lines:
   `#include "midigenesis/workspace/lock_rule.h"` and `#include "midigenesis/workspace/merge_numbers.h"`
3. tests/core_standalone/workspace_plan_bridge_check.cpp. Keep both functions, checkMergeMemoryKeepsAttached (ours) and
   checkFittedWordsKeepAttached (theirs), and both `fails += ...` lines in the main. The two functions share their last
   lines, so git shows those once: each function needs its own copy of
   `CHECK(!sameMusic(other, b.score()));`, `CHECK(b.edit(handEdit(b.score()), "nudge").ok());`,
   `CHECK(b.head().envelope.planState == PlanState::Detached);`, `return 0;` and `}`.
