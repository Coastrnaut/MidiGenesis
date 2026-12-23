# Contract: lock refusal of shape, harmonize and restyle

Exit 5, text on stderr, no file, input unchanged:

```text
error: [shape.lock_violation] the change touches locked material, so nothing was saved. Unlock it first, or leave it out of the change: region lock rl1 (bars 5-8, reason: approved) is set (its tempo would change from bar 5).
```

- Codes: `shape.lock_violation`, `harmonize.lock_violation`, `restyle.lock_violation`.
- The text after the code is that of `specs/3558-mg-3558-locks-checked-before-saving/contracts/lock-refusal.md`.
- Refusals that come first and keep their text: `shape.locked`, `shape.locked_section`, `shape.already_shaped`, `restyle.locked`,
  `restyle.locked_section`.
