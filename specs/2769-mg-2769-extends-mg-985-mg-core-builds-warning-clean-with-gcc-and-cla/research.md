# Research: MG-2769

Source: tracked files at db4cb7b6b and the log of linux-ci run 49010571320 (GCC, libstdc++ 15 headers).

- **R1 What warns today.** Decision: fix 8 sites, switch off one diagnostic. Core library, distinct lines: 265
  `-Wmissing-field-initializers`, 6 `-Wformat-truncation`, 1 `-Wstringop-overflow`. The 5 `-Wmaybe-uninitialized` and
  `shared_ptr` reports come from compiling `contextual_actions.cpp` (core unit orchestration, 1) and a GUI panel (4).
  The one in the core unit is reported inside a standard header and is the 8th site: initialise the value at its call site. Rejected:
  `-Wno-maybe-uninitialized`, because FR-002 allows only one switched-off warning.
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
