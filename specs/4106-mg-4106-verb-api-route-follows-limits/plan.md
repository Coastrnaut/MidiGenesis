# Implementation Plan: The Claude API verb route follows the limits (MG-4106)

**Branch**: `fix/mg-4105-running-work-offline` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

StudioAiConnection records, next to the network key (MG-4071), a limits key of exactly what `buildVerbApiRoute` builds the session
from: the cost cap, every price field of the Provider Studio prefs, the output-token limit and the Claude model
(`verbApiLimitsKey`). `verbApiSessionCurrent` compares both keys; `verbApiRoute()` hands out the kept session and `buildVerbApiRoute`
returns early only while both are current. Otherwise the old session is retired (MG-4105) and a new one is built from the stored
values, so the next preview shows the new price and cap and the route's own cap check refuses an over-cap send before anything is sent.

## Technical Context

**Language/Version**: C++20, Qt 6 (mg_gui); mg_core unchanged by this id
**Testing**: tests/gui/test_verb_api_route_follows_limits.cpp (4 cases); core.api_verb_route keeps the cap refusal
**Constraints**: no local build now; compile checked by reading
**Scope**: src/gui/ai_connection.h/.cpp, one test

## Constitution Check

- Spend safety: a lowered cap applies at the next click; no send passes an old cap; nothing is resent. Pass.
- Mocks only, no key, no network. Pass.

## Deviation

The code (386f282183) was committed after clarify and before this plan; the plan describes it.

## Results

Run 2026-12-22 ~17:50 EST in slot-2b on 927704acca (same run as MG-4105): test_verb_api_route_follows_limits passed with
all 5 cases, windowPriceAndCapFollow included (the window test first failed because it did not open the studio shell, which
installs the AI connection: fixed in 927704acca).

Planted fault MG_PLANT_4106_EARLY_RETURN (scratchpad planted-fault-4106.patch, applied, rebuilt, run, reverted):
eachLimitMakesTheSessionOld (cap lowered), priceShowsInNextPreview and windowPriceAndCapFollow fail. Caught.
