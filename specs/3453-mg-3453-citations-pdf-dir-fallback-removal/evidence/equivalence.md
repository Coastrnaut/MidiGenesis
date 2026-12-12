# Evidence: citation check default folder

Run on 2026-12-12 on branch `chore/lane-d-cleanup`, with `python -I`. Network attempts in every test run: 0.

## Tests

`python -I tests/r6/paper/citations/test_citations.py <group>`

| Group | Before | New test, old script | After |
|---|---|---|---|
| recount | OK, 8 | - | OK, 8 |
| cache | OK, 6 | FAIL: the default also lists `docs/pdf` | OK, 7 |
| keys | OK, 5 | - | OK, 5 |
| pins | OK, 3 | - | OK, 3 |

## Old and new report on planted inputs

A temporary tree held the script (old from git, new from the branch, both with LF line ends), the test suite's planted
paper, `integrate.py` and the suite's three planted cache files. Old and new ran in the same place with the same arguments.
Running the old script twice gave identical bytes. Hashes are the first 16 characters of the sha256.

| Case | Exit | JSON old / new | Text report old / new | Printed verdict |
|---|---|---|---|---|
| Default, `docs/lab/pdf` present | 0 / 0 | `cf7f2c7447de6648` / `d434253ebc25a557` | `496f9d65eb621374`, same | same |
| Cache folder named | 0 / 0 | `5269db42d0ff6028`, same | `37c69056ef92b315`, same | same |
| Default, no cache folder | 0 / 0 | `d1f61d233cd38ef4` / `8d50923b30208c49` | `cba625bc021a63f5`, same | same |
| Default, only the old `docs/pdf` present | 0 / 0 | differs, as intended | differs, as intended | differs: cache absent |

In the first and third case the only difference is the removed entry of the searched-folder list (with the comma before it):

```text
-   "docs/lab/pdf",
-   "docs/pdf"
+   "docs/lab/pdf"
```

In the first case both versions verify the same 3 cached files. The fourth case is the removed fallback itself.

## Unchanged records

`git diff origin/main -- docs/lab/engineering/rounds/round6/evidence-release/` is empty.

Not run here: CTest. For the batch gate: `governance.r6_citations_recount`, `governance.r6_citations_cache_hashes`,
`governance.r6_citations_keys`, `governance.r6_citations_source_pins` and the evidence source tests (`^evidence\.`).
