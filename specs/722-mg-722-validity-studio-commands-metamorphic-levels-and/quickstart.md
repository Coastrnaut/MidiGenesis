# Quickstart: MG-722

```
midigenesis_ws studio validity metamorphic --component canary --cases 200 --out out/v --json   # outcome violations, exit 0
midigenesis_ws studio validity metamorphic --metrics pitch.range --relation transpose --cases 20 --json
midigenesis_ws studio validity levels --input tests/fixtures/<song>.mgl --construct repetition --json
midigenesis_ws studio validity matrix --input tests/fixtures/<song>.mgl --json
ctest --preset agent-ninja-release -R "^cli\.r6_validity_"
```
