# Quickstart: MG-5339

Build `mg_core_tests` (Release), then:

```text
ctest --preset agent-ninja-release -R "r6_album_motif_map|album_motif_transposed"
```

Expected: both pass. At the commit "MG-5339 test" both are red: the two-note motif has two pairs. See
[contracts/order-links.md](contracts/order-links.md).
