# Quickstart: MG-4918

Build `midigenesis_studio_core` and `mg_core_tests` (context_section_routes_check), then run:

```text
ctest -R "^(core\.context_section_routes|cli\.studio_part_motif_register|cli\.studio_part_context_section)$" -j 8 --timeout 900
```

Expected: all pass. By hand, on a synthetic song (the CLI test writes one):

```text
midigenesis_studio_core studio part alternatives --track ID --start-bar 8 --end-bar 12 --n 1 --input song.mgl --dry-run --json --context --register-low 60 --register-high 67
```

gives one version whose event hash differs from the same request without the register; without `--context` the same
options exit 5 with `regen.context_required`. See [the contract](contracts/part-alternatives-options.md).
