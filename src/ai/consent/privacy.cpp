// MG-179 privacy: redaction, minimal score context, request sanitising, redaction wrapper and retention
// disclosures. Core module: no Qt, no network, no I/O.
#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/intent_words.h"
#include "midigenesis/ai/sent_names.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <map>
#include <mutex>
#include <optional>
#include <set>
#include <sstream>
#include <utility>

#include "midigenesis/ai/context_scope.h"
#include "midigenesis/ai/redaction_surfaces.h"
#include "midigenesis/ai/secret_scan.h"
#include "midigenesis/core/text.h"
#include "midigenesis/mgl/diagnostic.h"
#include "midigenesis/mgl/grammar_export.h"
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
    textLimit = std::max(textLimit, o.textLimit);
    if (o.longestText > longestText) {
        longestText = o.longestText;
        longestPlace = o.longestPlace;
    }
    withheld = withheld || o.withheld;
    intentConflicts += o.intentConflicts;
    return *this;
}

namespace {
bool wordChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; }

// MG-4717 FR-012: a personal term ends at any character that is not a letter or a digit, '_' included, so "Song_for_Greta"
// has the term "Greta" replaced. The alias pass keeps wordChar.
bool termChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0; }

// The start of the word that holds in[from]. An escape of JSON text (\n, \u0001) ends the word before it (MG-5320).
std::size_t wordStart(const std::string& in, std::size_t from) {
    while (from > 0 && wordChar(in[from - 1]) && !secretscan::escapeEndsAt(in, from)) --from;
    return from;
}

// MG-4717 FR-012 (ruling 505): in[from, to) is, or lies in, one of the program's own names, which a personal word never changes:
// the key of a JSON object ("max":), or a longer word of small letters and digits joined with '_' (max_velocity). Both begin with a
// small letter, so "Song_for_Max" and "Max": are the person's words, and so is a user name such as max_power by itself.
bool ownName(const std::string& in, std::size_t from, std::size_t to) {
    const std::size_t found = to - from;
    from = wordStart(in, from);
    while (to < in.size() && wordChar(in[to])) ++to;
    const std::string_view word(in.data() + from, to - from);
    if (!std::islower(static_cast<unsigned char>(word.front())) || !std::all_of(word.begin(), word.end(), wordChar)) return false;
    const bool small = std::none_of(word.begin(), word.end(), [](char c) { return std::isupper(static_cast<unsigned char>(c)) != 0; });
    if (small && word.size() > found && word.back() != '_' && word.find('_') != std::string_view::npos) return true;
    if (from == 0 || in[from - 1] != '"') return false;
    while (to < in.size() && in[to] == '\\') ++to;  // JSON inside a JSON text
    if (to >= in.size() || in[to] != '"') return false;
    const std::size_t next = in.find_first_not_of(" \t\r\n", to + 1);
    return next != std::string::npos && in[next] == ':';
}

// MGL's own words, closed lists read from the grammar: the words that hold a '_' (MAX_LEAP, KEY_CHANGE), and the names of the scales
// (HARMONIC_MINOR), alone or after a tonic as a key (D_DORIAN; of F#_DORIAN the part after the '#').
using WordList = std::set<std::string, std::less<>>;
const WordList& mglWords() {
    static const WordList words = [] {
        WordList out;
        for (const auto& production : mgl::grammarProductions())
            for (const auto& term : mgl::grammarRhsTerms(production.rhs))
                if (term.quote != 0 && term.text.find('_') != std::string::npos) out.insert(term.text);
        return out;
    }();
    return words;
}
const WordList& mglScales(bool withTonic) {
    static const std::pair<WordList, WordList> names = [] {
        std::pair<WordList, WordList> out;
        for (const auto& scale : theory::builtinScales()) {
            std::string name = scale.name;
            std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
            out.first.insert(name);
            out.second.insert("_" + name);
            for (char tonic = 'A'; tonic <= 'G'; ++tonic) {
                out.second.insert(std::string(1, tonic) + "_" + name);
                out.second.insert(std::string(1, tonic) + "b_" + name);
            }
        }
        return out;
    }();
    return withTonic ? names.second : names.first;
}

// The words after which the grammar takes a scale, and whether it takes it with a tonic: KEY and MODULATE do, SCALE takes the name
// alone. A value names a scale when the grammar says that it can be an unknown one.
const std::map<std::string, bool, std::less<>>& mglScalePlaces() {
    static const std::map<std::string, bool, std::less<>> places = [] {
        const auto namesScale = [](const mgl::GrammarProduction& p) {
            return std::find(p.follow.begin(), p.follow.end(), "mgl.sem.unknown_scale") != p.follow.end();
        };
        std::set<std::string> tonicValues;  // tonic_mode
        for (const auto& p : mgl::grammarProductions())
            if (p.kind == "value" && namesScale(p)) tonicValues.insert(p.name);
        std::map<std::string, bool, std::less<>> out;
        for (const auto& p : mgl::grammarProductions()) {
            const auto terms = mgl::grammarRhsTerms(p.rhs);
            for (std::size_t i = 1; i < terms.size(); ++i) {
                if (terms[i - 1].quote == 0 || terms[i].quote != 0) continue;
                if (tonicValues.count(terms[i].text) != 0) out[terms[i - 1].text] = true;
                else if (i == 1 && namesScale(p)) out[terms[0].text] = false;
            }
        }
        return out;
    }();
    return places;
}

// A text that carries MGL or its grammar says so: "MGL 1", "mgl_grammar", "mgl.compile.max_leap".
bool carriesMgl(const std::string& lowerText) {
    for (std::size_t p = lowerText.find("mgl"); p != std::string::npos; p = lowerText.find("mgl", p + 3))
        if ((p == 0 || !termChar(lowerText[p - 1])) && (p + 3 >= lowerText.size() || !termChar(lowerText[p + 3]))) return true;
    return false;
}

// MG-4717 FR-012: in[from, to) is a part of one of MGL's own words, written exactly like it; the name of a scale only where the
// grammar takes one ("KEY D_DORIAN", "SCALE DORIAN"). A user name that is a word like MAX_LEAP by itself is the person's.
bool mglWord(const std::string& in, std::size_t from, std::size_t to) {
    const std::size_t found = to - from;
    from = wordStart(in, from);
    while (to < in.size() && wordChar(in[to])) ++to;
    const auto word = std::string_view(in).substr(from, to - from);
    if (mglWords().count(word) != 0) return word.size() > found;
    const bool key = mglScales(true).count(word) != 0;
    if (!key && mglScales(false).count(word) == 0) return false;
    if (in[from] == '_') {
        if (from < 2 || in[from - 1] != '#' || in[from - 2] < 'A' || in[from - 2] > 'G') return false;
        from -= 2;
    }
    std::size_t end = from;
    while (end > 0 && in[end - 1] == ' ') --end;
    if (end == from) return false;
    const std::size_t start = wordStart(in, end);
    const auto place = mglScalePlaces().find(std::string_view(in).substr(start, end - start));
    return place != mglScalePlaces().end() && place->second == key;
}

enum class Words { Text, Name };  // running text keeps the program's own names and MGL's words; the name of a track, section or song has none

std::string replaceTerm(const std::string& in, const std::string& term, Words kind, int* count) {
    if (term.size() < 3) return in;
    std::string lowerIn(in), lowerTerm(term);
    std::transform(lowerIn.begin(), lowerIn.end(), lowerIn.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    std::transform(lowerTerm.begin(), lowerTerm.end(), lowerTerm.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    const bool mglText = kind == Words::Text && carriesMgl(lowerIn);
    std::string out;
    std::size_t pos = 0, last = 0;
    while ((pos = lowerIn.find(lowerTerm, pos)) != std::string::npos) {
        const bool startOk = pos == 0 || !termChar(in[pos - 1]) || secretscan::escapeEndsAt(in, pos);
        const bool endOk = pos + term.size() >= in.size() || !termChar(in[pos + term.size()]);
        const std::size_t end = pos + term.size();
        if (startOk && endOk && (kind == Words::Name || !(ownName(in, pos, end) || (mglText && mglWord(in, pos, end))))) {
            out.append(in, last, secretscan::replacementStart(in, pos, last) - last);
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
// MG-5320 FR-004: the patterns and examples of MGL's own terminals that look like a network path when they are written as JSON, with
// their quote marks; a closed list, read from the grammar.
const std::vector<std::string>& grammarPathLikes() {
    static const std::vector<std::string> texts = [] {
        std::vector<std::string> out;
        const auto add = [&out](const std::string& text) {
            RedactionReport found;
            std::string json = Json(text).dump();
            if (secretscan::redactPatterns(json, found) != json) out.push_back(std::move(json));
        };
        for (const auto& terminal : mgl::grammarTerminals()) {
            add(terminal.pattern);
            for (const auto& example : terminal.examples) add(example);
        }
        return out;
    }();
    return texts;
}

std::string redactWords(std::string_view text, const PrivacyPolicy& p, Words kind, RedactionReport* report) {
    // MG-1031: the boundary secret scanner (secret_scan.h) replaces the regular-expression passes. Listed values and
    // registered session secrets first, then the size limit (longer text is withheld as a whole), the long-run rule
    // (runs over 256 bytes become [long token], on every platform), the key, auth, e-mail and path passes, then
    // personal terms.
    RedactionReport r;
    r.charsBefore = text.size();
    std::vector<std::string> all = p.secrets;
    for (auto& k : sessionSecrets()) all.push_back(std::move(k));
    std::string s = secretscan::replaceListed(text, all, 4, "[secret]", &r.secrets);
    if (s.size() > secretscan::kMaxRedactBytes) {
        s = "[text withheld: it could not be checked for private data]";
        ++r.secrets;
        r.withheld = true;  // MG-4314: a request that holds this text is refused, never sent with the remark in its place
    } else {
        s = secretscan::replaceLongRuns(s, &r.secrets);
        s = secretscan::redactPatterns(s, r, &grammarPathLikes());
    }
    // Personal terms (whole word, case-insensitive, length >= 3; in running text never in the program's own names).
    for (const auto& term : p.personalTerms) {
        const int before = r.personal;
        s = replaceTerm(s, term, kind, &r.personal);
        if (isIntentWord(term)) r.intentConflicts += r.personal - before;  // MG-1364
    }
    r.charsAfter = s.size();
    if (report) *report += r;
    return s;
}
}  // namespace

std::string redactText(std::string_view text, const PrivacyPolicy& p, RedactionReport* report) { return redactWords(text, p, Words::Text, report); }

std::string nameForProvider(std::string_view name, const PrivacyPolicy& p, RedactionReport* report) {
    // Redacted before it is cut, so that no half of a secret is left that the scanner would not know.
    return text::cutBetweenLetters(redactWords(text::oneLine(name), p, Words::Name, report), kMaxNameBytes);
}

std::string minimalScoreContext(const Composition& c, const PrivacyPolicy& p, RedactionReport* report) {
    RedactionReport r;
    std::ostringstream os;
    const auto meter = c.timeMap.meterAtBar(0);
    os << "tempo: " << fmt(c.timeMap.bpmAt(0), "%g") << " BPM\nmeter: " << meter.numerator << "/" << meter.denominator
       << "\nkey: " << theory::spellPitchClass(c.key.tonic, false) << " " << plainValue(c.key.scale) << "\n";
    os << "title: " << (p.shareTitle ? nameForProvider(c.title, p, &r) : std::string("(title withheld)")) << "\n";
    os << "sections:\n";
    for (const auto& s : c.sections) {
        os << "- " << nameForProvider(s.label, p, &r) << " (" << nameForProvider(s.type, p, &r) << ") bars " << s.startBar << "-" << s.startBar + s.bars
           << " energy " << fmt(s.energy, "%.2f") << " chords:";
        const Tick a = c.timeMap.barToTick(s.startBar), b = c.timeMap.barToTick(s.startBar + s.bars);
        int n = 0;
        for (const auto& ch : c.chords)
            if (ch.start >= a && ch.start < b && n++ < 16) os << " " << redactText(plainValue(ch.roman), p, &r);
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
        const std::string byRole = roleName(t.role) + " " + std::to_string(++perRole[t.role]);
        const std::string name = p.shareTrackNames ? nameForProvider(t.name, p, &r) : byRole;
        os << "- " << (name.empty() ? byRole : name) << " [" << roleName(t.role) << "] notes " << t.notes.size();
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
constexpr std::size_t kMinTextNameChars = 3;  // shorter names are replaced only as a whole JSON value and where namesTrack() holds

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
    std::string from, lowerFrom;
    std::string to;
    bool wordStart = false, wordEnd = false;  // the pattern's edge is a word character: the text's must not be
    bool shortName = false;                   // MG-4315: replaced only where the text names a track
};

bool endsWith(std::string_view s, std::string_view end) { return s.size() >= end.size() && s.substr(s.size() - end.size()) == end; }

// MG-4315: a name of one or two letters at [from, end) stands where a tool answer or a refusal names a track: "Qx@3", "track:Qx",
// "track 'Qx'", "no track named 'Qx'", TRACK Qx, or a whole value "Qx" of JSON text (never a key); in a role's own sentences, where
// the letters are `exact`ly the name's: "Bass Qx: ", "Bar 3, Qx: ", "Qx:upper/Qx:lower", "on Qx". `in` and `lower` are the same text.
bool namesTrack(std::string_view in, std::string_view lower, std::size_t from, std::size_t end, bool exact) {
    const bool wordBefore = from > 0 && wordChar(in[from - 1]) && !secretscan::escapeEndsAt(in, from);
    const bool wordAfter = end < in.size() && wordChar(in[end]);
    const std::string_view before = lower.substr(0, from), after = lower.substr(end);
    if (endsWith(before, "track:") && !wordAfter) return true;
    if (endsWith(in.substr(0, from), "TRACK ") && !wordAfter) return true;
    if (!wordBefore && after.size() > 1 && after[0] == '@' && std::isdigit(static_cast<unsigned char>(after[1]))) return true;
    if (exact && !wordBefore && !wordAfter) {
        const bool colon = !after.empty() && after[0] == ':';
        if (colon && (endsWith(before, ", ") || endsWith(before, "/") || after.substr(0, 7) == ":upper/")) return true;
        if (const std::size_t space = before.rfind(' '); colon && space != std::string_view::npos && space + 1 == before.size()) {
            const std::size_t start = before.find_last_not_of("abcdefghijklmnopqrstuvwxyz_", space - (space > 0));
            if (isRoleName(before.substr(start == std::string_view::npos ? 0 : start + 1, space - (start == std::string_view::npos ? 0 : start + 1)))) return true;
        }
        // Not a single letter and not a chord ("on Am"): such words stand for themselves.
        const bool two = end - from == 2;
        const bool chord = two && in[from] >= 'A' && in[from] <= 'G' && (lower[from + 1] == 'm' || lower[from + 1] == 'b' || std::isdigit(static_cast<unsigned char>(in[from + 1])));
        const bool capital = std::isupper(static_cast<unsigned char>(in[from])) != 0;
        if (two && capital && !chord && (endsWith(before, " on ") || endsWith(before, " of "))) return true;
    }
    for (const std::string_view quote : {"\\\"", "\"", "'"}) {
        if (!endsWith(before, quote) || after.substr(0, quote.size()) != quote) continue;
        const std::string_view words = before.substr(0, before.size() - quote.size());
        if (endsWith(words, "track ") || endsWith(words, "track named ")) return true;
        if (quote == "'") return false;
        const auto next = after.find_first_not_of(" \t\r\n", quote.size());
        const auto last = words.find_last_not_of(" \t\r\n");
        const bool value = last != std::string_view::npos && (words[last] == ':' || words[last] == '[' || words[last] == ',');
        return value && next != std::string_view::npos && (after[next] == ',' || after[next] == ']' || after[next] == '}');
    }
    return false;
}

std::vector<NamePattern> namePatterns(const std::vector<TrackAlias>& aliases, bool restore) {
    std::vector<NamePattern> out;
    auto add = [&out, restore](const std::string& from, const std::string& to) {
        const bool shortName = from.size() < kMinTextNameChars;
        if (from.empty() || (shortName && restore)) return;
        out.push_back({from, lowerAscii(from), to, wordChar(from.front()), wordChar(from.back()), shortName});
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

std::string replacePatterns(std::string_view in, const std::vector<NamePattern>& pats, bool restore, int* count) {
    if (pats.empty() || in.empty()) return std::string(in);
    const std::string lower = lowerAscii(in);
    std::string out;
    out.reserve(in.size());
    std::size_t i = 0, last = 0;  // last: the end of the last replacement
    while (i < in.size()) {
        const NamePattern* hit = nullptr;
        for (const auto& p : pats) {
            if (lower.compare(i, p.lowerFrom.size(), p.lowerFrom) != 0) continue;
            if (p.wordStart && i > 0 && wordChar(in[i - 1]) && !secretscan::escapeEndsAt(in, i)) continue;
            const std::size_t end = i + p.lowerFrom.size();
            if (p.wordEnd && end < in.size() && wordChar(in[end])) continue;
            if (p.shortName && !namesTrack(in, lower, i, end, in.compare(i, p.from.size(), p.from) == 0)) continue;
            hit = &p;
            break;
        }
        if (hit) {
            // MG-5320: \nova can be read as the escape \n: it stays one, and what stands before it stays a word (\\server\nova).
            const auto [from, escape] = secretscan::escapedStart(in, i, last);
            if (escape && !restore) {
                out.resize(out.size() - (i - from));
                out += 'n';
            }
            out += hit->to;
            i = last = i + hit->lowerFrom.size();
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
        // MG-4315: JSON text in an answer (a draft change) takes a name with quotes or backslashes as a JSON value.
        if (const auto first = s.find_first_not_of(" \t\r\n"); restore && first != std::string::npos && (s[first] == '{' || s[first] == '['))
            if (auto parsed = Json::parse(s); parsed.ok()) {
                int n = 0;
                const Json replaced = replaceInJson(parsed.value(), aliases, pats, restore, &n);
                if (count) *count += n;
                return Json(n == 0 ? s : replaced.dump());
            }
        return Json(replacePatterns(s, pats, restore, count));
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

std::vector<std::string> trackAliasNames(const Composition& c) {
    std::vector<std::string> out;
    std::map<TrackRole, int> perRole;
    for (const Track& t : c.tracks) out.push_back(roleName(t.role) + " " + std::to_string(++perRole[t.role]));
    return out;
}

std::vector<TrackAlias> songTrackAliases(const Composition& c) {
    std::vector<TrackAlias> out;
    const SentTrackNames names(c);
    const std::vector<std::string> aliases = trackAliasNames(c);
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        const Track& t = c.tracks[i];
        const std::string& alias = aliases[i];
        // MG-3551: the cleaned name is withheld too. It comes first, so that an answer leads back to exactly this track.
        if (names.at(i) != t.name) out.push_back({names.at(i), alias});
        out.push_back({t.name, alias});
    }
    return out;
}

std::vector<TrackAlias> effectiveTrackAliases(const std::vector<TrackAlias>& tracks) {
    std::vector<TrackAlias> out;
    std::set<std::string> known;
    const auto add = [&](const std::string& name, const std::string& alias) {
        if (name.empty() || alias.empty() || lowerAscii(name) == lowerAscii(alias) || isRoleName(name)) return;
        if (known.insert(lowerAscii(name)).second) out.push_back({name, alias});
    };
    for (const auto& t : tracks) add(t.name, t.alias);
    // MG-4315: the forms that a text may give a name: readable letters, one line, cleaned, or with \x0a for a line break. They
    // come after every name of the song, so an answer leads back to the name itself.
    for (const auto& t : tracks)
        for (const std::string& form : {text::readableText(t.name), text::oneLine(t.name), nameForProvider(t.name, PrivacyPolicy{}),
                                        mgl::sanitizeText(t.name, t.name.size() * 8)})
            add(form, t.alias);
    return out;
}

std::string replaceTrackNames(std::string_view text, const std::vector<TrackAlias>& aliases, bool restore, int* count) {
    return replacePatterns(text, namePatterns(aliases, restore), restore, count);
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
}  // namespace

Json redactJson(const Json& v, const PrivacyPolicy& p, RedactionReport* r) {
    if (v.isString()) return Json(redactText(v.asString(), p, r));
    if (v.isArray()) {
        Json out = Json::array();
        for (const auto& x : v.asArray()) out.push(redactJson(x, p, r));
        return out;
    }
    if (v.isObject()) {
        Json out = Json::object();
        for (const auto& [k, x] : v.asObject()) {
            if (credentialKey(k) && !x.isNull() && !(x.isString() && x.asString() == "[secret]")) {
                if (r) ++r->secrets;
                out[k] = Json("[secret]");
            } else {
                out[k] = redactJson(x, p, r);
            }
        }
        return out;
    }
    return v;
}

namespace {
// MG-4717 FR-011: the " #<id>" (or " #<id> #<n>") ending of a default sent name that MG-3551 cut, or nothing when `sent` is
// not a cut form of `cleaned` (the name redacted with the default policy).
std::optional<std::string> cutEnding(const std::string& sent, const std::string& cleaned) {
    const std::string base = cleaned.empty() ? std::string("track") : cleaned;
    for (std::size_t k = sent.find(" #"); k != std::string::npos; k = sent.find(" #", k + 1)) {
        const std::string ending = sent.substr(k);
        bool numbers = true;
        int hashes = 0;
        for (std::size_t i = 0; i < ending.size() && numbers; ++i) {
            if (ending.compare(i, 2, " #") == 0 && i + 2 < ending.size() && std::isdigit(static_cast<unsigned char>(ending[i + 2]))) {
                ++hashes;
                ++i;
            } else {
                numbers = std::isdigit(static_cast<unsigned char>(ending[i])) != 0;
            }
        }
        if (!numbers || hashes < 1 || hashes > 2 || ending.size() >= kMaxSentTrackNameBytes) continue;
        const std::size_t room = kMaxSentTrackNameBytes - ending.size();
        if (base.size() > room && text::cutBetweenLetters(base, room) == sent.substr(0, k)) return ending;
    }
    return std::nullopt;
}

// MG-4717 FR-011: with track names shared, each song track whose default sent name was cut gets a safe form: its name with the
// person's policy applied to the whole name, then today's cut, keeping the default form's ending. A pair {default, safe} is
// kept only where the two differ; a safe form equal to another name of the song or another safe form (any case) gets the
// next " #<n>" ending. FR-012: a name that isn't cut but holds a personal word gets one too, wherever the text pass would leave
// the word because the name looks like one of the program's own: "song_for_max", "MAX_LEAP", or "max" as a JSON key. `tracks` is
// StructuredRequest::songTracks: per track an optional {sent name, alias} before {name, alias}.
std::vector<TrackAlias> safeSharedNames(const std::vector<TrackAlias>& tracks, const PrivacyPolicy& p) {
    std::vector<TrackAlias> out;
    std::vector<std::string> used;
    for (const auto& t : tracks) used.push_back(lowerAscii(t.name));
    for (std::size_t i = 0; i < tracks.size(); ++i) {
        const std::string& sent = tracks[i].name;
        const bool two = i + 1 < tracks.size() && !tracks[i].alias.empty() && tracks[i].alias == tracks[i + 1].alias;
        const std::string& own = two ? tracks[++i].name : sent;
        auto ending = two ? cutEnding(sent, nameForProvider(own, PrivacyPolicy{})) : std::nullopt;
        std::string redacted = nameForProvider(ending ? own : sent, p);
        if (!ending) {
            // The text pass gives the same, also where the name is a JSON key (a context may use it as one) in a text with MGL.
            const std::string before = "MGL ", after = ":";
            if (redactText(before + Json(sent).dump() + after, p) == before + Json(redacted).dump() + after) continue;
            ending = std::string();
        }
        if (redacted.empty()) redacted = "track";
        const auto form = [&](const std::string& end) { return text::cutBetweenLetters(redacted, kMaxSentTrackNameBytes - end.size()) + end; };
        std::string safe = form(*ending);
        if (safe == sent) continue;
        // the ending's id and its count (" #7" is 1, " #7 #2" is 2)
        const std::size_t second = ending->empty() ? std::string::npos : ending->find(" #", 2);
        const std::string id = ending->substr(0, second);
        int again = second == std::string::npos ? 1 : std::stoi(ending->substr(second + 2));
        while (std::find(used.begin(), used.end(), lowerAscii(safe)) != used.end()) safe = form(id + " #" + std::to_string(++again));
        used.push_back(lowerAscii(safe));
        out.push_back({sent, safe});
    }
    return out;
}

// Puts each safe form in place of its default form (one pass, whole words, JSON-escaped forms too, JSON keys included).
Json replaceInJsonText(const Json& value, const std::vector<TrackAlias>& names, bool restore, int* count = nullptr) {
    auto parsed = Json::parse(replaceTrackNames(value.dump(), names, restore, count));
    return parsed.ok() ? parsed.value() : value;
}
}  // namespace

StructuredRequest sanitizeRequest(StructuredRequest req, const PrivacyPolicy& p, RedactionReport* report) {
    RedactionReport r;
    r.textLimit = std::max<std::size_t>(p.maxTurnChars, 16);
    // MG-4314: measured after the replacement and never cut; the caller refuses the request when r.tooLong().
    const auto redacted = [&](const std::string& text, const char* place) {
        std::string s = redactSurfaceText(text, p, &r);
        if (s.size() > r.longestText) {
            r.longestText = s.size();
            r.longestPlace = place;
        }
        return s;
    };
    // MG-611/MG-179: withheld track names first (the redaction placeholders below must not be rewritten).
    const std::vector<TrackAlias> aliases = p.shareTrackNames ? std::vector<TrackAlias>{} : effectiveTrackAliases(req.songTracks);
    // MG-4717 FR-011: shared names that were cut carry no fragment of what the person's policy protects.
    const std::vector<TrackAlias> safe = p.shareTrackNames ? safeSharedNames(req.songTracks, p) : std::vector<TrackAlias>{};
    req.songTracks.clear();
    if (!safe.empty()) {
        req.system = replaceTrackNames(req.system, safe, false, &r.personal);
        for (auto& t : req.turns) {
            t.text = replaceTrackNames(t.text, safe, false, &r.personal);
            for (auto& c : t.toolCalls) c.input = replaceInJsonText(c.input, safe, false, &r.personal);
            for (auto& x : t.toolResults) x.content = replaceTrackNames(x.content, safe, false, &r.personal);
        }
    }
    if (!aliases.empty()) {
        req.system = replaceTrackNames(req.system, aliases, false, &r.trackNames);
        for (auto& t : req.turns) {
            t.text = replaceTrackNames(t.text, aliases, false, &r.trackNames);
            for (auto& c : t.toolCalls) c.input = replaceTrackNamesInJson(c.input, aliases, false, &r.trackNames);
            for (auto& x : t.toolResults) x.content = replaceInContent(x.content, aliases, false, &r.trackNames);
        }
    }
    // MG-3474: the consent preview's free text is the one shared surface redaction.
    req.system = redacted(req.system, "the instructions");
    for (auto& t : req.turns) {
        t.text = redacted(t.text, "a message");
        // MG-660: earlier tool-call inputs are what the model wrote from tool answers; same redaction, structure kept.
        for (auto& c : t.toolCalls) c.input = redactJson(c.input, p, &r);
        // MG-611/MG-179: tool results are what a tool read from the song; they get the same redaction and limit.
        for (auto& x : t.toolResults) x.content = redacted(x.content, "a tool answer");
    }
    PrivacyPolicy ours = p;  // MG-4717 FR-012: a tool's description is the program's own text
    ours.personalTerms.clear();
    for (auto& t : req.tools) t.description = redactSurfaceText(t.description, ours, &r);
    if (report) *report += r;
    return req;
}

ProviderFailure textTooLongFailure(const RedactionReport& r) {
    const std::string what =
        r.withheld ? "it has more than " + std::to_string(secretscan::kMaxRedactBytes) + " bytes and could not be checked for private data"
                   : r.longestPlace + (r.longestPlace == "the instructions" ? " have " : " has ") + std::to_string(r.longestText) +
                         " bytes, the limit is " + std::to_string(r.textLimit);
    return makeFailure(FailureKind::PolicyRefused, kPrivacyTextTooLong,
                       "the text is too long to send: " + what +
                           "; it was not cut and nothing was sent; choose fewer tracks or bars, or a shorter text");
}

namespace {
// MG-488: no raw audio or file content leaves by default.
std::optional<ProviderFailure> rawMediaRefusal(const StructuredRequest& req, const PrivacyPolicy& p) {
    if (p.allowRawMedia) return std::nullopt;
    const auto kind = rawMediaViolation(req);
    if (!kind) return std::nullopt;
    return makeFailure(FailureKind::PolicyRefused, "privacy.raw_media",
                       "the request contains raw media or file content (" + *kind + "); only symbolic music is shared; nothing was sent");
}
}  // namespace

std::optional<ProviderFailure> PrivacyFilteredProvider::refusalBeforeSend(const StructuredRequest& req) const {
    if (auto raw = rawMediaRefusal(req, policy_)) return raw;
    RedactionReport r;
    (void)sanitizeRequest(req, policy_, &r);
    if (r.tooLong()) return textTooLongFailure(r);
    return std::nullopt;
}

StructuredResponse PrivacyFilteredProvider::send(const StructuredRequest& req) {
    last_ = {};
    if (auto raw = rawMediaRefusal(req, policy_)) return failedResponse(inner_, std::move(*raw));
    const std::vector<TrackAlias> aliases = policy_.shareTrackNames ? std::vector<TrackAlias>{} : effectiveTrackAliases(req.songTracks);
    const StructuredRequest clean = sanitizeRequest(req, policy_, &last_);
    if (last_.tooLong()) return failedResponse(inner_, textTooLongFailure(last_));  // MG-4314: whole or not at all
    ++prepared_;
    StructuredResponse resp = inner_.send(clean);
    if (!aliases.empty()) {  // the model only saw aliases: tools and callers get the song's own names back
        resp.text = replaceInContent(resp.text, aliases, true, nullptr);
        for (auto& c : resp.toolCalls) c.input = replaceTrackNamesInJson(c.input, aliases, true);
    }
    // MG-4717 FR-011: a safe form leads back to the default sent name, which SentTrackNames maps to the track.
    if (const auto safe = policy_.shareTrackNames ? safeSharedNames(req.songTracks, policy_) : std::vector<TrackAlias>{}; !safe.empty()) {
        resp.text = replaceTrackNames(resp.text, safe, true);
        for (auto& c : resp.toolCalls) c.input = replaceInJsonText(c.input, safe, true);
    }
    return resp;
}

StructuredResponse SongScopedProvider::send(const StructuredRequest& req) {
    StructuredRequest scoped = req;
    scoped.songTracks = tracks_;
    scoped.content = content_;
    return inner_.send(scoped);
}

std::optional<ProviderFailure> SongScopedProvider::refusalBeforeSend(const StructuredRequest& req) const {
    StructuredRequest scoped = req;
    scoped.songTracks = tracks_;
    return inner_.refusalBeforeSend(scoped);
}

// MG-2355: who controls what each recipient keeps (docs/guides/privacy-security.md, "Who controls it").
namespace {
constexpr const char* kControlClaude =
    "Who controls what it keeps: Anthropic, under your own agreement with it; MidiGenesis is not a party to it.";
constexpr const char* kControlLocal =
    "Who controls what it keeps: you, through the local server's own settings; MidiGenesis does not operate it.";
constexpr const char* kControlRemote = "Who controls what it keeps: that server's operator, not MidiGenesis.";
constexpr const char* kControlNoProvider = "Who controls what it keeps: nobody; nothing is sent to a provider.";  // MG-4438
constexpr const char* kControlNobody = "Who controls what it keeps: nobody; nothing leaves this computer.";
}  // namespace

RetentionDisclosure claudeBatchRetention() {
    RetentionDisclosure d;
    d.provider = providerKindName(ProviderKind::Claude);
    d.leavesComputer = true;
    d.summary = "Anthropic stores the requests and results of a batch for up to 29 days after it is created, longer than a normal request.";
    d.facts = {"MidiGenesis does not delete the batch there."};
    d.sourceUrl = "https://platform.claude.com/docs/en/build-with-claude/batch-processing";
    d.checkedOn = "2026-12-21";
    d.controlledBy = kControlClaude;  // MG-2355
    return d;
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
            d.controlledBy = kControlClaude;
            break;
        case ProviderKind::LocalCompatible:
            d.leavesComputer = remote;
            if (remote) {
                d.summary = "Requests go to a server you approved on another computer or host. MidiGenesis cannot know what that server keeps; "
                            "check its operator's terms.";
                d.controlledBy = kControlRemote;
            } else {
                d.summary = "Requests stay on this computer. The local server (for example LM Studio) keeps data according to its own settings.";
                d.controlledBy = kControlLocal;
            }
            break;
        case ProviderKind::Mock:
            d.summary = "Test provider: nothing leaves this computer.";
            d.controlledBy = kControlNobody;
            break;
        default:
            d.summary = "Offline: no AI provider is chosen, so none keeps anything.";
            d.controlledBy = kControlNoProvider;
            break;
    }
    return d;
}

}  // namespace mg::ai
