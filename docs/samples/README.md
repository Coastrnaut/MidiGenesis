# Sample compositions

What this is: four short sample pieces made by MidiGenesis, with the command and seed that made each one.
How to run it: open a `.mid` file in a DAW or MIDI player; to make it again, run the command shown in its row.

Four short pieces made by MidiGenesis itself, each from one seeded command. They are here so you can open real
output in a DAW or MIDI player without building anything, and reproduce it byte for byte when you do build.

| File | Made with | Bars | Tracks | Seed |
|---|---|---|---|---|
| [ambient_piano_sketch.mid](ambient_piano_sketch.mid) | genre profile `ambient_piano` | 16 | 2 | 300 |
| [folk_waltz_sketch.mid](folk_waltz_sketch.mid) | genre profile `folk_waltz` (3/4) | 16 | 3 | 301 |
| [cool_jazz_sketch.mid](cool_jazz_sketch.mid) | genre profile `cool_jazz` | 16 | 4 | 302 |
| [morning_canon.mid](morning_canon.mid) | MGL plan [morning_canon.mgl](morning_canon.mgl) | 8 | 4 | 303 |

Exact commands, SHA-256 and sizes are recorded in [samples.json](samples.json); the documentation checker
regenerates every sample with the built tool and fails if a hash changes.

**Provenance.** The three engine sketches come from the product's own engines and genre profiles. The canon is
compiled from an MGL plan written for this repository: a six-note theme and its transposed retrograde over a pad and
a bass line. Nothing was copied and no artist or work is imitated. No listening test has been run; nothing is claimed
about how these pieces sound.

## Reproduce them

The documentation checker runs these commands in an empty folder holding a copy of this directory as `samples/`.

```console mg-verify
$ midigenesis generate --preset ambient_piano --form a:8,b:8 --seed 300 --title "Ambient piano sketch" --out ambient_piano_sketch.mid
wrote ambient_piano_sketch.mid bars=16 tracks=2 notes=108 seconds=58.1818 engine=algorithmic
$ midigenesis generate --preset folk_waltz --form verse:8,chorus:8 --seed 301 --title "Folk waltz sketch" --out folk_waltz_sketch.mid
wrote folk_waltz_sketch.mid bars=16 tracks=3 notes=222 seconds=30 engine=algorithmic
$ midigenesis generate --preset cool_jazz --form a1:8,a2:8 --seed 302 --title "Cool jazz sketch" --out cool_jazz_sketch.mid
wrote cool_jazz_sketch.mid bars=16 tracks=4 notes=559 seconds=32 engine=algorithmic
```

The canon starts from a plan: `mgl validate` checks it and `mgl compile` turns it into notes.

```console mg-verify
$ midigenesis mgl validate samples/morning_canon.mgl
ok samples/morning_canon.mgl warnings=0 notes=0
$ midigenesis mgl compile samples/morning_canon.mgl --seed 303 --out morning_canon.mid
wrote morning_canon.mid tracks=4 notes=144 bars=8 seed=303
$ midigenesis validate morning_canon.mid
tracks=4 ppq=480
```

The same seed and arguments always give the same bytes; a different `--seed` gives a different piece in the same
style. See the [tutorial](../guides/quickstart.md) for the full workflow and the [MGL reference](../mgl/README.md) for
the plan language.
