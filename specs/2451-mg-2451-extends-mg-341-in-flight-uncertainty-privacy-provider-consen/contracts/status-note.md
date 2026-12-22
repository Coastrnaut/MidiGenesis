# Contract: uncertain-request note (MG-2451)

- `std::string uncertainRequestsNote(std::size_t n)`: "" for 0; "; 1 request with no known outcome, not resent"; "; N
  requests with no known outcome, not resent".
- `std::string connectionStatusText(const ConnectionStatus& s, std::size_t uncertainRequests)`:
  `connectionStatusText(s) + uncertainRequestsNote(uncertainRequests)`.
- `RequestJournal::resolve` on an attempt already resolved by a retry: `ws.journal.state`, message "attempt <id> was
  already resolved; a retry already exists: <child id>". Nothing written.
