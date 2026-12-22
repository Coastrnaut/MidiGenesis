# Implementation Plan: MGL schema checked by the provider schema checker (MG-3438)

**Branch**: `feat/g-critique-5` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

New core test `core.mgl_schema_provider` (tests/core_standalone/mgl_schema_provider_check.cpp, tests/mgl_schema_provider.cmake)
reads docs/mgl/mgl-1.schema.json, runs ai::checkProviderSchema, groups the problems by category, asserts ok == false and
the pinned tally, and checks an accepted small schema with two planted keywords. No product code change.

## Technical Context

C++20, mg_core (ai unit), Qt-free, offline. The test takes the source dir as its argument.

## Constitution Check

Qt-free PASS; no provider call (the checker is local) PASS; no schema or golden change PASS; honest reporting of an unmet
acceptance (no faked pass) PASS.

## Project Structure

tests/core_standalone/mgl_schema_provider_check.cpp, tests/mgl_schema_provider.cmake (new); tests/CMakeLists.txt (one include).
