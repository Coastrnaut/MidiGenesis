# Contract: mg.accept.verdict/1 additions (MG-3640)

Additive fields; existing fields and meanings unchanged.

- `rules_stamp`: `128-142+RG7` [+`HD1` when every decision-154 sound rule blocks] [+`E1` when `e1.blocking_mode`].
- `e1`: see data-model.md. A blocking failure adds the cause
  `e1_entropy_drop (E1): lead <track> normalised interval entropy <final> vs O <o>, delta <d> (limit -0.2; bits <f> vs <o>)` to the retained-reference causes.
- `rule_hashes`: see data-model.md; present on every verdict, including `error`.

- `hook`: hook survival and label (data-model.md); never a cause, never in the stamp.

CLI additions to accept.py:
- `--grandfathered FILE`: step ids, one per line, `#` comments and blank lines ignored; unreadable -> verdict `error`.
- `--e1-report-only`: E1 never blocks and the stamp has no `+E1`.
- `--hookmap FILE`: Music's frozen hook map (`hookmaps/maps/<id>.json`); report only; unreadable -> verdict `error`.
