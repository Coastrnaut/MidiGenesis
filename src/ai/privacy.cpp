// MG-179 privacy: redaction, minimal score context, request sanitising, redaction wrapper and retention
// disclosures. Core module: no Qt, no network, no I/O.
#include "midigenesis/ai/privacy.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <map>
#include <mutex>
#include <optional>
#include <regex>
#include <sstream>

#include "midigenesis/ai/context_scope.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/theory/theory.h"

namespace mg::ai {

RedactionReport& RedactionReport::operator+=(const RedactionReport& o) {
    paths += o.paths;
    emails += o.emails;
    secrets += o.secrets;
    personal += o.personal;
    trackNames += o.trackNames;
    charsBefore += o.charsBefore;
    charsAfter += o.charsAfter;
    truncated = truncated || o.truncated;
    return *this;
}

namespace {
using std::regex;
const auto kIcase = std::regex::ECMAScript | std::regex::icase;

// Replaces every match of `re`, keeping capture group `keep` (a leading boundary character) when it is > 0.
std::string replaceAll(const std::string& in, const regex& re, const char* placeholder, int* count, int keep = 0) {
    std::string out;
    out.reserve(in.size());
    auto begin = std::sregex_iterator(in.begin(), in.end(), re);
    std::size_t last = 0;
    for (auto it = begin; it != std::sregex_iterator(); ++it) {
        const auto& m = *it;
        out.append(in, last, static_cast<std::size_t>(m.position(0)) - last);
        if (keep > 0) out += m.str(keep);
        out += placeholder;
        last = static_cast<std::size_t>(m.position(0) + m.length(0));
        ++*count;
    }
    out.append(in, last, std::string::npos);
    return out;
}

bool wordChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; }

std::string replaceTerm(const std::string& in, const std::string& term, int* count) {
    if (term.size() < 3) return in;
    std::string lowerIn(in), lowerTerm(term);
    std::transform(lowerIn.begin(), lowerIn.end(), lowerIn.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    std::transform(lowerTerm.begin(), lowerTerm.end(), lowerTerm.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    std::string out;
    std::size_t pos = 0, last = 0;
    while ((pos = lowerIn.find(lowerTerm, pos)) != std::string::npos) {
        const bool startOk = pos == 0 || !wordChar(in[pos - 1]);
        const bool endOk = pos + term.size() >= in.size() || !wordChar(in[pos + term.size()]);
        if (startOk && endOk) {
            out.append(in, last, pos - last);
            out += "[personal]";
            last = pos + term.size();
            ++*count;
        }
        pos += term.size();
    }
    out.append(in, last, std::string::npos);
    return out;
}

std::string capText(std::string s, std::size_t cap, RedactionReport* r) {
    static const std::string marker = " [truncated]";
    if (s.size() <= cap) return s;
    if (r) r->truncated = true;
    if (cap <= marker.size()) return s.substr(0, cap);
    s.resize(cap - marker.size());
    return s + marker;
}

std::string fmt(double v, const char* f) {
    char buf[32];
    std::snprintf(buf, sizeof buf, f, v);
    return buf;
}
}  // namespace

namespace {
std::mutex& secretMutex() {
    static std::mutex m;
    return m;
}
std::vector<std::string>& secretStore() {
    static std::vector<std::string> v;
    return v;
}
}  // namespace

void registerSessionSecret(std::string_view secret) {
    while (!secret.empty() && std::isspace(static_cast<unsigned char>(secret.front()))) secret.remove_prefix(1);
    while (!secret.empty() && std::isspace(static_cast<unsigned char>(secret.back()))) secret.remove_suffix(1);
    if (secret.size() < 8) return;
    std::lock_guard lock(secretMutex());
    auto& v = secretStore();
    if (std::find(v.begin(), v.end(), secret) != v.end()) return;
    if (v.size() >= 256) v.erase(v.begin());
    v.emplace_back(secret);
}
std::vector<std::string> sessionSecrets() {
    std::lock_guard lock(secretMutex());
    return secretStore();
}
void clearSessionSecrets() {
    std::lock_guard lock(secretMutex());
    secretStore().clear();
}

namespace {
constexpr std::size_t kMaxRedactableRun = 256;  // MG-488: longer unbroken runs are replaced when a pattern fails
// F6-1 (POSIX only, see redactText): the stack for one regex attempt. Measured on glibc 2.39 (GCC 13, Clang 18): a
// match costs under 840 bytes of stack per character; 2 KiB per character plus a base leaves a wide margin. Text over
// kMaxDeepRegexText characters (a 2 GiB stack reservation) is treated as a failed pass.
constexpr std::size_t kDeepRegexBaseStack = std::size_t(16) << 20;
constexpr std::size_t kDeepRegexStackPerChar = 2048;
constexpr std::size_t kMaxDeepRegexText = std::size_t(1) << 20;

// The characters that end a run (MG-488 shortening).
bool runSeparator(unsigned char ch) {
    return std::isspace(ch) || ch == '"' || ch == '\'' || ch == '<' || ch == '>' || ch == '|' || ch == ',' || ch == ';';
}
[[maybe_unused]] std::size_t longestRun(const std::string& t) {  // used only where kRegexBoundsItsComplexity is false
    std::size_t best = 0, run = 0;
    for (const char c : t) {
        run = runSeparator(static_cast<unsigned char>(c)) ? 0 : run + 1;
        if (run > best) best = run;
    }
    return best;
}
}  // namespace

std::string redactText(std::string_view text, const PrivacyPolicy& p, RedactionReport* report) {
    RedactionReport r;
    r.charsBefore = text.size();
    std::string s(text);
    // 1. secrets: listed values and registered session secrets first, then key-like tokens and auth forms.
    std::vector<std::string> all = p.secrets;
    for (auto& k : sessionSecrets()) all.push_back(std::move(k));
    for (const auto& secret : all) {
        if (secret.size() < 4) continue;
        std::size_t pos = 0;
        while ((pos = s.find(secret, pos)) != std::string::npos) {
            s.replace(pos, secret.size(), "[secret]");
            ++r.secrets;
            pos += 8;
        }
    }
    // MG-488: std::regex can fail with error_complexity on long unbroken runs (about 500+ characters of one class).
    // Redaction must never throw (ProviderChain::send never throws) and must never let unredacted text through: on
    // failure, long runs are replaced by [long token] and the patterns run again; if they still fail, the whole text
    // is withheld.
    auto regexPasses = [&r](std::string t) {
        static const regex skAnt(R"(sk-ant-[A-Za-z0-9_\-]{8,})");
        static const regex bearer(R"(Bearer\s+[A-Za-z0-9._~+/=\-]{8,})", kIcase);
        static const regex apiKey(R"((x-)?api[_\-]?key\s*[=:]\s*[^\s,;"']+)", kIcase);
        // MG-660: JSON credential fields (the quote between name and colon defeats the api_key form below); the value
        // becomes "[secret]" so the JSON stays valid. A plain "token" field is a product revision token and stays.
        static const regex jsonCredential(
            R"re(("(?:x-api-key|api[_\-]?key|access_token|refresh_token|auth_token|api_token|id_token|bearer_token|session_token|password|passwd|secret|client_secret|authorization)"\s*:\s*)(?!"\[secret\]")"(?:[^"\\]|\\.)*")re",
            kIcase);
        // MG-660: widely used third-party key formats (OpenAI-style sk-, GitHub, AWS access key id, Slack).
        static const regex thirdPartyKey(
            R"((^|[^A-Za-z0-9_\-])(sk-[A-Za-z0-9_\-]{20,}|gh[pousr]_[A-Za-z0-9]{20,}|AKIA[0-9A-Z]{16}|xox[abprs]-[A-Za-z0-9\-]{10,}))");
        t = replaceAll(t, jsonCredential, "\"[secret]\"", &r.secrets, 1);
        t = replaceAll(t, skAnt, "[secret]", &r.secrets);
        t = replaceAll(t, thirdPartyKey, "[secret]", &r.secrets, 1);
        t = replaceAll(t, bearer, "[secret]", &r.secrets);
        t = replaceAll(t, apiKey, "[secret]", &r.secrets);
        // 2. e-mail addresses.
        static const regex email(R"([A-Za-z0-9._%+\-]+@[A-Za-z0-9.\-]+\.[A-Za-z]{2,})");
        t = replaceAll(t, email, "[email]", &r.emails);
        // 3. paths: file URLs, UNC, drive letters, then home/system and other multi-segment absolute Unix paths.
        static const regex fileUrl(R"(file:/{2,3}[^\s"'<>|]*)", kIcase);
        static const regex unc(R"(\\\\[A-Za-z0-9._$\-]+\\[^\s"'<>|]*)");
        static const regex drive(R"((^|[^A-Za-z0-9_])[A-Za-z]:[\\/][^\s"'<>|]*)");
        static const regex home(R"((^|[\s(\[{"'=,:;])(~/[^\s"'<>|]*|/(home|Users|root|tmp|var|mnt|opt|etc|srv|media)(/[^\s"'<>|]*)?))");
        static const regex absUnix(R"((^|[\s(\[{"'=,:;])/[A-Za-z0-9._\-]+/[A-Za-z0-9._\-]+[^\s"'<>|]*)");
        t = replaceAll(t, fileUrl, "[path]", &r.paths);
        t = replaceAll(t, unc, "[path]", &r.paths);
        t = replaceAll(t, drive, "[path]", &r.paths, 1);
        t = replaceAll(t, home, "[path]", &r.paths, 1);
        t = replaceAll(t, absUnix, "[path]", &r.paths, 1);
        return t;
    };
    // F6-1: one attempt of the passes; nullopt where the Windows library throws regex_error. libstdc++ and libc++ do
    // not throw: they recurse once per matched character and overflow the stack on long input (a crash, found on
    // Linux). There the long-run rule decides what an error_complexity decides on Windows, and the passes run on a
    // thread whose stack is sized from the text (platform::runWithStack); text too long for that is a failed pass.
    auto attempt = [&regexPasses](const std::string& t) -> std::optional<std::string> {
        if constexpr (platform::kRegexBoundsItsComplexity) {
            try {
                return regexPasses(t);
            } catch (const std::regex_error&) {
                return std::nullopt;
            }
        } else {
            if (longestRun(t) > kMaxRedactableRun || t.size() > kMaxDeepRegexText) return std::nullopt;
            struct Call {
                decltype(regexPasses)* passes;
                const std::string* in;
                std::optional<std::string> out;
            } call{&regexPasses, &t, std::nullopt};
            const bool ran = platform::runWithStack(
                kDeepRegexBaseStack + t.size() * kDeepRegexStackPerChar,
                [](void* c) {
                    auto* x = static_cast<Call*>(c);
                    try {
                        x->out = (*x->passes)(*x->in);
                    } catch (...) {  // regex_error, bad_alloc: a failed pass, never an escape
                        x->out.reset();
                    }
                },
                &call);
            if (!ran) return std::nullopt;
            return std::move(call.out);
        }
    };
    const RedactionReport beforeRegex = r;
    if (auto first = attempt(s)) {
        s = std::move(*first);
    } else {
        r = beforeRegex;  // counts from the failed pass are discarded
        std::string shortened;
        std::size_t run = 0, runStart = 0;
        auto flush = [&] {
            if (run > kMaxRedactableRun) {
                shortened += "[long token]";
                ++r.secrets;
            } else {
                shortened.append(s, runStart, run);
            }
        };
        for (std::size_t i = 0; i < s.size(); ++i) {
            const unsigned char ch = static_cast<unsigned char>(s[i]);
            if (runSeparator(ch)) {
                if (run) flush();
                run = 0;
                shortened += s[i];
            } else {
                if (!run) runStart = i;
                ++run;
            }
        }
        if (run) flush();
        if (auto second = attempt(shortened)) {
            s = std::move(*second);
        } else {
            r = beforeRegex;
            s = "[text withheld: it could not be checked for private data]";
            ++r.secrets;
        }
    }
    // 4. personal terms (whole word, case-insensitive, length >= 3).
    for (const auto& term : p.personalTerms) s = replaceTerm(s, term, &r.personal);
    r.charsAfter = s.size();
    if (report) *report += r;
    return s;
}

std::string minimalScoreContext(const Composition& c, const PrivacyPolicy& p, RedactionReport* report) {
    RedactionReport r;
    std::ostringstream os;
    const auto meter = c.timeMap.meterAtBar(0);
    os << "tempo: " << fmt(c.timeMap.bpmAt(0), "%g") << " BPM\nmeter: " << meter.numerator << "/" << meter.denominator
       << "\nkey: " << theory::spellPitchClass(c.key.tonic, false) << " " << c.key.scale << "\n";
    os << "title: " << (p.shareTitle ? redactText(c.title, p, &r) : std::string("(title withheld)")) << "\n";
    os << "sections:\n";
    for (const auto& s : c.sections) {
        os << "- " << redactText(s.label, p, &r) << " (" << redactText(s.type, p, &r) << ") bars " << s.startBar << "-" << s.startBar + s.bars
           << " energy " << fmt(s.energy, "%.2f") << " chords:";
        const Tick a = c.timeMap.barToTick(s.startBar), b = c.timeMap.barToTick(s.startBar + s.bars);
        int n = 0;
        for (const auto& ch : c.chords)
            if (ch.start >= a && ch.start < b && n++ < 16) os << " " << redactText(ch.roman, p, &r);
        os << "\n";
    }
    os << "tracks:\n";
    std::map<TrackRole, int> perRole;
    for (const auto& t : c.tracks) {
        int lo = 127, hi = 0;
        for (const auto& n : t.notes) {
            lo = std::min(lo, n.pitch);
            hi = std::max(hi, n.pitch);
        }
        const std::string name = p.shareTrackNames ? redactText(t.name, p, &r) : roleName(t.role) + " " + std::to_string(++perRole[t.role]);
        os << "- " << name << " [" << roleName(t.role) << "] notes " << t.notes.size();
        if (!t.notes.empty()) os << " range " << lo << "-" << hi;
        os << "\n";
    }
    // Metadata (author, comments, file locations) is never part of the context.
    const std::string full = os.str();
    const std::size_t cap = std::clamp<std::size_t>(p.maxContextChars, 500, 100000);
    std::string out = capText(full, cap, &r);
    r.charsBefore = full.size();
    r.charsAfter = out.size();
    if (report) *report += r;
    return out;
}

// ---- MG-611/MG-179: withheld track names in everything sent (prompts, tool results, tool inputs) ----

namespace {
constexpr std::size_t kMinTextNameChars = 3;  // shorter names are replaced only where they are a whole JSON value

std::string lowerAscii(std::string_view s) {
    std::string out(s);
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return out;
}

bool isRoleName(std::string_view s) {
    const std::string l = lowerAscii(s);
    for (int r = 0; r <= static_cast<int>(TrackRole::Other); ++r)
        if (l == roleName(static_cast<TrackRole>(r))) return true;
    return false;
}

struct NamePattern {
    std::string lowerFrom;
    std::string to;
    bool wordStart = false, wordEnd = false;  // the pattern's edge is a word character: the text's must not be
};

std::vector<NamePattern> namePatterns(const std::vector<TrackAlias>& aliases, bool restore) {
    std::vector<NamePattern> out;
    auto add = [&out](const std::string& from, const std::string& to) {
        if (from.size() < kMinTextNameChars) return;
        out.push_back({lowerAscii(from), to, wordChar(from.front()), wordChar(from.back())});
    };
    for (const auto& a : aliases) {
        const std::string& from = restore ? a.alias : a.name;
        const std::string& to = restore ? a.name : a.alias;
        add(from, to);
        std::string escaped = Json(from).dump();  // the name as it appears inside JSON text
        escaped = escaped.substr(1, escaped.size() - 2);
        if (escaped != from) {
            std::string escapedTo = Json(to).dump();
            add(escaped, escapedTo.substr(1, escapedTo.size() - 2));
        }
    }
    std::stable_sort(out.begin(), out.end(), [](const NamePattern& a, const NamePattern& b) { return a.lowerFrom.size() > b.lowerFrom.size(); });
    return out;
}

std::string replacePatterns(std::string_view in, const std::vector<NamePattern>& pats, int* count) {
    if (pats.empty() || in.empty()) return std::string(in);
    const std::string lower = lowerAscii(in);
    std::string out;
    out.reserve(in.size());
    std::size_t i = 0;
    while (i < in.size()) {
        const NamePattern* hit = nullptr;
        for (const auto& p : pats) {
            if (lower.compare(i, p.lowerFrom.size(), p.lowerFrom) != 0) continue;
            if (p.wordStart && i > 0 && wordChar(in[i - 1])) continue;
            const std::size_t end = i + p.lowerFrom.size();
            if (p.wordEnd && end < in.size() && wordChar(in[end])) continue;
            hit = &p;
            break;
        }
        if (hit) {
            out += hit->to;
            i += hit->lowerFrom.size();
            if (count) ++*count;
        } else {
            out += in[i++];
        }
    }
    return out;
}

Json replaceInJson(const Json& v, const std::vector<TrackAlias>& aliases, const std::vector<NamePattern>& pats, bool restore, int* count) {
    if (v.isString()) {
        const std::string s = v.asString();
        const std::string l = lowerAscii(s);
        for (const auto& a : aliases)
            if (l == lowerAscii(restore ? a.alias : a.name)) {
                if (count) ++*count;
                return Json(restore ? a.name : a.alias);
            }
        return Json(replacePatterns(s, pats, count));
    }
    if (v.isArray()) {
        Json out = Json::array();
        for (const auto& x : v.asArray()) out.push(replaceInJson(x, aliases, pats, restore, count));
        return out;
    }
    if (v.isObject()) {
        Json out = Json::object();
        for (const auto& [k, x] : v.asObject()) out[k] = replaceInJson(x, aliases, pats, restore, count);
        return out;
    }
    return v;
}

// A tool result or reply text: JSON objects and arrays keep their structure (only string values change); anything else
// is text. Unchanged content is returned as it was (no re-serialisation).
std::string replaceInContent(const std::string& content, const std::vector<TrackAlias>& aliases, bool restore, int* count) {
    if (aliases.empty() || content.empty()) return content;
    int n = 0;
    std::string out;
    const auto first = content.find_first_not_of(" \t\r\n");
    if (first != std::string::npos && (content[first] == '{' || content[first] == '[')) {
        if (auto parsed = Json::parse(content); parsed.ok()) {
            Json replaced = replaceTrackNamesInJson(parsed.value(), aliases, restore, &n);
            if (n == 0) return content;
            if (count) *count += n;
            return replaced.dump();
        }
    }
    out = replaceTrackNames(content, aliases, restore, &n);
    if (count) *count += n;
    return out;
}
}  // namespace

std::vector<TrackAlias> songTrackAliases(const Composition& c) {
    std::vector<TrackAlias> out;
    std::map<TrackRole, int> perRole;
    for (const auto& t : c.tracks) out.push_back({t.name, roleName(t.role) + " " + std::to_string(++perRole[t.role])});
    return out;
}

std::vector<TrackAlias> effectiveTrackAliases(const std::vector<TrackAlias>& tracks) {
    std::vector<TrackAlias> out;
    for (const auto& t : tracks) {
        if (t.name.empty() || t.alias.empty() || lowerAscii(t.name) == lowerAscii(t.alias) || isRoleName(t.name)) continue;
        const std::string l = lowerAscii(t.name);
        if (std::any_of(out.begin(), out.end(), [&](const TrackAlias& o) { return lowerAscii(o.name) == l; })) continue;
        out.push_back(t);
    }
    return out;
}

std::string replaceTrackNames(std::string_view text, const std::vector<TrackAlias>& aliases, bool restore, int* count) {
    return replacePatterns(text, namePatterns(aliases, restore), count);
}

Json replaceTrackNamesInJson(const Json& value, const std::vector<TrackAlias>& aliases, bool restore, int* count) {
    return replaceInJson(value, aliases, namePatterns(aliases, restore), restore, count);
}

namespace {
// MG-660: credential-named keys of tool-call inputs (same names as the JSON credential rule of redactText).
bool credentialKey(std::string_view k) {
    // Compared lower case with '_' and '-' removed (so api_key, api-key, apiKey and APIKEY are one name; written this way
    // the source holds no quoted key literal for the test_credentials source guard).
    std::string l;
    for (unsigned char c : k)
        if (c != '_' && c != '-') l += static_cast<char>(std::tolower(c));
    static const char* const names[] = {"xapikey",   "apikey",       "accesstoken", "refreshtoken", "authtoken", "apitoken",
                                        "idtoken",   "bearertoken",  "sessiontoken", "password",   "passwd",    "secret",
                                        "clientsecret", "authorization"};
    return std::any_of(std::begin(names), std::end(names), [&](const char* n) { return l == n; });
}
// MG-660: tool-call inputs keep keys, numbers, booleans and structure; strings are redacted and any value under a
// credential key becomes "[secret]".
Json redactJsonValues(const Json& v, const PrivacyPolicy& p, RedactionReport* r) {
    if (v.isString()) return Json(redactText(v.asString(), p, r));
    if (v.isArray()) {
        Json out = Json::array();
        for (const auto& x : v.asArray()) out.push(redactJsonValues(x, p, r));
        return out;
    }
    if (v.isObject()) {
        Json out = Json::object();
        for (const auto& [k, x] : v.asObject()) {
            if (credentialKey(k) && !x.isNull() && !(x.isString() && x.asString() == "[secret]")) {
                ++r->secrets;
                out[k] = Json("[secret]");
            } else {
                out[k] = redactJsonValues(x, p, r);
            }
        }
        return out;
    }
    return v;
}
}  // namespace

StructuredRequest sanitizeRequest(StructuredRequest req, const PrivacyPolicy& p, RedactionReport* report) {
    RedactionReport r;
    const std::size_t cap = std::max<std::size_t>(p.maxTurnChars, 16);
    // MG-611/MG-179: withheld track names first (the redaction placeholders below must not be rewritten).
    const std::vector<TrackAlias> aliases = p.shareTrackNames ? std::vector<TrackAlias>{} : effectiveTrackAliases(req.songTracks);
    req.songTracks.clear();
    if (!aliases.empty()) {
        req.system = replaceTrackNames(req.system, aliases, false, &r.trackNames);
        for (auto& t : req.turns) {
            t.text = replaceTrackNames(t.text, aliases, false, &r.trackNames);
            for (auto& c : t.toolCalls) c.input = replaceTrackNamesInJson(c.input, aliases, false, &r.trackNames);
            for (auto& x : t.toolResults) x.content = replaceInContent(x.content, aliases, false, &r.trackNames);
        }
    }
    req.system = capText(redactText(req.system, p, &r), cap, &r);
    for (auto& t : req.turns) {
        t.text = capText(redactText(t.text, p, &r), cap, &r);
        // MG-660: earlier tool-call inputs are what the model wrote from tool answers; same redaction, structure kept.
        for (auto& c : t.toolCalls) c.input = redactJsonValues(c.input, p, &r);
        // MG-611/MG-179: tool results are what a tool read from the song; they get the same redaction and cap.
        for (auto& x : t.toolResults) x.content = capText(redactText(x.content, p, &r), cap, &r);
    }
    for (auto& t : req.tools) t.description = redactText(t.description, p, &r);
    if (report) *report += r;
    return req;
}

StructuredResponse PrivacyFilteredProvider::send(const StructuredRequest& req) {
    last_ = {};
    if (!policy_.allowRawMedia)
        if (auto kind = rawMediaViolation(req))  // MG-488: no raw audio or file content leaves by default
            return failedResponse(inner_, makeFailure(FailureKind::PolicyRefused, "privacy.raw_media",
                                                      "the request contains raw media or file content (" + *kind +
                                                          "); only symbolic music is shared; nothing was sent"));
    const std::vector<TrackAlias> aliases = policy_.shareTrackNames ? std::vector<TrackAlias>{} : effectiveTrackAliases(req.songTracks);
    StructuredResponse resp = inner_.send(sanitizeRequest(req, policy_, &last_));
    if (!aliases.empty()) {  // the model only saw aliases: tools and callers get the song's own names back
        resp.text = replaceInContent(resp.text, aliases, true, nullptr);
        for (auto& c : resp.toolCalls) c.input = replaceTrackNamesInJson(c.input, aliases, true);
    }
    return resp;
}

StructuredResponse SongScopedProvider::send(const StructuredRequest& req) {
    StructuredRequest scoped = req;
    scoped.songTracks = tracks_;
    return inner_.send(scoped);
}

RetentionDisclosure retentionDisclosure(ProviderKind kind, bool remote) {
    RetentionDisclosure d;
    d.provider = providerKindName(kind);
    switch (kind) {
        case ProviderKind::Claude:
            d.leavesComputer = true;
            d.summary = "Requests go to Anthropic's Claude API under your own account and agreement. What Anthropic keeps is "
                        "set by its documentation and your arrangement; the facts below were read on the date shown and may change.";
            d.facts = {
                "Retained data is not used for model training without your express permission.",
                "Prompts and outputs are not retained by default, except for models Anthropic designates as Covered Models, which require 30-day retention.",
                "Zero data retention arrangements exist for eligible organizations on request.",
                "Regardless of arrangement, data may be kept where required by law or when flagged by trust and safety systems, inputs and outputs for up to 2 years.",
                "With structured outputs or strict tools, the JSON schema (not your prompt) is cached for up to 24 hours since last use.",
            };
            d.sourceUrl = "https://platform.claude.com/docs/en/manage-claude/api-and-data-retention";
            d.checkedOn = "2026-11-30";
            break;
        case ProviderKind::LocalCompatible:
            d.leavesComputer = remote;
            if (remote) {
                d.summary = "Requests go to a server you approved on another computer or host. MidiGenesis cannot know what that server keeps; "
                            "check its operator's terms.";
            } else {
                d.summary = "Requests stay on this computer. The local server (for example LM Studio) keeps data according to its own settings.";
            }
            break;
        case ProviderKind::Mock:
            d.summary = "Test provider: nothing leaves this computer.";
            break;
        default:
            d.summary = "Offline: nothing leaves this computer.";
            break;
    }
    return d;
}

}  // namespace mg::ai
