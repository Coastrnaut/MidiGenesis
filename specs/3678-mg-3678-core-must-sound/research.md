# Research: MG-3678

- **Decision**: port the Python guards line by line onto mg::midi::noteEvents and pairEvents.
  **Rationale**: pairEvents is already the C++ original of the Python `pair_events` mirror, so pairing is identical by
  construction; the remaining logic (key state, group bound, chain carry, cells) is small and deterministic.
  **Alternatives**: calling Python from C++ (rejected: no Python in the product); a new pairing (rejected: two rules).
- **Decision**: keymap hash = sha256 over a canonical JSON writer in the module that matches Python's
  `json.dumps(sort_keys=True, separators=(",", ":"), ensure_ascii=True)` for the value types a keymap holds (objects,
  arrays, strings, integers, booleans, null). **Rationale**: the oracle's `fingerprint` hashes those bytes. Floats are
  refused in a keymap (none are allowed by the schema except inside `sources`/`note`, which are strings or objects of
  strings in Music's files); a float there is written with the core Json's shortest round-trip form.
- **Decision**: cc7/cc11 are added to NoteEvent as `std::optional<int>`; `events` output is unchanged.
- **Decision**: `studio sound check` reports (exit 0) by default and refuses (exit 7) with `--enforce` when the status is
  fail or pending. **Rationale**: "analyze reports, accept enforces".
- **Decision**: accept.py parity = equality of the parity fields of spec Clarifications; on mismatch, `inconclusive`.
- **Decision**: proven receipt cells enter the command as `--proven FILE` (a JSON list of cells), so the command never
  reads receipts itself; accept.py keeps asking MG-3608 `studio audibility check --keys` as today.
- **Decision**: the factory's absolute check counts silent and unknown notes per lane; a lane missing from the keymap
  makes its notes unknown.
