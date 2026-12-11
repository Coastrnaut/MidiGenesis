# Research: Locked docs environment

## R1. Lock format
- Decision: one requirements-style file, one package per line with `==` exact version and one or more `--hash=sha256:`
  values, first line a comment naming the pinned Python minor version.
- Rationale: pip installs it directly with hash checking turned on, and a person can read it without tools.
- Alternatives: a TOML lock from another tool (adds a second tool to the exception); a JSON lock (harder to read).

## R2. Where the wheels come from
- Decision: a gitignored `.docs-wheels/` folder, filled only by `docs.py fetch` (only prebuilt wheels, hash-checked).
- Rationale: CLAUDE.md forbids automatic downloads; an explicit step keeps the download visible and reviewable.
- Alternatives: committing wheels (large binary files in history); downloading during build (forbidden).

## R3. Private environment
- Decision: `build/docs-env/` created by the standard virtual-environment module, installed with no index and with
  required hashes.
- Rationale: keeps the docs tools away from any other Python on the machine and away from product build trees.

## R4. Licence record and accepted list
- Decision: `licences.tsv` with package, version, licence and source; the accepted list of the clarifications; other
  licences need a `reviewed` row.
- Rationale: project keeps MIT; reviewing only the unusual licences keeps the record small.

## R5. Checking for no compiler and no network
- Decision: the docs CI job (MG-1173) runs `build` on a runner with no C++ compiler on the path and outbound network
  blocked for that step; locally the quickstart shows the same with the network turned off.
- Rationale: the drafted acceptance; proving it on the runner is cheaper than proving it on every machine.

## R6. Sphinx-Test-Reports
- Decision: not locked now; added only after its fixture pilot passes (steer 11.10 Q1; MG-1174 owns the pilot).
