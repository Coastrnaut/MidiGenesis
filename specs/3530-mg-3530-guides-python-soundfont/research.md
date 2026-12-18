# Research: MG-3530

## R1. Python in the troubleshooting guide
- Decision: reword the one Python item (both copies) to "If you build MidiGenesis from source ...; the studio itself
  needs no Python, and these developer checks are optional".
- Rationale: a search finds Python only in that item (lines ~101 and ~211); its fix ("Install Python") is the only
  instruction that reaches users.
- Alternatives: delete the item (rejected: builders lose the explanation of the missing tests).

## R2. Where the product limits live
- Decision: `include/midigenesis/export/fluidsynth.h`: `kMaxSoundFontBytes = 1ull << 30; // 1 GiB` and
  `kMinFluidMajor = 2`. The guide text is in `docs/guides/professional.md`, "Fallback reasons".
- Rationale: these constants are what `inspectSoundFont` and the library loader enforce.
- Alternatives: reading a compiled value through a test binary (rejected: needs C++ and a build).

## R3. Check form
- Decision: a CMake script like `docs.bench_field_name`, registered from `tests/repo_check/CMakeLists.txt`, listed in
  `MG_GATE_DOCS`, no pass pattern (exit code only). `tests/test-audit.tsv` is a generated census table; its
  completeness test is not registered in this build, so the row is added when the table is next regenerated.
- Rationale: no new C++ in the repository checker; runs in the gate's product set.
