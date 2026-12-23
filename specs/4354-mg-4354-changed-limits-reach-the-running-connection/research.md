# Research: MG-4354

**R1. New connection per change, or one connection that asks?** Decision: the limits are asked for before each request. A new connection helps only the next song; the running one would
keep its copy (story 1.2). *Alternative*: put the limits into the comparison of the kept connection (`ai_connection.cpp:305-312`). It is the smaller change and passes AC-1, but not
story 1.2, and each change would throw the count away. The pattern exists: network settings are asked for before each request (`liveNetwork`, MG-2335, MG-4227).

**R2. Where the count lives.** Decision: in the window, one per page and way, and the budget layer books into it directly. *Alternative*: hand the count over when a connection is replaced, as
MG-4280 does. On the Create page an old connection can still have a request on its way while the new one starts; what the old one books later would be lost. Booking must therefore be done
under a short lock: look and reserve together, then send without the lock, then settle. A lock held during a send would stop the other work.

**R3. The consent layer.** Decision: with a source of limits it no longer counts requests; its check of the grant and of a withdrawn consent stays exactly as it is. Its limit for one request
(output tokens) reads the source, and for a running song the smaller of start and now. *Alternative*: give it the source for both. Two counters for one limit is how it came to differ.
Without a source (tests, other callers) it behaves as today.

**R4. Cache, timeout, effort.** Decision: they join the comparison of the kept connection. They do not limit spending in the middle of a song, so the next request of a *new* song is enough for
timeout and effort; the cache mark is read per request, because the acceptance says "the next request". The window's count makes a replaced connection harmless.

**R5. Lowered output limit in a running song.** Decision: refuse the next request that was planned with more. *Alternative*: lower the number in the request. An answer cut at the smaller limit is paid and
often useless.

**R6. The table.** Decision: the panel gets a function that returns the limits that hold now and puts them beside the record's sums for the present period. *Alternative*: write the limits into the record.
The record is append-only and by design records only (MG-833); a limit there would start to refuse by itself and would be wrong after the next change.

**R7. A row for all tokens.** The person's limit counts input and output together; the record has two rows. Decision: the panel adds one row "tokens" with the sum, for the present period only.
The view on the command line and in the MCP server stays.

**R8. What counts as "set by the person".** Decision: an output limit is chosen when it differs from the automatic one that the page would write, or when it is stored as an own setting of the parameters
page. A person who typed exactly the automatic value cannot be told apart; then the limit follows the context and is named, as FR-014 says.

**R9. Existing tests that could be affected** (names looked up in the list of allowed test files): test_consent_gate.cpp (request limit of the consent layer without a source: unchanged),
test_mg4280_compose_limits.cpp (`requestLimitOverTwoComposes`: same outcome, the reason now always comes from the budget layer), test_verb_api_route_follows_limits.cpp, test_ai_connection_e2e.cpp.
