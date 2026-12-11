# Closure of MG-1092 finding 1 (F08, fault map row F40-19)

- Finding (MG-1092 `evidence/findings.md` row 1): a project save over an existing folder failed with `io.backup` and the
  message "cannot create backup; original preserved", which named no file.
- Change (MG-1092b, `src/core/project.cpp`, `writeTextAtomic`): the message is now
  `cannot create backup of '<path>'; original preserved`, with `<path>` the target path as the caller passed it (the
  same form as the `io.open` message of the same function). Code `io.backup` unchanged; no other message changed.
- Test: `core.r8_reliability_write_real` (`tests/reliability/rel_write.cpp`) now asserts "message names the path" for
  all four real write failures; the `FINDING write_message` special case is removed. It failed on the old message
  (test-first run, see `targeted-tests.md`) and passes on the new one.
- Fault map: `tests/reliability/fault-map.tsv` row F40-19 is `covered` by `core.r8_reliability_write_real`, reason
  empty, review `pending`.
- MG-1092's spec folder is not edited (its record stays as written).
