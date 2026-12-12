# Data Model: MG-1207

## CliExpectations
| field | type | rule |
|---|---|---|
| model | string | pinned full id; empty = no model check (tests only) |
| allowedTools | list of string | exact names; init tools must be a subset |
| allowedMcpServers | list of string | init MCP server names must be a subset |

## CliStreamRecord
| field | meaning |
|---|---|
| response | StructuredResponse (provider `claude-code-cli`, kind Claude) |
| sessionId, cliVersion, initModel, authSource | from init |
| initTools, mcpServers, plugins | from init |
| servedModels, auxModels | assistant models; modelUsage keys other than the pinned model |
| hookEvents, unknownEvents, extraResults, lines | counts |
| numTurns, permissionDenials, resultSubtype, isError | from result |
| costEstimateUsd (optional) | total_cost_usd, cost_basis estimate_subscription |
| stopReasonInferred | true when no stop_reason was given |
| voidRule | "" or tools / plugins / mcp_servers / hook_event / no_init |
| mock | as given |

Failure precedence (Clarifications): malformed > no_init > isolation void > api_key_source > model_swap > result
endings > uncertain.
