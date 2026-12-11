# Extra fixtures for RAM-3-02 and RAM-3-11 (for research to fold in)

RAM-3-02 and RAM-3-11 are research's rows (research/paper,
`docs/lab/idea-inventory/merged/a-recheck/pending-a/amendments-r3.tsv`, rows 3 and 12). Engineering does not edit
them. This file proposes the extra fixtures that steer.md 11.7.77 item 4 asks for (adopted in 11.7.79), for research to
fold into those rows. The lead scope calls of 11.7.71 still stand: both are b new items, RAM-3-11 depends on MG-1012,
reads only the bin-root manifest (never the bin-root) and runs only after the runs of record. Everything here is a
proposed test on dev or synthetic fixtures. Nothing was run and no failure is recorded. These extend the scope calls;
they do not change any frozen procedure.

## RAM-3-02: labels survive the CLI, MCP and SMF export routes

**Why the current fixture is weak.** With one label, or two labels of equal text, a check that only asks whether some
label is present passes, and so does a route that swaps the two fields. 11.7.77: "existence of any label cannot pass."

**Input.** One dev song with two different non-empty labels in its project metadata:
- `reference_label` = `ref:dev-fixture-A`
- `licence_label` = `licence:dev-only-B`

It is exported through the three routes of the row: (1) CLI package export, read from the package manifest; (2) the
MCP export tool, read from its result; (3) SMF export, read after re-import into a project.

**The check.** For every route and every label, the exported text must be byte-equal to the source text. On any
mismatch the check reports the route name and the label name, and the expected and found values.

| fixture | planted change | expected result of the check |
|---|---|---|
| F-pass | none | pass: 3 routes x 2 labels byte-equal |
| F-disagree | the MCP route returns `licence_label` = `licence:dev-only-C`; the other two routes are correct | fail, naming `route=mcp_export`, `label=licence_label`, expected `licence:dev-only-B`, found `licence:dev-only-C` |
| F-swap | the SMF route writes the two values into each other's fields | fail, naming `route=smf_reimport` with both `reference_label` and `licence_label` |
| F-missing | the CLI package manifest omits `reference_label` | fail, naming `route=cli_package`, `label=reference_label`, found nothing |
| M-any-label (mutation control) | swap in a checker that passes when each route has any non-empty label | this checker passes F-disagree and F-swap. The row's real check must fail both, which shows it is not an "any label" check |

The check must name the route and the label; a bare pass/fail is not enough. A check that fails F-disagree without
naming `mcp_export` and `licence_label` does not meet the row.

Precondition kept from the row: the product has no such labels today (research's placement note, spec.md:148-149), so
this waits for the scope decision on the b new item.

## RAM-3-11: frozen-commit rebuild compared with the bin-root manifest

**11.7.77 wording (quoted):** "compare exact distinct relative paths and bytes from an independent rebuild; remove one
path and substitute another with identical bytes, then poison both fixture manifests identically to test the
independence guard."

**Why the current fixture is weak.** One changed DLL hash catches only the easiest error. Two weaker checks still pass
the current pair. A comparison of hash multisets ignores which path holds which bytes. A manifest-to-manifest
comparison passes when both manifests are wrong in the same way.

**The check.**
1. Build the set of distinct relative paths on each side. A duplicate path in either manifest is itself a failure.
2. Require the two path sets to be equal. Name every path that is only in the rebuild and every path that is only in
   the committed manifest.
3. For each path, compare the exact bytes: sha256 and byte length.
4. **The independence guard:** the rebuild side is computed by hashing the rebuilt files themselves. It is never read
   from a manifest the rebuild wrote or copied. The committed side is read only from the committed bin-root manifest,
   never from the bin-root folder.

All fixtures use a synthetic 46-entry manifest and a synthetic rebuild folder in a temporary directory, never the real
bin-root.

| fixture | planted change | expected result of the check |
|---|---|---|
| F-pass | rebuild files match the committed manifest exactly | pass: 46 paths, 0 differences |
| F-hash | one rebuilt DLL differs by one byte | fail, naming that path with both sha256 values |
| F-substitute | path `bin/a.dll` is removed from the rebuild and `bin/b.dll` is added with bytes identical to the committed `bin/a.dll` | fail, naming `bin/a.dll` as missing and `bin/b.dll` as extra. A hash-multiset comparison passes this, so it shows path-exactness |
| F-duplicate | the rebuild side lists `bin/c.dll` twice, with one other path left out | fail: duplicate path and missing path named |
| F-poison-both | both the committed fixture manifest and the rebuild's own manifest file carry the same wrong sha256 for `bin/d.dll`, while the rebuilt `bin/d.dll` bytes are unchanged | fail, naming `bin/d.dll`: the guard hashes the rebuilt file and finds that it disagrees with the committed manifest. A manifest-to-manifest comparison passes this, so it tests the independence guard |
| F-size | same sha256 entry text, but the recorded byte length differs | fail, naming the path and both lengths |

Kept from the row and from the 11.7.71 call: read the committed bin-root manifest only; never touch the frozen
bin-root, the freeze worktree or the reserve-build binaries; real use only after the runs of record. These fixtures
run on synthetic data at any time.
