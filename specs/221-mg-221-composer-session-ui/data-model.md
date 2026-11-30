# Data Model: MG-221 Composer session UI

## ComposerSessionPanel (state)

| Field | Description |
|---|---|
| state | MG-202 composition state of the session (null before start) |
| coordinator | MG-218 coordinator (null before start) |
| provider chain | inner provider, optional consent gate, effective provider (null = offline) |
| providerMode | "offline" or the provider name, plus "(mock provider, protocol test, not a real model)" for mocks |
| status | last user-facing status line |

## ProviderAccess

| Field | Description |
|---|---|
| provider | shared provider, or null when unavailable |
| request | MG-171 consent request (destination, provider, model, data categories, limits) |
| unavailable | reason shown when the provider is null |

## Controls (object name, accessible name)

| Object name | Accessible name |
|---|---|
| sessionGenre | Genre |
| sessionDuration | Duration in seconds |
| sessionSeed | Seed |
| sessionMaxSteps | Maximum role steps |
| sessionProviderCalls | Maximum provider calls per session |
| sessionUseProvider | Use the selected provider |
| sessionStartBrief, sessionStartPlan, sessionCancel, sessionApprove, sessionReject | descriptive button names |
| sessionPlan | Session plan and role order |
| sessionProposals | Proposed changes |
| sessionFindings | Role findings |
| sessionBudget | Budget usage |
| sessionLog | Session run log |
| sessionStatus | Session status |

The dock `dockComposerSession` is titled "Composer session".

## Status flow

| Step | Result |
|---|---|
| No session | Running |
| Running, after a brief | Awaiting plan approval |
| Running, otherwise | Completed, budget exhausted, cancelled or failed |
| Awaiting plan approval: approve or reject | Running again |
| Awaiting plan approval: cancel | Cancelled |
