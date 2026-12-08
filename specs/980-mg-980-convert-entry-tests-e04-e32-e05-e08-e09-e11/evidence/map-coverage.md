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
