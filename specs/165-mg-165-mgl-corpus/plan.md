# Implementation Plan: MG-165 MGL corpus

**Branch**: `worktree-agent-aa9a42e42997b4240` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add an original MGL corpus as test fixtures: 9 five-minute song plans in 9 genre families and 12 short exercises, all canonical,
warning-free and compiled by tests that pin the SMF SHA-256 per plan and seed in a manifest. A QtTest suite enforces manifest
completeness, validation, duration bounds, canonical form, reproduction and originality guards (unique titles outside a deny list,
no free text besides titles, unique theme identities vs the corpus and existing fixtures). A CLI CTest reproduces one song through
the shipped executable (also in the core-only build). No production code change is expected.

## Technical Context

**Language/Version**: C++20 / MSVC x64, /W4 /WX; fixtures in MGL text

**Primary Dependencies**: mg_core MGL (parser, formatter, preview, compiler, motif identities), midi SMF writer, core SHA-256

**Storage**: tests/fixtures/mgl/corpus/{songs,exercises}/*.mgl, corpus.json

**Testing**: tests/unit/test_mgl_corpus.cpp; CTest cli.mgl_corpus_song_a/_b + compare_files; MG-165 step in mgl_check (one song
and one exercise compile in the core-only preset)

**Target Platform**: Windows x64 Debug/Release/core-only

**Project Type**: test data + tests

**Performance Goals**: corpus suite < 60 s in Debug (each plan compiled twice)

**Constraints**: originality (constitution VII), no network, existing fixtures unchanged

**Scale/Scope**: 21 plans, 1 manifest, 1 test suite, CTest entries, contract §9.14

## Constitution Check

I PASS; II deterministic pins PASS; III no dependency PASS; IV compiled scores validated PASS; V test-first (manifest/test before
pins) PASS; VI no quality claims about the music PASS; VII original material, provenance recorded, deny-list guard PASS.
Post-design: PASS.

## Project Structure

```text
tests/fixtures/mgl/corpus/corpus.json
tests/fixtures/mgl/corpus/songs/*.mgl        # 9 songs: pop, rock, house, lofi, jazz, ambient, folk, cinematic, latin
tests/fixtures/mgl/corpus/exercises/*.mgl    # 12 exercises
tests/unit/test_mgl_corpus.cpp               # NEW
tests/CMakeLists.txt                         # cli.mgl_corpus_* entries
tests/core_standalone/mgl_check.cpp          # MG-165 step
specs/147-.../contracts/mgl-ast-v1.md         # §9.14
```

## Complexity Tracking

No violations.
