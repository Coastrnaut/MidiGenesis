# Contract: screening explanation (include/midigenesis/composer/templates.h)

```cpp
struct ScreeningExplanation { std::string code, where; std::size_t position = 0; std::string found, why, writingSystems, fix; };
std::vector<ScreeningExplanation> explainScreening(std::string_view text, std::string_view where = {});
std::vector<ScreeningExplanation> explainTemplateScreening(const PromptTemplate& t);  // fields in templateSafetyIssues order
std::string screeningNoticeText(const std::vector<ScreeningExplanation>& e);           // one line each, plus "N more"
```

Line form: `<where>, character <position>: <found>. <why> <writingSystems sentence> Fix: <fix>`.
Test `backlog.r8_238.ac01`: Persian (U+200C), Hindi (U+200D), Hebrew (U+200F) fixtures, two hidden characters, phrase,
artist, clean text, invalid UTF-8, 9+ hidden characters, built-in templates unchanged; planted fault: an explanation
reduced to the generic message is rejected. Prints `r8_238_screening_explanation_check: OK`.
