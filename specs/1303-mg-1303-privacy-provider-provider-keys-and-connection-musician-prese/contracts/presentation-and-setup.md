# Contract: MG-1303

## mg::ai (claude_connect.h)
- `enum class ConnectProblem { None, Key, KeyCustody, Connection, Cancelled }`; `connectProblemName` → none | key |
  key_custody | connection | cancelled.
- `ConnectPresentation connectPresentation(const ConnectError&)`:

Covers all 14 `ConnectErrorKind` values (include/midigenesis/ai/claude_connect.h:120).

| ConnectErrorKind | problem | keepDialogOpen | statusFailure |
|------------------|---------|----------------|---------------|
| None | none | false | none |
| KeyFormat, ConsentMissing, InvalidKey, NoAccess, NoModels, NoOpus, PinnedUnavailable | key | true | none |
| StoreFailed | key_custody | true | none |
| Network, RateLimited, ProviderError, Malformed | connection | true | kind + HTTP status |
| Cancelled | cancelled | true | none |

## mg::ai (resilience.h)
- `enum class RemedyKind { Billing, Overload, RateLimit, Key, Permission, Network, Timeout, Request, Other }`; `remedyKindName`.
- `ProviderErrorNotice providerErrorNotice(const ProviderFailure&)`: SpendLimit → billing; Overloaded → overload;
  RateLimited → rate_limit; Authentication, CredentialMissing → key; Permission → permission; Network, Offline → network; Timeout → timeout; InvalidRequest, ContextExhausted, LimitExceeded, Unsupported → request;
  every other kind (None, PolicyRefused, ConsentRequired, NotFound, ServerError, Cancelled, MalformedResponse, Refusal,
  RemoteFallbackRefused) → other. Remedy text: billing and overload as in plan.md; others = `adviseFailure(f).remediation`.

## mg::qt (cli_studio_route.h)
- `struct CliSetupSummary { QString workFolder, program; std::string cliVersion; std::vector<std::string> args; bool programFound; std::string text, sha256; };`
- `CliSetupSummary setupSummary() const` (no start, no file write).
- `Status confirmSetup(const std::string& sha256)`: equal to the current summary → saved `setup_confirmed` + log line
  "<time> setup summary <sha256> confirmed by the person"; else `cli.route.setup_not_shown`. Program not found →
  `cli.route.setup_not_shown` too.
- `Status choose(bool on)`: on and no confirmation equal to the current summary → `cli.route.setup_not_shown`, state
  unchanged; off → as today.

## Tests
| Test | Program / mode | Checks |
|------|----------------|--------|
| backlog.cap_0017.ac01_show_key_without_model_access_key_pr | mg_core_tests connect_presentation_check ac01 | NoModels/NoAccess (from planted 403 and an empty list through `classifyModelsFailure`) → key, open, no statusFailure; feeding a `ConnectionStatusMachine` only `statusFailure` gives 0 announcements; Network/ProviderError → 1 announcement; plant (announce for no-access) fails |
| backlog.cap_0017.ac02_show_remedy_provider_error_type | mg_core_tests connect_presentation_check ac02 | 402 → billing remedy, 529 → overload remedy, every FailureKind non-empty remedy, no planted secret; plant (one generic remedy) fails |
| backlog.cap_0017.ac03_show_target_workspace_command_before | mg_qt_tests cli_setup_summary_check | summary lists folder, program, version, args with placeholders; choose(true) refused before confirm and after a change; confirm + choose succeeds; stored chosen without confirmation stays on; fake program never started; plant (choose without summary) fails |
