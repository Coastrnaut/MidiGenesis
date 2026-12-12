# Quickstart: MG-1247

1. Build Release (mg_evidence, midigenesis, studio core; through the build token).
2. `ctest --preset agent-ninja-release -R "^evidence\.r7_release$" --timeout 900`: prints `r7_release: OK`; the planted
   licence cases (RL-083 onwards) pass.
3. Manual: `mg_evidence release assemble --dev-bin <bin> --out <dir>` then `mg_evidence release check --release <dir>`;
   the report lists `licences`.
