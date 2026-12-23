# Quickstart: MG-4250

```text
ctest --preset agent-ninja-release -R "^(core\.factory_run|core\.factory_interleave|core\.factory_seam_damage|core\.factory_watch|core\.factory_reprove|core\.factory_filled_row|cli\.factory_from_cell|cli\.factory_cli_route)$"
```

Expected: 8 tests pass. The three made-up shapes are joined, the damaged ones are held, and the records name version 3
([contracts/bar-rule.md](contracts/bar-rule.md)). Nothing is sent.
