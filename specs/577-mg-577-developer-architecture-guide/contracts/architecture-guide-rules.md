# Contract: guide_facts_check.py additions for MG-577

`python -I scripts/guide_facts_check.py --guide developer-architecture` -> `guide facts developer-architecture: OK (...)`.

All MG-575 rules apply, plus:

- `dependency`: table under `## Dependency rules` with header `Rule | Kind | ADR | What it forbids`; the set of rule
  ids equals the ids in `docs/architecture/dependency-rules.json`; each row's kind matches its list (`include_rules`
  -> include, `link_rules` -> link, `construct_rules` -> construct); each row's ADR number equals the rule's `adr`
  stem number; `core-no-qt` and `core-links-no-qt` present; the guide text names `workspace-writes-service-only`,
  `workspace-open-hosts-only`, `governance.architecture` and `governance.edit_paths`.
- `adr-index`: table under `## ADR index` with header `ADR | Decision`; every file in `docs/architecture/adr/*.md`
  and `docs/round3/adr/*.md` is linked from it.

Self-test mutations added: a rule row removed, an unknown rule row, a wrong ADR on a rule, a wrong kind, an ADR index
row removed.
