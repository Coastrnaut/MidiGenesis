# Contract: scripts/guide_facts_check.py

```text
python -I scripts/guide_facts_check.py --guide NAME [--root DIR]
python -I scripts/guide_facts_check.py --self-test [--root DIR]
```

- `NAME`: a key of the checker's guide table. MG-575 adds `ai-composer` -> `docs/guides/ai-composer.md`.
  MG-576 and MG-577 add their own keys and guide-specific rules.
- Reads only; no network, no subprocess, no writes.

## Exit codes and output

- 0: `guide facts NAME: OK (F facts, C codes, L links, P paths)`.
- 1: one `ERROR <file>:<line> <class>: <detail>` line per finding, then `guide facts NAME: N defects`.
- 2: unreadable guide or unknown NAME.
- Self-test: `guide facts selftest: all N defects detected` (exit 0) or `MISSED <class>` lines (exit 1).

## Rules (all guides)

1. `section`: every required `##` heading of the guide is present.
2. `facts`: a `## Source facts` table with header Claim | File | Symbol | Test | Code and at least the guide's
   minimum number of rows.
3. `file`, `symbol`, `test`, `code`: per fact row as in data-model.md.
4. `required-code`: each code the guide must explain appears in the Code column.
5. `path`: each backticked token that starts with `src/`, `include/`, `tests/`, `scripts/`, `docs/`, `specs/` or
   `.autonomy/` and has no wildcard exists.
6. `link`: each relative Markdown link resolves; `#anchor` matches a heading slug of the target (or this guide).
7. `adr`: each "ADR 000N" and "ADR R3-000N" resolves to an ADR file.
8. `claim`: blanket privacy/retention phrases (list of `provider_privacy_check.py`) only on a line attributing them
   to a provider.
9. `secret`: no e-mail address, user-profile path or key-shaped text.
10. `wording`: none of the words excluded by the repository wording policy.

## Self-test

Applies one mutation per class to the live guide text in memory (drop a section, rename a file, rename a symbol, an
unknown test, an unknown code, delete a required code, an unknown path, a broken link, an unknown ADR, a blanket
claim, an e-mail address, an excluded word) and requires each to produce a finding of exactly that class.
