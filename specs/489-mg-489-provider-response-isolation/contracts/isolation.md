# Contract: response isolation (MG-489)

- `std::optional<ProviderFailure> isolateResponse(const StructuredRequest&, const StructuredResponse&, const IsolationLimits& = {})`: nullopt when clean or when `!resp.ok`. Order: oversized (tool calls, text) → encoding (text) → injection (text) → malformed_json (only when `req.outputSchema`) → bounds, encoding and injection inside the parsed value → per tool call: unexpected_tool → tool_input (not an object, bounds, encoding, schema) → injection.
- `std::optional<std::string> injectionMarker(std::string_view)`: the first matching marker, lowercased.
- `Result<bool> validateIsolationLimits(const IsolationLimits&)`: `isolation.invalid_limits`.
- Factory: `ProviderChainOptions::isolation` (optional). Invalid limits fail the build with `isolation.invalid_limits`. A denial keeps `model`, `usage` and `requestId`, clears `text` and `toolCalls`, and its message names the check, never the model text.
