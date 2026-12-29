# Quickstart: MG-5064

```text
ctest --preset agent-ninja-release -R "^cli\.(range|output_never_input|r7_theory_fixtures|r7_theory_fixtures_generate|r8_explicit_inputs)|cap_0563"
midigenesis_studio_core studio range variants --list list.txt --seeds 1 --ops C0,C1 --out out --dry-run
```

The second command reports `"written": 0` and `out` stays empty. With the build c3c9a59fe9 it makes three files.
