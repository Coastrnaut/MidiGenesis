# Research: MG-2769

Source: tracked files at db4cb7b6b and the log of linux-ci run 49010571320 (GCC, libstdc++ 15 headers).

- **R1 What warns today.** Decision: fix 8 sites, switch off one diagnostic. Core library, distinct lines: 265
  `-Wmissing-field-initializers`, 6 `-Wformat-truncation`, 1 `-Wstringop-overflow`. The 5 `-Wmaybe-uninitialized` and
  `shared_ptr` reports come from compiling `contextual_actions.cpp` (core unit orchestration, 1) and a GUI panel (4).
  The one in the core unit is reported inside a standard header and is the 8th site: initialise the value at its call site. Rejected:
  `-Wno-maybe-uninitialized`, because FR-002 allows only one switched-off warning. Checked again on 2026-12-12: run
  49010571320 is still the newest linux-ci build on main, and the 8 lines are the ones of plan.md.
- **R2 Same-flag precedent.** Clang already compiles with `-Wno-missing-field-initializers` (MAC-WARN-001) and with
  warnings as errors on macOS. Rejected: filling about 400 initializer sites by hand.
- **R3 Why a per-core option.** `governance.r7_linux_presets` fixes `MIDIGENESIS_WARNINGS_AS_ERRORS` OFF on Linux because
  tests and tools still warn (dangling-reference in `tools/evidence` alone is about 350). A core-only option keeps that.
- **R4 Order sites.** 189 `std::sort`, 3 `std::nth_element`, 1 `std::partial_sort`, 1 `std::priority_queue`; by folder
  analysis 86, generators 48, mgl 21, theory 19, evolution 6, export 6, core 4, midi 2 (192 lines, 194 uses). Unordered
  containers: `render_cache.h`, `experiment_stats_base.cpp`, `mutation_catalog.cpp`, `fixtures_v1.cpp`. The code already
  uses `std::stable_sort` 251 times. Rejected: replacing every `std::sort`, which could change Windows bytes at ties.
- **R5 Receipts.** linux-ci already runs `core.r7_note_identity` and uploads its log. Rejected: a job that waits for the
  two other workflows (slower, and it needs extra token rights).
- **R6 New test names.** `governance.round_wording_inventory` counts round words, so new names carry none.
- **R7 Review result (T006, T007).** 203 sites were found. Five became `std::stable_sort`: chords in `evolution.cpp` and
  `theory/harmony.cpp`, key changes in `theory/harmony.cpp`, completion items in `mgl/editor.cpp`, fix edits in
  `mgl/fixits.cpp`. Why the Windows pins stay equal: without equal elements both sorts give the one sorted list. With equal
  elements, MSVC's `std::sort` is an order-keeping insertion sort up to 32 elements (`_ISORT_MAX` in its `<algorithm>`), the same
  result as `std::stable_sort`. Generated songs and compiled MGL write one chord per start and one key change per bar, and
  a scan of the 21 chord, key and section lists in the tracked JSON fixtures found no equal starts. A fix made by the
  library has one edit; equal completion texts need a theme and a phrase of one name. This is reasoning, not a test run.
  The other 198 sites (188 rows) are listed: 144 `values`, 30 `total`, 7 `not-output`, 7 `open-tie`.
- **R8 Open ties.** Seven real ties can change a result and equal output cannot be shown for more than 32 elements, so the
  code is unchanged: reversed album motifs (`album_motif_map.cpp`), originality rows (`originality_screen.cpp`), suite label
  notes (`transform_suite.cpp`), the lab's top voice (`lab_commands.cpp`), semantic descriptors (`semantic_diversity.cpp`),
  and sections and chords of the round-trip projection (`mgl/decompiler.cpp`). Their follow-up id is the lead's to allocate;
  until then each note says `MG-2769 (follow-up id not allocated yet)`, and T007 stays open.
- **R9 Sorts that arrive with other branches.** A new sort in a core folder needs its row when the branch is merged. A row
  for a file that is not there yet stays refused: otherwise a deleted file would keep its row, and the list would say less
  than it seems to. Four sorts came with the metrics group: figures in `album_links.cpp` (two, whole numbers) and the rates
  in `album_links.cpp` and draws in `groove_baseline.cpp` (plain numbers). For MG-1041 (`src/export/bundle_recovery.cpp`,
  not merged here) the row goes between `ai_provenance.cpp` and `fluidsynth.cpp`; its tokens are plain texts, reason `values`.
- **R10 Compile result (2026-12-12, Windows Release, MSVC, warnings as errors).** Commit `976d3ccd6`, targets
  `mg_repo_check` (links the whole core library with the warning fixes and the five stable sorts) and the two changed test
  objects `r7_linux_build_check` and `r7_note_identity_check`: built, exit 0, no warnings. `mg_core_tests` was not linked.
  GCC and Clang were not compiled: that needs the CI builds after the push (T012). No test was run.
