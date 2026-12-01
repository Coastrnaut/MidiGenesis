#pragma once
// Privacy and retention (MG-179). Pure C++20 in the composition core (no Qt, no network, no I/O): what may leave
// the machine in a provider request. A minimal musical score context replaces free text (title, track names and
// metadata are withheld unless the user shares them), every request is redacted (file paths, e-mail addresses,
// key-like secrets, listed secrets and listed personal terms) and capped, and a provider wrapper applies this to
// every request so no caller can forget it. Retention disclosures state what the provider keeps, quoting facts
// verified on the provider's documentation with the source and the check date.
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/score.h"

namespace mg::ai {

struct PrivacyPolicy {
    bool shareTitle = false;               // include the (redacted) title in the score context
    bool shareTrackNames = false;          // include (redacted) track names; otherwise "<role> <n>"
    std::size_t maxContextChars = 8000;    // 500..100 000; the summary is cut with "[truncated]"
    std::size_t maxTurnChars = 20000;      // system prompt and each turn
    std::vector<std::string> secrets;      // exact strings replaced by [secret]
    std::vector<std::string> personalTerms;  // whole word, case-insensitive, length >= 3 -> [personal]
    // MG-488: raw audio or file content (data:/file: URIs, long base64 runs, audio/MIDI signatures, NUL bytes) is
    // refused by PrivacyFilteredProvider (privacy.raw_media, nothing sent) unless explicitly allowed. Off by default.
    bool allowRawMedia = false;
};

struct RedactionReport {
    int paths = 0, emails = 0, secrets = 0, personal = 0;
    std::size_t charsBefore = 0, charsAfter = 0;
    bool truncated = false;
    int total() const { return paths + emails + secrets + personal; }
    RedactionReport& operator+=(const RedactionReport& o);
};

// Session secret registry (MG-169 key-file amendment): API keys loaded in this process (key-file accounts, the
// credential store) are registered here and replaced by every redaction, redactText below and the Qt-layer
// redactSecrets, whatever their prefix. Thread-safe; values shorter than 8 characters are ignored; at most 256 kept.
void registerSessionSecret(std::string_view secret);
std::vector<std::string> sessionSecrets();
void clearSessionSecrets();  // tests only

// Replaces paths ([path]), e-mails ([email]), secrets ([secret]) and personal terms ([personal]). Idempotent; the
// placeholders never match; musical notation such as C/G, V/V or 4/4 is left alone.
std::string redactText(std::string_view text, const PrivacyPolicy& p, RedactionReport* report = nullptr);
// Musical summary for providers: tempo, meter, key, sections (label/type, bars, energy, chords), tracks (role,
// note count, range). Title/track names only when shared (and redacted); metadata never.
std::string minimalScoreContext(const Composition& c, const PrivacyPolicy& p, RedactionReport* report = nullptr);
// Redacts and caps the system prompt and every turn; redacts tool descriptions (names and schemas are product
// constants and stay unchanged).
StructuredRequest sanitizeRequest(StructuredRequest req, const PrivacyPolicy& p, RedactionReport* report = nullptr);

// Decorator: every request is sanitised before the inner provider sees it; MG-488: a request carrying raw media or
// file content is refused (privacy.raw_media) unless the policy allows it.
class PrivacyFilteredProvider : public ModelProvider {
public:
    PrivacyFilteredProvider(ModelProvider& inner, PrivacyPolicy policy) : inner_(inner), policy_(std::move(policy)) {}
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    StructuredResponse send(const StructuredRequest& req) override;
    void cancel() override { inner_.cancel(); }
    const RedactionReport& lastReport() const { return last_; }
    const PrivacyPolicy& policy() const { return policy_; }

private:
    ModelProvider& inner_;
    PrivacyPolicy policy_;
    RedactionReport last_;
};

struct RetentionDisclosure {
    std::string provider;  // provider kind name
    bool leavesComputer = false;
    std::string summary;
    std::vector<std::string> facts;
    std::string sourceUrl;
    std::string checkedOn;  // date the facts were read on the provider's documentation
};
RetentionDisclosure retentionDisclosure(ProviderKind kind, bool remote);

}  // namespace mg::ai
