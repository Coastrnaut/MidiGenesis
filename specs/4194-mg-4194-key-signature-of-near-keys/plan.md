# Implementation Plan: A pentatonic or blues key is written with its minor or major signature (MG-4194)

**Branch**: `fix/export-key-muted` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

## Summary

The version 3 key signature (`v3KeySignature`, src/midi/smf.cpp:399) falls back to the version 1/2 rule for every scale
that is not a church mode, and that rule calls only the four minor-named scales minor. This id gives that fallback one
rule taken from the scale's own interval list: a minor third (3 semitones) and no major third (4) means the root's minor
signature, otherwise the root's major signature. The church modes keep F3-03, versions 1 and 2 keep their bytes, and the
reader still recognises files written before the change. Only the key signature bytes of five scales change:
minor_pentatonic, blues, hungarian_minor, hirajoshi and octatonic_wh.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core (midi, theory)
**Storage**: none
**Testing**: one Qt-free core check (`mg_core_tests`); one CLI script test through `midigenesis midi-export`
**Target Platform**: Windows x64 (record), Linux and macOS development
**Project Type**: desktop app with CLI and core library
**Performance Goals**: one look-up in a 23-entry table per key; nothing more is needed
**Constraints**: mg_core stays Qt-free; MGL grammar and schema unchanged; versions 1 and 2 byte-identical; notes unchanged
**Scale/Scope**: 23 scales x 12 roots

## Constitution Check

- I Native toolchains: C++/CMake only. Pass.
- II Offline, deterministic core: a pure function of the key. Pass.
- III Modular engines: the change stays in the MIDI writer and reader. Pass.
- IV Verified MIDI: the signature bytes are read back from the file in both tests; old files still read back. Pass.
- V Proportionate verification: each AC has a test with its planted fault (quickstart). Pass.
- VI Honest quality: the remark keeps saying the signature is the nearest one, not the exact key. Pass.
- VII Provenance and privacy: no data leaves the computer. Pass.

## Project Structure

### Documentation (this feature)

```text
specs/4194-mg-4194-key-signature-of-near-keys/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/key-signature.md
└── tasks.md
```

### Source Code (repository root)

```text
src/midi/smf.cpp                                     v3KeySignature: the third rule after the church modes;
                                                     v3KeySignatureBefore4194 (reader only); importer queues each
                                                     mg:key text under both signatures and skips used texts
tests/core_standalone/mg4194_key_signature_check.cpp new: 23 x 12 keys at version 3, versions 1/2 unchanged, notes
                                                     unchanged, old file read back, the planted present choice
tests/core/CMakeLists.txt                            core.mg4194.key_signature (after core.midi_value_limits)
tests/cmake/mg4194_key_signature_cli.cmake           new: midi-export of A minor_pentatonic and A blues, FF 59 bytes
                                                     and the remark; the present choice planted on the bytes
tests/generators/CMakeLists.txt                      cli.mg4194.key_signature (beside midi_export_exclude_muted)
docs/cli/README.md                                   one sentence where the MIDI key signature is described
```

**Structure Decision**: the rule lives where the signature is chosen; no new file in src.

## Complexity Tracking

No constitution violation.
