# Contract: architecture rules (extension of the MG-1171 rule check)

- New option `--interfaces FILE` (default `manual/architecture/interfaces.tsv`), passed by the docs command's `rules` step.
- Rules: `req-unmapped` (pilot or accepted-wave system `req` with neither `satisfies` nor `component_gap`), `gap-stale`
  (both), `interface-unknown`, `risk-design`, `decision-fields`, `arc42-order` (the page's level-two headings are not the
  twelve arc42 names in order).
- Notice `interfaces-stale` when the table's built commit is not an ancestor of the commit being checked; never a failure and
  never a pass for an interface missing from the table.
- Count line: `requirements N, mapped M, gaps G, components C, interfaces I, high risk H, detailed D, decisions K`.
- Exit codes and output form as the MG-1171 contract. Metamodel version 4 with a change note naming MG-1178.
