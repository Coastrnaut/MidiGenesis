# Contract: MG-2430 AI change announcement (Qt-free, mg::shell)

```cpp
struct AiChangeFacts { std::string role; std::vector<std::string> tracks; int firstBar = 0, lastBar = 0;
                       std::string author; std::uint64_t version = 0; };
AiChangeFacts aiChangeFacts(const Composition& before, const Composition& after, std::string role, std::string author,
                            std::uint64_t version);
std::string aiChangeAppliedText(const AiChangeFacts& f);
// "AI change applied: <role> changed <tracks>, bars A-B, by <author>; version N. Undo reverts it."
std::string aiChangeRefusedText(const std::string& role, const std::string& code, const std::string& reason);
// "AI change not applied: <role>; <code> <reason>."
```

GUI wiring: ComposerSessionService emits `aiChangeDecided(bool applied, QString text)` once per approveRow of an
AI-authored proposal (applied or refused); MainWindow posts it as AlertKind::AiChange, polite, unless
`setAiChangeAnnouncements(false)` (test-only, planted variant).
