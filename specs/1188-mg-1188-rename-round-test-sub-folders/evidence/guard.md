# Guard (MG-1188 US2)

Planted git trees with the real term lists, ratchet `tests/<name> 0 0` (guard-run.txt):
- `tests/r7/a.cmake`: exit 1, `tests/r7 paths=1 allowed=0`, `tests/r7/a.cmake:0: r7`.
- `tests/r9x/a.cmake`: exit 0, `0 live round matches` (`r9x` is not a listed word).

Path rows still allowed by the ratchet for tests/r6, tests/r7 and tests/r8 (MG-1033's folders), from
summary-after.txt: tests/r6 3217 paths, tests/r7 70, tests/r8 1. SC-004 is checked when MG-1033 lands.
