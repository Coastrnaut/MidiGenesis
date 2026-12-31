#pragma once
// Privacy and retention (MG-179). Pure C++20 in the composition core (no Qt, no network, no I/O): what may leave
// the machine in a provider request. A minimal musical score context replaces free text (title, track names and
// metadata are withheld unless the user shares them), every request is redacted (file paths, e-mail addresses,
// key-like secrets, listed secrets and listed personal terms) and measured (MG-4314: a text over the limit
// refuses the request, no text is ever cut), and a provider wrapper applies this to every request so no caller can forget it. Retention disclosures state what the provider keeps, quoting facts
// verified on the provider's documentation with the source and the check date.
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/score.h"

namespace mg::ai {

// MG-4314: the longest text of a request, in bytes, after private data was replaced: the instructions, one message or one
// tool answer. A longer text refuses the whole request (kPrivacyTextTooLong) before anything is booked or sent.
inline constexpr std::size_t kMaxTextBytes = 400000;
inline constexpr const char* kPrivacyTextTooLong = "privacy.text_too_long";

struct PrivacyPolicy {
    bool shareTitle = false;               // include the (redacted) title in the score context
    bool shareTrackNames = false;          // include (redacted) track names; otherwise "<role> <n>"
    std::size_t maxContextChars = 8000;    // 500..100 000; the summary is cut with "[truncated]"
    std::size_t maxTurnChars = kMaxTextBytes;  // bytes of the instructions, each message and each tool answer (at least 16)
    std::vector<std::string> secrets;      // exact strings replaced by [secret]
    std::vector<std::string> personalTerms;  // whole word, case-insensitive, length >= 3 -> [personal]
    // MG-488: raw audio or file content (data:/file: URIs, long base64 runs, audio/MIDI signatures, NUL bytes) is
    // refused by PrivacyFilteredProvider (privacy.raw_media, nothing sent) unless explicitly allowed. Off by default.
    bool allowRawMedia = false;
};

struct RedactionReport {
    int paths = 0, emails = 0, secrets = 0, personal = 0;
    int trackNames = 0;  // MG-611/MG-179: withheld track names replaced by their "<role> <n>" alias
    std::size_t charsBefore = 0, charsAfter = 0;
    bool truncated = false;  // the song summary was cut to maxContextChars; a request's text is never cut
    // MG-4314: the request's texts against the limit.
    std::size_t textLimit = 0;    // 0: nothing was measured
    std::size_t longestText = 0;  // bytes after replacement
    std::string longestPlace;     // "the instructions", "a message" or "a tool answer"
    bool withheld = false;        // a text was too long to be checked for private data
    // MG-1364: replacements of a listed personal term that is also a tempo or mood word (intent_words.h); the term is
    // still removed (privacy wins) and this counts it for the request preview. Excluded from total().
    int intentConflicts = 0;
    bool tooLong() const { return withheld || (textLimit > 0 && longestText > textLimit); }
    int total() const { return paths + emails + secrets + personal + trackNames; }
    RedactionReport& operator+=(const RedactionReport& o);
};

// Session secret registry (MG-169 key-file amendment): API keys loaded in this process (key-file accounts, the
// credential store) are registered here and replaced by every redaction, redactText below and the Qt-layer
// redactSecrets, whatever their prefix. Thread-safe; values shorter than 8 characters are ignored; at most 256 kept.
void registerSessionSecret(std::string_view secret);
std::vector<std::string> sessionSecrets();
void clearSessionSecrets();  // tests only

// Replaces paths ([path]), e-mails ([email]), secrets ([secret]) and personal terms ([personal]). MG-660: secrets also
// cover JSON credential fields ("api_key", "access_token", "password", "secret", "authorization" and the like: the value
// becomes "[secret]", the JSON stays valid; a plain "token" field is a product revision token and stays) and the sk-,
// gh?_, AKIA and xox?- key formats. Idempotent; the
// placeholders never match; musical notation such as C/G, V/V or 4/4 is left alone. MG-4717 (ruling 505): a personal term ends at
// '_' too ("Song_for_Max"), but never changes one of the program's own names: a JSON key ("max":) or a word of small letters
// joined with '_' (max_velocity).
std::string redactText(std::string_view text, const PrivacyPolicy& p, RedactionReport* report = nullptr);
// A track, section or song name for a provider: one line without control characters, redacted, at most kMaxNameBytes
// (MG-3551). Names come from files of other people and must not look like further lines of the context.
inline constexpr std::size_t kMaxNameBytes = 200;
std::string nameForProvider(std::string_view name, const PrivacyPolicy& p, RedactionReport* report = nullptr);
// Musical summary for providers: tempo, meter, key, sections (label/type, bars, energy, chords), tracks (role,
// note count, range). Title/track names only when shared (and redacted); metadata never.
std::string minimalScoreContext(const Composition& c, const PrivacyPolicy& p, RedactionReport* report = nullptr);
// MG-611/MG-179 privacy fix: the song's tracks with their "<role> <n>" alias, numbered per role in track order exactly
// as minimalScoreContext and the scoped context name them.
std::vector<TrackAlias> songTrackAliases(const Composition& c);
// MG-4315: the alias of each track, in track order ("lead 1").
std::vector<std::string> trackAliasNames(const Composition& c);
// The aliases that are applied: a track is left out when its name is empty, already its alias, or a role name (any
// case; it says nothing private and replacing it would rewrite role fields); later duplicates of a name are left out.
std::vector<TrackAlias> effectiveTrackAliases(const std::vector<TrackAlias>& tracks);
// Withheld track names -> aliases (restore = false) or aliases -> names (restore = true) in one pass (no chaining),
// case-insensitive, whole words. Text: names of at least 3 characters, also in their JSON-escaped form. JSON: every
// string value (never keys) that equals a name is replaced whatever its length, longer strings as text.
std::string replaceTrackNames(std::string_view text, const std::vector<TrackAlias>& aliases, bool restore, int* count = nullptr);
Json replaceTrackNamesInJson(const Json& value, const std::vector<TrackAlias>& aliases, bool restore, int* count = nullptr);

// MG-660, MG-4171: the one redaction of a tool-call input, for what is sent (sanitizeRequest) and what is kept (the session
// audit's transcript). Object keys, numbers, booleans and structure stay; every string value at any depth is redacted as
// text (redactText), and any value under a credential name (password, api_key, accessToken and the like, any case, with or
// without '_' and '-') becomes "[secret]" whatever its type; null stays null. Idempotent.
Json redactJson(const Json& value, const PrivacyPolicy& p, RedactionReport* report = nullptr);

// Redacts and measures the system prompt, every turn and every tool result (never cut: `report` says whether one is over
// maxTurnChars, and the caller must then not send, see tooLong()); redacts the string values of earlier tool-call
// inputs (MG-660: keys, numbers and structure kept; values under credential keys become "[secret]"); redacts tool descriptions, except for
// personal terms (MG-4717: descriptions, names and schemas are the program's own text; names and schemas stay unchanged). MG-611/MG-179: unless the policy shares track names, the request's song
// tracks are replaced by their aliases first in the system prompt, turn text, tool results (JSON structure kept) and
// the tool inputs of earlier assistant turns; the returned request carries no songTracks.
StructuredRequest sanitizeRequest(StructuredRequest req, const PrivacyPolicy& p, RedactionReport* report = nullptr);

// MG-4314: the refusal for a report with tooLong(): kPrivacyTextTooLong with the longest text's place, size and limit;
// never a part of the text.
ProviderFailure textTooLongFailure(const RedactionReport& report);

// Decorator: every request is sanitised before the inner provider sees it; MG-4314: a request with a text over the limit is
// refused whole, before the inner provider (budget, consent, network) sees it; MG-488: a request carrying raw media or
// file content is refused (privacy.raw_media) unless the policy allows it. MG-611/MG-179: with track names withheld the
// reply's text and tool inputs get the real names back, so tools and callers see the song's own names.
class PrivacyFilteredProvider : public ModelProvider {
public:
    PrivacyFilteredProvider(ModelProvider& inner, PrivacyPolicy policy) : inner_(inner), policy_(std::move(policy)) {}
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    StructuredResponse send(const StructuredRequest& req) override;
    std::optional<ProviderFailure> refusalBeforeSend(const StructuredRequest& req) const override;  // MG-4314
    void cancel() override { inner_.cancel(); }
    void resetCancel() override { inner_.resetCancel(); }  // MG-832
    bool sharesTrackNames() const override { return policy_.shareTrackNames; }  // MG-4315: what this very filter does
    const RedactionReport& lastReport() const { return last_; }
    // MG-3799: requests that passed this step; lastReport() belongs to the last request, passed or refused.
    std::int64_t preparedCount() const { return prepared_; }
    const PrivacyPolicy& policy() const { return policy_; }

private:
    ModelProvider& inner_;
    PrivacyPolicy policy_;
    RedactionReport last_;
    std::int64_t prepared_ = 0;
};

// MG-611/MG-179: attaches the song's tracks to every request (StructuredRequest::songTracks) so the privacy layer
// below can withhold their names, and says that the request holds this song (MG-4338); everything else passes through unchanged.
class SongScopedProvider : public ModelProvider {
public:
    // MG-4338: `present` reads the private marks that hold for this song at each send.
    SongScopedProvider(ModelProvider& inner, const Composition& song, PrivateMarksSource present)
        : inner_(inner), tracks_(songTrackAliases(song)), content_(SongContent::of(song, std::move(present))) {}
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    StructuredResponse send(const StructuredRequest& req) override;
    std::optional<ProviderFailure> refusalBeforeSend(const StructuredRequest& req) const override;  // MG-4314: with the tracks
    void cancel() override { inner_.cancel(); }
    void resetCancel() override { inner_.resetCancel(); }  // MG-832
    bool sharesTrackNames() const override { return inner_.sharesTrackNames(); }

private:
    ModelProvider& inner_;
    std::vector<TrackAlias> tracks_;
    SongContent content_;
};

struct RetentionDisclosure {
    std::string provider;  // provider kind name
    bool leavesComputer = false;
    std::string summary;
    std::vector<std::string> facts;
    std::string sourceUrl;
    std::string checkedOn;  // date the facts were read on the provider's documentation
    // MG-2355: who controls what the recipient keeps (the user guide's "Who controls it"); shown by the privacy notice.
    std::string controlledBy;
};
RetentionDisclosure retentionDisclosure(ProviderKind kind, bool remote);
// MG-3801: what Anthropic's documentation says about the content of a Claude batch.
RetentionDisclosure claudeBatchRetention();

}  // namespace mg::ai
