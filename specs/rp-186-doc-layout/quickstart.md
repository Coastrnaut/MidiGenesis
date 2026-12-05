# Quickstart: validate RP-186

From the worktree root (helpers live in gitignored out/rp186/):

1. `python -I out/rp186/links.py check` → 0 broken links in public and moved pages, 0 newly broken links vs base.
2. `git diff --name-status -M 14bfa905a..HEAD` → every moved page is `R`; no path outside FR-010's allow-list
   (`python -I out/rp186/links.py scope`).
3. `python -I out/rp186/links.py strings` → every check string found at its location; `Supported revisions:` line
   equal in docs/mcp/README.md and docs/lab/reference/mcp/protocol.md.
4. `sh out/rp186/runchecks.sh out/rp186/after.txt` and compare with `out/rp186/baseline.txt` → differences are only
   checks that read moved paths; each is listed in docs/lab/process/rp186-engineering-followup.md.
5. Count: `git ls-files 'docs/*.md' ':!docs/lab/**' ':!docs/licenses/**' | wc -l` ≤ 20.
