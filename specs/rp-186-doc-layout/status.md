# Status: RP-186 simple public docs layout

Branch `research/doc-layout` (base 14bfa905a), not merged into main.

## Counts

| | before | after |
|---|---|---|
| markdown pages in docs/ outside docs/lab and docs/licenses | 62 | 15 (14 hand-written + generated docs/mcp/tool-catalog.md) |
| lines in those pages + README.md + CONTRIBUTING.md | 9,896 + 245 = 10,141 | 2,270 + 156 = 2,426 |
| moved (`git mv`, renames) | | 38 |
| merged (`git mv` of the full original + content folded into a public page) | | 12 |
| kept public pages trimmed in place (full pre-trim copy in docs/lab/reference/) | | 13 (11 under docs/ + README.md + CONTRIBUTING.md) |
| new public pages | | 3 (docs/cli/README.md, docs/mcp/README.md, docs/architecture/README.md) |
| relative links rewritten | | 36 files (moves) + 13 copies + 20 files (merges) |
| broken relative links (throwaway checker) | 307 (all in docs/lab, pre-existing) | 307, 0 newly broken, 0 in public or moved pages, 0 bad anchors from public pages |

## Check results

Baseline 29/29 doc-related runs pass. After: 13 runs fail, all because a check reads a moved path or a cut
section (list and fixes in docs/lab/process/rp186-engineering-followup.md); docs.check, audit-fields, mgl-grammar-doc,
the claims_docs checks, the exit-table check and the MCP revisions line hold on the public pages.

## Deviations from the approved plan

- README keeps a five-line `## Status` with round markers and the per-round record breakdown (claims_docs
  readme-status), and engines.md keeps its determinism section verbatim, which names a Round 6 entry and an item id
  (claims_docs engines). Both are the only round/id mentions on public pages.
- quickstart.md is 263 lines (target ~220): the AI-first steps and the verified CLI blocks are kept whole.
- grammar.md is 345 lines (target ~300): every keyword, form and example had to stay.
- scripts/README.md is not trimmed (clarification: folder readme required by a repo check; left as is).
- The generated docs/lab/reference/cli/command-catalog.md has its schema link rewritten (otherwise broken from its new
  folder); the generator text must change accordingly (follow-up, slot A).
- docs/mcp/tool-catalog.md is left byte-identical (generated); its "see host-configuration.md" text is fixed by the
  generator change in the follow-up.
