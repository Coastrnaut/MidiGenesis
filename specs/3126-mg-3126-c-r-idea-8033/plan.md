# Implementation Plan: No source file claims a measured benefit of tool use (MG-3126)

**Branch**: `feat/done-main-0102` | **Date**: 2027-01-02 | **Spec**: [spec.md](spec.md)

## Summary

Nothing is built. MG-2220 corrected the sentence and added the check; this plan names the lines that prove it.

## Technical Context

One CMake script that reads text files. No new file, option, stored data or contract, so there is no research.md,
data-model.md or contracts folder. No risk area (money, keys, consent, privacy, lost work).

## Constitution Check

VI (no unsupported claims): this check guards it, unchanged. V: only tests that ran are named. Pass.

## What proves each requirement

| Requirement | Test | Where |
|---|---|---|
| FR-001, FR-002 | `backlog.cap_0579.ac01` | `tests/governance/claims/no_benefit_claim.cmake`, `_scan` over `src/` and `include/` (case ignored; reading no file is a failure) |
| FR-003 | `backlog.cap_0579.ac01_planted` | the same script with `PLANT`: the old sentence in a scratch folder |

Commit: 52ed76c208 (MG-2220). `git grep -i "measured a benefit" -- src include` on d850a65449: no hit.

Gate 43 (run 20270102T033636Z at e684946632, `.autonomy/evidence/MG-1807/20270102T033636Z/test-product.log`): tests 3981 and
3982 passed.

## Project Structure

`specs/3126-mg-3126-c-r-idea-8033/`: spec.md, plan.md, quickstart.md, tasks.md, checklists/. No source file changes.
