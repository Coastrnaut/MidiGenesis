# Contract: `midigenesis midi-export FILE --preview [options]`

Exit 0 and text on standard output; nothing is written; `--dir` and `--name` beside it are refused (exit 2). Form:

```text
preview map=keyswitch-basic written=no
track 1 "Lead" articulation=applied
track 1 keyswitch key=25 name=C#1 articulation=staccato bar=1 start=0 end=120 velocity=100
track 1 controller cc=20 value=40 articulation=legato bar=3 start=3840
track 1 count cc:11=5 cc:20=3
track 2 "Pad" not exported (muted)
track 3 "Drums" articulation=skipped_percussion
total keyswitches=1 articulation_controllers=1
```

Key names use middle C = C4. Ticks count from the start of the song. A track without counted controllers has no `count` line.

Other refusals: the same codes and exit codes as without `--preview`.
