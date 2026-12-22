# Contract: redaction surfaces (MG-3474)

```text
std::string redactSurfaceText(std::string_view text, const PrivacyPolicy& p, RedactionReport* report = nullptr);
    // == redactText(text, p, report), byte for byte
struct PlantedValue { std::string kind, value; };
struct SurfaceText { std::string name, text, freeText; };
Json redactionParity(const std::vector<PlantedValue>& planted, const std::vector<SurfaceText>& surfaces, const std::string& shared);
```
