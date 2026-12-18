# Data model: MG-3691

## Contract (mg.accept.contract/1) addition

`traces`: optional list of `{path, sha256}`, oldest edit first, paths relative to the contract.

## Trace file

One `mg.edit.trace/1` object; or a list of them; or a chart-tool result with `edit_trace` (morph, write) or
`scopes[].edit_trace` (replace). Every trace object needs `schema`, `lane`, `section`, `before_sha256`,
`after_sha256`, `directives` and `occurrences`.

## Verdict `gen171` section

```
gen171: {
  label: "gen171" | "gen171+post-edit" | "none" | "refused",
  reason: string | null,
  source: "contract" | "--trace" | null,
  traces: [sha256...],
  edits: n (edits on the parent -> final path),
  generators: [op...] (sorted, distinct),
  post_edits: [ {lane, section, op, kind, fields, before, after} ] (first 20),
  post_edit_count: n,
  policy: "keep-attack-count" | "allow",
  attack_count: {parent: [lanes], original: [lanes], applies: bool, blocking: bool},
  rule: GEN171_RULE
}
```

## States

refused when the traces are missing, unreadable, mismatched or not joining; otherwise none, gen171 or
gen171+post-edit. Under the default policy the attack-count rule applies to every label except gen171.
