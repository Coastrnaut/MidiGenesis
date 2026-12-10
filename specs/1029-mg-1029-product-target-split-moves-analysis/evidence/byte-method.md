# Byte comparison method (MG-1029)

The programs embed the configure-time source commit (`MG_BUILD_SOURCE_COMMIT` in the generated
`build/windows-msvc-ninja/src/generated/midigenesis/build_provenance_config.h`, cmake/MidiGenesisBuildProvenance.cmake,
MG-645), so every commit changes the program bytes on purpose. For the before/after comparisons the header is held at
the base value: the copy generated at base b7b298880 is saved (C:/GIT/MidiGenesis-tmp/mg-1028-1030-split/m29/
build_provenance_config.before.h) and restored after each reconfigure and before the comparison build, so
build_provenance.cpp compiles with the same commit string. Every other input is the change under test. After the
comparisons the slot is reconfigured, which writes the real commit again. Approved by the lead (2026-12-10).
