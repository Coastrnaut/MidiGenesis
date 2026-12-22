# Data Model: MG-1366

- Failure code `response.empty` (kind MalformedResponse, httpStatus 200, usage kept).
- Failure code `response.truncated` (kind LimitExceeded, httpStatus 200) now also for partial text.
- `StructuredResponse.truncatedText` (string, empty unless a cut-off reply was turned into a failure; never serialised to a provider).
