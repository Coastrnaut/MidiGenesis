# Contract: notice checks (mg_core, include/midigenesis/ai/privacy_summary.h)

```cpp
// PrivacySummaryInput gains: bool importedMaterial = false;
std::vector<std::string> noticeStaleIds(const PrivacySummary& shown, const PrivacySummaryInput& current);
std::vector<std::string> noticeDisclosureGaps(const PrivacySummary& notice, std::string_view summaryText);
```

- `send_rights` text: "Before an AI action sends imported material (from a MIDI file or a song text), it asks you to confirm you may send it. Other AI requests do not ask this yet." (amended 2026-12-22 after review: only the AI action transports enforce the confirmation).
- noticeStaleIds: ids differing in text or sent flag, missing or extra; "retention_facts" when facts, source or date differ;
  "recipient_header" when the recipient or the leaves-this-computer flag differs.
- noticeDisclosureGaps: summary fields with count > 0 whose required words are absent (see research.md map).
- Tests: `backlog.mg2356.ac01` (staleness, 11 inputs flipped, planted stale notice), `backlog.mg2356.ac02` (rights line,
  4 provider kinds unchanged without the flag, planted notice missing the line), `backlog.mg2356.ac03` (disclosure, planted
  composition line without chords). Each prints `planted fault (...): caught` and `mg2356_notice_check <mode>: OK`.
