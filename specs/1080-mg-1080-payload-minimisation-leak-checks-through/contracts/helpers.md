# Contract: record text and leak check (Qt-free)

- `std::string boundedRedacted(std::string_view text, std::size_t maxBytes, const PrivacyPolicy&)` - redact, then cut at
  the last UTF-8 boundary <= maxBytes; the withheld marker is returned unchanged.
- `std::vector<LeakFinding> scanText(std::string_view text, const std::vector<std::string>& sessionSecrets)` - findings
  per line; kinds secret, email, path.
Tool: `mgrv::recordedRequests()` (tests), records keep their field names; no new CLI option.
