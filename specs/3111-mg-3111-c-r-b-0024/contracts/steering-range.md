# Contract: notes-per-bar range

- Request: steering.notes_per_bar {low, high}, optional; only regenerate and vary; not with a relative density choice.
- Refusals: ctx.steering (request), steer.bad (stored JSON).
- Preview line per target track: "<track>: N onsets before, M now; X.XX notes per bar (asked L-H): met|not met".
- Without the field: every byte as before.
