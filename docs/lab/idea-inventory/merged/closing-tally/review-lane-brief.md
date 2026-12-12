# Review lane brief (shared by all new lanes)

You are a reviewer for the MidiGenesis engineering lead. You are read-only on code and specs.

**Where to write**
- Your only write is your own lane TSV in C:/GIT/MidiGenesis/.claude/worktrees/review-discovery/docs/lab/idea-inventory/merged/closing-tally/ (local branch review/discovery-local).
- Write rows to the file as you go.
- Commit at most every 25 rows: `git add <your file> && git commit -m "<lane>: rows A-B"`.
- Commit only your own file. If the index is locked, retry.
- Do NOT push. The lead pushes.

**Standard**
- Follow C:/GIT/MidiGenesis-tmp/review-standard.md (Codex 11.7.147) for the columns.
- Base every verdict on origin/main code, specs and tests. Use `git -C C:/GIT/MidiGenesis show origin/main:<path>`, or read C:/GIT/MidiGenesis/specs read-only.
- A covered or delivered verdict must cite the spec file:line AND the test file:line, and state would_fail_on_plant.
- Privacy, provider, consent and spend rows: review them fully and set domain=pcps (joint with Codex).

**Inputs** (all in closing-tally/)
- rule8-ids.tsv: the R8 items, in file order. Skip comment lines starting with '#'.
- e5-trace-eng.tsv: the covered calls and the class-a units (class `a(i+ii)` or `a(i only)`), in file order.
- Find a unit's ask text by grepping its id under docs/lab/idea-inventory/.

**Rules**
- No co-author or AI attribution.
- No builds or ctest.
- Never read holdout paths: out/r6-holdout, C:/GIT/MidiGenesis-holdout-backup, docs/lab/engineering/protocol/prompts/holdout.json.
- Keep your context small: grep first, then read only the lines you need.
- If a usage limit stops you, your last commit is the resume point.

**Final report** (5 lines or fewer): rows done, verdict counts, last sha.

## No script triage (lead, 2026-12-12 ~10:25)

Review every row one by one: read the ask, then the target spec FR/AC, then the test body. Never set a verdict from a keyword or word-overlap match. A script may only help you find where to look.

- `covered` or `delivered` needs a test assertion that checks that behaviour.
- `would_fail_on_plant=yes` only if that assertion would fail on the planted wrong behaviour.
