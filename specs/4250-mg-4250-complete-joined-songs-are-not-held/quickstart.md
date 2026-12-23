# Quickstart: MG-4250

```text
ctest --preset agent-ninja-release -R "^(core\.factory_run|core\.factory_interleave|core\.factory_seam_damage|cli\.factory_from_cell|cli\.factory_cli_route)$"
```

Expected: 5 tests pass. The three made-up shapes are joined, the damaged ones are held, and the records name version 2
([contracts/bar-rule.md](contracts/bar-rule.md)). Nothing is sent.
