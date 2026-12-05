"""MG-666 (R6-002) experiment runner package. RUNNER_VERSION is part of the reuse key of every run manifest."""
RUNNER_VERSION = "r6-runner/1.0.0"

# Exit codes: the R6-061 table only (docs/cli/studio-cli.md); no new code.
EXIT_OK = 0
EXIT_USAGE = 2
EXIT_IO = 3
EXIT_VALIDATION = 5
EXIT_REFUSED = 7

OUTCOMES = ("support", "null", "contrary", "not_estimable", "not_run")
CONFIGURATIONS = ("release", "core-release", "fp-fast-probe")
STUDIO_PROGRAMS = ("midigenesis_ws", "midigenesis_studio_core")

EXPERIMENTS = "docs/lab/round6/experiments-r6.md"
FROZEN = "scripts/r6/runner/frozen.json"
RULES = "docs/lab/engineering/rounds/round6/claim-table-rules.md"
VALIDATED_METHODS = "scripts/r6/stats/validated_methods.json"
EVIDENCE_BUILD = "docs/lab/engineering/rounds/round6/evidence-build.json"
FIXTURE_MANIFEST = "tests/fixtures/r6/manifest.json"
RESULTS = "docs/lab/engineering/rounds/round6/results"
DRY_RESULTS = "out/r6-dry"
