# Quickstart: MG-2464

Prerequisite: an agent Release build (`agent-ninja-release`) with `mg_core_tests`.

```
ctest --preset agent-ninja-release -R "^backlog\.r8_191\.ac0[12]$|^core\.role_tools$" -j 8 --timeout 900
```

Expected:
- `backlog.r8_191.ac01` prints `role_lineage_check ac01: OK`: proposal lineage names exactly the edited tracks; refused names are reported with the right reasons; the role set is unchanged.
- `backlog.r8_191.ac02` prints `role_lineage_check ac02: OK`: two open songs; song B's head, token, branches and candidates unchanged; a B base token in an A run is refused with `mcp.roletools.song_mismatch`.
- `core.role_tools` still passes (MG-361 behaviour kept).

See [contracts/role-tool-lineage.md](contracts/role-tool-lineage.md).
