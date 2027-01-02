# Implementation Plan: A consent update keeps what this version doesn't know

**Branch**: `feat/small-s2-cost-consent` | **Date**: 2027-01-01 | **Spec**: [spec.md](spec.md)

## Summary

Reading keeps what it can't use: whole entries in three lists of `ConsentSnapshot`, other members beside the entry or the file they came from. Writing puts them back. The places that replace or remove an entry also remove the unreadable ones for the same thing.

## Technical Context

**Language**: C++20 | **Dependencies**: none new; Qt-free (`src/workspace`)
**Storage**: `consent-store.json`, same schema name, no new member
**Testing**: a standalone CTest program; files only in its own folder below the build tree, never the person's file
**Platform**: Windows x64, Linux and macOS, no platform code | **Project type**: desktop program with a command line
**Performance**: one more pass over a small file for each update
**Constraints**: one writer under the store's lock; never read anything unknown as consent
**Scale**: one header, one source file, one test

## Research and design (kept here, the feature is small)

- A member counts as unknown when this version's own text of the same entry doesn't have it. So a known member in an unusable form is kept too, and no list of names has to be maintained.
- Kept entries are not handed to callers as grants; `load()` gives them only in separate lists. So none can become consent by mistake.
- Alternative considered: change the text in place instead of writing it anew. Rejected, every writer of the store would change.
- Data: `unknown` on a grant, an import mark, an answer and the file; `unreadGrants`, `unreadImports` and `unreadAnswers` in `ConsentSnapshot`. No contract with the outside changes.
- A list of answers in another form (`answersOfAnotherForm` in consent_store.cpp): refused before the song is touched, and once more for every writer of the file right before it is written.
- The record of withdrawals isn't asked about unreadable entries, because their notes may have another meaning. They are removed in the step that clears the file.

## Constitution Check

No network, no Qt in the core, no secret in the file, one writer under the store's lock as before. Pass, also after the design.

## Project Structure

```text
include/midigenesis/workspace/consent_store.h                unknown members and unread entries
src/workspace/consent_store.cpp                              read, write, replace, take back
tests/core_standalone/mg4794_consent_unknown_check.cpp       new
tests/privacy_provider.cmake                                 registration
```

## How to check

The tests were written but not run red before the code. `backlog.mg4794.keeps_unknown`, `backlog.mg4201.*` and `backlog.r8_257.ac01` passed in `C:/GIT/MidiGenesis-tmp/closeout/build-logs-small-s2/own-1.log`; `backlog.mg_4365.*` was not in that run.

`ctest --preset agent-ninja-release -R "mg4794|mg4201|mg_4365|r8_257|consent"`. Fault patches (not run): `4794-drop-unread.patch`, `4794-drop-members.patch`, `4794-keep-after-withdrawal.patch`, `4794-one-stays-after-withdrawal.patch` must turn `backlog.mg4794.keeps_unknown` red.
