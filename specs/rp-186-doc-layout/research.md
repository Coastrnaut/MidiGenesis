# Research: Simple public docs layout (RP-186)

Phase 0 decisions. Inputs: approved plan v2 (out/rp186/summary-v2.md, classification-v2.csv, references-v2.md,
against origin/main 1014c5442) and the branch base 14bfa905a.

## D1. Plan still valid on the branch base
- Decision: use the v2 classification unchanged.
- Rationale: `git diff --stat 1014c5442 14bfa905a -- docs ':!docs/lab' README.md CONTRIBUTING.md scripts/README.md
  examples/README.md` is empty; the 62 docs pages and 2 root files are as classified.
- Alternatives: re-classify (no change found, not needed).

## D2. Mirror targets
- Decision: `docs/<p>` moves to `docs/lab/reference/<p>`; `docs/process/speckit.md` to `docs/lab/process/speckit.md`;
  root originals to `docs/lab/reference/root/`.
- Rationale: owner decision; relative links between moved pages keep their form.

## D3. Link rewriting
- Decision: one rewriter (out/rp186) that, for every markdown file outside `specs/`, `.autonomy/`, `.claude/`,
  `.specify/`, `tests/`, resolves each relative inline link against the file's base location, maps the target through
  the move map, and writes the path relative to the file's new location (anchor kept). Links to a merge source from a
  public page go to the absorbing public page; from any other page to the lab copy. A link whose anchor exists in the
  base target but not in the new public target goes to the lab copy. Links in code fences are left alone.
- Rationale: deterministic, covers moved pages linking out and live lab pages linking in, fixes links in the same
  commit as the move.
- Alternatives: hand edits (error-prone over 128 files).

## D4. Verification by the existing checks
- Decision: copy a current Release `mg_repo_check.exe` from a warm slot into `out/rp186/bin/` and run 29 doc-related
  checks (21 subcommands, round3-guides x4, guide-facts x3, docs-check through its job driver) before and after; plus
  the `claims_docs` Python checker (readme-status, loopback, engines). Baseline on 14bfa905a: all 29 pass.
- Rationale: shows exactly which checks lose a target and must be retargeted by engineering; no native build.

## D5. Check strings on trimmed public pages
- Decision: keep on the public page every string that states real product behaviour or that a check reads from a page
  that stays public: README research-preview and release-hold statements, docs links list, `## Status` markers and
  per-round breakdown, loopback sentence phrases, count markers, verified example sessions; engines.md determinism
  section; privacy-security recorded-fields tables and online-offer statements; `Supported revisions:` line in
  docs/mcp/README.md; studio exit table in docs/cli/README.md; MGL grammar keywords and examples. Strings in sections
  cut for being internal (per-workflow test citations, Source facts tables, ADR index) stay in the full lab copy.
- Rationale: plan trim table; a passing check on a public page is kept passing where it costs little; the rest is
  retargeted by engineering (follow-up file).
- Alternatives: keep everything public (defeats the purpose).

## D6. README status wording
- Decision: README keeps a two-to-three-line `## Status` with the round and record markers and the per-round
  breakdown, because `claims_docs` readme-status requires them. It is the only public place with round names.
- Rationale: FR-005 yields to a passing product check; recorded as a deviation.

## D7. Parallel drafting
- Decision: draft the public pages in up to four parallel subagents on disjoint files in this worktree (no commits by
  them); the lead runs the link checker and the checks and commits.
- Rationale: volume (~5,000 source lines read, ~2,300 written).

## D8. Non-markdown references
- Decision: re-grep the base for every moved/merged path (string forms `docs/<p>`, `/<p>` joins, `"dir" / "file"`
  joins as listed in references-v2.md), and write the follow-up with base line numbers, two engineering slots and the
  check-string locations. Agreed targets: `src/export/production_midi.cpp:476` → `docs/guides/professional.md#export`;
  `src/cli/adherence_cli.cpp` → `docs/cli/README.md#adherence`.

## Analyze pass (2026-12-05)

`/speckit-analyze` findings, all fixed in tasks.md: U1 (MEDIUM) T005 did not name the pages to copy; now lists the 13
pages plus the two root files. C1 (MEDIUM) FR-011 and SC-001 had no explicit task; T022 now checks them. No CRITICAL
or HIGH finding; coverage 13/13 FR and 6/6 SC have at least one task; constitution alignment PASS.
