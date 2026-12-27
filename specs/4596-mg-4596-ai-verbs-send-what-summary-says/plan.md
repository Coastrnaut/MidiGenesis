# Implementation Plan: The AI verbs send what the privacy summary says

**Branch**: `spec/t1-privacy-b` | **Date**: 2026-12-24 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4596-mg-4596-ai-verbs-send-what-summary-says/spec.md`

## Summary

Make the request text of every AI verb honour Share title and Share track names, at the one place where the text is built, so the
preview, the consent hash, the call record and both routes (Claude API and Claude Code) see the same withheld text; map role names in
the reply back to the song's tracks; change the summary's `score_context` statement and the pages to say the song's notes are sent.
FR-003 (text sent to an AI) and FR-005 (shown text) wait for the owner's yes before implement.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang on Linux and macOS CI)

**Primary Dependencies**: Qt 6 only in src/gui and src/qt; the verb text builder (src/ai/verbs.cpp) and the privacy code
(src/ai/consent/) are in Qt-free code

**Storage**: none new; the call record keeps the outbound text as sent (FR-009)

**Testing**: CTest; Qt Test for the two routes offscreen (`QT_QPA_PLATFORM=offscreen`), stand-in providers only

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Project Type**: desktop application with Qt-free core

**Performance Goals**: renaming adds one pass over the request text (at most the turn limit in bytes); no measurable change

**Constraints**: no network in tests; no `claude` process; the request text stays byte-identical between preview, hash and send

**Scale/Scope**: about 4 source files, 2 pages, 2 test files

## Where the change goes (read at the copy's commit)

- Text builder: `src/ai/verbs.cpp` builds the request text (`mglOrNotes` :511-518, song block :621-631, whole text :705-716) from
  `VerbInput` (include/midigenesis/ai/verbs.h:61-63). The builder gets the person's privacy policy (shareTitle, shareTrackNames) in
  `VerbInput` and, when they are off, writes `(title withheld)` for the title and role names for the tracks in the song text, the locks
  text (:501), the maps (:483), the scope and the critique. In the chart form (:618-624) the chart text's title line and lane `name=`
  values are renamed too (include/midigenesis/mgl/chart.h:258, :229); its comments are left as typed (spec Clarifications).
- Role names: reuse `songTrackAliases` / `effectiveTrackAliases` (include/midigenesis/ai/privacy.h:77-80), the same aliases the
  contextual actions use (MG-611, src/orchestration/contextual_actions.cpp:787), so the names match the rest of the product.
- Reply: `checkVerbReply` (verbs.h:185) maps role names back to the base song's tracks before it compares and applies; a name it does
  not know stays refused as today.
- Why not in the routes: both routes send `request.text` byte for byte (src/gui/cli_verb_transport.cpp:64-65,
  src/gui/ai_verb_transport.h:94, api route preview at src/gui/api_verb_transport.cpp:91) and the rights check hashes it
  (`textSha256`); renaming later would make the preview and the hash differ from what is sent.
- Summary: `src/ai/consent/privacy_summary.cpp:52-55` `score_context` statement gets the FR-005 sentence (owner's yes first).
- Pages: docs/guides/ai-composer.md (around :1195-1197 and :1438-1443) and docs/guides/privacy-security.md (around :842).

## Constitution Check

- I Native toolchains: no change. Pass.
- II Offline, deterministic core: the change is in Qt-free code, deterministic, no network. Pass.
- III Safe optional integrations: no new provider, no fallback, no switch. Pass.
- V Proportionate verification: one route test per route plus a planted fault (SC-003). Pass.
- VI No unsupported claims: the summary becomes true of the text sent. Pass.
- VII Privacy: this feature repairs a privacy promise; text sent to an AI changes only after the owner's yes (CLAUDE.md rule). Pass
  with the owner gate.

## Project Structure

```text
specs/4596-mg-4596-ai-verbs-send-what-summary-says/
  spec.md  plan.md  research.md  quickstart.md  tasks.md  checklists/
src/ai/verbs.cpp                      # text builder, reply mapping
include/midigenesis/ai/verbs.h        # policy in VerbInput
src/ai/consent/privacy_summary.cpp    # score_context statement (FR-005)
src/gui/ai_verb_panel.cpp             # passes the person's policy into VerbInput (both routes)
tests/unit/test_privacy.cpp           # summary statements
tests/gui/test_api_verb_route.cpp     # API route outbound text
tests/gui/test_ai_verbs_gui.cpp       # Claude Code route outbound text (stand-in CLI)
docs/guides/ai-composer.md, docs/guides/privacy-security.md
```

**Structure Decision**: change the one text builder; no new header outside the ai area (group brief rule 7, wide headers).

## Complexity Tracking

None.
