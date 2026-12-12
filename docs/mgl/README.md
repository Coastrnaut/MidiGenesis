# MGL reference

What this is: the reference for MGL, the plain text plan language that describes a piece's form, harmony, themes and
tracks.
How to run it: write a plan in a `.mgl` file and check or compile it with the `midigenesis` command line, as shown
below.

MGL (MidiGenesis Language) is a small, deterministic plan language: a plan states the form, harmony, themes and
tracks of a piece, and the compiler turns it into notes with the product's own engines. Plans are what language
models and the MCP tools exchange with MidiGenesis; they never contain URLs, paths or code. MGL 1 has
<!--count:mgl-constructs-->132 constructs (aliases not counted).

## A minimal plan

```mgl
MGL 1
KEY A_MINOR
TEMPO 100
SECTION VERSE 4 BARS { TYPE VERSE }
HARMONY main { Am | F | C | G }
THEME TUNE { MOTIF E4 G4 A4 G4; RHYTHM 1/4 1/4 1/4 1/4 }
TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2 }
TRACK LEAD { ROLE LEAD; THEME TUNE; FOLLOW HARMONY main SNAP }
```

Every plan starts with the header `MGL 1`. Sections run in order from bar 1, a `HARMONY` gives the chords, a
`THEME` is written melody, and each `TRACK` either names an `ENGINE` that writes its notes or plays a theme.
`PATCH` writes exact notes into a bar region after generation. Locks are respected: `PATCH` and compile never
change locked tracks, chords or notes.

## A plan from start to finish

The sample plan [morning_canon.mgl](../samples/morning_canon.mgl) (written for this repository) is used below; the
documentation checker runs these commands in a scratch folder that holds a copy of `docs/samples/` as `samples/`.

```console mg-verify
# Validate, then confirm the plan is already in canonical form.
$ midigenesis mgl validate samples/morning_canon.mgl
ok samples/morning_canon.mgl warnings=0 notes=0
$ midigenesis mgl format samples/morning_canon.mgl --check
canonical samples/morning_canon.mgl
# Compile with a seed; also write a project that remembers the plan.
$ midigenesis mgl compile samples/morning_canon.mgl --seed 303 --out canon.mid --project canon.mgproj
wrote canon.mid tracks=4 notes=144 bars=8 seed=303
# The revision identifies the plan and project pair that a patch must be based on.
$ midigenesis mgl revision samples/morning_canon.mgl canon.mgproj
r1-...
```

Other `midigenesis mgl` commands: `validate --lint` checks a plan for common problems (register limits, bar sums,
duplicate names, the MIDI channel budget) before any compile, without changing it; `inspect` previews what a compile
would change; `decompile` writes a plan that reproduces an existing MIDI file or project; `registers` suggests a
register band for each track of the mix; `grammar`, `schema`, `examples` and `coverage` print the generated
references. A file that is not a plan is refused with a located diagnostic and exit code 5. The full command list
is in the [CLI reference](../cli/README.md).

## Pages

| Page | Contents |
|---|---|
| [grammar.md](grammar.md) | Complete text grammar: every keyword (see the [keyword index](grammar.md#keyword-index)) and statement form, each with a validated example |
| [mgl-1.schema.json](mgl-1.schema.json) | JSON Schema of the JSON form of MGL 1 (`midigenesis mgl schema`) |
| [grammar/](grammar/mgl-1.ebnf) | Machine-readable grammar: [mgl-1.ebnf](grammar/mgl-1.ebnf), [mgl-1.grammar.json](grammar/mgl-1.grammar.json) and [mgl-1.grammar.schema.json](grammar/mgl-1.grammar.schema.json) (`midigenesis mgl grammar`) |
| [model-reference.md](../../tests/resources/generated/reference/mgl/model-reference.md) | Rules and eight worked examples: the quick reference given to models (`midigenesis mgl examples`) |
| [coverage-matrix.md](../../tests/resources/generated/reference/mgl/coverage-matrix.md) | Every construct with its realization: compiled, validated or recorded (`midigenesis mgl coverage`) |

More detail on section overrides, engine parameters, section tension and cadences:
[full MGL reference](../lab/reference/mgl/README.md).

## Grammar bundle

[grammar/](grammar/mgl-1.ebnf) holds the machine-readable grammar bundle: the grammar as EBNF and JSON and its schema.
The diagnostic registry ([diagnostics.json](../../resources/mgl/diagnostics.json), every code with stage, severity,
message template, hint and an example) lives with the other product resources under resources/mgl. Agents and experiment scripts reach the same bundle through the studio CLI, with JSON
in and out and the usual studio exit codes:

```
midigenesis_ws studio mgl grammar --format ebnf|json --json      # byte-identical to the committed files
midigenesis_ws studio mgl diagnostics --list --json               # every registered code
midigenesis_ws studio mgl diagnostics --explain CODE --json       # one code's entry, and whether a fix is offered
midigenesis_ws studio mgl fuzz --mode grammar|uniform|bytes ...   # grammar campaign or the byte fuzzer
midigenesis_ws studio mgl roundtrip --mgl FILE --json             # the five round-trip properties
midigenesis_ws studio mgl validate --mgl FILE [--fixes] --json    # diagnostics, with machine-applicable fixes
midigenesis_ws studio mgl repair --provider mock --info code|locator|hint|fix --mgl FILE --json
```

`mgl repair` runs one offline repair turn on the mock provider only; any other provider is refused. The MCP server
offers the read-only tool `mgl.grammar` (clients see `mgl_grammar`): the grammar JSON, or the registry entry of one code.

## Where MGL is used

- The studio's MGL editor edits, validates and previews plans.
- The MCP server exposes `mgl.validate`, `mgl.lint`, `mgl.format`, `mgl.registers`, `mgl.grammar` and `mgl.compile_candidate` and
  the transactional edit tools ([API and MCP setup](../mcp/README.md)).
- Model providers receive [model-reference.md](../../tests/resources/generated/reference/mgl/model-reference.md) as the language description.
