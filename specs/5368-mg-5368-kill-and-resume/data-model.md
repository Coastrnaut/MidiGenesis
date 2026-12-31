# Data model: MG-5368

**Points** of a run with two entries (E82 depends on E81), in order. R: before a journal record. F: inside a file, or while packing.

| Kind | Names |
|---|---|
| R | `start:` and `done:` of `plan`, `E81`, `E82`, `summary`, `bundle` |
| F | `atomic:` of `plan.json`, `selfcheck-probe.json`, `selfcheck.json`, `summary.json`, `bundle.zip`, `bundle-manifest.json`; `bundle:mid` |

The tests take the points from the program. They ask that all of these are among them, so a point that is gone is noticed.

**State of a stopped run**, read from its folder:

- *finished stages*: the stages with a whole `done` record
- *starts before*: how often each entry stands in the list of starts
- *plan written*: plan.json is there

**Expected after the resume**

| State | Outcome | Starts of an entry | Files of a finished entry |
|---|---|---|---|
| plan not written | refused, exit 7, folder unchanged | none | - |
| plan written, entry finished | complete, content root of the uninterrupted run | as before | unchanged |
| plan written, entry not finished | the same | one more than before | - |

**Stand-in's files** in an entry folder: result.json, manifest.json, .mg-run/state.json (each with `mode` `dry`), attempts.jsonl, deviations.md.
