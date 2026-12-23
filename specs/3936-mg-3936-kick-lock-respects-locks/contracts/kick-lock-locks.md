# Contract: kick-lock and locks

Adds to `specs/3762-mg-3762-kick-bass-lock-edit/contracts/kick-lock-cli.md`:

- Exit 5 also when the change touches locked material. Text on stderr, nothing on stdout, no file:

```text
error: [locks.refused] the change touches locked material, so nothing was saved. Unlock it first, or leave it out of the change: track 'Bass' is locked (bars 1-4 would change).
```

- The parts of the text are those of `specs/3558-mg-3558-locks-checked-before-saving/contracts/lock-refusal.md`.
- A locked drum track is not a reason to refuse. A run that would move nothing is not refused.
