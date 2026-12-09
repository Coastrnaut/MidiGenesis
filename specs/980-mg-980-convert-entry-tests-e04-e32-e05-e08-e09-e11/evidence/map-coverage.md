# MG-980 assertion-map coverage at cac9854ca (T002 follow-up; a file check, no build)

Rule (MG-966): every line of the current old test_eNN.py with `expect(`, `assert ` or `check(` is a site. Listed: sites whose current line number is not in the map's old-line column. The maps cite the lines of the main revision each conversion read, so a listed line is either line drift (the map has a row for it under its earlier number; map rows >= sites) or a real gap (rows < sites). See the per-entry verdicts below.

```
e04 28 missing: [(57, 'def check(self, *a):')]
e05 23 missing: [(46, 'def check(self, *a):')]
e08 19 missing: [(52, 'def check(self, *a):'), (119, 'def check(self, *a):')]
e09 21 missing: [(42, 'def check(self, *a):')]
e11 27 missing: [(39, 'def check(self, *a):'), (46, 'assert program == "midigenesis_ws" and config == "release"')]
e32 43 missing: [(78, 'def check(self, *a):'), (194, 'def expect(cond, what):')]
```

Map rows (map-lint.txt) vs sites: see map-lint.txt and the line above (second field).
## Verdicts

- Every listed site except one is a fake-studio stub (`def check(self, *a)`, `def expect(cond, what)` helper in e32 194): no assertion of its own, mapped nowhere (e48's map style maps such stubs as `equivalent (fake studio removed)`).
- e11 46 `assert program == "midigenesis_ws" and config == "release"` is the fake studio's call-shape assert (also not mapped): same class.
- Result: no real assertion unmapped; each map is short by its stub rows only (e04 1, e05 1, e08 2, e09 1, e11 2, e32 2). Open for the lead: add the stub rows so rows equal the rule's count.

## Resolution 2026-12-08 (T037)

Each listed stub site now has a map row with a retired id that occurs once in its program's kRetired array: e04 57
E04-sim-057; e05 46 E05-sim-046; e08 52 E08-sim-052 and 119 E08-sim-119; e09 42 E09-sim-042; e11 39 E11-sim-039 and 46
E11-sim-046; e32 78 E32-sim-078 and 194 E32-sim-194. The map headers declare the rule's count and the rows equal it:
e04 28, e05 23, e08 19, e09 21, e11 27, e32 43 (a reading check of the map-lint rules: 5 cells, no old line twice, every
new id exactly once as a quoted string in the program sources; the map-lint run itself is in the post-merge gate round).
