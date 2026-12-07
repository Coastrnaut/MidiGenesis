# Contract: Linux preset names (consumed by cmake/host_platform.cmake, gate.cmake, agent_slot.cmake, MG-993 CI)

| Kind | Names (family F in linux-gcc, linux-clang) |
|---|---|
| configure | F, F-core |
| build | F-debug, F-release, F-core-debug, F-core-release, F-install |
| test | F-debug, F-release, F-core-debug, F-core-release |

`linux-gcc` is the default Linux family (`MG_HOST_PRESET_FAMILY`); `GATE_PRESET_FAMILY=linux-clang` selects Clang.
