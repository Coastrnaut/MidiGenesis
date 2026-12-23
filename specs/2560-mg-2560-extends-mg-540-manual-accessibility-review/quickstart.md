# Quickstart: MG-2560

```
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -R "^(backlog\.r8_287\.ac0[12]|test_accessibility_review|governance\.accessibility_review(_negative)?)$" -j 8
```
Expected: all pass. The owner later performs the NR, HC and AX scripts and adds record files; until then every result stays pending.
