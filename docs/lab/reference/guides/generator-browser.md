# Generator browser (MG-256)

Browse, search and try the strategy catalog from the studio ("Generators" dock) or the command line. Everything runs
offline; previews never change the document; applying a preview is one undoable step that honours locks.

API: `midigenesis/generators/strategy_browser.h` (Qt-free). Studio: `src/gui/generator_browser.*`.

## Finding strategies

The search box matches case-insensitively; every whitespace-separated word must occur in the strategy's id, name,
category, description or provenance. Category, role and seed-policy filters combine with the text (AND); results
are in id order. Disabled strategies are listed only with "Include disabled" and cannot be previewed.

Selecting a strategy shows its name, version, category, roles, seed policy (with the reason when the policy is
limited or independent), whether it is enabled, its description, its provenance and every parameter with range and
default.

## Preview, compare, apply, export

- **Parameters** are spin boxes bounded to the declared ranges (integers when range and default are integral);
  Reset restores the declared defaults.
- **Seed**: any non-negative integer. **Pin seed** stores the seed for that strategy in the studio settings
  (`generators/pins`, same JSON as the CLI pins file); a pinned seed is restored whenever the strategy is selected.
- **Role** (the strategy's declared roles) and **Start bar / bars** (0..1023, 1..64) define the request.
- **Preview** runs a one-stage MG-254 pipeline (`preview` stage) on the current composition's tempo, meter, key and
  harmony. The status line shows note count and fingerprint and states that the document is unchanged.
- **Keep as A / Keep as B** store two previews; the comparison table lists every registered symbolic metric of
  both (each preview measured as a single-track composition) and the difference B - A, largest first. These are
  measurements, not judgements.
- **Apply** writes the preview to the **Target** track (or the first track of the role, or a new track) through the
  document's undo path with the MG-254 transactional apply: locked tracks are refused, locked notes and events
  outside the region stay unchanged, and a percussion preview cannot go to a pitched track (`pipeline.type_mismatch`).
- **Export MIDI** writes the preview as a single-track MIDI file in the document's context.

## Keyboard

| Key | Action |
|---|---|
| Ctrl+F | Focus the search box |
| Arrow keys / Home / End | Move in the strategy table |
| Enter (in the table) | Preview |
| Alt+P | Preview |
| Alt+K / Alt+B | Keep as A / B |
| Alt+A | Apply |
| Alt+E | Export MIDI |
| Alt+R | Reset parameters |
| Tab / Shift+Tab | Every control, in visual order |

Every interactive control has an accessible name; action buttons also carry their shortcut in the label and in
their accessible description.

## Command line

```
midigenesis strategies [--search TEXT] [--category C] [--role R] [--seed-policy P] [--include-disabled] [--pins FILE]
midigenesis preview ID [--param K=V[,K=V]] [--seed N] [--pins FILE] [--role R] [--start-bar N] [--bars N] [--strict] [--manifest FILE.json] [--out FILE.mid]
```

`strategies` prints `id<TAB>roles<TAB>category<TAB>seed policy<TAB>name[<TAB>pinned=<seed>]` per strategy and a count.
`preview` uses the catalog fixture context (D minor, 128 BPM, 4/4, i-VI-III-VII), takes `--seed`, else the pinned
seed from `--pins`, else 1, and prints `preview <id> v<version> role=<role> seed=<seed> bars=<start>+<n> notes=<n>
sha256=<fingerprint>`; `--out` writes the MIDI file. Exit codes: 2 usage, 3 I/O, 4 pins JSON, 5 validation, 6 run.

MG-653 parameter integrity: every `--param` value and the `--seed`, `--start-bar` and `--bars` options must be a
complete finite number (`2.5abc`, `nan`, empty or repeated names exit 2). A fractional value where only whole numbers
act (integer parameters, `density`, the options) is rounded down with `warning: [cli.param_rounded]` or
`[cli.option_rounded]`; `--strict` turns that into exit 5 and writes nothing. A value other than the default whose output
equals the default output warns `[cli.param_no_effect]` (never an error). One `param|option NAME requested=R effective=E
action=A` line per given value follows the preview line, and `--manifest FILE.json` writes the same record as
`midigenesis.param_record` version 1 (deterministic, no paths). `generate` applies the same rule to `--seed` and needs a
complete number for `--tempo`.

Pins file: `{"schema":"midigenesis.pins","version":1,"pins":{"<strategy id>":<seed>}}`. Unknown keys
(`pins.unknown_key`), unknown strategies (`pins.unknown_strategy`) and negative or non-integer seeds
(`pins.bad_seed`) are refused.
