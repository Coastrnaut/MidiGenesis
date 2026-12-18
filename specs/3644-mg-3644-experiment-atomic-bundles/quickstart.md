# Quickstart: MG-3644 validation

Prerequisites: a Release build (`build/windows-msvc-ninja/Release`) and the experiment Python.

1. `ctest --test-dir build/windows-msvc-ninja -C Release -R "^cli\.(chart_replace|experiment_atomic_bundles)$"`:
   both pass.
2. By hand: extract BASS notes of `tests/fixtures/chart/funk-002.mgchart` (`midigenesis chart-extract … --section N`),
   write a `mg.chart.replace/1` request adding one note, removing one and repitching one, run
   `midigenesis chart-replace REQ.json --base funk-002.mgchart --out new.mgchart`: exit 0, the answer lists the
   section with one added and one removed row per change. Add a same-pitch overlap: exit 5,
   `chart.replace.overlap` naming lane, pitch and ticks, and `new.mgchart` absent.
3. Existing suites: `ctest -R "^(cli\.chart_write|core\.experiment_|cli\.lifecycle)"` still pass.

## Note for Music (revise.md is Music's file)

Reported to the lead for Music: choices may now hold up to 4096 edits (recorded as parts of 512, one step); overlaps are
checked on each scope's final notes and a refusal names the bundle positions; `{"replace":{path,sha256}}` entries carry
generator or chart-morph output as whole lanes (`mg.lane.replace/1`), may add, remove and repitch notes, and pass
accept.py before they can be eligible; every row carries `category` ("171-add-remove" or "171-none", decision 181).
Music folds this into docs/lab/engineering/revise.md.

## Results (T020, 2026-12-17, slot-5 on feat/quick-nine at proto d61fa0ca5, Release Ninja build)

- **Targeted run: 29/29 pass.** This covers cli.experiment_atomic_bundles (167 s), cli.chart_replace, cli.chart_write,
  cli.experiment_lifecycle, all core.experiment_* (including core.experiment_contract, whose resume and replay cases
  cover FR-014), and core.revision_*.
- **`ctest --preset agent-ninja-product`: 2348 of 2354 pass.** Seven tests are skipped by design (XSD, DAW, parallel
  compile, fsc_qualify_local). The 6 failures all come from MG-3665 (Factory Ask) in proto, not from this feature:
  - ux.capability_map, ux.capability_map_negative, governance.ia_catalogue and docs.ia_catalogue_view: the new
    command is not in the catalogues yet;
  - governance.architecture: factory_host.cpp includes qt/factory_cli_route.h;
  - governance.r8_module_edges: the ai to orchestration edge from factory_ask.cpp.
