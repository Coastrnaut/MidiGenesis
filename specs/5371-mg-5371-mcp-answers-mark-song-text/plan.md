# Implementation Plan: Tool answers with text from a song say that it is data

**Branch**: `feat/mg-5371-5375` | **Date**: 2026-12-30 | **Spec**: [spec.md](spec.md)

## Summary

The MCP server adds the field to the answers of the tools that a short list in the program names, and the tool listing describes it for the same tools. The tools themselves and the studio's own role requests, which call
the tools without the server, stay as they are.

## Technical Context

**Language/Version**: C++20, without Qt

**Primary Dependencies**: the tool registry (MG-182) and the stdio server (MG-181) of `mg_mcp`; the free-text list of MG-1154

**Storage**: none

**Testing**: a check program that starts the server in memory with a planted project and reads its answers; the kept list in tests/ai/boundary

**Target Platform**: Windows x64, Linux x64, macOS arm64

**Project Type**: local server for AI programs over standard input and output

**Performance Goals**: none; one field

**Constraints**: no change of a tool's own answer; the recorded role texts stay; the listing stays valid against docs/mcp/tool-registry.schema.json

**Scale/Scope**: about 100 tools, one new source file, two places in the server

## Constitution Check

- Qt stays out of `mg_mcp`: pass.
- Local first, no silent sending: nothing new is sent to a provider. Pass.
- Proportionate, honest verification: real answers with planted text, not only the list. Pass.
- After the design: the same.

## Project Structure

```text
include/midigenesis/mcp/song_text.h         names of the marked tools; the listed schema and the answer with the field
src/mcp/song_text.cpp                       (found by the module's file list)
src/mcp/tool_registry.cpp                   toolListEntry and exportDocument list the schema with the field
src/mcp/protocol/server.cpp                 the answer of a successful call gets the field
docs/mcp/README.md                          one sentence
tests/ai/boundary/song-text-tools.tsv       the kept list
tests/core_standalone/song_text_mark_check.cpp
tests/mcp/CMakeLists.txt                    registration
```

## Order

Kept list and check with their registration, then the code, then the sentence in the guide.

## Complexity Tracking

None.
