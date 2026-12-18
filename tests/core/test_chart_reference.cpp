// MG-3682: the MGChart format reference (docs/mgl/chart.md) and the product agree.
// 1. Every directive id of the MG-3674 catalogue has exactly one entry, and the reference has no entry the catalogue
//    lacks; failures name the id (missing / duplicate / unknown).
// 2. Each entry has its seven fields in order, and its Syntax line names the catalogue form's leading word.
// 3. Three planted references (written into the scratch folder) are refused, each naming its id.
// 4. The labelled examples equal this test's copies and build with the stated facts.
// Arguments: <path of docs/mgl/chart.md> <scratch folder>. Qt-free (mg_core only), no network.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/mgl/nollm.h"

using namespace mg;

namespace {

int gFailures = 0;
void fail(const std::string& what) {
    std::fprintf(stderr, "chart_reference_check: FAIL %s\n", what.c_str());
    ++gFailures;
}

std::string readText(const std::filesystem::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    std::string s = ss.str(), out;
    for (char c : s)
        if (c != '\r') out += c;
    return out;
}

std::vector<std::string> lines(const std::string& s) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : s) {
        if (c == '\n') {
            out.push_back(cur);
            cur.clear();
        } else {
            cur += c;
        }
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

bool startsWith(const std::string& s, const std::string& p) { return s.rfind(p, 0) == 0; }

// "### `id`" with id made of lower-case letters, digits, '_' and '.' (layout contract rule 1); "" otherwise.
std::string entryId(const std::string& line) {
    if (!startsWith(line, "### `") || line.size() < 7 || line.back() != '`') return "";
    const std::string id = line.substr(5, line.size() - 6);
    if (id.empty() || id.find('.') == std::string::npos) return "";
    for (char c : id)
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '.')) return "";
    return id;
}

struct Example {
    std::string dialect, text;
};

struct Reference {
    std::vector<std::string> ids;                 // entry ids in document order (repeats kept)
    std::map<std::string, std::string> bodies;    // first entry of each id
    std::map<std::string, Example> examples;
};

Reference parse(const std::string& text) {
    Reference r;
    const auto ls = lines(text);
    std::string current;  // id of the open entry
    bool fenced = false;
    std::string exampleName, lastLine;
    Example ex;
    for (const auto& l : ls) {
        if (startsWith(l, "```")) {
            if (!fenced) {
                fenced = true;
                const std::string info = l.substr(3);
                exampleName = startsWith(info, "chart example ") ? info.substr(14) : "";
                ex = Example{startsWith(lastLine, "Dialect: ") ? lastLine.substr(9) : "", ""};
            } else {
                fenced = false;
                if (!exampleName.empty()) r.examples[exampleName] = ex;
                exampleName.clear();
            }
            if (!current.empty()) r.bodies[current] += l + "\n";
            continue;
        }
        if (fenced) {
            if (!exampleName.empty()) ex.text += l + "\n";
            if (!current.empty()) r.bodies[current] += l + "\n";
            continue;
        }
        if (!l.empty()) lastLine = l;
        if (startsWith(l, "#")) {
            current.clear();
            const std::string id = entryId(l);
            if (!id.empty()) {
                const bool seen = std::find(r.ids.begin(), r.ids.end(), id) != r.ids.end();
                r.ids.push_back(id);
                if (!seen) {
                    current = id;
                    r.bodies[id] = "";
                }
            }
            continue;
        }
        if (!current.empty()) r.bodies[current] += l + "\n";
    }
    return r;
}

const std::set<std::string> kExempt = {"pattern.drum_row", "section.use",    "section.use_flag", "section.use_options",
                                       "section.mute",     "section.derive", "other.unknown"};
const char* kFields[] = {"**Syntax**", "**Where**", "**Accepted**", "**Units and ranges**", "**Effect**", "**Precedence**", "**Refusals**"};

// The agreement of one reference text with the catalogue: one message per problem, empty when they agree.
std::vector<std::string> agreement(const Reference& r) {
    std::vector<std::string> out;
    std::map<std::string, std::string> leading;  // id -> leading word of its first catalogue form
    for (const auto& t : chart::nollm::catalogue())
        if (!leading.count(t.id)) leading[t.id] = t.form.substr(0, t.form.find(' '));
    std::map<std::string, int> count;
    for (const auto& id : r.ids) ++count[id];
    for (const auto& [id, word] : leading)
        if (!count.count(id)) out.push_back("missing " + id);
    for (const auto& [id, n] : count) {
        if (n > 1) out.push_back("duplicate " + id);
        if (!leading.count(id)) out.push_back("unknown " + id);
    }
    for (const auto& [id, word] : leading) {
        auto it = r.bodies.find(id);
        if (it == r.bodies.end()) continue;
        const std::string& body = it->second;
        std::size_t at = 0;
        for (const char* f : kFields) {
            const auto p = body.find(f, at);
            if (p == std::string::npos) {
                out.push_back("entry " + id + " lacks " + f);
                break;
            }
            at = p;
        }
        if (kExempt.count(id)) continue;
        std::string syntax;
        for (const auto& l : lines(body))
            if (l.find("**Syntax**") != std::string::npos) syntax = l;
        if (syntax.find("`" + word + " ") == std::string::npos) out.push_back("entry " + id + " lacks " + word);
    }
    return out;
}

bool has(const std::vector<std::string>& v, const std::string& s) { return std::find(v.begin(), v.end(), s) != v.end(); }

// Planted references: a copy of the reference with one change, written to the scratch folder and read back.
void planted(const std::string& text, const std::filesystem::path& dir, const std::string& name, const std::string& edited,
             const std::string& expect) {
    if (edited == text) {
        fail("planted " + name + " made no change");
        return;
    }
    const auto path = dir / ("planted-" + name + ".md");
    {
        std::ofstream o(path, std::ios::binary);
        o << edited;
    }
    const auto got = agreement(parse(readText(path)));
    if (!has(got, expect)) fail("planted " + name + " not refused with '" + expect + "'");
    else std::printf("chart_reference_check: planted %s refused: %s\n", name.c_str(), expect.c_str());
}

std::string replaceOnce(std::string s, const std::string& a, const std::string& b) {
    const auto p = s.find(a);
    if (p != std::string::npos) s.replace(p, a.size(), b);
    return s;
}

// ---- the labelled examples: this test's copies and their facts ----
const std::map<std::string, Example>& copies() {
    static const std::map<std::string, Example> m = {
        {"swing_precedence", {"funk", R"(SONG "Swing order"
SWING 60
PAT a KICK
kick xx..............
PAT b KICK swing=66
kick xx..............
SECTION "one" bars=1
SWING 54
1 a
SECTION "two" bars=1
1 a
SECTION "three" bars=1
1 b
END OF SONG
)"}},
        {"take_over_kit", {"funk", R"(SONG "Take over kit"
PAT d KIT
kick X...X...X...X...
snare ....X.......X...
SECTION "one" bars=1
1 d
TAKE KICK 0 240 36 100 960 240 36 90
END OF SONG
)"}},
        {"tempo_twice", {"industrial", R"(SONG "Tempo twice"
TEMPO 100
PAT b BASS
N 1:4:E1:100
SECTION "one" bars=2
1-2 b
TEMPO 2 90
TEMPO 2 140
END OF SONG
)"}},
        {"unknown_outside", {"industrial", R"(SONG "Unknown word"
WOBBLE 1
PAT b BASS
N 1:4:E1:100
SECTION "one" bars=1
1 b
END OF SONG
)"}},
        {"unknown_pattern", {"industrial", R"(SONG "Unknown word in patterns"
PAT b BASS
N 1:4:E1:100
WOBBLE 1
PAT d KIT
kick X...............
WOBBLE 1
SECTION "one" bars=1
1 b
1 d
END OF SONG
)"}},
        {"unknown_section", {"funk", R"(SONG "Unknown word in a section"
PAT b BASS
N 1:4:E1:100
SECTION "one" bars=1
1 b
WOBBLE 1
END OF SONG
)"}},
    };
    return m;
}

chart::Dialect dialectOf(const std::string& d) { return d == "funk" ? chart::Dialect::Funk : chart::Dialect::Industrial; }

const chart::BuiltLane* laneOf(const chart::BuiltSong& s, const std::string& code) {
    for (const auto& l : s.lanes)
        if (l.info.code == code) return &l;
    return nullptr;
}

bool finding(const chart::ChartCheck& c, int line, const std::string& code) {
    for (const auto& f : c.findings)
        if (!f.songLevel && f.span.line == line && f.code == code && f.severity == chart::Severity::Error) return true;
    return false;
}

void exampleFacts(const std::string& name, const Example& e) {
    const auto d = dialectOf(e.dialect);
    const auto check = chart::checkChart(e.text, d);
    if (startsWith(name, "unknown_")) {
        if (check.accepted) fail("example " + name + " was accepted");
        if (name == "unknown_outside" && !finding(check, 2, "chart.syntax.outside")) fail("example unknown_outside: no chart.syntax.outside at line 2");
        if (name == "unknown_pattern" && !finding(check, 4, "chart.syntax.unknown_word")) fail("example unknown_pattern: no chart.syntax.unknown_word at line 4");
        if (name == "unknown_pattern" && !finding(check, 7, "chart.instrument.unknown_drum")) fail("example unknown_pattern: no chart.instrument.unknown_drum at line 7");
        if (name == "unknown_section" && !finding(check, 6, "chart.syntax.place")) fail("example unknown_section: no chart.syntax.place at line 6");
        return;
    }
    if (!check.accepted) {
        fail("example " + name + " was not accepted: " + chart::firstErrorText(check));
        return;
    }
    const auto built = chart::compileChart(e.text, d);
    if (!built.ok()) {
        fail("example " + name + " did not build");
        return;
    }
    const auto& song = built.value().song;
    if (name == "swing_precedence") {
        const auto* kick = laneOf(song, "KICK");
        std::vector<int> starts;
        for (const auto& n : kick->notes) starts.push_back(n.start);
        std::sort(starts.begin(), starts.end());
        if (starts != std::vector<int>{0, 129, 1920, 2064, 3840, 3998}) fail("example swing_precedence: kick starts differ");
    } else if (name == "take_over_kit") {
        const auto* kick = laneOf(song, "KICK");
        std::vector<std::vector<int>> notes;
        for (const auto& n : kick->notes) notes.push_back({n.start, n.length, n.pitch, n.vel});
        std::sort(notes.begin(), notes.end());
        if (notes != std::vector<std::vector<int>>{{0, 240, 36, 100}, {960, 240, 36, 90}}) fail("example take_over_kit: KICK is not the TAKE");
        if (laneOf(song, "SNARE")->notes.size() != 2) fail("example take_over_kit: SNARE lost its hits");
    } else if (name == "tempo_twice") {
        std::vector<std::pair<int, int>> tempos;
        for (const auto& m : song.meta)
            if (m.kind == 0x51 && m.data.size() == 3) tempos.emplace_back(m.tick, (m.data[0] << 16) | (m.data[1] << 8) | m.data[2]);
        if (tempos != std::vector<std::pair<int, int>>{{0, 600000}, {1920, 666666}, {1920, 428571}}) fail("example tempo_twice: tempo events differ");
    }
}

}  // namespace

MG_TEST_MAIN_ARGS(chart_reference_check, int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: chart_reference_check <docs/mgl/chart.md> <scratch folder>\n");
        return 2;
    }
    const std::filesystem::path doc = argv[1], scratch = argv[2];
    const std::string text = readText(doc);
    if (text.empty()) {
        fail("cannot read " + doc.string());
        return 1;
    }
    std::error_code ec;
    std::filesystem::create_directories(scratch, ec);

    // 1-2: agreement with the catalogue
    const Reference ref = parse(text);
    const auto problems = agreement(ref);
    for (const auto& p : problems) fail(p);
    std::set<std::string> unique(ref.ids.begin(), ref.ids.end());
    std::set<std::string> catalogue;
    for (const auto& t : chart::nollm::catalogue()) catalogue.insert(t.id);
    if (problems.empty()) std::printf("chart_reference_check: ids %zu agree\n", unique.size());
    if (catalogue.size() != 50) fail("the catalogue has " + std::to_string(catalogue.size()) + " ids, the reference was written for 50");

    // 3: planted references
    planted(text, scratch, "missing", replaceOnce(text, "### `take.empty`\n", "### take empty\n"), "missing take.empty");
    {
        const auto at = text.find("### `pattern.bend`\n");
        const auto end = text.find("\n### ", at + 1);
        const std::string entry = at == std::string::npos ? "" : text.substr(at, end - at + 1);
        planted(text, scratch, "duplicate", text + "\n" + entry, "duplicate pattern.bend");
    }
    planted(text, scratch, "unknown",
            text + "\n### `pattern.wobble`\n\n- **Syntax**: `WOBBLE 1`\n- **Where**: a pattern.\n- **Accepted**: never.\n"
                   "- **Units and ranges**: none.\n- **Effect**: none.\n- **Precedence**: none.\n- **Refusals**: none.\n",
            "unknown pattern.wobble");

    // 4: examples
    for (const auto& [name, mine] : copies()) {
        const auto it = ref.examples.find(name);
        if (it == ref.examples.end()) {
            fail("example " + name + " not found");
            continue;
        }
        if (it->second.text != mine.text) fail("example " + name + " text differs from the test's copy");
        if (it->second.dialect != mine.dialect) fail("example " + name + " dialect differs");
        exampleFacts(name, mine);
    }
    for (const auto& [name, e] : ref.examples)
        if (!copies().count(name)) fail("example " + name + " is not known to the test");

    if (gFailures) return 1;
    std::printf("chart_reference_check: OK\n");
    return 0;
}
