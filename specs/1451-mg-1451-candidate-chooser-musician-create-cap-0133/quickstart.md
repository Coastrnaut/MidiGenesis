# Quickstart: MG-1451

```
ctest --preset agent-ninja-release -R "^core\.candidate\.(scoped_regeneration|restyle_keeps_melody|reimport_against_origin)$" -j 8 --timeout 900
```
- scoped_regeneration: track, region and phrase scopes, N = 3 each; outside-scope identity; metric changes listed; reject leaves main unchanged; N = 9 refused.
- restyle_keeps_melody: melody notes and sections identical; an accompaniment track differs; no-Lead song refused.
See [contracts/scoped-candidates.md](contracts/scoped-candidates.md).
