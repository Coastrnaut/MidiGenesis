// MG-3593 (design v2 F1): chart_check. Cases:
//   core   - stable codes on the two committed fixtures, 20 planted pairs (10 per dialect) made here from a fixed seed
//            (no fixture tree: one fault per copy at a known line, the unplanted twin is the control), the three
//            documented funk variants, the lane manifest hook with synthetic manifests, and the corpus check table.
//   mcp    - the MCP tool chart.check returns exactly chart::checkJson (the object `studio chart check` returns) for
//            both fixtures and every planted copy; bad input is a typed error.
//   corpus - development check only (not registered, not counted): chart_check_check corpus <out-dir> <manifest.tsv>...;
//            picks 10 songs per dialect by seed 3593, plants into the effective source and writes planted.tsv.
//   listed - the counted free run (not registered): chart_check_check listed <out-dir> <list.tsv> <line-seed>
//            <manifest.tsv>...; songs and fault kinds come from the frozen list file, never from a draw here.
// Argument 1 is the case, argument 2 the fixture folder (tests/fixtures/chart). Reads only; the corpus case writes only
// into <out-dir>. No provider, no network.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/ai/structured.h"
#include "midigenesis/core/daw_layout.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mcp/role_tools.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/mgl/chart_corpus.h"

namespace fs = std::filesystem;
using namespace mg;
using namespace mg::chart;

#define CK(x) do { if (!(x)) { std::printf("chart_check_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

constexpr std::uint64_t kSeed = 3593;  // fixed before any run; changing it is a new planted set

std::string slurp(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

std::vector<std::string> linesOf(const std::string& text) {
    std::vector<std::string> out;
    std::string cur;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '\r') continue;
        if (text[i] == '\n') {
            out.push_back(cur);
            cur.clear();
        } else {
            cur += text[i];
        }
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

std::string joinLines(const std::vector<std::string>& ls) {
    std::string s;
    for (const auto& l : ls) s += l + "\n";
    return s;
}

std::vector<std::string> words(const std::string& s) {
    std::vector<std::string> w;
    std::istringstream in(s);
    std::string x;
    while (in >> x) w.push_back(x);
    return w;
}

std::string trimmed(const std::string& s) {
    const auto a = s.find_first_not_of(" \t");
    if (a == std::string::npos) return {};
    return s.substr(a, s.find_last_not_of(" \t") - a + 1);
}

std::uint64_t lcg(std::uint64_t x) { return x * 6364136223846793005ULL + 1442695040888963407ULL; }

// ---------------- planted faults ----------------
enum class Kind { SyntaxNote, UnknownDrum, UnknownLane, HitsNotes, UnknownPattern, Truncated };
const char* kindName(Kind k) {
    switch (k) {
        case Kind::SyntaxNote: return "syntax_note";
        case Kind::UnknownDrum: return "unknown_drum";
        case Kind::UnknownLane: return "unknown_lane";
        case Kind::HitsNotes: return "hits_notes";
        case Kind::UnknownPattern: return "unknown_pattern";
        case Kind::Truncated: return "truncated";
    }
    return "";
}
const char* expectedCode(Kind k) {
    switch (k) {
        case Kind::SyntaxNote: return "chart.syntax.note";
        case Kind::UnknownDrum: return "chart.instrument.unknown_drum";
        case Kind::UnknownLane: return "chart.lane.unknown";
        case Kind::HitsNotes: return "chart.count.hits_notes";
        case Kind::UnknownPattern: return "chart.reference.unknown_pattern";
        case Kind::Truncated: return "chart.syntax.truncated";
    }
    return "";
}
constexpr Kind kKinds[] = {Kind::SyntaxNote, Kind::UnknownDrum, Kind::UnknownLane, Kind::HitsNotes, Kind::UnknownPattern, Kind::Truncated};

struct Planted {
    Kind kind{};
    int line = 0;  // 0 = song level
    std::string text;
};

bool isNoteName(const std::string& x) {
    std::size_t i = 0;
    if (x.empty() || x[0] < 'A' || x[0] > 'G') return false;
    ++i;
    if (i < x.size() && (x[i] == '#' || x[i] == 'b')) ++i;
    if (i < x.size() && x[i] == '-') ++i;
    return i + 1 == x.size() && x[i] >= '0' && x[i] <= '9';
}

// Lines (from 1) with no finding in the control check.
std::set<int> quietLines(const ChartCheck& control, std::size_t n) {
    std::set<int> busy, out;
    for (const auto& f : control.findings)
        if (!f.songLevel) busy.insert(f.span.line);
    for (int i = 1; i <= static_cast<int>(n); ++i)
        if (!busy.count(i)) out.insert(i);
    return out;
}

// One fault of `kind` at a line chosen from the candidates by `pick`; nullopt when the chart has no candidate.
std::optional<Planted> plant(const std::string& text, Dialect d, Kind kind, std::uint64_t pick) {
    auto ls = linesOf(text);
    const ChartDocument doc = readChart(text, d);
    const ChartCheck control = checkChart(text, d);
    const auto quiet = quietLines(control, ls.size());
    const DialectInfo& info = dialectInfo(d);
    std::vector<int> cand;
    auto take = [&](int line) {
        if (quiet.count(line) && std::find(cand.begin(), cand.end(), line) == cand.end()) cand.push_back(line);
    };
    if (kind == Kind::Truncated) {
        for (std::size_t i = 0; i < ls.size(); ++i)
            if (trimmed(ls[i]) == "END OF SONG") {
                ls.resize(i);
                return Planted{kind, 0, joinLines(ls)};
            }
        return std::nullopt;
    }
    for (const auto& p : doc.patterns) {
        if (kind == Kind::UnknownLane && p.copiedFrom.empty()) take(p.line);
        for (const auto& e : p.events) {
            const std::string t = trimmed(ls[static_cast<std::size_t>(e.line - 1)]);
            const auto w = words(t);
            if (w.empty()) continue;
            if ((kind == Kind::SyntaxNote || kind == Kind::HitsNotes) && w[0] == "G" && (p.kind == "guitar" || p.kind == "notes")) {
                const auto colon = t.find(" : ");
                if (colon == std::string::npos) continue;
                const auto notes = words(t.substr(colon + 3));
                bool plain = notes.size() >= 2;
                for (const auto& x : notes) plain = plain && x.find('*') == std::string::npos && x.find('(') == std::string::npos;
                if (kind == Kind::SyntaxNote || plain) take(e.line);
            }
            if (kind == Kind::UnknownDrum && p.kind == "drums" && info.drum(w[0]) && t.find(':') == std::string::npos) take(e.line);
        }
    }
    if (kind == Kind::UnknownPattern)
        for (const auto& s : doc.sections)
            for (const auto& u : s.uses) take(u.line);
    std::sort(cand.begin(), cand.end());
    if (cand.empty()) return std::nullopt;
    const int line = cand[static_cast<std::size_t>(pick % cand.size())];
    std::string& l = ls[static_cast<std::size_t>(line - 1)];
    switch (kind) {
        case Kind::SyntaxNote: l.replace(l.find(" : "), 3, " : Q9 "); break;
        case Kind::HitsNotes: l.replace(l.find(" : "), 3, " : C3 "); break;
        case Kind::UnknownDrum: {
            const auto a = l.find_first_not_of(" \t");
            const auto b = l.find_first_of(" \t", a);
            l.replace(a, b - a, "COWBELLZ");
            break;
        }
        case Kind::UnknownLane: {  // PAT <name> <lane> ...
            const auto w = words(l);
            const auto name = l.find(w[1], l.find(w[0]) + w[0].size());
            const auto at = l.find(w[2], name + w[1].size());
            l.replace(at, w[2].size(), "ZZLANE");
            break;
        }
        case Kind::UnknownPattern: {  // first whole-word pattern name of the use line
            std::string name;
            for (const auto& s : doc.sections)
                for (const auto& u : s.uses)
                    if (u.line == line && name.empty()) name = u.pattern;
            std::size_t at = 0;
            for (;;) {
                at = l.find(name, at);
                if (at == std::string::npos) return std::nullopt;
                const bool left = at == 0 || l[at - 1] == ' ' || l[at - 1] == ',' || l[at - 1] == '\t';
                const std::size_t e = at + name.size();
                const bool right = e == l.size() || l[e] == ' ' || l[e] == ',' || l[e] == '\t';
                if (left && right) break;
                at = e;
            }
            l.replace(at, name.size(), "nopatZ");
            break;
        }
        case Kind::Truncated: break;
    }
    return Planted{kind, line, joinLines(ls)};
}

using Key = std::pair<std::string, int>;  // (code, line) of an error
std::multiset<Key> errorKeys(const ChartCheck& c) {
    std::multiset<Key> k;
    for (const auto& f : c.findings)
        if (f.severity == Severity::Error) k.insert({f.code, f.songLevel ? 0 : f.span.line});
    return k;
}

struct Score {
    bool located = false;
    int newErrors = 0;          // errors in the planted copy beyond the control and the planted finding
    int consequenceErrors = 0;  // of those, the documented consequences of the fault (unknown lane only)
};

Score score(const ChartCheck& control, const ChartCheck& planted, const Planted& p) {
    Score s;
    auto base = errorKeys(control);
    for (const auto& k : errorKeys(planted)) {
        if (!s.located && k.first == expectedCode(p.kind) && k.second == p.line) {
            s.located = true;
            continue;
        }
        if (auto it = base.find(k); it != base.end()) {
            base.erase(it);
            continue;
        }
        ++s.newErrors;
        if (p.kind == Kind::UnknownLane && (k.first == "chart.syntax.outside" || k.first == "chart.reference.unknown_pattern")) ++s.consequenceErrors;
    }
    return s;
}

// ---------------- documented funk variants (C3): must raise no error ----------------
std::vector<std::pair<std::string, std::string>> funkVariants(const std::string& text) {
    std::vector<std::pair<std::string, std::string>> out;
    const auto ls = linesOf(text);
    const ChartDocument doc = readChart(text, Dialect::Funk);
    std::set<int> eventLines;
    std::map<int, std::string> kindOfLine;
    for (const auto& p : doc.patterns)
        for (const auto& e : p.events) kindOfLine[e.line] = p.kind;
    bool chord = false, mark = false, open = false;
    for (const auto& [line, kind] : kindOfLine) {
        auto v = ls;
        std::string& l = v[static_cast<std::size_t>(line - 1)];
        const auto w = words(l);
        if (w.empty()) continue;
        if (!chord && w[0] == "N" && kind != "drums") {  // N 2:0.6:C#4:80 -> N 2:0.6:[C#4 E5]:80
            for (std::size_t i = 1; i < w.size() && !chord; ++i) {
                std::vector<std::string> f;
                std::string cur;
                for (char c : w[i]) {
                    if (c == ':') f.push_back(cur), cur.clear();
                    else cur += c;
                }
                f.push_back(cur);
                if (f.size() != 4 || !isNoteName(f[2])) continue;
                const std::string to = f[0] + ":" + f[1] + ":[" + f[2] + " E5]:" + f[3];
                l.replace(l.find(w[i]), w[i].size(), to);
                out.push_back({"bracket_chord_in_N", joinLines(v)});
                chord = true;
            }
        } else if (!mark && w[0] == "M") {  // M A4 4 -> M A4 4!
            std::size_t k = 1;
            while (k + 1 < w.size()) {
                if (w[k][0] == '@') {
                    ++k;
                    continue;
                }
                if (isNoteName(w[k]) && w[k + 1].find_first_not_of("0123456789.") == std::string::npos) {
                    std::size_t at = 0;
                    for (std::size_t j = 0; j <= k; ++j) at = l.find(w[j], at) + w[j].size();
                    at = l.find(w[k + 1], at);
                    l.insert(at + w[k + 1].size(), "!");
                    out.push_back({"mark_after_M_length", joinLines(v)});
                    mark = true;
                    break;
                }
                k += 2;
            }
        } else if (!open && kind == "drums" && dialectInfo(Dialect::Funk).drum(w[0]) && l.find('X', l.find(w[0]) + w[0].size()) != std::string::npos &&
                   l.find(':') == std::string::npos) {  // KICK X... -> KICK O...
            l[l.find('X', l.find(w[0]) + w[0].size())] = 'O';
            out.push_back({"O_in_drum_grid", joinLines(v)});
            open = true;
        }
    }
    return out;
}

Json callTool(const std::string& source, const char* dialect, bool* isError) {
    static const mcp::ToolRegistry registry = mcp::builtinRegistry();
    mcp::ToolContext ctx;
    Json a = Json::object();
    a["source"] = Json(source);
    a["dialect"] = Json(dialect);
    const auto out = registry.call("chart.check", a, ctx);
    *isError = !out || out->isError;
    return out ? out->structured : Json();
}

struct PlantRun {
    std::string base, dialect;
    Planted p;
    ChartCheck control, planted;
    Score s;
};

std::vector<PlantRun> plantedSet(const std::vector<std::pair<std::string, std::string>>& bases, Dialect d, std::uint64_t seed) {
    // bases: (name, text); copy i uses base i % bases.size(), kind i % 6, line by the seeded generator
    std::vector<PlantRun> out;
    std::uint64_t x = seed + (d == Dialect::Funk ? 1000 : 0);
    for (int i = 0; i < 10; ++i) {
        x = lcg(x);
        const auto& [name, text] = bases[static_cast<std::size_t>(i) % bases.size()];
        for (int tries = 0; tries < 6; ++tries) {
            const Kind kind = kKinds[(static_cast<std::size_t>(i) + static_cast<std::size_t>(tries)) % 6];
            auto p = plant(text, d, kind, x >> 17);
            if (!p) continue;
            PlantRun r;
            r.base = name;
            r.dialect = dialectName(d);
            r.p = *p;
            r.control = checkChart(text, d);
            r.planted = checkChart(p->text, d);
            r.s = score(r.control, r.planted, r.p);
            out.push_back(std::move(r));
            break;
        }
    }
    return out;
}

int caseCore(const fs::path& fix) {
    const std::string ind = slurp(fix / "industrial-035.mgchart"), funk = slurp(fix / "funk-002.mgchart");
    CK(!ind.empty() && !funk.empty());

    // Codes on every finding; fixtures read and expand
    for (const auto& [text, d] : {std::pair{ind, Dialect::Industrial}, std::pair{funk, Dialect::Funk}}) {
        const ChartCheck c = checkChart(text, d);
        CK(c.summary.finished && c.summary.patterns > 0 && c.summary.sections > 0 && !c.summary.lanesUsed.empty());
        CK(c.range == "unassessed");
        for (const auto& f : c.findings) {
            CK(f.code.rfind("chart.", 0) == 0);
            CK(f.code != "chart.read.other" && f.code != "chart.expand.other");  // every builder wording is classified
        }
        CK(c.accepted == (c.errors == 0));
        std::printf("chart_check_check: fixture %s errors %d warnings %d notes %d accepted %s\n", dialectName(d), c.errors, c.warnings,
                    c.notes, c.accepted ? "yes" : "no");
    }
    // One wording per area, checked directly
    {
        const ChartCheck c = checkChart("SONG \"T\"\nPAT d BASS\nG X... : Q9\nSECTION A bars=1\n1 d\nEND OF SONG\n", Dialect::Industrial);
        CK(!c.accepted && c.findings[0].code == "chart.syntax.note" && c.findings[0].span.line == 3 && c.findings[0].phase == Phase::Read);
        const ChartCheck k = checkChart("SONG \"T\"\nPAT d KIT\nN 1:1:C1,C#9:100\nSECTION A bars=1\n1 d\nEND OF SONG\n", Dialect::Industrial);
        CK(!k.accepted && k.findings.back().phase == Phase::Expand && k.findings.back().code.rfind("chart.expand.", 0) == 0);
        const ChartCheck t = checkChart("SONG \"T\"\n", Dialect::Funk);
        CK(!t.accepted && t.findings.back().code == "chart.syntax.truncated" && t.findings.back().songLevel);
        const ChartCheck u = checkChart("SONG \"T\"\nPAT a BASS\nG X... .... .... .... : C2\nPAT b BASS\nG X... .... .... .... : C2\nSECTION A bars=1\n1 a\nEND OF SONG\n",
                                        Dialect::Funk);
        bool unused = false;
        for (const auto& f : u.findings) unused = unused || (f.code == "chart.reference.unused_pattern" && f.phase == Phase::Expand && f.severity == Severity::Warning);
        CK(unused && u.accepted);
    }

    // Planted pairs: 10 per dialect from the fixed seed
    int located = 0, total = 0, unexplained = 0;
    for (const Dialect d : {Dialect::Industrial, Dialect::Funk}) {
        const auto runs = plantedSet({{d == Dialect::Funk ? "funk-002" : "industrial-035", d == Dialect::Funk ? funk : ind}}, d, kSeed);
        CK(runs.size() == 10);
        for (const auto& r : runs) {
            ++total;
            located += r.s.located;
            unexplained += r.s.newErrors - r.s.consequenceErrors;
            std::printf("chart_check_check: planted %s %s line %d located %s new %d consequences %d\n", r.dialect.c_str(), kindName(r.p.kind),
                        r.p.line, r.s.located ? "yes" : "no", r.s.newErrors, r.s.consequenceErrors);
            CK(r.s.located);
            CK(r.s.newErrors == r.s.consequenceErrors);
            CK(!r.planted.accepted);
        }
    }
    CK(total == 20 && located == 20 && unexplained == 0);
    // The controls are the committed fixtures: checking twice gives the same result
    CK(checkJson(checkChart(ind, Dialect::Industrial)).dump() == checkJson(checkChart(ind, Dialect::Industrial)).dump());

    // Documented funk variants raise no new error
    const auto variants = funkVariants(funk);
    CK(variants.size() == 3);
    const auto funkErrors = errorKeys(checkChart(funk, Dialect::Funk));
    for (const auto& [name, text] : variants) {
        CK(text != funk);
        const bool same = errorKeys(checkChart(text, Dialect::Funk)) == funkErrors;
        std::printf("chart_check_check: variant %s errors unchanged %s\n", name.c_str(), same ? "yes" : "no");
        CK(same);
    }
    // ... while industrial, which never had them, still refuses O in a drum grid
    {
        const ChartCheck c = checkChart("SONG \"T\"\nPAT k KIT\n" + dialectInfo(Dialect::Industrial).drums.front().first +
                                            " O... .... .... ....\nSECTION A bars=1\n1 k\nEND OF SONG\n",
                                        Dialect::Industrial);
        // MG-3620: the same refusal, now coded chart.dialect.funk_only with the portable form in the message
        CK(!c.accepted && c.findings[0].code == "chart.dialect.funk_only" && c.findings[0].severity == Severity::Error);
    }

    // Lane manifest hook (FR-004)
    {
        const ChartCheck plain = checkChart(funk, Dialect::Funk);
        LaneManifest wide;
        wide.version = "mg.lane-manifest/1";
        wide.kitRevision = "synthetic-wide";
        for (const auto& l : plain.summary.lanesUsed) wide.lanes.push_back({l, 0, 127, std::nullopt});
        CheckOptions o;
        o.lanes = &wide;
        const ChartCheck all = checkChart(funk, Dialect::Funk, o);
        CK(all.range == "assessed" && all.errors == plain.errors && all.kitRevision == "synthetic-wide");
        CK(checkJson(all)["lane_manifest"]["kit_revision"].asString() == "synthetic-wide");
        LaneManifest narrow;
        narrow.version = "mg.lane-manifest/1";
        narrow.kitRevision = "synthetic-narrow";
        narrow.lanes.push_back({"BASS", 60, 72, std::nullopt});  // the bass plays below C4: proven violations
        narrow.lanes.push_back({"CLAV", std::nullopt, std::nullopt, std::vector<std::string>{"main"}});
        o.lanes = &narrow;
        const ChartCheck some = checkChart(funk, Dialect::Funk, o);
        int range = 0, located2 = 0;
        for (const auto& f : some.findings)
            if (f.code == "chart.lane.out_of_range") {
                ++range;
                located2 += f.span.line > 0;
                CK(f.phase == Phase::Check && f.severity == Severity::Error);
            }
        CK(range > 0 && located2 > 0 && some.range == "partial" && !some.accepted);
        // an articulation list that holds every voice the clav uses raises nothing; unknown fields stay unknown
        for (const auto& f : some.findings) CK(f.code != "chart.lane.articulation");
        LaneManifest muteOnly;
        muteOnly.lanes.push_back({"GTL", std::nullopt, std::nullopt, std::vector<std::string>{"mute"}});
        o.lanes = &muteOnly;
        const ChartCheck arts = checkChart(ind, Dialect::Industrial, o);
        int art = 0;
        for (const auto& f : arts.findings) art += f.code == "chart.lane.articulation";
        CK(art > 0 && arts.range == "unassessed");
    }

    // MG-3591 wiring: lane references by id:<n> (findLane on the chart's score), unresolved references, a DAW lane layout
    {
        auto built = compileChart(funk, Dialect::Funk);
        CK(built.ok());
        const Composition score = toComposition(built.value().song, built.value().doc);
        const LaneInfo* bass = dialectInfo(Dialect::Funk).lane("BASS");
        CK(bass);
        std::string bassId;
        for (const auto& t : score.tracks)
            if (t.name == bass->trackName) bassId = "id:" + std::to_string(t.id);
        CK(!bassId.empty());
        Json mj = Json::object();
        mj["kit_revision"] = "synthetic-ids";
        Json lanes = Json::array();
        Json one = Json::object();
        one["lane"] = bassId;
        one["low"] = 60;
        one["high"] = 72;
        lanes.push(one);
        Json bad = Json::object();
        bad["lane"] = "no such lane";
        lanes.push(bad);
        mj["lanes"] = lanes;
        auto m = laneManifestFromJson(mj);
        CK(m.ok());
        CheckOptions o;
        o.lanes = &m.value();
        const ChartCheck c = checkChart(funk, Dialect::Funk, o);
        int range = 0, unresolved = 0;
        for (const auto& f : c.findings) {
            range += f.code == "chart.lane.out_of_range";
            unresolved += f.code == "chart.lane.unresolved" && f.severity == Severity::Warning;
        }
        CK(range > 0 && unresolved == 1 && c.range == "partial");
        // the MCP surface takes the same lanes and gives the same result
        static const mcp::ToolRegistry registry = mcp::builtinRegistry();
        mcp::ToolContext ctx;
        Json a = Json::object();
        a["source"] = Json(funk);
        a["dialect"] = Json("funk");
        a["kit_revision"] = Json("synthetic-ids");
        a["lanes"] = lanes;
        const auto viaMcp = registry.call("chart.check", a, ctx);
        CK(viaMcp && !viaMcp->isError && viaMcp->structured.dump() == checkJson(c).dump());
        Json low = Json::object();
        low["lane"] = "BASS";
        low["low"] = 80;
        low["high"] = 70;
        Json badLanes = Json::array();
        badLanes.push(low);
        mj["lanes"] = badLanes;
        CK(!laneManifestFromJson(mj).ok());

        exporter::LaneLayout layout;
        layout.name = "synthetic-layout";
        layout.title = "Synthetic";
        exporter::Lane l;
        l.number = 1;
        l.name = "Bass";
        l.words = {"bass"};
        l.range = std::pair<int, int>{60, 72};
        layout.lanes.push_back(l);
        CheckOptions lo;
        lo.layout = &layout;
        const ChartCheck viaLayout = checkChart(funk, Dialect::Funk, lo);
        int layoutRange = 0;
        for (const auto& f : viaLayout.findings) layoutRange += f.code == "chart.lane.out_of_range";
        std::printf("chart_check_check: layout range findings %d, range %s, kit %s\n", layoutRange, viaLayout.range.c_str(), viaLayout.kitRevision.c_str());
        CK(layoutRange > 0 && viaLayout.kitRevision == "synthetic-layout");

        // M1: a lane with one bound is checked on that side only and keeps the range partial, even when every other used
        // lane has both bounds
        Json halfLanes = Json::array();
        for (const auto& bl : built.value().song.lanes) {
            if (bl.notes.empty()) continue;
            Json e = Json::object();
            e["lane"] = bl.info.code;
            if (bl.info.code == "BASS") {
                e["low"] = 60;
            } else {
                e["low"] = 0;
                e["high"] = 127;
            }
            halfLanes.push(e);
        }
        Json hm = Json::object();
        hm["kit_revision"] = "synthetic-half";
        hm["version"] = "synthetic-manifest/2";
        hm["lanes"] = halfLanes;
        auto half = laneManifestFromJson(hm);
        CK(half.ok());
        CheckOptions ho;
        ho.lanes = &half.value();
        const ChartCheck hc = checkChart(funk, Dialect::Funk, ho);
        int below = 0, above = 0;
        for (const auto& f : hc.findings)
            if (f.code == "chart.lane.out_of_range") {
                below += f.message.find("below its lowest") != std::string::npos;
                above += f.message.find("above its highest") != std::string::npos;
            }
        CK(below > 0 && above == 0 && hc.range == "partial");
        Json both = halfLanes;  // with the second bound the same lanes are fully assessed
        Json full = Json::array();
        for (const auto& e : both.asArray()) {
            Json f = e;
            if (!f.contains("high")) f["high"] = 127;
            full.push(f);
        }
        hm["lanes"] = full;
        auto fullM = laneManifestFromJson(hm);
        CK(fullM.ok());
        CheckOptions fo;
        fo.lanes = &fullM.value();
        CK(checkChart(funk, Dialect::Funk, fo).range == "assessed");
        // L2: MCP takes the manifest version too, so the same manifest gives the same output as studio
        Json ha = Json::object();
        ha["source"] = Json(funk);
        ha["dialect"] = Json("funk");
        ha["kit_revision"] = Json("synthetic-half");
        ha["version"] = Json("synthetic-manifest/2");
        ha["lanes"] = halfLanes;
        const auto halfMcp = registry.call("chart.check", ha, ctx);
        CK(halfMcp && !halfMcp->isError && halfMcp->structured.dump() == checkJson(hc).dump());
        CK(checkJson(hc)["lane_manifest"]["version"].asString() == "synthetic-manifest/2");

        // L3: a manifest entry naming only articulations keeps the layout's range for that lane
        Json artsOnly = Json::object();
        artsOnly["kit_revision"] = "synthetic-arts";
        Json al = Json::array();
        Json ae = Json::object();
        ae["lane"] = "BASS";
        Json arts = Json::array();
        for (const char* v : {"main", "mute", "open", "large", "small", "far"}) arts.push(Json(v));
        ae["articulations"] = arts;
        al.push(ae);
        artsOnly["lanes"] = al;
        auto am = laneManifestFromJson(artsOnly);
        CK(am.ok());
        CheckOptions bothO;
        bothO.layout = &layout;
        bothO.lanes = &am.value();
        int keptRange = 0;
        for (const auto& f : checkChart(funk, Dialect::Funk, bothO).findings) keptRange += f.code == "chart.lane.out_of_range";
        CK(keptRange == layoutRange);
        std::printf("chart_check_check: one-bound lane below %d above %d range %s; layout range kept %d\n", below, above,
                    hc.range.c_str(), keptRange);
    }

    // Corpus check table on a temporary manifest of the two fixtures
    {
        const auto tmp = fs::temp_directory_path() / ("mg-chart-check-" + sha256Hex(fix.string()).substr(0, 12));
        std::error_code ec;
        fs::remove_all(tmp, ec);
        fs::create_directories(tmp, ec);
        auto put = [](const fs::path& p, const std::string& b) {
            std::ofstream f(p, std::ios::binary);
            f << b;
        };
        put(tmp / "ind.txt", ind);
        put(tmp / "ind-raw.txt", ind.substr(0, ind.size() / 2));
        put(tmp / "funk.txt", funk);
        std::vector<CorpusManifestRow> rows(3);
        rows[0].row.id = "industrial-007";
        rows[0].row.dialect = "industrial";
        rows[0].row.rawReply = pathToUtf8(tmp / "ind-raw.txt");
        rows[0].row.effectiveSource = pathToUtf8(tmp / "ind.txt");
        rows[0].rawFrom = "replies";
        rows[1].row.id = "industrial-035";
        rows[1].row.dialect = "industrial";
        rows[1].row.rawReply = rows[1].row.effectiveSource = pathToUtf8(tmp / "ind.txt");
        rows[1].rawFrom = "source";
        rows[2].row.id = "funk-002";
        rows[2].row.dialect = "funk";
        rows[2].row.rawReply = pathToUtf8(tmp / "missing.txt");
        rows[2].row.effectiveSource = pathToUtf8(tmp / "funk.txt");
        rows[2].rawFrom = "replies";
        const auto run = runCheckCorpus(rows);
        CK(run.rows.size() == 3);
        CK(run.rows[0].group == "industrial-001-014" && run.rows[1].group == "industrial-015-200" && run.rows[2].group == "funk");
        CK(run.rows[0].raw.state == "checked" && !run.rows[0].raw.accepted && !run.rows[0].rawEqualsSource);
        CK(run.rows[1].rawEqualsSource && run.rows[2].raw.state == "missing" && run.rows[2].source.state == "checked");
        CK(run.totals.at("all").songs == 3 && run.totals.at("industrial").songs == 2 && run.totals.at("raw_from=source").songs == 1 &&
           run.totals.at("industrial-001-014").songs == 1 && run.totals.at("funk").rawChecked == 0);
        const std::string table = checkCorpusTableText(run);
        CK(table.rfind("id\tdialect\tgroup\traw_from\trules\traw_equals_source\traw_accepted", 0) == 0);
        CK(table.find("\tmissing\t") != std::string::npos && table.find(kCheckRules) != std::string::npos);
        CK(checkCorpusTotalsJson(run)["all"]["songs"].asInt() == 3);
        fs::remove_all(tmp, ec);
    }
    std::printf("chart_check_check: planted located %d/%d, unexplained new errors %d\n", located, total, unexplained);
    std::printf("chart_check_check core: OK\n");
    return 0;
}

int caseMcp(const fs::path& fix) {
    const std::string ind = slurp(fix / "industrial-035.mgchart"), funk = slurp(fix / "funk-002.mgchart");
    int compared = 0;
    for (const Dialect d : {Dialect::Industrial, Dialect::Funk}) {
        const std::string& text = d == Dialect::Funk ? funk : ind;
        std::vector<std::string> texts = {text};
        for (const auto& r : plantedSet({{"base", text}}, d, kSeed)) texts.push_back(r.p.text);
        for (const auto& t : texts) {
            bool err = true;
            const Json viaMcp = callTool(t, dialectName(d), &err);
            CK(!err);
            CK(viaMcp.dump() == checkJson(checkChart(t, d)).dump());
            ++compared;
        }
    }
    {  // the input schema fits the providers' strict subset, so a role can bind it later (Codex 17:18 EST)
        const mcp::ToolRegistry reg = mcp::builtinRegistry();
        const mcp::ToolSpec* spec = reg.find("chart.check");
        CK(spec && spec->sideEffect == mcp::SideEffect::ReadOnly);
        // as a role would bind it: the strict projection with both optional lane inputs (mcp/role_tools.h)
        const auto projected = mcp::strictProjection(spec->inputSchema, {"kit_revision", "lanes", "version"});
        CK(projected.ok());
        const auto rep = ai::checkProviderSchema(projected.value());
        for (const auto& pr : rep.problems) std::printf("chart_check_check: provider schema %s\n", pr.c_str());
        CK(rep.ok);
    }
    bool err = false;
    callTool(funk, "jazz", &err);
    CK(err);  // the input schema's enum refuses another dialect
    callTool("", "funk", &err);
    CK(err);  // and an empty source
    {  // MG-3726 FR-004: a note of length 0 reaches the reader of the check as a warning, not as an error
        const std::string head = "CHART 3\nSONG \"t\"\nTEMPO 100\nMETRE 4/4\nSWING 50\nKEY C D E F G A B\nPAT b BASS\nN 3:2:G1:90 9:2:A1:90\n"
                                 "SECTION \"A\" bars=1\n1 b\nTAKE KICK 0 120 36 100 480 ";
        const Json zero = callTool(head + "0 36 100\nEND OF SONG\n", "funk", &err);
        CK(!err && zero.dump().find("chart.write.zero_length_note") != std::string::npos);
        const Json clean = callTool(head + "120 36 100\nEND OF SONG\n", "funk", &err);
        CK(!err && clean.dump().find("chart.write.zero_length_note") == std::string::npos);
        CK(zero["accepted"].dump() == clean["accepted"].dump());
    }
    std::printf("chart_check_check: mcp equals the core result on %d charts\n", compared);
    std::printf("chart_check_check mcp: OK\n");
    return 0;
}

// Local free run over the delivered corpus (not a registered test).
int caseCorpus(const fs::path& outDir, const std::vector<std::string>& manifests) {
    std::vector<CorpusManifestRow> rows;
    for (const auto& m : manifests) {
        auto part = readCorpusManifest(m);
        CK(part.ok());
        for (auto& r : part.value()) rows.push_back(std::move(r));
    }
    for (const auto& r : rows)
        for (const auto& p : {r.row.rawReply, r.row.effectiveSource}) {
            std::string low = p;
            for (auto& c : low) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            CK(low.find("holdout") == std::string::npos);
        }
    std::error_code ec;
    fs::create_directories(outDir, ec);
    std::ofstream out(outDir / "planted.tsv", std::ios::binary);
    out << "seed\tdialect\tsong\tkind\tline\texpected_code\tlocated\tnew_errors\tconsequence_errors\tcontrol_errors\tvariant\n";
    int located = 0, total = 0, unexplained = 0, controlsWithErrors = 0;
    int variantRuns = 0, variantAlarms = 0;
    for (const Dialect d : {Dialect::Industrial, Dialect::Funk}) {
        std::vector<const CorpusManifestRow*> pool;
        for (const auto& r : rows)
            if (r.row.dialect == dialectName(d)) pool.push_back(&r);
        CK(pool.size() >= 10);
        // 10 songs by the fixed seed (a seeded partial shuffle), frozen before the run
        std::uint64_t x = kSeed + (d == Dialect::Funk ? 7 : 0);
        for (std::size_t i = 0; i < 10; ++i) {
            x = lcg(x);
            std::swap(pool[i], pool[i + static_cast<std::size_t>((x >> 17) % (pool.size() - i))]);
        }
        for (std::size_t i = 0; i < 10; ++i) {
            const std::string text = slurp(pathFromUtf8(pool[i]->row.effectiveSource));
            const auto runs = plantedSet({{pool[i]->row.id, text}}, d, kSeed + i);
            if (runs.empty()) continue;
            const auto& r = runs[i % runs.size()];  // one fault per copy, kinds spread over the ten songs
            ++total;
            located += r.s.located;
            unexplained += r.s.newErrors - r.s.consequenceErrors;
            controlsWithErrors += r.control.errors > 0;
            out << kSeed << "\t" << r.dialect << "\t" << pool[i]->row.id << "\t" << kindName(r.p.kind) << "\t" << r.p.line << "\t"
                << expectedCode(r.p.kind) << "\t" << (r.s.located ? "yes" : "no") << "\t" << r.s.newErrors << "\t" << r.s.consequenceErrors
                << "\t" << r.control.errors << "\t\n";
            if (d == Dialect::Funk) {
                const auto base = errorKeys(r.control);
                for (const auto& [name, vt] : funkVariants(text)) {
                    ++variantRuns;
                    const bool alarm = errorKeys(checkChart(vt, d)) != base;
                    variantAlarms += alarm;
                    out << kSeed << "\tfunk\t" << pool[i]->row.id << "\tvariant\t\t\t\t\t\t" << r.control.errors << "\t" << name
                        << (alarm ? ":alarm" : ":clean") << "\n";
                }
            }
        }
    }
    std::ofstream sum(outDir / "planted-summary.txt", std::ios::binary);
    sum << "rules " << kCheckRules << " timing " << kTimingRules << " seed " << kSeed << "\n"
        << "located " << located << "/" << total << "\n"
        << "new errors beyond the planted fault and its documented consequences: " << unexplained << "\n"
        << "controls with errors of their own: " << controlsWithErrors << "/" << total << "\n"
        << "variant runs " << variantRuns << ", variant false alarms " << variantAlarms << "\n";
    std::printf("chart_check_check corpus: located %d/%d unexplained %d variants %d alarms %d\n", located, total, unexplained, variantRuns,
                variantAlarms);
    return 0;
}

// The counted free run (research's frozen plan, mg3593-free-slice-plan.md on research/paper 3239d5e76): the songs and
// fault kinds come from a list file (dialect, song, kind per tab-separated row; '#' lines are comments), never from a
// draw here. The line inside each chart is picked by the seeded generator from --seed and the row index, and written to
// planted.tsv. A row with no candidate line for its kind is reported as not located (no other kind is substituted).
int caseListed(const fs::path& outDir, const std::string& listPath, std::uint64_t seed, const std::vector<std::string>& manifests) {
    std::map<std::string, const CorpusManifestRow*> byId;
    std::vector<CorpusManifestRow> rows;
    for (const auto& m : manifests) {
        auto part = readCorpusManifest(m);
        CK(part.ok());
        for (auto& r : part.value()) rows.push_back(std::move(r));
    }
    for (const auto& r : rows) {
        for (const auto& p : {r.row.rawReply, r.row.effectiveSource}) {
            std::string low = p;
            for (auto& c : low) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            CK(low.find("holdout") == std::string::npos);
        }
        byId[r.row.id] = &r;
    }
    struct Item {
        std::string dialect, song;
        Kind kind{};
    };
    std::vector<Item> items;
    for (const auto& raw : linesOf(slurp(pathFromUtf8(listPath)))) {
        const std::string l = trimmed(raw);
        if (l.empty() || l[0] == '#') continue;
        const auto w = words(l);
        CK(w.size() == 3);
        Item it{w[0], w[1], Kind::SyntaxNote};
        bool known = false;
        for (Kind k : kKinds)
            if (w[2] == kindName(k)) it.kind = k, known = true;
        CK(known && dialectFromName(w[0]) && byId.count(w[1]));
        items.push_back(it);
    }
    std::error_code ec;
    fs::create_directories(outDir, ec);
    std::ofstream out(outDir / "planted.tsv", std::ios::binary);
    out << "row\tdialect\tsong\tkind\tline\texpected_code\tlocated\tnew_errors\tconsequence_errors\tcontrol_errors\n";
    std::ofstream var(outDir / "variants.tsv", std::ios::binary);
    var << "song\tvariant\tcontrol_errors\tvariant_errors\tfalse_alarm\n";
    std::map<std::string, int> located, copies;
    int newErr = 0, consequence = 0, controlsClean = 0, variantRuns = 0, variantAlarms = 0;
    std::vector<std::string> controlsWithErrors;
    for (std::size_t i = 0; i < items.size(); ++i) {
        const auto& it = items[i];
        const Dialect d = *dialectFromName(it.dialect);
        const std::string text = slurp(pathFromUtf8(byId.at(it.song)->row.effectiveSource));
        CK(!text.empty());
        const ChartCheck control = checkChart(text, d);
        const std::uint64_t pick = lcg(seed + i) >> 17;
        const auto p = plant(text, d, it.kind, pick);
        ++copies[it.dialect];
        if (!p) {
            out << i + 1 << "\t" << it.dialect << "\t" << it.song << "\t" << kindName(it.kind) << "\t\t" << expectedCode(it.kind)
                << "\tno_candidate\t\t\t" << control.errors << "\n";
            continue;
        }
        const ChartCheck planted = checkChart(p->text, d);
        const Score s = score(control, planted, *p);
        located[it.dialect] += s.located;
        if (control.errors > 0) {
            controlsWithErrors.push_back(it.song);
        } else {
            ++controlsClean;
            newErr += s.newErrors - s.consequenceErrors;
            consequence += s.consequenceErrors;
        }
        out << i + 1 << "\t" << it.dialect << "\t" << it.song << "\t" << kindName(it.kind) << "\t" << p->line << "\t" << expectedCode(it.kind)
            << "\t" << (s.located ? "yes" : "no") << "\t" << s.newErrors - s.consequenceErrors << "\t" << s.consequenceErrors << "\t"
            << control.errors << "\n";
        if (d == Dialect::Funk) {
            const auto base = errorKeys(control);
            for (const auto& [name, vt] : funkVariants(text)) {
                ++variantRuns;
                const auto ve = checkChart(vt, d);
                const bool alarm = errorKeys(ve) != base;
                variantAlarms += alarm;
                var << it.song << "\t" << name << "\t" << control.errors << "\t" << ve.errors << "\t" << (alarm ? "yes" : "no") << "\n";
            }
        }
    }
    std::string cwe;
    for (const auto& c : controlsWithErrors) cwe += (cwe.empty() ? "" : ", ") + c;
    std::ofstream sum(outDir / "summary.txt", std::ios::binary);
    sum << "rules " << kCheckRules << " timing " << kTimingRules << " line seed " << seed << " list " << listPath << "\n"
        << "1. located: industrial " << located["industrial"] << "/" << copies["industrial"] << ", funk " << located["funk"] << "/"
        << copies["funk"] << ", total " << located["industrial"] + located["funk"] << "/" << copies["industrial"] + copies["funk"] << "\n"
        << "2. new errors (other lines, consequences apart) on copies with clean controls (" << controlsClean << "): " << newErr
        << "; consequence errors: " << consequence << "\n"
        << "3. controls with errors of their own (" << controlsWithErrors.size() << "): " << (cwe.empty() ? "none" : cwe) << "\n"
        << "4. funk variant copies " << variantRuns << ", false alarms " << variantAlarms << "\n";
    std::printf("chart_check_check listed: located %d/%zu new %d consequences %d controls-with-errors %zu variants %d alarms %d\n",
                located["industrial"] + located["funk"], items.size(), newErr, consequence, controlsWithErrors.size(), variantRuns,
                variantAlarms);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(chart_check_check, int argc, char** argv) {
    if (argc < 3) {
        std::printf("chart_check_check: FAIL usage: chart_check_check core|mcp <fixture-dir> | corpus <out-dir> <manifest>...\n");
        return 1;
    }
    const std::string c = argv[1];
    if (c == "core") return caseCore(pathFromUtf8(argv[2]));
    if (c == "mcp") return caseMcp(pathFromUtf8(argv[2]));
    if (c == "listed" && argc >= 6) {  // listed <out-dir> <list.tsv> <line-seed> <manifest>...
        std::vector<std::string> m;
        for (int i = 5; i < argc; ++i) m.push_back(argv[i]);
        return caseListed(pathFromUtf8(argv[2]), argv[3], std::stoull(argv[4]), m);
    }
    if (c == "corpus") {
        std::vector<std::string> m;
        for (int i = 3; i < argc; ++i) m.push_back(argv[i]);
        return caseCorpus(pathFromUtf8(argv[2]), m);
    }
    std::printf("chart_check_check: FAIL unknown case %s\n", c.c_str());
    return 1;
}
