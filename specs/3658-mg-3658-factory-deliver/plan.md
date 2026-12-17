# Implementation Plan: Song factory delivery (MG-3658)

**Branch**: `feat/mg-3657-factory-post` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

## Summary

A `deliverSong` step in the MG-3657 orchestration module and `factory deliver` in the factory CLI: checks the song record,
names and writes the album folder write-once, records delivery.json, appends the catalogue index row and the print store
entry, and appends a `state delivered` event through the MG-3659 record API.

## Technical Context

C++20, mg_core (core/project, core/platform placeNewFile and saveAtomic, analysis/corpus holdout guard); CTest; Windows x64
primary. Offline, Qt-free, no Python, no DAW.

## Constitution Check

I PASS; II offline, deterministic names PASS; III orchestration module, CLI file PASS; IV MIDI copied byte for byte PASS;
V/VI planted tests PASS; VII hashes of every file, credit none, holdout guard PASS.

## Project Structure

```text
include/midigenesis/orchestration/factory_post.h   # DeliverOptions, deliverSong, cleanName
src/orchestration/factory_deliver.cpp              # delivery, index row, print store
src/cli/factory_post_cli.cpp                       # factory deliver
tests/cli/factory_deliver.cmake                    # planted album, CRLF index, prints, foreign folder, versions
docs/cli/README.md
```
