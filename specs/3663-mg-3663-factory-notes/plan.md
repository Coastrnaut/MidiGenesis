# Implementation Plan: Per-song listening notes (MG-3663)

**Branch**: `feat/mg-3657-factory-post` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

## Summary

`notesText(songDir)` in the Qt-free orchestration module builds the text from post.json, the attempt's chart (compiled in
memory with the same options) and the events. Deliver writes it; `factory notes` prints or writes it; `listen` joins the
event kinds.

## Technical Context

C++20 mg_core (mgl/chart compile, core/time TimeMap, analysis/factory_judge facts); CTest. Offline, Qt-free.

## Constitution Check

I PASS; II deterministic text PASS; III orchestration + CLI PASS; V/VI planted tests PASS; VII never a quality claim
(banned-word test) PASS.

## Project Structure

```text
include/midigenesis/orchestration/factory_post.h   # notesText, kBannedNoteWords
src/orchestration/factory_notes.cpp                # notes text
src/orchestration/factory_post.cpp                 # listen kind; deliver writes notes
src/cli/factory_post_cli.cpp                       # factory notes
tests/cli/factory_deliver.cmake                    # notes in delivery, listen event, held notes, banned words, byte-stable
```
