# Contract: MG-2473 proofs

| Test | Mode | Holds | Planted |
|------|------|-------|---------|
| backlog.mg2473.ac01 | revision_graph_residuals_check ac01 | NCA(h6,h7) = NCA(h7,h6) = r3 of rivals {r2,r3}; control fork answer | planted-earlier-rival |
| backlog.mg2473.ac02 | ... ac02 | one new version, parents[0] = start head, earlier records equal, verifyGraph(true) ok | planted-changed-content |
| backlog.mg2473.ac03 | ... ac03 | uncertain + interrupted, graph unchanged, bases in graph, 0 provider calls | planted-missing-base |

Each mode prints `revision_graph_residuals_check: OK`.
