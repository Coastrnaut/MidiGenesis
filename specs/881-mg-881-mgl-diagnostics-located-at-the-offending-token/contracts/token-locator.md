# Contract: token locators (MG-881)

```cpp
// include/midigenesis/mgl/ast.h (mg_core, Qt-free)
struct Document { /* ... */ std::map<std::string, SourceLocation> spans, nameSpans; };  // text input only; not serialized
SourceLocation tokenSpan(const Document& d, std::string_view pointer, SourceLocation fallback);  // longest recorded prefix
SourceLocation nameSpan(const Document& d, std::string_view pointer, SourceLocation fallback);   // key token, else tokenSpan
void locateAtTokens(const Document& d, std::vector<Diagnostic>& diagnostics);  // relocates text-input diagnostics by path
```

Guarantees: codes, messages, hints, severities and paths unchanged; JSON input unchanged; idempotent.
