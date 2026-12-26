# Data model: MG-4325

Nothing new is stored. MG-1128 records already hold: per attempt the requests (first, continuation marked `kind: continuation`, repair), `continuationTurns` (0 or 1), the
failure code (`provider.max_tokens`, `budget.tokens` with reason `continuation`).

In memory only: `AiSongFlow::Connection.precheck`, `AiSongFlow::Connection.reserve`; `ai::ProviderResponse.cut` (not stored).
