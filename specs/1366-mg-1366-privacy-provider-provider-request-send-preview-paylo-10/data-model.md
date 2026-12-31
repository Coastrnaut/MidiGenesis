# Data Model: MG-1366

- Failure code `response.empty` (kind MalformedResponse, httpStatus 200, usage kept, never resent; cost without a usage: worst case).
- No new field. The part of a cut-off reply stays where main keeps it (`text`, or `refusedText` once the reply is refused).
