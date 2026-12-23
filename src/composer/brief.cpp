// Natural-language song brief (MG-447). Contract: specs/447-mg-447-natural-language-brief/contracts/brief.md.
#include "midigenesis/composer/brief.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <set>

#include "midigenesis/ai/ai.h"
#include "midigenesis/ai/beat_unit.h"
#include "midigenesis/ai/number_words.h"
#include "midigenesis/core/file_names.h"
#include "midigenesis/core/project.h"
#include "midigenesis/generators/genre_profiles.h"
#include "midigenesis/generators/lyric_prosody.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/orchestration/genre_specialist.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/theory/low_tuning.h"

namespace mg::composer {

namespace {

Error err(std::string code, std::string message) { return Error{std::move(code), std::move(message)}; }

std::string lowerAscii(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// Control characters other than tab, CR and LF (C0 and DEL).
bool hasControl(std::string_view s, bool allowLines) {
    for (unsigned char c : s) {
        if (c == 0x7F) return true;
        if (c < 0x20) {
            if (allowLines && (c == '\t' || c == '\n' || c == '\r')) continue;
            return true;
        }
    }
    return false;
}

// A token that looks like an API key: starts with "sk-" (any case) followed by at least 8 key characters.
bool hasKeyShape(std::string_view s) {
    for (std::size_t i = 0; i + 3 <= s.size(); ++i) {
        if (i > 0) {
            const unsigned char p = static_cast<unsigned char>(s[i - 1]);
            if (std::isalnum(p) || p == '-' || p == '_') continue;
        }
        if (std::tolower(static_cast<unsigned char>(s[i])) != 's' || std::tolower(static_cast<unsigned char>(s[i + 1])) != 'k' || s[i + 2] != '-')
            continue;
        std::size_t n = 0;
        for (std::size_t j = i + 3; j < s.size(); ++j) {
            const unsigned char c = static_cast<unsigned char>(s[j]);
            if (std::isalnum(c) || c == '-' || c == '_') ++n;
            else break;
        }
        if (n >= 8) return true;
    }
    return false;
}

bool knownGenre(const std::string& g) {  // MG-4135: every style of the program's list
    const std::string want = lowerAscii(g);
    for (const auto& id : gen::genreProfileIds())
        if (lowerAscii(id) == want) return true;
    return false;
}

std::string knownGenreList() {
    std::string out;
    for (const auto& id : gen::genreProfileIds()) out += (out.empty() ? "" : ", ") + id;
    return out;
}

bool validDenominator(int d) { return d == 1 || d == 2 || d == 4 || d == 8 || d == 16 || d == 32; }

Result<std::string> textField(const Json& v, const char* name, std::size_t limit) {
    if (!v.isString()) return err("composer.brief.field", std::string("field '") + name + "' must be text");
    std::string s = v.asString();
    if (s.size() > limit) return err("composer.brief.limit", std::string("field '") + name + "' is longer than " + std::to_string(limit) + " bytes");
    if (!mgl::isValidUtf8(s)) return err("composer.brief.limit", std::string("field '") + name + "' is not valid UTF-8");
    return s;
}

Result<std::vector<std::string>> listField(const Json& v, const char* name, std::size_t maxItems, std::size_t itemLimit) {
    if (!v.isArray()) return err("composer.brief.field", std::string("field '") + name + "' must be a list of texts");
    if (v.asArray().size() > maxItems)
        return err("composer.brief.limit", std::string("field '") + name + "' has more than " + std::to_string(maxItems) + " entries");
    std::vector<std::string> out;
    for (const auto& e : v.asArray()) {
        auto t = textField(e, name, itemLimit);
        if (!t.ok()) return t.error();
        out.push_back(std::move(t).take());
    }
    return out;
}

Result<double> numberField(const Json& v, const char* name) {
    if (!v.isNumber()) return err("composer.brief.field", std::string("field '") + name + "' must be a number");
    return v.asDouble();
}

}  // namespace

ai::RequestReading briefReading(const SongBrief& b) {
    return b.reading ? static_cast<ai::RequestReading>(*b.reading) : ai::RequestReading::Earlier;
}

void markNewBrief(SongBrief& b) {
    const ai::RequestReading now = briefReading(b), newest = ai::kNewestRequestReading;
    // MG-3952 FR-005: also when only the studio's metre reader reads the text differently
    if (ai::requestReadingsDiffer(b.prompt, now, newest) || meterFromText(b.prompt, now) != meterFromText(b.prompt, newest) ||
        tempoFromText(b.prompt, now) != tempoFromText(b.prompt, newest) ||  // MG-4134: or its tempo
        lengthFromText(b.prompt, now) != lengthFromText(b.prompt, newest))  // MG-4136: or its length, also while the length field wins
        b.reading = static_cast<int>(newest);
}

std::string readingNote(const SongBrief& b) {
    if (b.reading) return "";
    auto differences = ai::earlierReadingDifferences(b.prompt);
    // MG-4136: the plan of such a brief keeps the default length
    if (const auto len = lengthFromText(b.prompt, ai::kNewestRequestReading); !b.durationSeconds && len.any()) {
        differences.push_back("its plan keeps the default length, not \"" + len.text + "\"");
    }
    if (differences.empty()) return "";
    std::string what;
    for (const auto& d : differences) what += (what.empty() ? "" : ", ") + d;
    return "note: this brief file has no \"reading\" field, so it is read as when it was stored: " + what + "; add \"reading\": " +
           std::to_string(static_cast<int>(ai::kNewestRequestReading)) + " to read it as a new request";
}

bool briefIsEmpty(const SongBrief& b) {
    const bool blank = b.prompt.find_first_not_of(" \t\r\n") == std::string::npos;
    return blank && !b.genre && !b.mood && !b.tempo && !b.meter && !b.durationSeconds && b.instruments.empty() && b.constraints.empty() && !b.layers && !b.tuning && !b.lyrics;
}

Json briefToJson(const SongBrief& b) {
    Json j = Json::object();
    j["schema"] = kBriefSchema;
    j["prompt"] = b.prompt;
    if (b.genre) j["genre"] = *b.genre;
    if (b.mood) j["mood"] = *b.mood;
    if (b.tempo) j["tempo"] = *b.tempo;
    if (b.meter) {
        Json m = Json::object();
        m["numerator"] = b.meter->numerator;
        m["denominator"] = b.meter->denominator;
        j["meter"] = m;
    }
    if (b.durationSeconds) j["duration_seconds"] = *b.durationSeconds;
    Json ins = Json::array();
    for (const auto& s : b.instruments) ins.push(s);
    j["instruments"] = ins;
    Json con = Json::array();
    for (const auto& s : b.constraints) con.push(s);
    j["constraints"] = con;
    if (b.layers) j["layers"] = *b.layers;
    if (b.tuning) j["tuning"] = *b.tuning;
    if (b.lyrics) j["lyrics"] = *b.lyrics;  // MG-1613
    if (b.reading) j["reading"] = *b.reading;  // MG-3948
    return j;
}

std::string canonicalBriefText(const SongBrief& b) { return briefToJson(b).dump(); }
std::string briefHash(const SongBrief& b) { return sha256Hex(canonicalBriefText(b)); }

Result<SongBrief> parseBrief(std::string_view text) {
    Json::Limits lim;
    lim.maxBytes = 256u * 1024u;
    lim.maxDepth = 8;
    auto parsed = Json::parse(text, lim);
    if (!parsed.ok()) return err("composer.brief.json", "the brief is not readable JSON: " + parsed.error().message);
    const Json& j = parsed.value();
    if (!j.isObject()) return err("composer.brief.json", "the brief must be a JSON object");
    if (!j["schema"].isString() || j["schema"].asString() != kBriefSchema)
        return err("composer.brief.schema", std::string("not a brief of schema ") + kBriefSchema);
    static const std::set<std::string, std::less<>> known = {"schema", "prompt", "genre", "mood", "tempo", "meter",
                                                              "duration_seconds", "instruments", "constraints", "layers", "tuning", "lyrics",
                                                              "reading"};
    for (const auto& [k, v] : j.asObject()) {
        (void)v;
        if (!known.count(k)) return err("composer.brief.unknown", "unknown brief field '" + k.substr(0, 64) + "'");
    }
    SongBrief b;
    if (!j.contains("prompt")) return err("composer.brief.field", "the brief has no prompt field");
    auto p = textField(j["prompt"], "prompt", kMaxPromptBytes);
    if (!p.ok()) return p.error();
    b.prompt = std::move(p).take();
    if (j.contains("genre")) {
        auto g = textField(j["genre"], "genre", kMaxGenreBytes);
        if (!g.ok()) return g.error();
        b.genre = std::move(g).take();
    }
    if (j.contains("mood")) {
        auto m = textField(j["mood"], "mood", kMaxMoodBytes);
        if (!m.ok()) return m.error();
        b.mood = std::move(m).take();
    }
    if (j.contains("tempo")) {
        auto t = numberField(j["tempo"], "tempo");
        if (!t.ok()) return t.error();
        b.tempo = t.value();
    }
    if (j.contains("meter")) {
        const Json& m = j["meter"];
        if (!m.isObject() || !m["numerator"].isInt() || !m["denominator"].isInt() || m.size() != 2)
            return err("composer.brief.field", "field 'meter' must be {numerator, denominator} integers");
        const double n = m["numerator"].asDouble(), d = m["denominator"].asDouble();
        if (std::abs(n) > 1e6 || std::abs(d) > 1e6) return err("composer.brief.limit", "field 'meter' is out of bounds");
        b.meter = Meter{static_cast<int>(n), static_cast<int>(d)};
    }
    if (j.contains("duration_seconds")) {
        auto t = numberField(j["duration_seconds"], "duration_seconds");
        if (!t.ok()) return t.error();
        b.durationSeconds = t.value();
    }
    if (j.contains("tuning")) {
        auto t = textField(j["tuning"], "tuning", 32);
        if (!t.ok()) return t.error();
        b.tuning = std::move(t).take();
    }
    if (j.contains("lyrics")) {  // MG-1613
        auto t = textField(j["lyrics"], "lyrics", gen::kMaxLyricBytes * 4);  // the lyric rules are briefIssues'
        if (!t.ok()) return t.error();
        b.lyrics = std::move(t).take();
    }
    if (j.contains("layers")) {
        const Json& n = j["layers"];
        if (!n.isInt()) return err("composer.brief.field", "field 'layers' must be a whole number");
        if (n.asInt() < orch::kMinSongLayers || n.asInt() > orch::kMaxSongLayers)
            return err("composer.brief.layers", "field 'layers' must be between 2 and 32");
        b.layers = static_cast<int>(n.asInt());
    }
    if (j.contains("reading")) {  // MG-3948: a whole number this version knows
        const Json& n = j["reading"];
        const int newest = static_cast<int>(ai::kNewestRequestReading);
        if (!n.isInt() || n.asInt() < 2 || n.asInt() > newest)
            return err("composer.brief.reading", "field 'reading' must be a whole number from 2 to " + std::to_string(newest) +
                                                     "; this version does not know how to read the brief otherwise");
        b.reading = static_cast<int>(n.asInt());
    }
    if (j.contains("instruments")) {
        auto l = listField(j["instruments"], "instruments", b.layers ? kMaxInstrumentsWithLayers : kMaxInstruments, kMaxInstrumentBytes);
        if (!l.ok()) return l.error();
        b.instruments = std::move(l).take();
    }
    if (j.contains("constraints")) {
        auto l = listField(j["constraints"], "constraints", kMaxConstraints, kMaxConstraintBytes);
        if (!l.ok()) return l.error();
        b.constraints = std::move(l).take();
    }
    return b;
}

std::vector<BriefIssue> briefIssues(const SongBrief& b) {
    std::vector<BriefIssue> out;
    auto add = [&](const char* field, std::string message) {
        out.push_back({field, std::string("composer.brief.") + field, std::move(message)});
    };
    if (b.prompt.size() > kMaxPromptBytes) add("prompt", "The description is longer than 16 KiB.");
    else if (!mgl::isValidUtf8(b.prompt) || hasControl(b.prompt, true)) add("prompt", "The description contains control characters.");
    else if (hasKeyShape(b.prompt)) add("prompt", "The description contains something that looks like an access key; remove it.");
    if (b.genre) {
        if (b.genre->empty()) add("genre", "Choose a genre or leave it unset.");
        else if (!knownGenre(*b.genre)) add("genre", "'" + b.genre->substr(0, 64) + "' is not a known genre profile; known: " + knownGenreList());
    }
    if (b.mood) {
        if (b.mood->empty() || b.mood->size() > kMaxMoodBytes || !mgl::isValidUtf8(*b.mood) || hasControl(*b.mood, false))
            add("mood", "The mood must be 1 to 128 characters without control characters.");
        else if (hasKeyShape(*b.mood)) add("mood", "The mood contains something that looks like an access key; remove it.");
    }
    if (b.tempo && !(std::isfinite(*b.tempo) && *b.tempo >= kMinBriefTempo && *b.tempo <= kMaxBriefTempo))
        add("tempo", "The tempo must be between 20 and 300 BPM.");
    if (b.meter && !(b.meter->numerator >= 1 && b.meter->numerator <= 32 && validDenominator(b.meter->denominator)))
        add("meter", "The meter must be 1 to 32 beats of 1, 2, 4, 8, 16 or 32.");
    if (b.durationSeconds && !(std::isfinite(*b.durationSeconds) && *b.durationSeconds >= kMinBriefSeconds && *b.durationSeconds <= kMaxBriefSeconds))
        add("duration_seconds", "The duration must be between 2 seconds and 20 minutes.");
    auto checkList = [&](const char* field, const std::vector<std::string>& l, std::size_t maxItems, std::size_t itemLimit, const char* what) {
        if (l.size() > maxItems) {
            add(field, std::string("At most ") + std::to_string(maxItems) + " " + what + " are allowed.");
            return;
        }
        for (const auto& s : l) {
            if (s.empty() || s.size() > itemLimit || !mgl::isValidUtf8(s) || hasControl(s, false)) {
                add(field, std::string("Each of the ") + what + " must be 1 to " + std::to_string(itemLimit) + " characters without control characters.");
                return;
            }
            if (hasKeyShape(s)) {
                add(field, std::string("One of the ") + what + " looks like an access key; remove it.");
                return;
            }
        }
    };
    if (b.tuning && !theory::findLowTuning(*b.tuning)) add("tuning", "The tuning must be drop_d, drop_c_sharp or drop_c, or not set.");
    if (b.layers && (*b.layers < orch::kMinSongLayers || *b.layers > orch::kMaxSongLayers)) add("layers", "The number of layers must be between 2 and 32.");
    checkList("instruments", b.instruments, b.layers ? kMaxInstrumentsWithLayers : kMaxInstruments, kMaxInstrumentBytes, "instruments");
    checkList("constraints", b.constraints, kMaxConstraints, kMaxConstraintBytes, "constraints");
    if (b.lyrics)  // MG-1613
        if (auto l = gen::parseLyric(*b.lyrics); !l.ok()) add("lyrics", "The " + l.error().message.substr(4) + ".");
    return out;
}

Status validateBrief(const SongBrief& b) {
    auto is = briefIssues(b);
    if (is.empty()) return okStatus();
    return Status::fail(is.front().code, is.front().message);
}

std::optional<std::string> briefArtistReference(const SongBrief& b) {
    if (auto r = orch::artistReference(b.prompt)) return r;
    if (b.mood)
        if (auto r = orch::artistReference(*b.mood)) return r;
    for (const auto& c : b.constraints)
        if (auto r = orch::artistReference(c)) return r;
    return std::nullopt;
}

namespace {

bool isDigit(char c) { return c >= '0' && c <= '9'; }
bool isAlnum(char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0; }

// A number starting at i (digits, optionally ".digits"), not preceded by a letter, digit or '.'.
std::optional<std::pair<double, std::size_t>> numberAt(std::string_view t, std::size_t i) {
    if (i >= t.size() || !isDigit(t[i])) return std::nullopt;
    if (i > 0 && (isAlnum(t[i - 1]) || t[i - 1] == '.')) return std::nullopt;
    std::size_t j = i;
    while (j < t.size() && isDigit(t[j])) ++j;
    if (j - i > 4) return std::nullopt;
    if (j + 1 < t.size() && t[j] == '.' && isDigit(t[j + 1])) {
        ++j;
        while (j < t.size() && isDigit(t[j])) ++j;
    }
    return std::make_pair(std::strtod(std::string(t.substr(i, j - i)).c_str(), nullptr), j);
}

bool bpmAt(std::string_view t, std::size_t i) {
    if (i + 3 > t.size()) return false;
    for (std::size_t k = 0; k < 3; ++k)
        if (std::tolower(static_cast<unsigned char>(t[i + k])) != "bpm"[k]) return false;
    return i + 3 == t.size() || !isAlnum(t[i + 3]);
}

std::size_t skipSpace(std::string_view t, std::size_t i, bool allowSeparator) {
    while (i < t.size() && (t[i] == ' ' || t[i] == '\t' || (allowSeparator && (t[i] == ':' || t[i] == '=' || t[i] == '-')))) ++i;
    return i;
}

// MG-886: a case-insensitive whole word at i; returns the index after it.
std::optional<std::size_t> wordAt(std::string_view t, std::size_t i, std::string_view w) {
    if (i + w.size() > t.size() || (i > 0 && isAlnum(t[i - 1]))) return std::nullopt;
    for (std::size_t k = 0; k < w.size(); ++k)
        if (std::tolower(static_cast<unsigned char>(t[i + k])) != w[k]) return std::nullopt;
    if (i + w.size() < t.size() && isAlnum(t[i + w.size()])) return std::nullopt;
    return i + w.size();
}

// MG-886: "beats per minute" or "beats a minute" at i (words separated by spaces); returns the index after it.
std::optional<std::size_t> beatsPerMinuteAt(std::string_view t, std::size_t i) {
    auto b = wordAt(t, i, "beats");
    if (!b) return std::nullopt;
    std::size_t j = skipSpace(t, *b, false);
    if (j == *b) return std::nullopt;
    auto per = wordAt(t, j, "per");
    if (!per) per = wordAt(t, j, "a");
    if (!per) return std::nullopt;
    std::size_t k = skipSpace(t, *per, false);
    if (k == *per) return std::nullopt;
    return wordAt(t, k, "minute");
}

// The unit after a number: "bpm" (after spaces or one of : = -; `bpm` set) or "beats per/a minute" (after spaces).
std::optional<std::size_t> tempoUnitAt(std::string_view t, std::size_t afterNumber, bool& bpm) {
    const std::size_t j = skipSpace(t, afterNumber, true);
    bpm = bpmAt(t, j);
    if (bpm) return j + 3;
    return beatsPerMinuteAt(t, skipSpace(t, afterNumber, false));
}

// MG-886: an English number in words at i (mg::ai::readNumberWords, shared with the prompt reader since MG-3329).
std::optional<std::pair<double, std::size_t>> numberWordsAt(std::string_view t, std::size_t i) { return ai::readNumberWords(t, i); }

// A phrase and whether the pre-MG-886 reader already read it (it contains a "bpm" unit or prefix).
struct FoundTempo {
    TempoPhrase phrase;
    bool earlierForm = false;
};

// MG-1408: a phrase with a note value ("dotted quarter = 60") comes first and is converted to quarter notes.
// Every tempo-like phrase of the text in order (MG-886): "<n> <unit>", "bpm <n>" and "tempo [:|=|of] <n> [<unit>]";
// a phrase is consumed whole, so "tempo 124 BPM" is one phrase.
std::vector<FoundTempo> tempoPhrases(std::string_view t) {
    std::vector<FoundTempo> out;
    for (std::size_t i = 0; i < t.size();) {
        if (const auto beat = ai::beatUnitTempoAt(t, i)) {
            out.push_back(FoundTempo{TempoPhrase{std::string(t.substr(i, beat->end - i)), beat->bpm}, beat->bpmWord});
            i = beat->end;
            continue;
        }
        std::optional<std::pair<double, std::size_t>> num;
        std::size_t end = 0;
        bool bpm = false;
        if (auto n = numberAt(t, i)) {  // "<n> BPM", "<n>bpm", "<n>-bpm", "<n> beats per minute"
            if (auto u = tempoUnitAt(t, n->second, bpm)) {
                num = n;
                end = *u;
            }
        } else if (auto w = numberWordsAt(t, i); w && tempoUnitAt(t, w->second, bpm)) {  // "ninety beats per minute"
            num = w;
            end = *tempoUnitAt(t, w->second, bpm);
            bpm = false;  // the earlier reader read no number words
        }
        if (num) {
            // a number with a unit, read above
        } else if ((i == 0 || !isAlnum(t[i - 1])) && bpmAt(t, i)) {  // "BPM: <n>", "bpm 92"
            if (auto m = numberAt(t, skipSpace(t, i + 3, true))) {
                num = m;
                end = m->second;
                bpm = true;
            }
        } else if (auto kw = wordAt(t, i, "tempo")) {  // "tempo 92", "tempo: 92", "tempo of 92"
            std::size_t j = skipSpace(t, *kw, true);
            if (auto of = wordAt(t, j, "of"); of && j > *kw) j = skipSpace(t, *of, false);
            if (j > *kw) {
                if (auto m = numberAt(t, j)) {
                    num = m;
                    end = m->second;
                    if (auto u = tempoUnitAt(t, m->second, bpm)) end = *u;
                }
            }
        }
        if (num && std::isfinite(num->first)) {
            out.push_back(FoundTempo{TempoPhrase{std::string(t.substr(i, end - i)), num->first}, bpm});
            i = end;
        } else {
            ++i;
        }
    }
    return out;
}

bool usableTempo(double bpm) { return bpm >= kMinBriefTempo && bpm <= kMaxBriefTempo; }

}  // namespace

// MG-3329: the MG-886 number-word reader above, for the prompt compiler's tempo grammar (body unchanged).

// Phrases with a "bpm" unit or prefix (the forms read before MG-886) win over the new forms, so prose the reader
// already understood keeps its result (MG-886 FR-004, US3).
std::optional<double> tempoFromText(std::string_view t, ai::RequestReading reading) {
    if (reading >= ai::RequestReading::NoteValues) {  // MG-4134: one rule with the prompt compiler
        const auto tempi = ai::statedTemposInPrompt(std::string(t), ai::PromptTempoGrammar::Current, reading);
        if (tempi.empty() || !usableTempo(tempi.front().bpm)) return std::nullopt;
        return tempi.front().bpm;
    }
    const std::vector<FoundTempo> all = tempoPhrases(t);
    for (const bool earlier : {true, false})
        for (const FoundTempo& f : all)
            if (f.earlierForm == earlier && usableTempo(f.phrase.value)) return f.phrase.value;
    return std::nullopt;
}

std::vector<TempoPhrase> tempoPhrasesNotUsed(std::string_view t) {
    std::vector<TempoPhrase> out;
    for (const FoundTempo& f : tempoPhrases(t)) {
        if (usableTempo(f.phrase.value)) return {};
        out.push_back(f.phrase);
    }
    return out;
}

namespace {
bool barWordAt(const std::string& s, std::size_t i, std::size_t& end) {  // "bar" or "bars" as a whole word at i
    if (s.compare(i, 3, "bar") != 0) return false;
    end = i + 3;
    if (end < s.size() && s[end] == 's') ++end;
    return end >= s.size() || !std::isalnum(static_cast<unsigned char>(s[end]));
}

// MG-4136: an "N bars" phrase of the text (lower case `s`), with where it starts and ends and whether the text says it is the
// song's length. It is, only when the text really says so: "32 bars long", "32 bars in total", "32 bars total", "a 32-bar
// song" (song, track, tune, piece, groove, jam, number), "length 32 bars", "lasting 32 bars", or bars as the only content of
// a phrase ("funk in E, 32 bars", "32 bars."). A form name ("a 12-bar blues"), "every 4 bars", "after 8 bars", "an 8 bar
// intro" and the like say nothing about the length.
struct BarsPhrase {
    std::size_t at = 0, end = 0;
    int bars = 0;
    bool length = false;
};

bool phraseEdge(char c) { return c == ',' || c == '.' || c == ';' || c == ':' || c == '!' || c == '?' || c == '(' || c == ')' || c == '\n' || c == '\r'; }

std::string wordBefore(const std::string& s, std::size_t i) {  // the word that ends just before i (spaces skipped)
    std::size_t e = i;
    while (e > 0 && s[e - 1] == ' ') --e;
    std::size_t b = e;
    while (b > 0 && std::isalpha(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(b, e - b);
}

std::vector<BarsPhrase> barsPhrases(const std::string& s) {
    static const std::set<std::string, std::less<>> songWords = {"song", "track", "tune", "piece", "groove", "jam", "number", "composition", "arrangement"};
    static const std::set<std::string, std::less<>> lengthWords = {"length", "lasting", "lasts", "runs", "running"};
    std::vector<BarsPhrase> out;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (!std::isdigit(static_cast<unsigned char>(s[i])) || (i > 0 && (std::isalnum(static_cast<unsigned char>(s[i - 1])) || s[i - 1] == '.' || s[i - 1] == '/'))) continue;
        std::size_t j = i;
        while (j < s.size() && std::isdigit(static_cast<unsigned char>(s[j]))) ++j;
        const std::size_t digits = j;
        if (j < s.size() && (s[j] == '.' || s[j] == ',' || s[j] == '/')) {  // part of a longer number or a fraction
            i = j;
            continue;
        }
        if (j < s.size() && (s[j] == ' ' || s[j] == '-')) ++j;
        std::size_t end = 0;
        if (!barWordAt(s, j, end)) {
            i = digits;
            continue;
        }
        BarsPhrase ph;
        ph.at = i;
        ph.end = end;
        ph.bars = digits - i <= 4 ? std::atoi(s.substr(i, digits - i).c_str()) : 0;
        // what follows: "long", "in total", "total", a song word after "N-bar", or the end of the phrase
        std::size_t w = end;
        while (w < s.size() && s[w] == ' ') ++w;
        std::size_t we = w;
        while (we < s.size() && std::isalpha(static_cast<unsigned char>(s[we]))) ++we;
        const std::string next = s.substr(w, we - w);
        std::size_t w2 = we;
        while (w2 < s.size() && s[w2] == ' ') ++w2;
        std::size_t we2 = w2;
        while (we2 < s.size() && std::isalpha(static_cast<unsigned char>(s[we2]))) ++we2;
        const std::string next2 = s.substr(w2, we2 - w2);
        const bool phraseEnds = w >= s.size() || phraseEdge(s[w]);
        // what comes before: the start of a phrase (articles and "in", "of", "about" allowed), or a length word
        std::size_t b = i;
        std::string before = wordBefore(s, b);
        bool linked = false;  // "a song of 32 bars", "the song is 32 bars", "a groove for 32 bars"
        while (before == "a" || before == "an" || before == "about" || before == "around" || before == "roughly" || before == "of" || before == "is" ||
               before == "just" || before == "only" || before == "exactly" || before == "for") {
            linked = linked || before == "of" || before == "is" || before == "for";
            std::size_t k = b;
            while (k > 0 && s[k - 1] == ' ') --k;
            b = k - before.size();
            before = wordBefore(s, b);
        }
        std::size_t k = b;
        while (k > 0 && s[k - 1] == ' ') --k;
        const bool phraseStarts = k == 0 || phraseEdge(s[k - 1]);
        ph.length = next == "long" || (next == "in" && next2 == "total") || next == "total" || next == "overall" ||  // "32 bars long", "in total"
                    (songWords.count(next) > 0 && wordBefore(s, i) != "every") ||  // "a 32-bar song", "a 32 bar track"
                    lengthWords.count(before) > 0 ||                                // "length 32 bars", "lasting 32 bars of funk"
                    (linked && songWords.count(before) > 0) ||                      // "a song of 32 bars", "the song is 32 bars"
                    (phraseStarts && phraseEnds);                                   // "funk in E, 32 bars"
        if (ph.bars < 1 || ph.bars > 2048) ph.length = false;
        out.push_back(ph);
        i = end;
    }
    return out;
}

std::optional<std::pair<std::size_t, StatedLength>> statedBars(const std::string& s, const std::string& original) {
    for (const auto& ph : barsPhrases(s)) {
        if (!ph.length) continue;
        StatedLength len;
        len.bars = ph.bars;
        len.text = original.substr(ph.at, ph.end - ph.at);
        return std::make_pair(ph.at, len);
    }
    return std::nullopt;
}
}  // namespace

StatedLength lengthFromText(std::string_view t, ai::RequestReading reading) {
    if (reading < ai::RequestReading::NoteValues) return {};
    const std::string original(t);
    std::string s = original;
    for (char& ch : s) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    std::optional<std::pair<std::size_t, StatedLength>> timed;
    ai::ConstraintSet c = ai::compilePrompt(original, ai::PromptKeyGrammar::Current, ai::PromptTempoGrammar::Current, reading);
    ai::readAsNewBrief(c);  // a length in words ("three minutes", MG-3385) counts too
    if (c.durationSeconds && std::isfinite(*c.durationSeconds) && !c.durationText.empty()) {
        const long secs = std::lround(*c.durationSeconds);
        std::string phrase = c.durationText;
        for (char& ch : phrase) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        const std::size_t at = s.find(phrase);
        if (secs >= 1 && secs <= 3600 && at != std::string::npos) {
            StatedLength len;
            len.seconds = static_cast<int>(secs);
            len.text = original.substr(at, c.durationText.size());
            timed = std::make_pair(at, len);
        }
    }
    const auto bars = statedBars(s, original);
    if (timed && (!bars || timed->first <= bars->first)) return timed->second;
    if (bars) return bars->second;
    return {};
}

std::vector<std::string> requestNotes(const SongBrief& b) {
    if (briefReading(b) < ai::RequestReading::NoteValues) return {};
    const auto c = ai::compilePrompt(b.prompt, ai::PromptKeyGrammar::Current, ai::PromptTempoGrammar::Current, briefReading(b));
    std::vector<std::string> out;
    for (auto& line : ai::requestNoteLines(c))
        if (!(b.tempo && (line.rfind("tempo ", 0) == 0 || line.find(" is not read as a new tempo") != std::string::npos))) out.push_back(std::move(line));
    return out;
}

std::string lengthNote(const SongBrief& b) {
    // any reading: no earlier reading reads a length, and when the newest finds one an unmarked brief's reading note speaks
    if (b.durationSeconds || lengthFromText(b.prompt, ai::kNewestRequestReading).any()) return "";
    std::string s = b.prompt;
    for (char& ch : s) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    std::string quoted;
    std::size_t n = 0;
    for (const auto& ph : barsPhrases(s)) {
        quoted += (quoted.empty() ? "\"" : ", \"") + b.prompt.substr(ph.at, ph.end - ph.at) + "\"";
        ++n;
    }
    if (n == 0) return "";
    return "note: " + quoted + (n == 1 ? " is" : " are") + " not read as the song's length, so the plan keeps the default length; write "
           "\"32 bars long\" or a time such as \"3 minutes\" to set it";
}

std::optional<Meter> meterFromText(std::string_view t, ai::RequestReading reading) {
    if (reading >= ai::RequestReading::NoteValues) {  // MG-3952: one rule with the prompt compiler
        const auto m = ai::statedMeterInPrompt(std::string(t)).meter;
        if (!m) return std::nullopt;
        return Meter{m->first, m->second};
    }
    for (std::size_t i = 0; i < t.size(); ++i) {
        if (!isDigit(t[i]) || (i > 0 && (isAlnum(t[i - 1]) || t[i - 1] == '/' || t[i - 1] == '.'))) continue;
        std::size_t j = i;
        while (j < t.size() && isDigit(t[j])) ++j;
        if (j - i > 2 || j >= t.size() || t[j] != '/') continue;
        std::size_t k = j + 1;
        while (k < t.size() && isDigit(t[k])) ++k;
        if (k == j + 1 || k - j - 1 > 2) continue;
        if (k < t.size() && (isAlnum(t[k]) || t[k] == '/' || (t[k] == '.' && k + 1 < t.size() && isDigit(t[k + 1])))) continue;
        const int n = std::atoi(std::string(t.substr(i, j - i)).c_str());
        const int d = std::atoi(std::string(t.substr(j + 1, k - j - 1)).c_str());
        const bool denOk = d == 1 || d == 2 || d == 4 || d == 8 || d == 16 || d == 32;
        if (n >= 1 && n <= 32 && denOk) return Meter{n, d};
    }
    return std::nullopt;
}

namespace {
// MG-1399: one line, single spaces, no space or closing punctuation at the ends.
std::string tidyTitle(std::string_view t) {
    std::string out;
    for (const char ch : t) {
        const bool blank = static_cast<unsigned char>(ch) <= ' ';
        if (!blank) out += ch;
        else if (!out.empty() && out.back() != ' ') out += ' ';
    }
    while (!out.empty() && std::string_view(" .,;:").find(out.back()) != std::string_view::npos) out.pop_back();
    return out;
}

std::string statedTitle(std::string_view t) {
    for (std::size_t i = 0; i < t.size(); ++i)
        for (const std::string_view w : {"titled", "called", "named", "title"}) {
            const auto end = wordAt(t, i, w);
            if (!end) continue;
            const std::size_t from = skipSpace(t, *end, true);
            if (from >= t.size()) continue;
            const bool quoted = t[from] == '"';
            const bool labelled = w == "title" && t.substr(*end, from - *end).find(':') != std::string_view::npos;
            if (!quoted && !labelled) continue;
            const std::size_t start = quoted ? from + 1 : from;
            const std::size_t stop = t.find(quoted ? '"' : '\n', start);
            if (quoted && stop == std::string_view::npos) continue;
            if (std::string title = tidyTitle(t.substr(start, stop - start)); !title.empty()) return cutUtf8(title, mgl::kMaxTitleBytes);
        }
    return {};
}
}  // namespace

std::string briefTitle(std::string_view text) {
    constexpr std::size_t kMaxDerivedBytes = 60;
    if (std::string stated = statedTitle(text); !stated.empty()) return stated;
    const std::string all = tidyTitle(text);
    std::string title = all;
    if (all.size() > kMaxDerivedBytes) {
        title = cutUtf8(all, kMaxDerivedBytes);
        if (const auto space = title.rfind(' '); all[title.size()] != ' ' && space != std::string::npos) title.resize(space);
        title = tidyTitle(title) + " (" + sha256Hex(all).substr(0, 6) + ")";
    }
    if (!title.empty()) title[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(title[0])));
    return title;
}

static std::string showTempo(double bpm) {
    char text[32];
    std::snprintf(text, sizeof text, "%g", bpm);
    return text;
}

Result<gen::ComposeRequest> requestFromBrief(const SongBrief& b, std::uint64_t seed, const std::string& preset, std::string* tempoNote) {
    if (tempoNote) tempoNote->clear();
    if (briefIsEmpty(b)) return err("composer.brief.empty", "Describe the song or set at least one musical field first.");
    if (auto st = validateBrief(b); !st.ok()) return st.error();
    if (auto ref = briefArtistReference(b))
        return err("composer.brief.artist_reference", "The brief asks to imitate an artist or a work ('" + ref->substr(0, 80) + "').");
    ai::ConstraintSet c = ai::compilePrompt(b.prompt, ai::PromptKeyGrammar::Current, ai::PromptTempoGrammar::Current, briefReading(b));
    if (b.genre) c.genre = lowerAscii(*b.genre);
    if (!preset.empty()) c.genre = preset;
    if (b.tempo) c.tempo = b.tempo;
    if (b.meter) c.meter = std::make_pair(b.meter->numerator, b.meter->denominator);
    if (b.mood) c.mood = b.mood;
    if (b.durationSeconds) c.durationSeconds = b.durationSeconds;
    if (!c.meter && c.genre)
        if (const auto g = gen::findGenreProfile(*c.genre); g.ok()) c.meter = std::make_pair(g.value().meterNumerator, g.value().meterDenominator);
    auto plan = ai::planFromConstraints(c, seed);
    if (!plan.ok()) return plan.error();
    gen::ComposeRequest r = ai::requestFromPlan(plan.value(), seed);
    if (tempoNote && c.tempo && std::abs(*c.tempo - plan.value().tempo) > 1e-9) {
        const std::string limit = showTempo(plan.value().tempo);
        *tempoNote = "the brief asks for " + showTempo(*c.tempo) + " BPM, the composer's limit is " + limit + "; the song runs at " + limit + " BPM";
    }
    if (!preset.empty()) {  // the preset's own form, parts, tempo and key where the brief states none
        if (!c.durationSeconds) r.sections.clear();
        if (c.instruments.empty()) {
            r.roles.clear();
            r.strategyOverride.clear();
        }
        if (!c.tempo) r.tempo.reset();
        if (!c.key) r.key.reset();
    }
    std::string title = briefTitle(b.prompt);
    if (title.empty()) title = briefTitle(b.genre.value_or(b.mood.value_or("Song")) + " " + briefHash(b).substr(0, 6));
    r.title = title;
    if (b.lyrics) r.lyrics = *b.lyrics;  // MG-1613
    return r;
}

namespace {
// MG-3110: what the text of a brief says that reaches the song. A field that something else sets is left out.
std::string readingOf(const std::string& text, const SongBrief& b, const std::string& preset) {
    const ai::ConstraintSet c = ai::compilePrompt(text, ai::PromptKeyGrammar::Current, ai::PromptTempoGrammar::Current, briefReading(b));
    std::string out = "title " + statedTitle(text);
    if (preset.empty() && !b.genre) out += "|genre " + c.genre.value_or("");
    if (!b.tempo && c.tempo) out += "|tempo " + showTempo(*c.tempo);
    if (!b.tempo && c.tempoStart && c.tempoEnd) out += "|range " + showTempo(*c.tempoStart) + " " + showTempo(*c.tempoEnd);
    if (c.key) out += "|key " + std::to_string(c.key->tonic) + " " + c.key->scale;
    if (!b.meter && c.meter) out += "|metre " + std::to_string(c.meter->first) + "/" + std::to_string(c.meter->second);
    if (!b.durationSeconds && c.durationSeconds) out += "|seconds " + showTempo(*c.durationSeconds);
    for (const auto role : c.instruments) out += "|part " + std::to_string(static_cast<int>(role));
    return out;
}

// Words that ask for nothing by themselves: function words, and words that only name a field or the song.
bool commonWord(const std::string& word) {
    static const std::set<std::string> words = {
        "a", "about", "all", "also", "an", "and", "any", "are", "as", "at", "be", "beat", "beats", "bpm", "but", "by", "can",
        "compose", "composition", "create", "do", "for", "from", "genre", "give", "has", "have", "i", "in", "into", "is", "it",
        "its", "key", "length", "like", "long", "make", "me", "meter", "metre", "min", "mins", "minute", "minutes", "mood", "music",
        "my", "of", "on", "or", "per", "piece", "please", "sec", "second", "seconds", "secs", "signature", "should", "so", "some",
        "song", "style", "tempo", "that", "the", "then", "this", "time", "to", "track", "tune", "very", "want", "was", "we", "with",
        "would", "write", "x", "you"};
    return words.count(word) > 0;
}

struct BriefWord {
    std::size_t at = 0, size = 0;
};

std::vector<BriefWord> wordsOf(const std::string& t) {
    const auto letter = [&](std::size_t i) { return i < t.size() && (isAlnum(t[i]) || static_cast<unsigned char>(t[i]) >= 0x80); };
    std::vector<BriefWord> out;
    for (std::size_t i = 0; i < t.size(); ++i) {
        if (!letter(i)) continue;
        const std::size_t from = i;
        while (letter(i) || (i < t.size() && std::string_view("/#-'.").find(t[i]) != std::string_view::npos && letter(i + 1)) ||
               (i < t.size() && t[i] == '#'))  // "F# minor"
            ++i;
        out.push_back({from, i - from});
    }
    return out;
}
}  // namespace

std::vector<std::string> unusedBriefWords(const SongBrief& b, const std::string& preset) {
    const std::string& text = b.prompt;
    const std::vector<BriefWord> words = wordsOf(text);
    // Blanked words keep their length, so the other words keep their distance and no new phrase appears.
    const auto blank = [&](std::string t, std::size_t from, std::size_t to) {
        for (std::size_t i = from; i < to; ++i) t.replace(words[i].at, words[i].size, words[i].size, 'x');
        return t;
    };
    const std::string asWritten = readingOf(text, b, preset);
    // Halves without any effect are unused as a whole; the others are looked at more closely.
    std::vector<std::size_t> silent;
    const auto search = [&](const auto& self, std::size_t from, std::size_t to) -> void {
        if (from >= to) return;
        const bool same = readingOf(blank(text, from, to), b, preset) == asWritten;
        if (same) {
            for (std::size_t i = from; i < to; ++i) silent.push_back(i);
        } else if (to - from > 1) {
            const std::size_t middle = from + (to - from) / 2;
            self(self, from, middle);
            self(self, middle, to);
        }
    };
    search(search, 0, words.size());

    std::set<std::string> done;  // common, known or already listed
    if (preset.empty() && !b.genre) {
        const std::string phrase = ai::compilePrompt(text, ai::PromptKeyGrammar::Current, ai::PromptTempoGrammar::Current, briefReading(b)).presetResolution.matchedPhrase;
        for (const BriefWord& w : wordsOf(phrase)) done.insert(lowerAscii(phrase.substr(w.at, w.size)));
    }
    const std::string nothing = readingOf("", b, preset);
    std::vector<std::string> unused;
    for (const std::size_t i : silent) {
        const std::string word = text.substr(words[i].at, words[i].size);
        if (commonWord(lowerAscii(word)) || !done.insert(lowerAscii(word)).second) continue;
        if (readingOf(word, b, preset) == nothing) unused.push_back(word);
    }
    return unused;
}

orch::CompositionBrief toCompositionBrief(const SongBrief& b) {
    orch::CompositionBrief c;
    c.text = b.prompt;
    c.genre = b.genre;
    c.mood = b.mood;
    c.tempo = b.tempo ? b.tempo : tempoFromText(b.prompt, briefReading(b));
    if (b.meter) c.meter = std::make_pair(b.meter->numerator, b.meter->denominator);
    else if (auto m = meterFromText(b.prompt, briefReading(b))) c.meter = std::make_pair(m->numerator, m->denominator);
    c.durationSeconds = b.durationSeconds;
    c.reading = static_cast<int>(briefReading(b));  // MG-3948
    return c;
}

orch::PlanBrief toPlanBrief(const SongBrief& b, orch::PlanBrief base) {
    base.prompt = b.prompt;
    if (b.genre) base.genre = *b.genre;
    if (b.mood) base.mood = *b.mood;
    const std::optional<double> tempo = b.tempo ? b.tempo : tempoFromText(b.prompt, briefReading(b));  // EP-25: the prose when unset
    if (tempo && std::isfinite(*tempo)) base.tempoBpm = static_cast<int>(std::lround(*tempo));
    if (const std::optional<Meter> meter = b.meter ? b.meter : meterFromText(b.prompt, briefReading(b))) {
        base.meterNumerator = meter->numerator;
        base.meterDenominator = meter->denominator;
    }
    if (b.durationSeconds && std::isfinite(*b.durationSeconds)) base.targetSeconds = static_cast<int>(std::lround(*b.durationSeconds));
    else if (const auto len = lengthFromText(b.prompt, briefReading(b)); !b.durationSeconds && len.seconds) base.targetSeconds = *len.seconds;  // MG-4136
    if (!b.instruments.empty()) base.instruments = b.instruments;
    if (!b.constraints.empty()) base.constraints = b.constraints;
    if (b.layers) base.layers = *b.layers;
    if (b.tuning) base.tuning = *b.tuning;
    return base;
}

orch::PlanDraft planDraftFromBrief(const SongBrief& b, orch::PlanDraft base) {
    const orch::PlanDraft usual = orch::defaultPlanDraft();
    base.defaults.tempo = !b.tempo && !tempoFromText(b.prompt, briefReading(b)) && base.brief.tempoBpm == usual.brief.tempoBpm;
    base.defaults.metre = !b.meter && !meterFromText(b.prompt, briefReading(b)) && base.brief.meterNumerator == usual.brief.meterNumerator &&
                          base.brief.meterDenominator == usual.brief.meterDenominator;
    base.defaults.sections = base.sections == usual.sections;  // a brief has no field for sections
    base.defaults.reading = static_cast<int>(briefReading(b));  // MG-3948: the offline plan reads the text as the brief says
    base.brief = toPlanBrief(b, std::move(base.brief));
    // MG-4136: a length in bars written in the text scales the sections, which stay the program's own
    if (const auto len = lengthFromText(b.prompt, briefReading(b)); !b.durationSeconds && len.bars && base.brief.targetSeconds <= 0 && !base.sections.empty()) {
        const int want = *len.bars;
        int total = 0;
        for (const auto& s : base.sections) total += s.bars;
        if (total > 0) {
            if (want < static_cast<int>(base.sections.size())) base.sections.resize(static_cast<std::size_t>(want));
            int assigned = 0;
            for (std::size_t i = 0; i < base.sections.size(); ++i) {
                const bool last = i + 1 == base.sections.size();
                const int left = static_cast<int>(base.sections.size() - i - 1);  // at least one bar for each section after this one
                int bars = last ? want - assigned : static_cast<int>(std::lround(double(base.sections[i].bars) * want / total));
                bars = std::clamp(bars, 1, std::max(1, want - assigned - left));
                base.sections[i].bars = bars;
                assigned += bars;
            }
            base.defaults.statedBars = want;
        }
    }
    return base;
}

Result<BriefTicket> saveForDispatch(const SongBrief& b, std::string branch, const BriefSaver& save, const BriefReader& reread) {
    if (briefIsEmpty(b)) return err("composer.brief.empty", "Describe the song or set at least one musical field first.");
    if (auto st = validateBrief(b); !st.ok()) return st.error();
    if (auto ref = briefArtistReference(b))
        return err("composer.brief.artist_reference", "The brief asks to imitate an artist or a work ('" + ref->substr(0, 80) +
                                                          "'); describe genre, mood and form instead. Nothing was saved or started.");
    const std::string text = canonicalBriefText(b);
    auto rec = save(kBriefDraftKey, text);
    if (!rec.ok())
        return err("composer.brief.save", "The brief was not saved (" + rec.error().code + ": " + rec.error().message + "); nothing was started.");
    auto back = reread(kBriefDraftKey);
    if (!back.ok())
        return err("composer.brief.verify", "The saved brief could not be read back (" + back.error().code + "); nothing was started.");
    if (!back.value() || *back.value() != text)
        return err("composer.brief.verify", "The saved brief does not match what is shown; nothing was started.");
    BriefTicket t;
    t.text = text;
    t.hash = sha256Hex(text);
    t.branch = std::move(branch);
    t.checkpoint = rec.value().id;
    return t;
}

Result<BriefTicket> saveForDispatch(ws::WorkspaceService& service, std::string_view branch, const SongBrief& b) {
    const std::string br(branch);
    auto saver = [&](const std::string& key, const std::string& text) { return ws::saveDraft(service, br, key, text); };
    auto reader = [&](const std::string& key) -> Result<std::optional<std::string>> {
        auto d = ws::latestDrafts(service, br);
        if (!d.ok()) return d.error();
        return d.value().get(key);
    };
    return saveForDispatch(b, br, saver, reader);
}

Result<std::optional<SongBrief>> loadBriefDraft(ws::WorkspaceService& service, std::string_view branch) {
    auto d = ws::latestDrafts(service, branch);
    if (!d.ok()) return d.error();
    auto text = d.value().get(kBriefDraftKey);
    if (!text) return std::optional<SongBrief>{};
    auto b = parseBrief(*text);
    if (!b.ok()) return err("composer.brief.stored", "The stored brief could not be read (" + b.error().code + "); it was left unchanged.");
    return std::optional<SongBrief>(std::move(b).take());
}

}  // namespace mg::composer
