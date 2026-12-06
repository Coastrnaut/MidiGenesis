# Contract: reference theory checker, version 2 additions (MG-875)

Extends specs/728-mg-728-reference-theory-checkers-built-from-the-frozen/contracts/reference-cli.md (unchanged
otherwise; its independence rule B5 and maintenance rule apply).

## Command

`python -I scripts/experiments/theory_reference/theory_reference.py check NOTES.json [--profile kk|temperley|as]
[--definitions 1|2] [--performed]`

- `--definitions 1` (default): reference version 1 behaviour, output byte-identical to MG-728's frozen v1.
- `--definitions 2`: theory-definitions-v2.md. Overlapping notes in one voice are separated (sep/1) instead of exit 5.
- `--performed` (version 2 only; with version 1 it is a usage error, exit 2): pre/1 before checking.
- Exit codes unchanged (0, 1, 2, 3, 5).

## Version 2 rule ids
The nine version 1 rules, `vl.dim_to_perfect_fifth`, `cad.type`, `key.estimate`.

## Dev scoring for version 2 labels
- `kind` worked_example: the rules of its family (TD section of the id: 3-10 the eight `vl.*` rules, 11 `cad.type`)
  must equal `expected` exactly (shared exact-multiset rule 2-3); not-applicable dict compared.
- `kind` rule with `scored_rules`: only those rules are scored (findings multiset of each scored rule equals the
  expected entries of that rule); not-applicable dict compared.
- `kind` rule without `scored_rules`: rules of `expected` by `expected`, rules of `expected_absent` silent; not-applicable
  dict compared.
- Matching key as version 1 (rule_id, subtype, voices, tick; cad.type adds iac_reason, none_reason).
