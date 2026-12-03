# Contract: listening loop (MG-632)

## Core API (`include/midigenesis/analysis/preference_loop.h`, namespace `mg::pref`)

| Function | Result / errors |
|---|---|
| `planListeningPackage(const LoopDesign&)` | `LoopPackage`; `pref.loop.variants`, `pref.loop.pairs`, `pref.loop.repeats` |
| `loopKeyJson(const LoopPackage&)` / `parseLoopKey(text)` | canonical JSON / `pref.loop.key` |
| `blankSheetCsv(const LoopPackage&)` | sheet text (provenance blank) |
| `writeListeningPackage(pkg, listeningDir, keyPath)` | writes clips, key, sheet; `pref.loop.key_inside`, `pref.loop.exists`, `pref.loop.clip`, `pref.loop.io` |
| `parseListeningSheet(pkg, csv)` | `ListeningSheet`; `pref.loop.sheet`, `pref.loop.provenance` |
| `syntheticSheetCsv(pkg, trueStrengths, seed)` | filled sheet, provenance `synthetic-test` (fixtures and tests only) |
| `rankListeningSheet(pkg, sheet, FitOptions)` | `LoopResult`; `pref.*` from the fit; writes nothing |
| `loopResultJson` / `loopResultText` | `mg.listening.rank/1` JSON / text with `consistency:` line |

## Workspace API (`include/midigenesis/orchestration/listening_import.h`, namespace `mg::orch`)

`importListeningSheet(song, ids, pkg, sheet, actor, at)` → `ListeningImport`; errors `orch.listening.actor` (not the
person), `orch.listening.synthetic` (provenance not `owner-run`), `orch.listening.empty` (no rated trial),
`cand.*`, `orch.preference.task` (variants of different tasks), `orch.preference.*`, `ws.*`. Refusals write nothing.

## CLI

```text
midigenesis listen package --variants VARIANTS.json --out DIR --key KEY.json [--repeats N] [--seed N]
midigenesis listen rank --key KEY.json --sheet SHEET.csv [--text]
```

`package` prints `package <id> trials=<n> repeats=<r> max_side_imbalance=<k> folder=<DIR> key=<KEY>`.
`rank --text` prints:

```text
package <id> provenance=<p|none> owner_listening=<yes|no> rated=<r>/<n>
<label line: data label; sufficiency>
consistency: <0.000..1.000|unknown> (<consistent> of <rated repeats> repeated pairs)
side_a_share: <x|unknown> (<a> of <decisive> decisive choices)
<position>. <id> weight=<w|unknown> preferred_over_average=<p|unknown> strength=<s|unknown> comparisons=<c>
note: synthetic-test ratings are a labelled fixture, not owner listening   (synthetic only)
```

Without `--text`, one canonical JSON object `mg.listening.rank/1`. Exit codes: 0 ok, 2 usage, 3 I/O, 4 parse
(key or sheet), 5 validation. The command never contacts a model or the network.
