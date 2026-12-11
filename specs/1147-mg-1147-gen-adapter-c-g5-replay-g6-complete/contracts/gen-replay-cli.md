# Contract: `real_validation gen-replay`

```
real_validation gen-replay --run <run folder> [--out <replay.json>]
```

- No-send: builds no provider, reads no key file, opens no transport (spy 0).
- Refuses to start during a quiet window or when `--run`/`--out` lies under the frozen bin-root or reserve-build
  folders (MG-1145 guard: the machine-wide marker `.claude/worktrees/build-tokens/quiet-window` and the protected roots
  listed in it or in `protected-roots.txt`; exit 7 with the guard's message).
- Reads the MG-1134 log receipt rows and `<run>/gen-snapshots/`; writes the replay record (data-model.md).
- Exit (MG-1023 table): 0 = every delivered receipt byte-equal and every refused receipt repeats its code; 5 = any
  mismatch (`gen.replay_mismatch`, `gen.replay_digest_mismatch`, `gen.replay_snapshot_missing`), listed by order
  number; 7 = guard refusal or unreadable log; 2 = usage; 1 = internal error only.
