# Implementation Plan: Listen-first picks (MG-3664)

**Branch**: `feat/mg-3657-factory-post` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

## Summary

`pickFirst(album, options)` in the Qt-free orchestration module (src/orchestration/factory_pick.cpp) reads delivery
records, chooses by farthest-point distance, moves earlier picks aside and writes copies, READ ME, record and playlist;
`factory pick` exposes it.

## Technical Context

C++20 mg_core (core/json, midi SMF reader, core/fs); CTest. Offline, Qt-free, no renderer.

## Constitution Check

I PASS; II deterministic PASS; III orchestration + CLI PASS; V/VI planted album test PASS; VII no quality claims, nothing
deleted PASS.

## Project Structure

```text
include/midigenesis/orchestration/factory_post.h   # PickOptions, pickFirst
src/orchestration/factory_pick.cpp
src/cli/factory_post_cli.cpp                       # factory pick
tests/cli/factory_deliver.cmake                    # planted album picks (with the delivered dev songs)
```
