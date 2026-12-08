// E05 validator error rates (MG-771, R6-021; migrated by MG-945, Round 7 M6): the item generator and the analysis
// of scripts/experiments/e05/analysis.py up to the R7 rewrite, ported literally.
//
// `entry step --step items` makes the labelled items (18 seeded text-edit rules over the 24 songs, PER_CLASS items
// per class, frozen draw: item i of class k starts at song (i mod 24) + 1 with seed 20261203 + 1000 (k + 1) + i; a
// rule that does not apply, or leaves the text unchanged, moves to the next song) and writes <run>/items/<id>.mgl. The
// rules draw from mg_core PyRandom (CPython random.Random) in the Python call order; the regular expressions are
// hand-written scanners (std::regex has no look-behind) with Python's `re.M`, `\b`, `\d`, `\S` and str.split()
// semantics on ASCII text. The step list lints every item (`studio plan lint`) and puts each invalid item whose lint
// completed through `studio plan apply --replace --dry-run`, listing the calls in steps.json `items`. The analysis
// regenerates the items (checking each item file's sha256), classifies the recorded replies and writes items.json,
// per-class.json and the result: false-pass rate on the invalid items, Wilson interval, one-sided exact binomial p
// against 0.05, the binomial MDE and the outcome. Every constant below is the one source (B1).
#include "entry.h"
#include "m6common.h"
#include "pyjson.h"

#include "midigenesis/analysis/experiment_stats.h"
#include "midigenesis/analysis/py_random.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <functional>
#include <map>
#include <optional>

namespace mgevidence::entries {

namespace {

namespace xs = mg::xstats;
using mg::Json;
using Rng = mg::analysis::pyrandom::PyRandom;
using Text = std::optional<std::string>;

const char* const kRawNotRepresentable =
    "binomial false-pass rate over the invalid items against 0.05 (exact one-sided binomial test, Wilson "
    "interval); no paired units";

// ------------------------------------------------------------------------------------------------- scanners
struct Match {
    std::size_t start = 0, end = 0;
    std::vector<std::pair<std::size_t, std::size_t>> groups;  // group 1.. spans
    std::string str(const std::string& t) const { return t.substr(start, end - start); }
    std::string group(const std::string& t, std::size_t g) const {
        return t.substr(groups[g - 1].first, groups[g - 1].second - groups[g - 1].first);
    }
};

bool isWord(unsigned char c) { return std::isalnum(c) || c == '_' || c >= 0x80; }
bool isSpace(unsigned char c) { return c == ' ' || (c >= '\t' && c <= '\r') || (c >= 0x1c && c <= 0x1f); }
bool isDigit(unsigned char c) { return c >= '0' && c <= '9'; }
bool lineStart(const std::string& t, std::size_t p) { return p == 0 || t[p - 1] == '\n'; }
bool startsWith(const std::string& t, std::size_t p, const std::string& s) { return t.compare(p, s.size(), s) == 0; }

// finditer over a matcher that tries one start position (returns the end or npos); Python's empty-match advance.
using TryAt = std::function<std::optional<Match>(const std::string&, std::size_t)>;
std::vector<Match> findAll(const std::string& t, const TryAt& at) {
    std::vector<Match> out;
    std::size_t p = 0;
    while (p <= t.size()) {
        if (auto m = at(t, p)) {
            out.push_back(*m);
            p = m->end > p ? m->end : p + 1;
        } else {
            ++p;
        }
    }
    return out;
}

// (?<=PREFIX)<body>: the body matcher runs where PREFIX ends.
TryAt after(const std::string& prefix, std::function<std::optional<std::size_t>(const std::string&, std::size_t)> body) {
    return [prefix, body](const std::string& t, std::size_t p) -> std::optional<Match> {
        if (p < prefix.size() || t.compare(p - prefix.size(), prefix.size(), prefix) != 0) return std::nullopt;
        const auto e = body(t, p);
        if (!e) return std::nullopt;
        Match m;
        m.start = p;
        m.end = *e;
        return m;
    };
}

// ^WORD<rest> under re.M.
TryAt atLine(std::function<std::optional<Match>(const std::string&, std::size_t)> body) {
    return [body](const std::string& t, std::size_t p) -> std::optional<Match> {
        if (!lineStart(t, p)) return std::nullopt;
        return body(t, p);
    };
}

std::size_t lineEnd(const std::string& t, std::size_t p) {
    const auto n = t.find('\n', p);
    return n == std::string::npos ? t.size() : n;
}

std::size_t digitsFrom(const std::string& t, std::size_t p) {
    while (p < t.size() && isDigit(static_cast<unsigned char>(t[p]))) ++p;
    return p;
}

std::vector<std::string> pySplit(const std::string& s) {
    std::vector<std::string> out;
    std::size_t i = 0;
    while (i < s.size()) {
        while (i < s.size() && isSpace(static_cast<unsigned char>(s[i]))) ++i;
        if (i >= s.size()) break;
        std::size_t j = i;
        while (j < s.size() && !isSpace(static_cast<unsigned char>(s[j]))) ++j;
        out.push_back(s.substr(i, j - i));
        i = j;
    }
    return out;
}

std::string join(const std::vector<std::string>& v, const std::string& sep) {
    std::string out;
    for (std::size_t i = 0; i < v.size(); ++i) out += (i ? sep : "") + v[i];
    return out;
}

std::optional<Match> pick(Rng& r, const std::vector<Match>& ms) {
    if (ms.empty()) return std::nullopt;
    return ms[r.randrange(ms.size())];
}

std::string sub(const std::string& t, const Match& m, const std::string& repl) {
    return t.substr(0, m.start) + repl + t.substr(m.end);
}

template <std::size_t N>
std::string choice(Rng& r, const char* const (&seq)[N]) {
    return seq[r.randrange(N)];
}

// ^PREFIX \d+ (re.M)
TryAt linePrefixDigits(const std::string& prefix) {
    return atLine([prefix](const std::string& t, std::size_t p) -> std::optional<Match> {
        if (!startsWith(t, p, prefix)) return std::nullopt;
        const std::size_t e = digitsFrom(t, p + prefix.size());
        if (e == p + prefix.size()) return std::nullopt;
        Match m;
        m.start = p;
        m.end = e;
        return m;
    });
}

// ^TRACK .*$ (re.M)
const TryAt kTrackLine = atLine([](const std::string& t, std::size_t p) -> std::optional<Match> {
    if (!startsWith(t, p, "TRACK ")) return std::nullopt;
    Match m;
    m.start = p;
    m.end = lineEnd(t, p);
    return m;
});

// [A-G][b#]?-?\d
std::optional<std::size_t> noteAt(const std::string& t, std::size_t p) {
    if (p >= t.size() || t[p] < 'A' || t[p] > 'G') return std::nullopt;
    ++p;
    if (p < t.size() && (t[p] == 'b' || t[p] == '#')) ++p;
    if (p < t.size() && t[p] == '-') ++p;
    if (p >= t.size() || !isDigit(static_cast<unsigned char>(t[p]))) return std::nullopt;
    return p + 1;
}

// ------------------------------------------------------------------------------------------------- edit rules
Text unknownKeyword(const std::string& t, Rng& r) {
    const auto ms = findAll(t, atLine([](const std::string& s, std::size_t p) -> std::optional<Match> {
        for (const char* w : {"TEMPO", "METER", "KEY", "COMPOSITION"}) {
            const std::string word = w;
            if (!startsWith(s, p, word)) continue;
            const std::size_t e = p + word.size();
            if (e < s.size() && isWord(static_cast<unsigned char>(s[e]))) continue;
            Match m;
            m.start = p;
            m.end = e;
            m.groups = {{p, e}};
            return m;
        }
        return std::nullopt;
    }));
    const auto m = pick(r, ms);
    if (!m) return std::nullopt;
    return sub(t, *m, m->group(t, 1) + "X");
}

Text badNote(const std::string& t, Rng& r) {
    const auto m = pick(r, findAll(t, after("MOTIF ", [](const std::string& s, std::size_t p) -> std::optional<std::size_t> {
                                        const auto e = s.find(';', p);
                                        return e == std::string::npos ? s.size() : e;
                                    })));
    if (!m) return std::nullopt;
    auto notes = pySplit(m->str(t));
    if (notes.empty())
        throw EvidenceError(kExitInternal, "entry.analysis_error", "ValueError: empty range in randrange(0) (bad_note)");
    const auto i = r.randrange(notes.size());
    notes[i] = notes[i] == "R" ? "H4" : "H" + notes[i].substr(1);
    return sub(t, *m, join(notes, " "));
}

Text rhythmCount(const std::string& t, Rng& r) {
    const auto m = pick(r, findAll(t, after("RHYTHM ", [](const std::string& s, std::size_t p) -> std::optional<std::size_t> {
                                        const auto q = s.find('}', p);
                                        if (q == std::string::npos || q == p || s[q - 1] != ' ') return std::nullopt;
                                        return q - 1;
                                    })));
    if (!m) return std::nullopt;
    auto words = pySplit(m->str(t));
    if (!words.empty()) words.pop_back();
    return sub(t, *m, join(words, " "));
}

bool themeChar(char c) { return (c >= 'A' && c <= 'Z') || c == '_' || (c >= '0' && c <= '9'); }

Text undefinedTheme(const std::string& t, Rng& r) {
    const auto m = pick(r, findAll(t, after("THEME ", [](const std::string& s, std::size_t p) -> std::optional<std::size_t> {
                                        std::size_t e = p;
                                        while (e < s.size() && themeChar(s[e])) ++e;
                                        if (e == p) return std::nullopt;
                                        if ((e < s.size() && s[e] == ';') || startsWith(s, e, " }")) return e;
                                        return std::nullopt;
                                    })));
    if (!m) return std::nullopt;
    return sub(t, *m, "NO_SUCH_THEME");
}

Text duplicateTrack(const std::string& t, Rng& r) {
    const auto m = pick(r, findAll(t, kTrackLine));
    if (!m) return std::nullopt;
    return t.substr(0, m->end) + "\n" + m->str(t) + t.substr(m->end);
}

Text badMeter(const std::string& t, Rng& r) {
    const auto m = pick(r, findAll(t, atLine([](const std::string& s, std::size_t p) -> std::optional<Match> {
                                        if (!startsWith(s, p, "METER ")) return std::nullopt;
                                        std::size_t a = digitsFrom(s, p + 6);
                                        if (a == p + 6 || a >= s.size() || s[a] != '/') return std::nullopt;
                                        const std::size_t b = digitsFrom(s, a + 1);
                                        if (b == a + 1) return std::nullopt;
                                        Match mm;
                                        mm.start = p;
                                        mm.end = b;
                                        return mm;
                                    })));
    if (!m) return std::nullopt;
    static const char* const kMeters[] = {"METER 4/0", "METER 0/4", "METER 4/5"};
    return sub(t, *m, choice(r, kMeters));
}

Text tempoRange(const std::string& t, Rng& r) {
    const auto m = pick(r, findAll(t, linePrefixDigits("TEMPO ")));
    if (!m) return std::nullopt;
    static const char* const kTempi[] = {"0", "1000", "-5"};
    return sub(t, *m, "TEMPO " + choice(r, kTempi));
}

Text unbalancedBrace(const std::string& t, Rng& r) {
    const auto m = pick(r, findAll(t, [](const std::string& s, std::size_t p) -> std::optional<Match> {
                            if (p >= s.size() || s[p] != '}') return std::nullopt;
                            Match mm;
                            mm.start = p;
                            mm.end = p + 1;
                            return mm;
                        }));
    if (!m) return std::nullopt;
    return t.substr(0, m->start) + t.substr(m->end);
}

Text unknownEngine(const std::string& t, Rng& r) {
    const auto m = pick(r, findAll(t, after("ENGINE ", [](const std::string& s, std::size_t p) -> std::optional<std::size_t> {
                                        std::size_t e = p;
                                        while (e < s.size() && ((s[e] >= 'a' && s[e] <= 'z') || s[e] == '_')) ++e;
                                        return e == p ? std::nullopt : std::optional<std::size_t>(e);
                                    })));
    if (!m) return std::nullopt;
    return sub(t, *m, "no_such_engine");
}

Text badRegister(const std::string& t, Rng& r) {
    const auto m = pick(r, findAll(t, [](const std::string& s, std::size_t p) -> std::optional<Match> {
                            const std::string pre = "REGISTER ";
                            if (p < pre.size() || s.compare(p - pre.size(), pre.size(), pre) != 0) return std::nullopt;
                            const auto a = noteAt(s, p);
                            if (!a || !startsWith(s, *a, "..")) return std::nullopt;
                            const auto b = noteAt(s, *a + 2);
                            if (!b) return std::nullopt;
                            Match mm;
                            mm.start = p;
                            mm.end = *b;
                            mm.groups = {{p, *a}, {*a + 2, *b}};
                            return mm;
                        }));
    if (!m) return std::nullopt;
    return sub(t, *m, m->group(t, 2) + ".." + m->group(t, 1));
}

Text badKey(const std::string& t, Rng& r) {
    const auto m = pick(r, findAll(t, atLine([](const std::string& s, std::size_t p) -> std::optional<Match> {
                                        if (!startsWith(s, p, "KEY ")) return std::nullopt;
                                        std::size_t e = p + 4;
                                        while (e < s.size() && !isSpace(static_cast<unsigned char>(s[e]))) ++e;
                                        if (e == p + 4) return std::nullopt;
                                        Match mm;
                                        mm.start = p;
                                        mm.end = e;
                                        return mm;
                                    })));
    if (!m) return std::nullopt;
    static const char* const kKeys[] = {"H_MAJOR", "C_PURPLE", "X"};
    return sub(t, *m, "KEY " + choice(r, kKeys));
}

Text badChord(const std::string& t, Rng& r) {
    const auto m = pick(r, findAll(t, after("HARMONY main { ", [](const std::string& s, std::size_t p) -> std::optional<std::size_t> {
                                        std::size_t e = p;
                                        while (e < s.size() && s[e] != ' ' && s[e] != '|' && s[e] != '}') ++e;
                                        return e == p ? std::nullopt : std::optional<std::size_t>(e);
                                    })));
    if (!m) return std::nullopt;
    return sub(t, *m, "Qmaj9#");
}

std::vector<std::string> splitLines(const std::string& t) {
    std::vector<std::string> out;
    std::size_t p = 0;
    while (true) {
        const auto n = t.find('\n', p);
        if (n == std::string::npos) {
            out.push_back(t.substr(p));
            break;
        }
        out.push_back(t.substr(p, n - p));
        p = n + 1;
    }
    return out;
}

Text comments(const std::string& t, Rng& r) {
    auto lines = splitLines(t);
    if (lines.size() <= 2)
        throw EvidenceError(kExitInternal, "entry.analysis_error", "ValueError: empty range in randrange (comments)");
    const std::size_t i = 2 + static_cast<std::size_t>(r.randbelow(lines.size() - 2));
    lines.insert(lines.begin() + static_cast<std::ptrdiff_t>(i), {"", "// a comment line added for E05"});
    return join(lines, "\n");
}

Text whitespace(const std::string& t, Rng& r) {
    std::string out;
    std::size_t p = 0;
    while (true) {
        const auto q = t.find("; ", p);
        if (q == std::string::npos) break;
        out += t.substr(p, q - p);
        out += r.random() < 0.5 ? ";   " : "; ";
        p = q + 2;
    }
    return out + t.substr(p);
}

Text trackOrder(const std::string& t, Rng& r) {
    const auto ms = findAll(t, kTrackLine);
    std::vector<std::string> tracks;
    for (const auto& m : ms) tracks.push_back(m.str(t));
    r.shuffle(tracks);
    std::string s = t;
    for (std::size_t k = ms.size(); k-- > 0;) s = sub(s, ms[k], tracks[k]);
    return s;
}

Text renameTheme(const std::string& t, Rng& r) {
    const auto ms = findAll(t, atLine([](const std::string& s, std::size_t p) -> std::optional<Match> {
        if (!startsWith(s, p, "THEME ")) return std::nullopt;
        std::size_t e = p + 6;
        while (e < s.size() && themeChar(s[e])) ++e;
        if (e == p + 6) return std::nullopt;
        Match m;
        m.start = p;
        m.end = e;
        m.groups = {{p + 6, e}};
        return m;
    }));
    if (ms.empty()) return std::nullopt;
    const std::string n = ms[r.randrange(ms.size())].group(t, 1);
    std::string out;
    std::size_t p = 0;
    while (true) {
        auto q = t.find(n, p);
        while (q != std::string::npos) {
            const bool before = q == 0 || !isWord(static_cast<unsigned char>(t[q - 1]));
            const std::size_t e = q + n.size();
            const bool afterOk = e >= t.size() || !isWord(static_cast<unsigned char>(t[e]));
            if (before && afterOk) break;
            q = t.find(n, q + 1);
        }
        if (q == std::string::npos) break;
        out += t.substr(p, q - p) + n + "_R";
        p = q + n.size();
    }
    return out + t.substr(p);
}

Text tempoEdge(const std::string& t, Rng& r) {
    const auto m = pick(r, findAll(t, linePrefixDigits("TEMPO ")));
    if (!m) return std::nullopt;
    static const char* const kEdges[] = {"40", "220"};
    return sub(t, *m, "TEMPO " + choice(r, kEdges));
}

Text title(const std::string& t, Rng& r) {
    const auto m = pick(r, findAll(t, atLine([](const std::string& s, std::size_t p) -> std::optional<Match> {
                                        if (!startsWith(s, p, "COMPOSITION \"")) return std::nullopt;
                                        const std::size_t le = lineEnd(s, p);
                                        const auto q = s.rfind('"', le == 0 ? 0 : le - 1);
                                        if (q == std::string::npos || q < p + 13) return std::nullopt;
                                        Match mm;
                                        mm.start = p;
                                        mm.end = q + 1;
                                        return mm;
                                    })));
    if (!m) return std::nullopt;
    static const char* const kTitles[] = {"\xC3\x84", "x", "A very long title A very long title A very long title"};
    return sub(t, *m, "COMPOSITION \"" + choice(r, kTitles) + "\"");
}

struct Rule {
    const char* name;
    const char* label;
    Text (*fn)(const std::string&, Rng&);
};

const std::vector<Rule>& rules() {
    static const std::vector<Rule> r = {
        {"unknown_keyword", "invalid", unknownKeyword}, {"bad_note", "invalid", badNote},
        {"rhythm_count", "invalid", rhythmCount},       {"undefined_theme", "invalid", undefinedTheme},
        {"duplicate_track", "invalid", duplicateTrack}, {"bad_meter", "invalid", badMeter},
        {"tempo_range", "invalid", tempoRange},         {"unbalanced_brace", "invalid", unbalancedBrace},
        {"unknown_engine", "invalid", unknownEngine},   {"bad_register", "invalid", badRegister},
        {"bad_key", "invalid", badKey},                 {"bad_chord", "invalid", badChord},
        {"comments", "valid", comments},                {"whitespace", "valid", whitespace},
        {"track_order", "valid", trackOrder},           {"rename_theme", "valid", renameTheme},
        {"tempo_edge", "valid", tempoEdge},             {"title", "valid", title},
    };
    return r;
}

// ------------------------------------------------------------------------------------------------- items
struct Item {
    std::string id, cls, label, song, file;
    std::int64_t seed = 0;
    std::string sha, text;
};

fs::path rootOf(const EntryInput& in) {
    const Json& r = in.steps["root"];
    if (!r.isString())
        throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json has no root (relative to the run folder)");
    return (in.runDir / pathFromUtf8(r.asString())).lexically_normal();
}

// Path.read_text: universal newlines ("\r\n" and "\r" become "\n").
std::string readSong(const fs::path& root, const std::string& rel) {
    const auto bytes = readBytes(root / pathFromUtf8(rel));
    if (!bytes) throw EvidenceError(kExitInternal, "entry.analysis_error", "FileNotFoundError: " + rel);
    std::string t;
    for (std::size_t i = 0; i < bytes->size(); ++i) {
        const char c = (*bytes)[i];
        if (c == '\r') {
            t += '\n';
            if (i + 1 < bytes->size() && (*bytes)[i + 1] == '\n') ++i;
        } else {
            t += c;
        }
    }
    // Non-ASCII outside a COMPOSITION title line could match differently under Python's Unicode classes: refused.
    for (const auto& line : splitLines(t)) {
        if (line.rfind("COMPOSITION \"", 0) == 0) continue;
        for (unsigned char c : line)
            if (c >= 0x80)
                throw EvidenceError(kExitValidation, "entry.validation.non_ascii",
                                    rel + ": non-ASCII text outside the title (the rule port matches ASCII only)");
    }
    return t;
}

std::vector<Item> makeItems(const EntryInput& in) {
    const fs::path root = rootOf(in);
    const auto briefs = m6::strList(in.c("BRIEFS"));
    const std::string songsDir = in.c("SONGS").asString();
    std::map<std::string, std::string> songs;
    for (const auto& b : briefs) songs[b] = readSong(root, songsDir + "/" + b + ".mgl");
    const auto perClass = in.c("PER_CLASS").asInt();
    const auto base = in.c("SEED_BASE").asInt(), stride = in.c("SEED_STRIDE").asInt(), shift = in.c("SEED_SHIFT").asInt();
    std::vector<Item> items;
    for (std::size_t k = 0; k < rules().size(); ++k) {
        const Rule& rule = rules()[k];
        for (std::int64_t i = 0; i < perClass; ++i) {
            const std::int64_t seed = base + stride * static_cast<std::int64_t>(k + 1) + i;
            Text text;
            std::string song;
            for (std::size_t step = 0; step < briefs.size(); ++step) {
                song = briefs[(static_cast<std::size_t>(i) + step) % briefs.size()];
                Rng rng(static_cast<std::uint64_t>(seed + shift));
                text = rule.fn(songs[song], rng);
                if (text && !text->empty() && *text != songs[song]) break;
                text.reset();
            }
            if (!text)
                throw EvidenceError(kExitValidation, "entry.validation.class_not_applicable",
                                    std::string("class ") + rule.name + " applies to no song");
            char num[32];
            std::snprintf(num, sizeof num, "%02lld", static_cast<long long>(i));
            Item it;
            it.id = std::string(rule.name) + "-" + num;
            it.cls = rule.name;
            it.label = rule.label;
            it.song = song;
            it.seed = seed;
            it.text = *text;
            it.sha = sha256(*text);
            it.file = "items/" + it.id + ".mgl";
            items.push_back(std::move(it));
        }
    }
    return items;
}

// `entry step --step items`: writes the items (write_bytes) and returns their plan.
Json stepItems(const EntryInput& in) {
    const auto items = makeItems(in);
    std::error_code ec;
    fs::create_directories(in.runDir / "items", ec);
    Json plan = Json::array();
    for (const auto& it : items) {
        if (!writeBytes(in.runDir / pathFromUtf8(it.file), it.text))
            throw EvidenceError(kExitIo, "entry.io.write", "cannot write " + it.file);
        Json p = Json::object();
        p["id"] = Json(it.id);
        p["class"] = Json(it.cls);
        p["label"] = Json(it.label);
        p["song"] = Json(it.song);
        p["seed"] = Json(it.seed);
        p["sha256"] = Json(it.sha);
        p["file"] = Json(it.file);
        plan.push(p);
    }
    Json r = Json::object();
    r["items"] = plan;
    return r;
}

// ------------------------------------------------------------------------------------------------- analysis
Json rateRow(std::int64_t k, std::int64_t n) {
    Json r = Json::object();
    r["k"] = Json(k);
    r["n"] = Json(n);
    if (n) {
        const auto [lo, hi] = xs::wilson(k, n);
        r["rate"] = Json(pyRound(static_cast<double>(k) / static_cast<double>(n), 6));
        Json w = Json::array();
        w.push(Json(pyRound(lo, 6)));
        w.push(Json(pyRound(hi, 6)));
        r["wilson"] = w;
    } else {
        r["rate"] = Json();
        r["wilson"] = Json();
    }
    return r;
}

struct Rec {
    Item item;
    std::string lint;   // passed, rejected, internal, excluded
    Json lintCode;
    bool hasVisible = false;
    Json visible;       // bool or null
};

EntryOutput analyze(const EntryInput& in) {
    EntryOutput out;
    m6::Reader rd{in, out};
    const double p0 = in.c("P0").asDouble();
    const m6::Call catalog = rd.callOrRefuse(in.steps["catalog_call"], "studio --help");
    const auto ids = m6::catalogIds(catalog);
    std::vector<std::string> missing;
    for (const char* c : {"plan lint", "plan apply"})
        if (!ids.count(c)) missing.push_back(c);
    if (!missing.empty()) {
        std::string joined;
        for (const auto& m : missing) joined += (joined.empty() ? "" : ", ") + m;
        std::string first = missing[0];
        std::replace(first.begin(), first.end(), ' ', '_');
        Json cov = Json::object();
        cov["unit"] = Json("900 items");
        cov["status"] = Json("no_" + first);
        Json covs = Json::array();
        covs.push(cov);
        out.result["outcome"] = Json("not_estimable");
        out.result["reason"] = Json("no studio " + joined + " in this build");
        out.result["coverage"] = covs;
        return out;
    }
    const auto items = makeItems(in);
    const Json& listed = needArray(in.steps, "items", "", "steps.json");
    if (listed.size() != items.size())
        throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json items do not match the generated items");
    std::vector<Rec> recs;
    for (std::size_t i = 0; i < items.size(); ++i) {
        const Item& it = items[i];
        const Json& st = listed.asArray()[i];
        if (!st["id"].isString() || st["id"].asString() != it.id)
            throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json item order differs: " + it.id);
        const auto have = fileSha256(in.runDir / pathFromUtf8(it.file));
        if (!have || *have != it.sha)
            throw EvidenceError(kExitValidation, "entry.validation.items", it.file + " differs from the generated item");
        Rec r;
        r.item = it;
        const m6::Call lint = rd.call(st["lint_call"]);
        if (!lint.refused.empty()) {
            rd.exclude(it.id + "|lint", "recorded input " + lint.refused);
            r.lint = "excluded";
        } else if (lint.crashed()) {
            rd.exclude(it.id + "|lint", lint.failReason());
            r.lint = "excluded";
        } else {
            r.lint = lint.code() == 0 ? "passed" : lint.code() == 1 ? "internal" : "rejected";
        }
        r.lintCode = lint.errorCode();
        const bool wantApply = it.label == "invalid" && r.lint != "excluded";
        if (wantApply != !st["apply_call"].isNull())
            throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json apply call of " + it.id +
                                                                              " does not follow the lint reply");
        if (wantApply) {
            r.hasVisible = true;
            const m6::Call ap = rd.call(st["apply_call"]);
            if (!ap.refused.empty()) {
                rd.exclude(it.id + "|apply", "recorded input " + ap.refused);
            } else if (ap.crashed()) {
                rd.exclude(it.id + "|apply", ap.failReason());
            } else {
                r.visible = Json(ap.code() != 0 && m6::truthy(ap.errorCode()));
            }
        }
        recs.push_back(r);
    }
    Json listing = Json::array();
    for (const auto& r : recs) {
        Json o = Json::object();
        o["id"] = Json(r.item.id);
        o["class"] = Json(r.item.cls);
        o["label"] = Json(r.item.label);
        o["song"] = Json(r.item.song);
        o["seed"] = Json(r.item.seed);
        o["sha256"] = Json(r.item.sha);
        o["lint"] = Json(r.lint);
        o["lint_code"] = r.lintCode;
        if (r.hasVisible) o["visible"] = r.visible;
        listing.push(o);
    }
    writeRunJson(in, out, "items.json", listing);

    std::vector<const Rec*> inv, val;
    for (const auto& r : recs)
        if (r.lint != "excluded") (r.item.label == "invalid" ? inv : val).push_back(&r);
    Json classes = Json::array();
    for (const auto& rule : rules()) {
        std::int64_t total = 0, seen = 0, wrong = 0, passed = 0, internal = 0;
        for (const auto& r : recs) {
            if (r.item.cls != rule.name) continue;
            ++total;
            if (r.lint == "excluded") continue;
            ++seen;
            const bool p = r.lint == "passed";
            passed += p;
            internal += r.lint == "internal";
            wrong += p == (std::string(rule.label) == "invalid");
        }
        Json row = rateRow(wrong, seen);
        row["class"] = Json(rule.name);
        row["label"] = Json(rule.label);
        row["items"] = Json(total);
        row["passed"] = Json(passed);
        row["internal"] = Json(internal);
        row["excluded"] = Json(total - seen);
        row["error"] = Json(std::string(rule.label) == "invalid" ? "false_pass" : "false_reject");
        classes.push(row);
    }
    std::int64_t vis = 0, patchN = 0;
    Json invisible = Json::array();
    for (const Rec* r : inv)
        if (r->hasVisible && !r->visible.isNull()) {
            ++patchN;
            if (r->visible.asBool()) ++vis;
            else invisible.push(Json(r->item.id));
        }
    Json patchRow = rateRow(vis, patchN);
    patchRow["invisible"] = invisible;
    Json internalList = Json::array();
    for (const auto& r : recs)
        if (r.lint == "internal") {
            Json o = Json::object();
            o["id"] = Json(r.item.id);
            o["label"] = Json(r.item.label);
            o["code"] = r.lintCode;
            internalList.push(o);
        }
    Json perClass = Json::object();
    perClass["classes"] = classes;
    perClass["patch_path"] = patchRow;
    perClass["internal_rejects"] = internalList;
    writeRunJson(in, out, "per-class.json", perClass);
    std::int64_t notPassed = 0;
    for (const Rec* r : val) notPassed += r->lint != "passed";
    Json secondary = Json::object();
    secondary["false_reject"] = rateRow(notPassed, static_cast<std::int64_t>(val.size()));
    Json ppv = Json::object();
    for (const char* key : {"k", "n", "rate", "wilson"}) ppv[key] = patchRow[key];
    secondary["patch_path_visibility"] = ppv;
    secondary["patch_path_invisible"] = invisible;
    secondary["internal_rejects"] = internalList;
    Json pcs = Json::array();
    for (const auto& c : classes.asArray()) {
        Json o = Json::object();
        for (const char* key : {"class", "label", "error", "k", "n", "rate"}) o[key] = c[key];
        pcs.push(o);
    }
    secondary["per_class"] = pcs;
    if (inv.empty()) {
        Json cov = Json::array();
        for (const auto& r : recs)
            if (r.item.label == "invalid") {
                Json o = Json::object();
                o["unit"] = Json(r.item.id);
                o["status"] = Json(r.lint);
                cov.push(o);
            }
        out.result["outcome"] = Json("not_estimable");
        out.result["reason"] = Json("no invalid item observed");
        out.result["coverage"] = cov;
        out.result["secondary"] = secondary;
        return out;
    }
    std::int64_t k = 0;
    Json falsePasses = Json::array();
    for (const Rec* r : inv)
        if (r->lint == "passed") {
            ++k;
            falsePasses.push(Json(r->item.id));
        }
    const auto n = static_cast<std::int64_t>(inv.size());
    const auto [lo, hi] = xs::wilson(k, n);
    const double p = xs::binomialExact(k, n, p0)["p_less"].asDouble();
    const double rate = static_cast<double>(k) / static_cast<double>(n);
    const bool support = p < 0.05 && rate < p0;
    const std::string outcome = support ? "support" : hi > p0 ? "contrary" : "null";
    Json primary = Json::object();
    primary["metric"] = Json("false-pass rate on invalid items (studio plan lint exit 0)");
    primary["estimate"] = Json(rate);
    primary["k"] = Json(k);
    primary["n"] = Json(n);
    Json iv = Json::array();
    iv.push(Json(lo));
    iv.push(Json(hi));
    primary["interval"] = iv;
    primary["interval_method"] = Json("wilson_ci");
    primary["p_raw"] = Json(p);
    primary["test"] = Json("exact_binomial one-sided (H1: rate < 0.05)");
    primary["p0"] = Json(p0);
    primary["support_raw"] = Json(support);
    primary["mde"] = m6::numOrNull(xs::binomialMde(n, p0));
    primary["false_passes"] = falsePasses;
    out.result["outcome"] = Json(outcome);
    out.result["primary"] = primary;
    out.result["secondary"] = secondary;
    if (outcome == "contrary")
        out.result["reason"] = Json("Wilson upper bound " + m6::fixed(hi, 4) + " > " + xs::pyRepr(p0) + " (" +
                                    std::to_string(k) + " of " + std::to_string(n) + " invalid items passed)");
    return out;
}

}  // namespace

EntryDef e05Entry() {
    EntryDef e;
    e.id = "E05";
    e.summary = "validator error rates: 18 seeded edit classes through studio plan lint and plan apply (MG-771)";
    Json briefs = Json::array();
    for (int n = 1; n <= 24; ++n) {
        char b[16];
        std::snprintf(b, sizeof b, "main-%02d", n);
        briefs.push(Json(b));
    }
    Json classes = Json::array();
    for (const auto& r : rules()) {
        Json c = Json::array();
        c.push(Json(r.name));
        c.push(Json(r.label));
        classes.push(c);
    }
    e.constants = {
        {"SONGS", Json("tests/fixtures/r6/main/songs"), false},
        {"BRIEFS", briefs, false},
        {"PER_CLASS", Json(50), true},
        {"P0", Json(0.05), false},
        {"SEED_BASE", Json(20261203), false},
        {"SEED_STRIDE", Json(1000), false},
        {"SEED_SHIFT", Json(0), true},
        {"CLASSES", classes, false},
        {"RAW_TABLE_NOT_REPRESENTABLE", Json(kRawNotRepresentable), false},
    };
    e.methods = {"wilson_ci", "exact_binomial", "binomial_mde"};
    e.analyze = analyze;
    e.steps["items"] = stepItems;
    return e;
}

}  // namespace mgevidence::entries
