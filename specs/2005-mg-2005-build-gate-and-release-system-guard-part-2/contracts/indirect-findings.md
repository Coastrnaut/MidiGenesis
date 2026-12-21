# Contract: output of `mg_repo_check architecture`

Direct lines are unchanged. New lines:

```text
ARCH <rule> <file>:<line> <forbidden include> through <helper>[ -> <helper>...]:<line>
NOTE <rule> <file>:<line> <forbidden include> through <helper>[ -> <helper>...]:<line> (approved include <header>)
```

- `<file>:<line>` is the include in the checked layer; the last `<line>` is the forbidden include in the last helper.
- Link lines keep the form `ARCH <rule> target:<target> <library>`.
- Exit 0 clean (notes allowed), 1 violations, 2 the rules cannot be read.
- `--indirect`: the planted indirect cases, then the repository. Last line when all is well:
  `architecture indirect: OK (<n> planted cases)`.
