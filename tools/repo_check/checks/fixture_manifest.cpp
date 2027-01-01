// fixture-manifest (CTest governance.r6_fixture_manifest; MG-866 port of tests/r6/fixture_manifest/
// check_fixture_manifest.py, MG-659): the frozen main fixture set of Round 6 under tests/fixtures/r6/
// (contract specs/659-mg-659-frozen-brief-and-fixture-sets/contracts/fixture-manifest.md).
//   mg_repo_check fixture-manifest [--main | --all | --self-test | --write-manifest | --write-seeds]
//  --main (CTest backlog.mg_4935.ac01_frozen_fixtures_checked, every gate): rules 1 to 5 and 8 on the main set. The seal
//  row of the manifest is compared as text only; the seal file, its folder and the recorded results are not read.
//  1. manifest.json equals its regeneration: every listed file recomputes to its sha256 and size, no file under main/
//     is unlisted or missing, the set hash recomputes, the authorship record is complete, seeds follow the rule.
//  2. 24 briefs, 24 sidecars, 24 songs; every sidecar is valid against the R6-245 schema and equals the seeded redraw
//     (draw-targets, seed 20261203); section bars sum to the length.
//  3. Every target marked stated_in_text is found in the brief prose; an unstated length is absent; levels state 3, 4
//     and 5 targets; no sentence of six or more words occurs in two briefs.
//  4. Every song carries the provenance lines and matches its brief's key, tempo, metre and sections.
//  5. The planted-transform seed list equals its rule.
//  6. The R6-245 seal file is referenced by its sha256 and set hash; no main fixture hash appears in the seal; no path
//     other than sealed.sha256 is under holdout/ (after the MG-776 unseal: the listed paths and unseal.json). Sealed
//     files themselves are never opened, and the shared holdout directory (out/r6-holdout) is never read.
//  7. Every experiment result JSON that records fixture_set_sha256 or fixture_manifest_sha256 matches the current
//     manifest, or a deviations.md in its folder or the parent folder names the current hash.
//  8. No imitation request in briefs or songs; no CR byte in any fixture.
// The text rules follow the Python regular expressions (lookbehind, word boundaries, code-point windows) by hand.
#include <functional>
#include <iostream>
#include <map>
#include <set>

#include "checks/draw_targets.h"
#include "checks/holdout_seal.h"
#include "checks/doc_jobs.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

using std::string;
using std::u32string;
using std::vector;
using py::Value;

constexpr const char* kManifest = "manifest.json";
constexpr const char* kSchema = "brief-targets.schema.json";
constexpr const char* kSeal = "holdout/sealed.sha256";
constexpr const char* kUnseal = "holdout/unseal.json";
constexpr const char* kSeeds = "main/planted-transform-seeds.json";
constexpr const char* kManifestSchema = "midigenesis.r6.fixture_manifest.v1";
constexpr const char* kSeedsSchema = "midigenesis.r6.planted_transform_seeds.v1";
constexpr long long kFamily = 20261203;
constexpr int kN = 24;
const vector<string> kTransforms = {"transpose", "re_rhythm", "ornament", "inner_voice", "reharmonise", "fragment", "augment"};
constexpr const char* kSeedRule =
    "seed = 20261203 + 1000 * (transform index + 1) + song number (transform index 0..6 in list order)";
// The manifest records the script that drew the sidecars; kept as recorded (the fixture hashes are frozen).
constexpr const char* kDrawScript = "tests/r6/fixture_manifest/draw_targets.py";

Value S(string s) { return Value::string(std::move(s)); }
Value I(long long i) { return Value::integer(i); }

Value authorship() {
    Value a = Value::object();
    a.set("author", S("Claude Code agent session"));
    a.set("model_id", S("claude-opus-5-5"));
    a.set("date", S("2026-12-04"));
    a.set("kind", S("llm_written_plans"));
    a.set("statement", S("The briefs and songs were written for MidiGenesis by a Claude Code agent session (MG-659, R6-004); "
                         "they are LLM-written plans, and every experiment entry that uses them says so. No copied music, "
                         "lyrics or text and no artist imitation; provenance per file in README.md."));
    return a;
}

Value runSeeds() {
    Value v = Value::array();
    for (int k = 0; k < 10; ++k) v.push(I(kFamily + k));
    return v;
}

string numOf(int i) {
    char b[16];
    std::snprintf(b, sizeof b, "main-%02d", i);
    return b;
}

string sha(std::string_view b) { return seal::sha256Hex(b); }

bool isFile(const fs::path& p) {
    std::error_code ec;
    return fs::is_regular_file(p, ec);
}

// ---------------------------------------------------------------- generated parts

Value expectedSeeds() {
    Value entries = Value::array();
    for (int n = 1; n <= kN; ++n)
        for (std::size_t ti = 0; ti < kTransforms.size(); ++ti) {
            Value e = Value::object();
            e.set("song", S(numOf(n)));
            e.set("transform", S(kTransforms[ti]));
            e.set("seed", I(kFamily + 1000 * static_cast<long long>(ti + 1) + n));
            entries.push(std::move(e));
        }
    Value d = Value::object();
    d.set("schema", S(kSeedsSchema));
    d.set("feature", S("MG-659"));
    d.set("family", I(kFamily));
    d.set("rule", S(kSeedRule));
    Value t = Value::array();
    for (const auto& x : kTransforms) t.push(S(x));
    d.set("transforms", t);
    d.set("entries", entries);
    return d;
}

string renderJson(const Value& doc) { return py::dumps(doc, 2, false) + "\n"; }

vector<string> listedPaths(const fs::path& root) {
    vector<string> paths;
    for (const auto& rel : rel::walkRel(root / "main")) paths.push_back("main/" + rel);
    paths.push_back(kSchema);
    paths.push_back(kSeal);
    std::sort(paths.begin(), paths.end());
    return paths;
}

string setHash(const vector<Value>& files) {
    vector<const Value*> v;
    for (const auto& f : files) v.push_back(&f);
    std::stable_sort(v.begin(), v.end(), [](const Value* a, const Value* b) { return py::less((*a)["path"], (*b)["path"]); });
    vector<string> lines;
    for (const auto* f : v) lines.push_back(py::str((*f)["sha256"]) + "  " + py::str((*f)["path"]));
    return sha(seal::joinLf(lines));
}

struct SealInfo {
    Value info;
    vector<seal::Entry> entries;
};

SealInfo sealInfo(const fs::path& root) {
    const string data = docjobs::readBytes(root / kSeal);
    const auto p = seal::parseHashFile(data);
    long long b = 0, s = 0, g = 0;
    for (const auto& e : p.entries)
        if (const auto k = seal::pathKind(e.second)) (k->first == "briefs" ? b : k->first == "sidecars" ? s : g) += 1;
    Value counts = Value::object();
    counts.set("briefs", I(b));
    counts.set("sidecars", I(s));
    counts.set("songs", I(g));
    Value info = Value::object();
    info.set("path", S(kSeal));
    info.set("sha256", S(sha(data)));
    info.set("set_sha256", p.setHash ? S(*p.setHash) : Value());
    info.set("counts", counts);
    return {info, p.entries};
}

// With `recorded` (--main) the seal row and the seal reference are taken from that manifest; the seal file is not read.
Value buildManifest(const fs::path& root, const Value* recorded = nullptr) {
    Value files = Value::array();
    for (const auto& p : listedPaths(root)) {
        if (recorded && p == kSeal) {
            const Value rows = recorded->get("files", Value::array());
            for (const auto& f : rows.items())
                if (f.isObj() && py::eq(f.get("path"), S(p))) files.push(f);
            continue;
        }
        const string data = docjobs::readBytes(root / pathFromUtf8(p));
        Value f = Value::object();
        f.set("path", S(p));
        f.set("sha256", S(sha(data)));
        f.set("bytes", I(static_cast<long long>(data.size())));
        files.push(std::move(f));
    }
    Value briefs = Value::array();
    for (int n = 1; n <= kN; ++n) {
        const auto [genre, level] = drawt::genreLevel(n);
        Value b = Value::object();
        b.set("id", S(numOf(n)));
        b.set("genre", S(genre));
        b.set("level", I(level));
        Value st = Value::array();
        for (const auto& t : drawt::levelStates(level)) st.push(S(t));
        b.set("stated", st);
        briefs.push(std::move(b));
    }
    Value draw = Value::object();
    draw.set("script", S(kDrawScript));
    draw.set("seed", I(drawt::kSeed));
    Value m = Value::object();
    m.set("schema", S(kManifestSchema));
    m.set("feature", S("MG-659"));
    m.set("r6_id", S("R6-004"));
    m.set("authorship", authorship());
    m.set("seed_family", I(kFamily));
    m.set("run_seeds", runSeeds());
    m.set("bootstrap_seed", I(kFamily));
    m.set("draw", draw);
    m.set("briefs", briefs);
    m.set("files", files);
    m.set("holdout_seal", recorded ? recorded->get("holdout_seal", Value::object()) : sealInfo(root).info);
    m.set("set_sha256", S(setHash(files.items())));
    return m;
}

// ---------------------------------------------------------------- text helpers (Python str semantics on code points)

u32string U(std::string_view s) {
    const auto cps = py::codepoints(s);
    return u32string(cps.begin(), cps.end());
}
[[maybe_unused]] string toUtf8(const u32string& s) {
    string out;
    for (char32_t c : s) py::appendUtf8(out, c);
    return out;
}
char32_t lowerC(char32_t c) {
    if (c >= 'A' && c <= 'Z') return c + 32;
    if (c >= 0xC0 && c <= 0xDE && c != 0xD7) return c + 32;
    return c;
}
u32string lower(u32string s) {
    for (auto& c : s) c = lowerC(c);
    return s;
}
bool isDigit(char32_t c) { return c >= '0' && c <= '9'; }
bool isAsciiAlpha(char32_t c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
bool isWord(char32_t c) {
    if (c < 0x80) return isAsciiAlpha(c) || isDigit(c) || c == '_';
    if (c <= 0xBF) return c == 0xAA || c == 0xB5 || c == 0xBA || c == 0xB2 || c == 0xB3 || c == 0xB9 || (c >= 0xBC && c <= 0xBE);
    if (c == 0xD7 || c == 0xF7) return false;
    if (c >= 0x2000 && c <= 0x2BFF) return false;
    if (c >= 0x3000 && c <= 0x303F) return false;
    if (c >= 0xFE30 && c <= 0xFE4F) return false;
    if (c >= 0xFF00 && c <= 0xFF0F) return false;
    return true;
}
bool isSpaceOrDash(char32_t c) { return c == '-' || py::isSpace(c); }

// case-insensitive literal at pos; returns the end or npos
std::size_t litCI(const u32string& t, std::size_t pos, const u32string& lit) {
    if (pos + lit.size() > t.size()) return u32string::npos;
    for (std::size_t i = 0; i < lit.size(); ++i)
        if (lowerC(t[pos + i]) != lowerC(lit[i])) return u32string::npos;
    return pos + lit.size();
}
std::size_t spacesDash(const u32string& t, std::size_t pos) {  // [\s-]+ (greedy); npos when none
    std::size_t e = pos;
    while (e < t.size() && isSpaceOrDash(t[e])) ++e;
    return e > pos ? e : u32string::npos;
}
bool wordEnd(const u32string& t, std::size_t pos) { return pos >= t.size() || !isWord(t[pos]); }  // \b after a word char
bool boundaryAt(const u32string& t, std::size_t pos) {
    const bool before = pos > 0 && isWord(t[pos - 1]);
    const bool after = pos < t.size() && isWord(t[pos]);
    return before != after;
}
// (?<!\d)N(?!\d) anywhere in t
bool numberAlone(const u32string& t, const u32string& n) {
    for (std::size_t p = t.find(n); p != u32string::npos; p = t.find(n, p + 1)) {
        const bool l = p == 0 || !isDigit(t[p - 1]);
        const bool r = p + n.size() >= t.size() || !isDigit(t[p + n.size()]);
        if (l && r) return true;
    }
    return false;
}

const std::map<string, vector<string>>& metreAliases() {
    static const std::map<string, vector<string>> m = {
        {"4/4", {"4/4", "common time", "four beats to the bar", "four beats per bar"}},
        {"3/4", {"3/4", "waltz time", "three beats to the bar", "three beats per bar"}},
        {"6/8", {"6/8", "six-eight", "six eight"}},
    };
    return m;
}

bool statedFound(const string& target, const Value& value, const string& proseUtf8) {
    const u32string prose = U(proseUtf8);
    if (target == "tempo_bpm") return numberAlone(prose, U(py::str(value)));
    if (target == "metre") {
        const u32string low = lower(prose);
        const auto it = metreAliases().find(value.str());
        const vector<string> aliases = it == metreAliases().end() ? vector<string>{value.str()} : it->second;
        for (const auto& a : aliases)
            if (low.find(U(a)) != u32string::npos) return true;
        return false;
    }
    if (target == "key") {
        const string v = value.str();
        const auto sp = v.find(' ');
        const string tonic = v.substr(0, sp), mode = v.substr(sp + 1);
        const u32string letter = U(tonic.substr(0, 1));
        const string acc = tonic.substr(1);
        const u32string umode = U(mode);
        for (std::size_t i = 0; i < prose.size(); ++i) {
            if (i > 0 && isAsciiAlpha(prose[i - 1])) continue;
            const std::size_t afterLetter = litCI(prose, i, letter);
            if (afterLetter == u32string::npos) continue;
            vector<std::size_t> ends;
            if (acc == "#" || acc == "b") {
                const u32string sym = acc == "#" ? U("#") : U("b");
                const u32string word = acc == "#" ? U("sharp") : U("flat");
                const u32string glyph = acc == "#" ? U("\xE2\x99\xAF") : U("\xE2\x99\xAD");
                if (auto e = litCI(prose, afterLetter, sym); e != u32string::npos) ends.push_back(e);
                if (afterLetter < prose.size() && isSpaceOrDash(prose[afterLetter]))
                    if (auto e = litCI(prose, afterLetter + 1, word); e != u32string::npos) ends.push_back(e);
                if (auto e = litCI(prose, afterLetter, glyph); e != u32string::npos) ends.push_back(e);
            } else {
                ends.push_back(afterLetter);
            }
            for (auto e : ends) {
                const auto s = spacesDash(prose, e);
                if (s == u32string::npos) continue;
                const auto m = litCI(prose, s, umode);
                if (m != u32string::npos && wordEnd(prose, m)) return true;
            }
        }
        return false;
    }
    if (target == "length_bars") {
        const u32string n = U(py::str(value));
        for (std::size_t p = prose.find(n); p != u32string::npos; p = prose.find(n, p + 1)) {
            if (p > 0 && isDigit(prose[p - 1])) continue;
            const auto s = spacesDash(prose, p + n.size());
            if (s == u32string::npos) continue;
            for (const char* w : {"bars", "bar", "measures", "measure"}) {
                const auto e = litCI(prose, s, U(w));
                if (e != u32string::npos && wordEnd(prose, e)) return true;
            }
        }
        return false;
    }
    if (target == "sections") {
        const u32string low = lower(prose);
        std::size_t pos = 0;
        for (const auto& s : value.items()) {
            string name = s["name"].str();
            // re.sub(r" \d+$", "", name)
            std::size_t k = name.size();
            while (k > 0 && std::isdigit(static_cast<unsigned char>(name[k - 1]))) --k;
            if (k < name.size() && k > 0 && name[k - 1] == ' ') name = name.substr(0, k - 1);
            const u32string base = lower(U(name));
            std::size_t start = u32string::npos;
            for (std::size_t p = low.find(base, pos); p != u32string::npos; p = low.find(base, p + 1))
                if (boundaryAt(low, p)) {
                    start = p;
                    break;
                }
            if (start == u32string::npos) return false;
            const std::size_t end = start + base.size();
            const std::size_t wb = start >= 60 ? start - 60 : 0;
            const u32string window = low.substr(wb, std::min(low.size(), end + 60) - wb);
            if (!numberAlone(window, U(py::str(s["bars"])))) return false;
            pos = end;
        }
        return true;
    }
    throw std::runtime_error(target);
}

// sentences(prose): split after .!?;: plus whitespace; lower; digits -> '#'; words [a-z#']+; six or more words.
vector<string> sentences(const string& proseUtf8) {
    const u32string p = U(proseUtf8);
    vector<u32string> parts;
    u32string cur;
    for (std::size_t i = 0; i < p.size();) {
        if (py::isSpace(p[i]) && i > 0 && u32string(U(".!?;:")).find(p[i - 1]) != u32string::npos) {
            parts.push_back(cur);
            cur.clear();
            while (i < p.size() && py::isSpace(p[i])) ++i;
            continue;
        }
        cur.push_back(p[i++]);
    }
    parts.push_back(cur);
    vector<string> out;
    std::set<string> seen;
    for (const auto& sent : parts) {
        u32string l = lower(sent), d;
        for (std::size_t i = 0; i < l.size();) {
            if (isDigit(l[i])) {
                d.push_back('#');
                while (i < l.size() && isDigit(l[i])) ++i;
            } else {
                d.push_back(l[i++]);
            }
        }
        vector<string> words;
        string w;
        for (char32_t c : d) {
            if ((c >= 'a' && c <= 'z') || c == '#' || c == '\'') w.push_back(static_cast<char>(c));
            else if (!w.empty()) {
                words.push_back(w);
                w.clear();
            }
        }
        if (!w.empty()) words.push_back(w);
        if (words.size() >= 6) {
            const string j = docjobs::join(words, " ");
            if (seen.insert(j).second) out.push_back(j);
        }
    }
    return out;
}

// IMITATION: in the style of|sounds like|cover of|like the song|\ba la\b|à la (re.I)
bool imitation(const string& text) {
    const u32string t = lower(U(text));
    for (const char* lit : {"in the style of", "sounds like", "cover of", "like the song", "\xC3\xA0 la"})
        if (t.find(U(lit)) != u32string::npos) return true;
    const u32string ala = U("a la");
    for (std::size_t p = t.find(ala); p != u32string::npos; p = t.find(ala, p + 1))
        if ((p == 0 || !isWord(t[p - 1])) && wordEnd(t, p + ala.size())) return true;
    return false;
}

// ---------------------------------------------------------------- song parsing (line-based form of the re.M patterns)

bool isSp(char c) { return c == ' ' || c == '\t' || c == '\f' || c == '\v'; }

struct SongTargets {
    std::optional<string> key, tempo, metre;
    vector<std::pair<string, long long>> sections;
};

// keyword, then \s+; returns the index after the whitespace or npos
std::size_t afterKeyword(const string& line, std::string_view kw) {
    if (line.compare(0, kw.size(), kw) != 0) return string::npos;
    std::size_t i = kw.size();
    if (i >= line.size() || !isSp(line[i])) return string::npos;
    while (i < line.size() && isSp(line[i])) ++i;
    return i;
}
// \s*(?://.*)?$ from i
bool tailOk(const string& line, std::size_t i) {
    while (i < line.size() && isSp(line[i])) ++i;
    return i == line.size() || line.compare(i, 2, "//") == 0;
}

SongTargets songTargets(const string& text) {
    SongTargets st;
    for (const auto& line : seal::splitLf(text)) {
        if (!st.tempo) {
            const auto i = afterKeyword(line, "TEMPO");
            if (i != string::npos) {
                std::size_t j = i;
                while (j < line.size() && (std::isdigit(static_cast<unsigned char>(line[j])) || line[j] == '.')) ++j;
                if (j > i) {
                    std::size_t k = j;
                    bool ok = tailOk(line, k);
                    if (!ok) {
                        std::size_t m = k;
                        while (m < line.size() && isSp(line[m])) ++m;
                        if (m > k && line.compare(m, 3, "BPM") == 0) ok = tailOk(line, m + 3);
                    }
                    if (ok) st.tempo = line.substr(i, j - i);
                }
            }
        }
        if (!st.key) {
            const auto i = afterKeyword(line, "KEY");
            if (i != string::npos && i < line.size()) {
                std::size_t j = i;
                while (j < line.size() && !isSp(line[j])) ++j;
                st.key = line.substr(i, j - i);
            }
        }
        if (!st.metre) {
            const auto i = afterKeyword(line, "METER");
            if (i != string::npos) {
                std::size_t j = i;
                while (j < line.size() && std::isdigit(static_cast<unsigned char>(line[j]))) ++j;
                if (j > i && j < line.size() && line[j] == '/') {
                    std::size_t k = j + 1;
                    while (k < line.size() && std::isdigit(static_cast<unsigned char>(line[k]))) ++k;
                    if (k > j + 1 && tailOk(line, k)) st.metre = line.substr(i, k - i);
                }
            }
        }
        const auto i = afterKeyword(line, "SECTION");
        if (i != string::npos && i < line.size() && (std::isalpha(static_cast<unsigned char>(line[i])) || line[i] == '_')) {
            std::size_t j = i;
            while (j < line.size() && (std::isalnum(static_cast<unsigned char>(line[j])) || line[j] == '_')) ++j;
            std::size_t k = j;
            while (k < line.size() && isSp(line[k])) ++k;
            if (k > j) {
                std::size_t d = k;
                while (d < line.size() && std::isdigit(static_cast<unsigned char>(line[d]))) ++d;
                std::size_t m = d;
                while (m < line.size() && isSp(line[m])) ++m;
                if (d > k && m > d && line.compare(m, 3, "BAR") == 0) {
                    auto wordAt = [&](std::size_t q) {
                        return q < line.size() && (std::isalnum(static_cast<unsigned char>(line[q])) || line[q] == '_' ||
                                                   static_cast<unsigned char>(line[q]) >= 0x80);
                    };
                    const bool bars = line.compare(m, 4, "BARS") == 0 && !wordAt(m + 4);
                    const bool bar = !wordAt(m + 3);
                    if (bars || bar) st.sections.emplace_back(line.substr(i, j - i), std::stoll(line.substr(k, d - k)));
                }
            }
        }
    }
    return st;
}

string reprOpt(const std::optional<string>& s) { return s ? py::reprString(*s) : "None"; }
string reprSections(const vector<std::pair<string, long long>>& v) {
    string out = "[";
    for (std::size_t i = 0; i < v.size(); ++i)
        out += (i ? ", " : "") + string("(") + py::reprString(v[i].first) + ", " + std::to_string(v[i].second) + ")";
    return out + "]";
}

string upperAscii(string s) {
    for (auto& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return s;
}

// ---------------------------------------------------------------- the check

std::size_t countGlob(const fs::path& dir, std::string_view suffix) {
    std::size_t n = 0;
    std::error_code ec;
    if (!fs::is_directory(dir, ec)) return 0;
    for (const auto& e : fs::directory_iterator(dir, ec)) {
        const string name = asciiLower(utf8(e.path().filename()));
        if (name.size() >= suffix.size() && name.compare(name.size() - suffix.size(), suffix.size(), suffix) == 0) ++n;
    }
    return n;
}

struct Result {
    vector<string> errors;
    int compared = 0;
};

Result check(const fs::path& root, const fs::path& results, bool mainOnly = false) {
    Result R;
    auto& errors = R.errors;
    const fs::path mpath = root / kManifest;
    if (!isFile(mpath)) return {{string(kManifest) + " missing"}, 0};
    const string mbytes = docjobs::readBytes(mpath);
    string jerr;
    const auto manifestOpt = py::loads(mbytes, &jerr);
    if (!manifestOpt) return {{string(kManifest) + " is not valid JSON: " + jerr}, 0};
    const Value& manifest = *manifestOpt;

    // 1. files, hashes, set hash
    std::map<string, Value> listed;
    if (const Value fl = manifest.get("files", Value::array()); fl.isArr())
        for (const auto& f : fl.items())
            if (f.isObj()) listed[py::str(f.get("path"))] = f;
    for (const auto& [p, f] : listed) {
        if (mainOnly && p == kSeal) {  // the row must agree with the seal reference; the file itself is not opened
            const Value ref = manifest.get("holdout_seal", Value::object());
            if (!(ref.isObj() && py::eq(ref.get("sha256"), f.get("sha256")))) errors.push_back("seal reference differs from its row");
            continue;
        }
        if (mainOnly && p != kSchema && p.rfind("main/", 0) != 0) {
            errors.push_back("listed path outside the main set: " + p);
            continue;
        }
        const fs::path fp = root / pathFromUtf8(p);
        if (!isFile(fp)) {
            errors.push_back("missing listed file: " + p);
            continue;
        }
        const string data = docjobs::readBytes(fp);
        if (!py::eq(S(sha(data)), f.get("sha256")) || !py::eq(I(static_cast<long long>(data.size())), f.get("bytes")))
            errors.push_back("hash mismatch: " + p);
        if (data.find('\r') != string::npos && p.rfind("main/", 0) == 0) errors.push_back("CR byte in " + p + " (fixtures are LF only)");
    }
    for (const auto& p : listedPaths(root))
        if (!listed.count(p)) errors.push_back("unlisted file: " + p);
    {
        vector<Value> vals;
        for (const auto& kv : listed) vals.push_back(kv.second);
        if (!py::eq(S(setHash(vals)), manifest.get("set_sha256"))) errors.push_back("set hash does not recompute from the listed files");
    }
    const Value auth = manifest.get("authorship", Value::object());
    const Value authKeys = authorship();
    for (const auto& k : authKeys.keys())
        if (!(auth.isObj() && auth.get(k).truthy())) errors.push_back("authorship record lacks " + k);
    if (!(auth.isObj() && py::eq(auth.get("kind"), S("llm_written_plans")))) errors.push_back("authorship kind must be llm_written_plans");
    if (!py::eq(manifest.get("run_seeds"), runSeeds()) || !py::eq(manifest.get("seed_family"), I(kFamily)))
        errors.push_back("run seeds do not follow the 20261203 family rule");
    if (errors.empty()) {
        const Value rebuilt = buildManifest(root, mainOnly ? &manifest : nullptr);
        for (std::size_t i = 0; i < rebuilt.keys().size(); ++i)
            if (!py::eq(manifest.get(rebuilt.keys()[i]), rebuilt.values()[i]))
                errors.push_back("manifest key " + rebuilt.keys()[i] + " differs from its regeneration");
        for (const auto& k : manifest.keys())
            if (!rebuilt.contains(k)) errors.push_back("manifest has unexpected key " + k);
    }

    // 2-3. briefs and sidecars
    const auto schemaText = py::readText(root / kSchema);
    const auto schemaOpt = schemaText ? py::loads(*schemaText) : std::nullopt;
    if (!schemaOpt) {
        errors.push_back(string(kSchema) + " unreadable");
        return R;
    }
    const Value& schema = *schemaOpt;
    std::map<string, Value> drawn;
    for (const auto& d : drawt::draw()) drawn[d["brief_id"].str()] = d;
    vector<std::pair<string, vector<string>>> shared;
    std::map<string, std::size_t> sharedIndex;
    for (const auto& [kind, suffix] : vector<std::pair<string, string>>{{"briefs", ".md"}, {"sidecars", ".targets.json"}, {"songs", ".mgl"}}) {
        const auto count = countGlob(root / "main" / kind, suffix);
        if (count != kN) errors.push_back(kind + ": " + std::to_string(count) + " files, expected " + std::to_string(kN));
    }
    for (int n = 1; n <= kN; ++n) {
        const string bid = numOf(n);
        const fs::path scPath = root / "main" / "sidecars" / (bid + ".targets.json");
        const fs::path brPath = root / "main" / "briefs" / (bid + ".md");
        const fs::path soPath = root / "main" / "songs" / (bid + ".mgl");
        if (!(isFile(scPath) && isFile(brPath) && isFile(soPath))) {
            errors.push_back(bid + ": brief, sidecar or song missing");
            continue;
        }
        string err;
        const auto docOpt = py::loads(py::readText(scPath).value_or(""), &err);
        if (!docOpt) {
            errors.push_back(bid + ".targets.json: not JSON: " + err);
            continue;
        }
        const Value& doc = *docOpt;
        const auto verr = seal::validateSidecar(doc, schema, bid);
        if (!verr.empty()) {
            for (const auto& e : verr) errors.push_back(bid + ".targets.json: " + e);
            continue;
        }
        if (!py::eq(doc, drawn[bid]))
            errors.push_back(bid + ".targets.json differs from the seeded redraw (seed " + std::to_string(drawt::kSeed) + ")");
        const string text = py::readText(brPath).value_or("");
        const auto nl = text.find('\n');
        const string first = text.substr(0, nl);
        const string prose = nl == string::npos ? string() : text.substr(nl + 1);
        if (!(first.rfind("<!-- provenance:", 0) == 0 && first.find("written for MidiGenesis") != string::npos &&
              first.find("MG-659") != string::npos))
            errors.push_back(bid + ".md: provenance line missing");
        if (imitation(text)) errors.push_back(bid + ".md: imitation request in the brief");
        std::size_t stated = 0;
        for (const auto& t : drawt::kTargets)
            if (doc[t]["stated_in_text"].truthy()) {
                ++stated;
                if (!statedFound(t, doc[t]["value"], prose)) errors.push_back(bid + ".md: stated target " + t + " not found in the prose");
            }
        if (!doc["length_bars"]["stated_in_text"].truthy()) {
            // (?<!\d)N\s+bars\b, re.I
            const u32string p = U(prose), num = U(py::str(doc["length_bars"]["value"]));
            bool hit = false;
            for (std::size_t q = p.find(num); !hit && q != u32string::npos; q = p.find(num, q + 1)) {
                if (q > 0 && isDigit(p[q - 1])) continue;
                std::size_t s = q + num.size();
                const std::size_t s0 = s;
                while (s < p.size() && py::isSpace(p[s])) ++s;
                if (s == s0) continue;
                const auto e = litCI(p, s, U("bars"));
                hit = e != u32string::npos && wordEnd(p, e);
            }
            if (hit)
                errors.push_back(bid + ".md: unstated length " + py::str(doc["length_bars"]["value"]) + " bars appears in the prose");
        }
        const int level = drawt::genreLevel(n).second;
        const auto want = drawt::levelStates(level).size();
        if (stated != want) errors.push_back(bid + ": level " + std::to_string(level) + " must state " + std::to_string(want) + " targets");
        for (const auto& s : sentences(prose)) {
            const auto it = sharedIndex.find(s);
            if (it == sharedIndex.end()) {
                sharedIndex[s] = shared.size();
                shared.push_back({s, {bid}});
            } else {
                shared[it->second].second.push_back(bid);
            }
        }

        // 4. song
        const string song = py::readText(soPath).value_or("");
        const auto lines = seal::splitLf(song);
        vector<string> head;
        for (std::size_t i = 0; i < lines.size() && i < 4; ++i)
            if (lines[i].rfind("//", 0) == 0) head.push_back(lines[i]);
        bool prov = !head.empty();
        for (const string& w : {string("written for MidiGenesis"), string("MG-659"), bid}) {
            bool any = false;
            for (const auto& l : head) any = any || l.find(w) != string::npos;
            prov = prov && any;
        }
        if (!prov) errors.push_back(bid + ".mgl: provenance lines missing");
        if (imitation(song)) errors.push_back(bid + ".mgl: imitation request in the song");
        const SongTargets st = songTargets(song);
        const string kv = doc["key"]["value"].str();
        const string wantKey = kv.substr(0, kv.find(' ')) + "_" + upperAscii(kv.substr(kv.find(' ') + 1));
        const string wantTempo = py::str(doc["tempo_bpm"]["value"]);
        const string wantMetre = doc["metre"]["value"].str();
        vector<std::pair<string, long long>> wantSections;
        for (const auto& s : doc["sections"]["value"].items())
            wantSections.emplace_back(docjobs::replaceAll(upperAscii(s["name"].str()), " ", "_"), s["bars"].integer());
        if (st.key != wantKey) errors.push_back("song " + bid + " key " + reprOpt(st.key) + " differs from its brief " + py::reprString(wantKey));
        if (st.tempo != wantTempo)
            errors.push_back("song " + bid + " tempo " + reprOpt(st.tempo) + " differs from its brief " + py::reprString(wantTempo));
        if (st.metre != wantMetre)
            errors.push_back("song " + bid + " metre " + reprOpt(st.metre) + " differs from its brief " + py::reprString(wantMetre));
        if (st.sections != wantSections)
            errors.push_back("song " + bid + " sections " + reprSections(st.sections) + " differs from its brief " + reprSections(wantSections));
    }
    for (const auto& [s, ids] : shared)
        if (ids.size() > 1) errors.push_back("shared sentence in " + docjobs::join(ids, ", ") + ": " + py::reprString(s));

    // 5. seed list
    const fs::path sp = root / kSeeds;
    if (isFile(sp)) {
        const auto d = py::loads(py::readText(sp).value_or(""));
        if (!d) errors.push_back("planted-transform seed list is not JSON");
        else if (!py::eq(*d, expectedSeeds())) errors.push_back("planted-transform seed list differs from its rule");
    } else {
        errors.push_back("planted-transform seed list missing");
    }

    if (mainOnly) return R;

    // 6. holdout seal (the seal file only; sealed files are never opened)
    const SealInfo si = sealInfo(root);
    const Value rec = manifest.get("holdout_seal", Value::object());
    if (!(rec.isObj() && py::eq(rec.get("sha256"), si.info["sha256"]) && py::eq(rec.get("set_sha256"), si.info["set_sha256"])))
        errors.push_back("manifest holdout_seal does not match the current seal file (stale seal reference)");
    std::set<string> sealed;
    for (const auto& e : si.entries) sealed.insert(e.first);
    for (const auto& p : listedPaths(root))
        if (p.rfind("main/", 0) == 0 && sealed.count(sha(docjobs::readBytes(root / pathFromUtf8(p)))))
            errors.push_back("holdout leak: " + p + " hashes to a sealed holdout file");
    std::set<string> allowed = {kSeal};
    if (isFile(root / kUnseal)) {
        for (const auto& e : si.entries) allowed.insert("holdout/" + e.second);
        allowed.insert(kUnseal);
    }
    {
        vector<string> hold;
        for (const auto& r : rel::walkRel(root / "holdout")) hold.push_back("holdout/" + r);
        std::sort(hold.begin(), hold.end());
        for (const auto& p : hold)
            if (!allowed.count(p)) errors.push_back("unexpected holdout path: " + p);
    }

    // 7. registered runs
    const Value curSet = manifest.get("set_sha256");
    const string curManifest = sha(mbytes);
    std::error_code ec;
    if (fs::is_directory(results, ec)) {
        vector<fs::path> jsons;
        for (fs::recursive_directory_iterator it(results, ec), end; !ec && it != end; it.increment(ec)) {
            const auto& p = it->path();
            if (asciiLower(utf8(p.extension())) == ".json") jsons.push_back(p);
        }
        std::sort(jsons.begin(), jsons.end(), [](const fs::path& a, const fs::path& b) { return utf8(a) < utf8(b); });
        for (const auto& jp : jsons) {
            const auto t = py::readText(jp);
            if (!t) continue;
            const auto doc = py::loads(*t);
            if (!doc || !doc->isObj()) continue;
            if (!doc->contains("fixture_set_sha256") && !doc->contains("fixture_manifest_sha256")) continue;
            ++R.compared;
            bool same = true;
            if (const Value* v = doc->find("fixture_set_sha256")) same = same && py::eq(*v, curSet);
            if (const Value* v = doc->find("fixture_manifest_sha256")) same = same && py::eq(*v, S(curManifest));
            if (same) continue;
            string notes;
            for (const fs::path& d : {jp.parent_path(), jp.parent_path().parent_path()})
                if (isFile(d / "deviations.md")) notes += py::readText(d / "deviations.md").value_or("");
            bool named = false;
            if (curSet.isStr() && !curSet.str().empty() && notes.find(curSet.str()) != string::npos) named = true;
            if (notes.find(curManifest) != string::npos) named = true;
            if (!named)
                errors.push_back("recorded run " + utf8(jp) + " used another fixture set and no deviation entry names the current hash");
        }
    }
    return R;
}

// ---------------------------------------------------------------- self-test

struct Planted {
    string name;
    std::function<void(const fs::path&, const fs::path&)> plant;
    string expect;
};

void editText(const fs::path& p, const std::function<string(string)>& fn) { docjobs::writeBytes(p, fn(docjobs::readBytes(p))); }
void editJson(const fs::path& p, const std::function<void(Value&)>& fn) {
    Value d = *py::loads(*py::readText(p));
    fn(d);
    docjobs::writeBytes(p, renderJson(d));
}

// Returns the case lines (Python's "self-test FAIL ..." and summary) and whether all passed.
bool selfTestFixtures(const fs::path& repo, vector<string>& out, vector<std::pair<string, bool>>& verdicts) {
    const fs::path fixtures = repo / "tests" / "fixtures" / "r6";
    for (const auto& need : {fixtures / kManifest, fixtures / "main"}) {
        std::error_code ec;
        if (!fs::exists(need, ec)) {
            out.push_back("self-test: fixture set not written yet (" + utf8(need.filename()) + " missing)");
            verdicts.push_back({"fixture set present", false});
            return false;
        }
    }
    TempTree td("fixman");
    const fs::path tmp = td.root();
    const fs::path root = tmp / "r6", results = tmp / "results";
    auto fresh = [&] {
        std::error_code ec;
        fs::remove_all(root, ec);
        fs::remove_all(results, ec);
        docjobs::copyTree(fixtures / "main", root / "main");
        fs::create_directories(root / "holdout", ec);
        fs::copy_file(fixtures / kSeal, root / kSeal, ec);
        fs::copy_file(fixtures / kSchema, root / kSchema, ec);
        fs::copy_file(fixtures / kManifest, root / kManifest, ec);
        fs::create_directories(results, ec);
    };
    auto remanifest = [&](const fs::path& r) { docjobs::writeBytes(r / kManifest, renderJson(buildManifest(r))); };
    auto sc = [](const fs::path& r, int n) { return r / "main" / "sidecars" / (numOf(n) + ".targets.json"); };
    auto br = [](const fs::path& r, int n) { return r / "main" / "briefs" / (numOf(n) + ".md"); };
    auto so = [](const fs::path& r, int n) { return r / "main" / "songs" / (numOf(n) + ".mgl"); };
    const auto drawn = drawt::draw();
    const string t1 = py::str(drawn[0]["tempo_bpm"]["value"]);
    const string len1 = py::str(drawn[0]["length_bars"]["value"]);
    auto record = [&](const fs::path& r, const fs::path& x, bool deviation) {
        const fs::path d = x / "E-99";
        docjobs::writeBytes(d / "manifest.json", "{\"fixture_set_sha256\": \"" + string(64, '0') + "\"}");
        if (deviation) {
            const string cur = (*py::loads(*py::readText(r / kManifest)))["set_sha256"].str();
            docjobs::writeBytes(d / "deviations.md", "- fixture set changed to " + cur + " (planted)\n");
        }
    };
    auto rm = [](const fs::path& p) {
        std::error_code ec;
        fs::remove(p, ec);
    };
    const vector<Planted> cases = {
        {"changed byte", [&](auto r, auto) { editText(br(r, 3), [](string t) { return t + " "; }); }, "hash mismatch: main/briefs/main-03.md"},
        {"unlisted file", [&](auto r, auto) { docjobs::writeBytes(r / "main/songs/extra.mgl", "MGL 1\n"); }, "unlisted file: main/songs/extra.mgl"},
        {"missing file", [&](auto r, auto) { rm(r / "main/songs/main-05.mgl"); }, "missing listed file: main/songs/main-05.mgl"},
        {"wrong set hash", [&](auto r, auto) { editJson(r / kManifest, [](Value& d) { d.set("set_sha256", S(string(64, '0'))); }); },
         "set hash does not recompute"},
        {"missing authorship", [&](auto r, auto) { editJson(r / kManifest, [](Value& d) { d["authorship"].erase("model_id"); }); },
         "authorship record lacks model_id"},
        {"invalid sidecar", [&](auto r, auto) { editJson(sc(r, 2), [](Value& d) { d.erase("key"); }); remanifest(r); },
         "main-02.targets.json: $: missing key"},
        {"bars not summing",
         [&](auto r, auto) { editJson(sc(r, 4), [](Value& d) { d["length_bars"].set("value", I(99)); }); remanifest(r); },
         "differs from the section sum"},
        {"stated tempo missing",
         [&](auto r, auto) { editText(br(r, 1), [&](string t) { return docjobs::replaceAll(t, t1, "one hundred"); }); remanifest(r); },
         "main-01.md: stated target tempo_bpm"},
        {"unstated length present",
         [&](auto r, auto) { editText(br(r, 1), [&](string t) { return t + "\nIt runs " + len1 + " bars.\n"; }); remanifest(r); },
         "main-01.md: unstated length"},
        {"redraw mismatch",
         [&](auto r, auto) { editJson(sc(r, 7), [](Value& d) { d["hints"].set("genre", S("polka")); }); remanifest(r); },
         "main-07.targets.json differs from the seeded redraw"},
        {"shared sentence",
         [&](auto r, auto) {
             for (int k : {5, 6})
                 editText(br(r, k), [](string t) { return t + "\nKeep the drums soft and the bass warm under every single line.\n"; });
             remanifest(r);
         },
         "shared sentence in main-05, main-06"},
        {"level count",
         [&](auto r, auto) { editJson(sc(r, 1), [](Value& d) { d["length_bars"].set("stated_in_text", Value::boolean(true)); }); remanifest(r); },
         "main-01: level 1 must state 3 targets"},
        {"imitation text",
         [&](auto r, auto) { editText(br(r, 9), [](string t) { return t + "\nMake it in the style of a famous band.\n"; }); remanifest(r); },
         "main-09.md: imitation request"},
        {"song provenance",
         [&](auto r, auto) {
             editText(so(r, 10), [](string t) {
                 vector<string> keep;
                 for (const auto& l : seal::splitLf(t))
                     if (l.rfind("//", 0) != 0) keep.push_back(l);
                 return seal::joinLf(keep);
             });
             remanifest(r);
         },
         "main-10.mgl: provenance lines missing"},
        {"song tempo",
         [&](auto r, auto) {
             editText(so(r, 11), [](string t) {  // re.sub(r"(?m)^TEMPO \d+", "TEMPO 300", t, 1)
                 auto lines = seal::splitLf(t);
                 for (auto& l : lines)
                     if (l.rfind("TEMPO ", 0) == 0 && l.size() > 6 && std::isdigit(static_cast<unsigned char>(l[6]))) {
                         std::size_t j = 6;
                         while (j < l.size() && std::isdigit(static_cast<unsigned char>(l[j]))) ++j;
                         l = "TEMPO 300" + l.substr(j);
                         break;
                     }
                 return seal::joinLf(lines);
             });
             remanifest(r);
         },
         "song main-11 tempo"},
        {"song sections",
         [&](auto r, auto) {
             editText(so(r, 12), [](string t) {  // re.sub(r"(?m)^(SECTION \w+ )(\d+)", ... "99", t, 1)
                 auto lines = seal::splitLf(t);
                 for (auto& l : lines) {
                     if (l.rfind("SECTION ", 0) != 0) continue;
                     std::size_t j = 8;
                     while (j < l.size() && (std::isalnum(static_cast<unsigned char>(l[j])) || l[j] == '_')) ++j;
                     if (j == 8 || j >= l.size() || l[j] != ' ') continue;
                     std::size_t d = j + 1;
                     while (d < l.size() && std::isdigit(static_cast<unsigned char>(l[d]))) ++d;
                     if (d == j + 1) continue;
                     l = l.substr(0, j + 1) + "99" + l.substr(d);
                     break;
                 }
                 return seal::joinLf(lines);
             });
             remanifest(r);
         },
         "song main-12 sections"},
        {"seed rule", [&](auto r, auto) { editJson(r / kSeeds, [](Value& d) { d["entries"].at(0).set("seed", I(1)); }); remanifest(r); },
         "planted-transform seed list differs"},
        {"CR byte",
         [&](auto r, auto) {
             editText(so(r, 13), [](string t) {
                 const auto p = t.find('\n');
                 return p == string::npos ? t : t.substr(0, p) + "\r\n" + t.substr(p + 1);
             });
             remanifest(r);
         },
         "CR byte in main/songs/main-13.mgl"},
        {"stale seal reference",
         [&](auto r, auto) { editJson(r / kManifest, [](Value& d) { d["holdout_seal"].set("sha256", S(string(64, '0'))); }); },
         "stale seal reference"},
        {"holdout leak",
         [&](auto r, auto) {
             auto entries = seal::parseHashFile(*py::readText(r / kSeal)).entries;
             entries.emplace_back(sha(docjobs::readBytes(so(r, 14))), "songs/song-99.mgl");
             docjobs::writeBytes(r / kSeal, seal::renderHashFile(entries));
         },
         "holdout leak: main/songs/main-14.mgl"},
        {"extra holdout path", [&](auto r, auto) { docjobs::writeBytes(r / "holdout/briefs/brief-01.md", "x"); },
         "unexpected holdout path: holdout/briefs/brief-01.md"},
        {"run without deviation", [&](auto r, auto x) { record(r, x, false); }, "recorded run"},
    };
    auto firstErrs = [](const vector<string>& e) {
        return py::reprList(vector<string>(e.begin(), e.begin() + static_cast<std::ptrdiff_t>(std::min<std::size_t>(3, e.size()))));
    };
    vector<string> failures;
    fresh();
    {
        const auto res = check(root, results);
        if (!res.errors.empty()) {
            out.push_back("self-test: the clean copy fails:");
            for (const auto& e : res.errors) out.push_back("  " + e);
            verdicts.push_back({"clean copy passes", false});
            return false;
        }
        verdicts.push_back({"clean copy passes", true});
    }
    int refused = 0;
    for (const auto& c : cases) {
        fresh();
        c.plant(root, results);
        const auto res = check(root, results);
        bool hit = false;
        for (const auto& e : res.errors) hit = hit || e.find(c.expect) != string::npos;
        if (hit) ++refused;
        else failures.push_back(c.name + ": expected " + py::reprString(c.expect) + ", got " + firstErrs(res.errors));
        verdicts.push_back({c.name, hit});
    }
    // MG-776: once the unseal record exists, the listed holdout paths are accepted (contents are not opened here)
    fresh();
    {
        const string firstPath = seal::parseHashFile(*py::readText(root / kSeal)).entries.at(0).second;
        docjobs::writeBytes(root / "holdout" / pathFromUtf8(firstPath), "x");
        docjobs::writeBytes(root / kUnseal, "{}");
        auto res = check(root, results);
        bool bad = false;
        for (const auto& e : res.errors) bad = bad || e.find("unexpected holdout path") != string::npos;
        if (bad) failures.push_back("unsealed listed path: expected acceptance, got " + firstErrs(res.errors));
        verdicts.push_back({"unsealed listed path accepted", !bad});
        docjobs::writeBytes(root / "holdout/notes.txt", "x");
        res = check(root, results);
        bool hit = false;
        for (const auto& e : res.errors) hit = hit || e.find("unexpected holdout path: holdout/notes.txt") != string::npos;
        if (!hit) failures.push_back("unsealed unlisted path: expected refusal, got " + firstErrs(res.errors));
        verdicts.push_back({"unsealed unlisted path refused", hit});
    }
    // a recorded mismatch with a deviation entry naming the current hash passes
    fresh();
    record(root, results, true);
    {
        const auto res = check(root, results);
        const bool ok = res.errors.empty() && res.compared == 1;
        if (!ok)
            failures.push_back("run with deviation entry: expected pass with 1 compared, got " + firstErrs(res.errors) + " (" +
                               std::to_string(res.compared) + ")");
        verdicts.push_back({"run with deviation entry passes", ok});
    }
    for (const auto& f : failures) out.push_back("self-test FAIL " + f);
    out.push_back("self-test: " + std::to_string(refused) + " of " + std::to_string(cases.size()) + " planted defects refused");
    return failures.empty();
}

int runRepoMode(const fs::path& repo, bool mainOnly) {
    const fs::path fixtures = repo / "tests" / "fixtures" / "r6";
    const auto res = check(fixtures, repo / "docs" / "lab" / "engineering" / "rounds" / "round6" / "results", mainOnly);
    for (const auto& e : res.errors) std::cout << "error: " << e << "\n";
    if (!res.errors.empty()) {
        std::cout << "fixture manifest: FAIL (" << res.errors.size() << " findings)\n";
        return kExitDefects;
    }
    const auto m = *py::loads(*py::readText(fixtures / kManifest));
    if (mainOnly) {
        std::cout << "fixture manifest: OK (main set: " << m["files"].items().size() - 1 << " files, set " << py::str(m["set_sha256"])
                  << "; seal and recorded results not read)\n";
        return kExitOk;
    }
    std::cout << "fixture manifest: OK (" << m["files"].items().size() << " files, set " << py::str(m["set_sha256"]) << ", "
              << res.compared << " recorded runs compared)\n";
    return kExitOk;
}

int run(const Context& ctx) {
    const fs::path fixtures = ctx.root / "tests" / "fixtures" / "r6";
    bool all = false, mainOnly = false;
    for (const auto& a : ctx.args) {
        if (a == "--write-seeds") {
            docjobs::writeBytes(fixtures / kSeeds, renderJson(expectedSeeds()));
            std::cout << "wrote " << kSeeds << "\n";
            return kExitOk;
        }
        if (a == "--write-manifest") {
            docjobs::writeBytes(fixtures / kManifest, renderJson(buildManifest(fixtures)));
            std::cout << "wrote " << kManifest << "\n";
            return kExitOk;
        }
        if (a == "--all") all = true;
        else if (a == "--main") mainOnly = true;
        else {
            std::cout << "fixture-manifest: unknown argument: " << a << "\n";
            return kExitError;
        }
    }
    if (all && mainOnly) {
        std::cout << "fixture-manifest: --main cannot be combined with --all\n";
        return kExitError;
    }
    if (all) {
        vector<string> lines;
        vector<std::pair<string, bool>> verdicts;
        const bool ok = selfTestFixtures(ctx.root, lines, verdicts);
        for (const auto& l : lines) std::cout << l << "\n";
        if (!ok) {
            std::cout << "fixture manifest: FAIL (self-test)\n";
            return kExitDefects;
        }
    }
    return runRepoMode(ctx.root, mainOnly);
}

void selfTest(Cases& c, const Context& ctx) {
    vector<string> lines;
    vector<std::pair<string, bool>> verdicts;
    selfTestFixtures(ctx.root, lines, verdicts);
    for (const auto& [name, ok] : verdicts) c.expect(name, ok);
    // text-rule cases
    c.expect("key with sharp words", statedFound("key", S("C# minor"), "A tune in C-sharp minor."));
    c.expect("key refused after a letter", !statedFound("key", S("C major"), "Abc major"));
    c.expect("tempo not inside a longer number", !statedFound("tempo_bpm", I(12), "at 120 bpm"));
    c.expect("length in measures", statedFound("length_bars", I(32), "about 32 measures long"));
    c.expect("sentences split", sentences("One two three four five six. Seven eight nine ten eleven 12;  x").size() == 2);
    c.expect("imitation a la", imitation("A la carte") && !imitation("gala lamp"));
}

}  // namespace
}  // namespace mg::repo_check

MG_REPO_CHECK(fixture_manifest, "fixture-manifest",
              "MG-659/MG-866: Round 6 frozen main fixture set (manifest, redraw, prose and song targets, seal reference)",
              mg::repo_check::run, mg::repo_check::selfTest);
