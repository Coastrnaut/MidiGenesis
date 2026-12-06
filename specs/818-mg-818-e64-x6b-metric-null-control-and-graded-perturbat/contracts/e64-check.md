# Contract: E64 analysis result

| Situation | outcome |
|-----------|---------|
| every cell observed, 0 metrics move under the null control | support |
| any metric value (or known/unknown state) changes under a round trip | contrary (metrics and songs named, invalid until fixed) |
| no `analyze`/`export`, a crash or timeout, a writer identity that moves a metric | not_estimable (coverage table) |

Graded responses and unexpected movers are descriptions; they never change the outcome. No p, no interval.
