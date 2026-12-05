# Sample compositions

Four short pieces made by MidiGenesis itself, each from one seeded command. They are here so you can open real
output in a DAW or MIDI player without building anything, and reproduce it byte for byte when you do build.

| File | Made with | Bars | Tracks | Seed |
|---|---|---|---|---|
| [ambient_piano_sketch.mid](../../../samples/ambient_piano_sketch.mid) | genre profile `ambient_piano` | 16 | 2 | 300 |
| [folk_waltz_sketch.mid](../../../samples/folk_waltz_sketch.mid) | genre profile `folk_waltz` (3/4) | 16 | 3 | 301 |
| [cool_jazz_sketch.mid](../../../samples/cool_jazz_sketch.mid) | genre profile `cool_jazz` | 16 | 4 | 302 |
| [morning_canon.mid](../../../samples/morning_canon.mid) | MGL plan [morning_canon.mgl](../../../samples/morning_canon.mgl) | 8 | 4 | 303 |

Exact commands, SHA-256 and sizes are recorded in [samples.json](../../../samples/samples.json). The documentation checker
(`mg_repo_check docs-check`, CTest `docs.check`) regenerates every sample with the built tool and fails if a hash
changes. If an intended engine change alters a sample, rerun the checker with `--write-samples` through its job driver
(`cmake -DMG_RC_EXE=<mg_repo_check> -DMG_RC_CHECK=docs-check -DMG_RC_ROOT=<repo> -DMG_RC_WORK=<scratch> -DMG_RC_ARGC=3
-DMG_RC_ARG0=--midigenesis -DMG_RC_ARG1=<midigenesis> -DMG_RC_ARG2=--write-samples -P
tests/repo_check/drivers/r6-277-jobs.cmake`), review the diff of `samples.json` and commit both.

Version note (2026-12-04): `ambient_piano_sketch.mid` was regenerated for SMF export version 3. The song is in a
lydian key, which is now written with its parent scale's key signature plus an `mg:key` text event instead of the
tonic's major signature (bug audit finding F3-03); its notes did not change. The other samples are byte-identical.

**Provenance.** The three engine sketches come from the product's own algorithmic engines and genre profiles. The
canon is compiled from an MGL plan written for this repository: a six-note theme and its transposed retrograde
over a pad and a bass line. No existing song, melody, recording or corpus was copied, and no artist, composer or work
is imitated. No listening test has been run; nothing is claimed about how these pieces sound.

## Reproduce them

The commands below are run by the documentation checker in an empty folder that contains a copy of this directory
as `samples/`; the output lines are what the current build prints.

```console mg-verify
$ midigenesis generate --preset ambient_piano --form a:8,b:8 --seed 300 --title "Ambient piano sketch" --out ambient_piano_sketch.mid
wrote ambient_piano_sketch.mid bars=16 tracks=2 notes=108 seconds=58.1818 engine=algorithmic
$ midigenesis generate --preset folk_waltz --form verse:8,chorus:8 --seed 301 --title "Folk waltz sketch" --out folk_waltz_sketch.mid
wrote folk_waltz_sketch.mid bars=16 tracks=3 notes=222 seconds=30 engine=algorithmic
$ midigenesis generate --preset cool_jazz --form a1:8,a2:8 --seed 302 --title "Cool jazz sketch" --out cool_jazz_sketch.mid
wrote cool_jazz_sketch.mid bars=16 tracks=4 notes=559 seconds=32 engine=algorithmic
```

The canon starts from a plan. `mgl validate` checks it, `mgl compile` turns it into notes. The harmony ends on V-I,
so the cadence is written in the chords themselves:

```console mg-verify
$ midigenesis mgl validate samples/morning_canon.mgl
ok samples/morning_canon.mgl warnings=0 notes=0
$ midigenesis mgl compile samples/morning_canon.mgl --seed 303 --out morning_canon.mid
wrote morning_canon.mid tracks=4 notes=144 bars=8 seed=303
$ midigenesis validate morning_canon.mid
tracks=4 ppq=480
```

The same seed and arguments always give the same bytes; a different `--seed` gives a different piece in the same
style. See the [tutorial](../../../guides/tutorial.md) for the full workflow and the [MGL reference](../../../mgl/README.md) for
the plan language.
