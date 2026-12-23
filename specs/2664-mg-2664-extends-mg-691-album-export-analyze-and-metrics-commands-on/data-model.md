# Data model: MG-2664

- **Catalogue id list**: ordered list of metric ids read from the generated catalogue rows.
- **Analyze id list**: ordered `result.report.metrics[].id` of `studio analyze --all`.
- **Key-flow expectation**: integer; keys of main-01 (C major), main-02 (D major), main-05 (A minor); order t1,t2,t3 -> 4; t2,t1,t3 -> 2.
- **Track row**: `position` (1..N), `energy` (0..1), `track` (album track id) from `result.order.tracks[]` of `studio album check`.
- **Workspace state record**: info output head and branches, album token.
