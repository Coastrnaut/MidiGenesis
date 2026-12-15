// MG-3594 (design v2 F5): chart format preview, diff only. Cases:
//   core   - the five rules at their known lines and spans (SC-003), the bracketed-chord proposal (SC-004), a planted
//            failing rewrite demoted to expansion_changed (US2-2), a canonical control with no change, CRLF and comment
//            lines, F1-blocking, empty, note-free and invalid UTF-8 text, both committed fixtures, idempotence (SC-002)
//            and the input bytes and SHA-256 unchanged after every call (FR-002).
//   mcp    - chart.format_preview returns exactly chart::toJson (inline text and the song workspace project id); bad
//            input is a typed error.
//   cli    - `studio chart format` (in process) gives the core and MCP object byte for byte on the five rule fixtures and
//            both committed fixtures (SC-005); usage and missing-file codes.
//   corpus - development run (not registered, not counted): chart_format_check corpus <out-dir> <manifest.tsv>...;
//            previews every effective source, writes format.tsv into <out-dir> and prints the totals (SC-001, -002, -006).
// Argument 1 is the case, argument 2 the fixture folder (tests/fixtures/chart). Reads only; the cli case writes its
// inputs into a temporary folder and the corpus case writes only into <out-dir>. No provider, no network.
#include "mg_test_main.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/mgl/chart_corpus.h"
#include "midigenesis/mgl/chart_format.h"
#include "midigenesis/midi/smf_canon.h"
#include "midigenesis/workspace/chart_project.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "studio_core.h"

namespace fs = std::filesystem;
using namespace mg;
using namespace mg::chart;

#define CK(x) do { if (!(x)) { std::printf("chart_format_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

std::string slurp(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

// A small funk chart; each rule fixture changes one line of it.
std::string funkChart(const std::string& keys, const std::string& lead, const std::string& kick, const std::string& tempo = "TEMPO 100",
                      const std::string& leadPat = "PAT lead TPT") {
    return "SONG \"Format  Check\"\n" + tempo + "\nMETRE 4/4\nSWING 55\nSEED 7\n\nPAT keys CLAV\n" + keys + "\n\n" + leadPat + "\n" + lead +
           "\n\nPAT kit KIT\n" + kick + "\n\nSECTION \"A\" bars=1\n1 keys, lead, kit\n\nEND OF SONG\n";
}
const std::string kKeys = "N 1:0.4:E3,A3,C#4:56 5:1:A3:80";
const std::string kLead = "M A4\\ 4 B4 4 r 8";
const std::string kKick = "kick X... x... x... ....";

struct Fixture {
    std::string name, text;
    Dialect dialect;
};

// The five rule fixtures (SC-003, SC-005) and the canonical control.
std::vector<Fixture> ruleFixtures() {
    return {{"control", funkChart(kKeys, kLead, kKick), Dialect::Funk},
            {"n_bracket_chord", funkChart("N 1:0.4:[E3 A3 C#4]:56 5:1:A3:80", kLead, kKick), Dialect::Funk},
            {"m_mark_after_length", funkChart(kKeys, "M A4 4\\ B4 4 r 8", kKick), Dialect::Funk},
            {"drum_o", funkChart(kKeys, kLead, "kick X... O... x... ...."), Dialect::Funk},
            {"trailing_space", funkChart(kKeys, kLead, kKick, "TEMPO 100 \t "), Dialect::Funk},
            {"inner_space", funkChart(kKeys, kLead, kKick, "TEMPO 100", "PAT lead \t TPT"), Dialect::Funk}};
}

int appliedCount(const FormatPreview& p) {
    return static_cast<int>(std::count_if(p.changes.begin(), p.changes.end(), [](const FormatChange& c) { return c.kind == "normalisation" || c.kind == "variant"; }));
}

// Design v2 equality, computed here from the public expansion (not through the formatter's own proof).
std::string scoreKey(const std::string& text, Dialect d) {
    auto c = compileChart(text, d);
    if (!c.ok()) return "fail:" + c.error().code;
    std::string key = midi::canon::decodeCanonical(c.value().smf).text();
    const Composition s = toComposition(c.value().song, c.value().doc);
    for (const auto& t : s.tracks) {
        key += "|";
        for (const auto& n : t.notes) key += n.motifId + "@" + std::to_string(n.start) + ":" + std::to_string(n.pitch) + ",";
    }
    return key;
}

// One preview with FR-002 checked: the input bytes and their hash do not change.
FormatPreview preview(const std::string& text, Dialect d, bool* ok) {
    const std::string copy = text;
    const std::string sha = sha256Hex(text);
    auto r = previewFormat(text, d);
    *ok = r.ok() && text == copy && sha256Hex(text) == sha && r.value().sourceSha256 == sha;
    return r.ok() ? r.value() : FormatPreview{};
}

const FormatChange* only(const FormatPreview& p, const std::string& rule) {
    const FormatChange* f = nullptr;
    for (const auto& c : p.changes)
        if (c.rule == rule) {
            if (f) return nullptr;
            f = &c;
        }
    return f;
}

std::vector<std::string> splitKeep(const std::string& s) {  // lines with their endings
    std::vector<std::string> out;
    std::string cur;
    for (char c : s) {
        cur += c;
        if (c == '\n') out.push_back(cur), cur.clear();
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

int caseCore(const fs::path& fixtures) {
    bool ok = false;
    const auto fx = ruleFixtures();
    std::map<std::string, FormatPreview> got;
    for (const auto& f : fx) {
        const FormatPreview p = preview(f.text, f.dialect, &ok);
        CK(ok);
        if (p.verdict != "identical") std::printf("chart_format_check: %s refused: %s\n", f.name.c_str(), p.refusals.empty() ? "" : p.refusals[0].c_str());
        CK(p.verdict == "identical");
        CK(p.refusals.empty());
        CK(scoreKey(p.formatted, f.dialect) == scoreKey(f.text, f.dialect));  // US1-3
        bool ok2 = false;
        const FormatPreview again = preview(p.formatted, f.dialect, &ok2);  // US1-4, SC-002
        CK(ok2 && appliedCount(again) == 0 && again.formatted == p.formatted);
        got[f.name] = p;
    }
    // canonical control: no change, formatted equals the source byte for byte, empty diff (SC-003, US1-4)
    CK(got["control"].changes.empty() && got["control"].formatted == fx[0].text && got["control"].diff.empty());
    CK(got["control"].formattedSha256 == got["control"].sourceSha256);
    // funk.n_bracket_chord/1 on line 8, span of [E3 A3 C#4] (US1-1)
    {
        const auto& p = got["n_bracket_chord"];
        CK(p.changes.size() == 1);
        const FormatChange& c = p.changes[0];
        CK(c.rule == "funk.n_bracket_chord/1" && c.kind == "variant" && c.line == 8 && c.col == 9 && c.endCol == 20);
        CK(c.oldText == "[E3 A3 C#4]" && c.newText == "E3,A3,C#4");
        CK(p.diff == "--- source\n+++ formatted\n@@ -8 +8 @@\n-N 1:0.4:[E3 A3 C#4]:56 5:1:A3:80\n+N 1:0.4:E3,A3,C#4:56 5:1:A3:80\n");
        CK(p.formatted == fx[0].text);
    }
    // funk.m_mark_after_length/1 on line 11 (US1-2)
    {
        const auto& p = got["m_mark_after_length"];
        CK(p.changes.size() == 1);
        const FormatChange& c = p.changes[0];
        CK(c.rule == "funk.m_mark_after_length/1" && c.kind == "variant" && c.line == 11 && c.col == 3 && c.endCol == 8);
        CK(c.oldText == "A4 4\\" && c.newText == "A4\\ 4");
        CK(p.formatted == fx[0].text);
    }
    // funk.drum_o/1 kept, no new text, nothing applied (US3-1)
    {
        const auto& p = got["drum_o"];
        CK(p.changes.size() == 1);
        const FormatChange& c = p.changes[0];
        CK(c.rule == "funk.drum_o/1" && c.kind == "kept" && c.line == 14 && c.col == 11 && c.endCol == 12 && c.oldText == "O" && c.newText.empty());
        CK(p.diff.empty() && p.formatted == fx[3].text);
    }
    // text.trailing_space/1 on line 2, text.inner_space/1 on line 10
    {
        const auto& t = got["trailing_space"];
        CK(t.changes.size() == 1 && t.changes[0].rule == "text.trailing_space/1" && t.changes[0].kind == "normalisation");
        CK(t.changes[0].line == 2 && t.changes[0].col == 10 && t.changes[0].oldText == " \t " && t.changes[0].newText.empty());
        CK(t.formatted == fx[0].text);
        const auto& i = got["inner_space"];
        CK(i.changes.size() == 1 && i.changes[0].rule == "text.inner_space/1" && i.changes[0].line == 10 && i.changes[0].col == 9);
        CK(i.changes[0].oldText == " \t " && i.changes[0].newText == " ");
        CK(i.formatted == fx[0].text);
    }
    // the header title keeps its two spaces (FR-007): no change on line 1 in any fixture
    for (const auto& [name, p] : got)
        for (const auto& c : p.changes) CK(c.line != 1);
    // SC-004 / US2-1: a mark after the length of a bracketed chord is one proposal, nothing applied, line unchanged
    {
        const std::string text = funkChart(kKeys, "M [A4 C5] 4\\ r 12", kKick);
        const FormatPreview p = preview(text, Dialect::Funk, &ok);
        CK(ok && p.verdict == "identical" && p.changes.size() == 1);
        const FormatChange& c = p.changes[0];
        CK(c.kind == "proposal" && c.rule == "funk.m_mark_after_length/1" && c.reason == "mark_ignored_by_builder" && !c.effect.empty());
        CK(c.oldText == "[A4 C5] 4\\" && c.newText == "[A4 C5]\\ 4" && c.line == 11);
        CK(p.formatted == text && p.diff.empty() && appliedCount(p) == 0);
        // the proposal really changes the music (that is why it is not applied)
        CK(scoreKey(funkChart(kKeys, "M [A4 C5]\\ 4 r 12", kKick), Dialect::Funk) != scoreKey(text, Dialect::Funk));
    }
    // US2-2: a planted rewrite that changes the score is demoted; the other changes still apply and expand identically
    {
        const std::string text = funkChart("N 1:0.4:[E3 A3 C#4]:56 5:1:A3:80", "M A4 4\\ B4 4 r 8", kKick);
        FormatChange planted;
        planted.line = 11;
        planted.col = 9;  // "B4" in "M A4 4\ B4 4 r 8"
        planted.endCol = 11;
        planted.kind = "variant";
        planted.rule = "test.planted/1";
        planted.oldText = "B4";
        planted.newText = "C5";
        auto r = mg::chart::detail::previewFormatPlanted(text, Dialect::Funk, {planted});
        CK(r.ok());
        const FormatPreview& p = r.value();
        CK(p.verdict == "identical" && p.changes.size() == 3);
        const FormatChange* bad = only(p, "test.planted/1");
        CK(bad && bad->kind == "proposal" && bad->reason == "expansion_changed" && !bad->effect.empty());
        CK(only(p, "funk.n_bracket_chord/1")->kind == "variant" && only(p, "funk.m_mark_after_length/1")->kind == "variant");
        CK(p.formatted == fx[0].text);
        CK(scoreKey(p.formatted, Dialect::Funk) == scoreKey(text, Dialect::Funk));
    }
    // two changes on one line: both listed, disjoint, in column order
    {
        const std::string text = funkChart("N 1:0.4:[E3 A3]:56  5:1:[A3 C4]:80", kLead, kKick);
        const FormatPreview p = preview(text, Dialect::Funk, &ok);
        CK(ok && p.verdict == "identical" && p.changes.size() == 3);
        for (std::size_t k = 1; k < p.changes.size(); ++k) CK(p.changes[k - 1].line == 8 && p.changes[k - 1].endCol <= p.changes[k].col);
        CK(scoreKey(p.formatted, Dialect::Funk) == scoreKey(text, Dialect::Funk));
    }
    // CRLF line endings, comment lines and an inline comment: every line keeps its ending, comments are untouched
    {
        std::string text = funkChart(kKeys, "M A4 4\\ B4 4 r 8   // a  comment   ", kKick, "TEMPO 100");
        std::string crlf;
        for (char c : text) crlf += c == '\n' ? std::string("\r\n") : std::string(1, c);
        crlf = "# a   comment  line  \r\n```\r\n" + crlf + "```\r\n";
        const FormatPreview p = preview(crlf, Dialect::Funk, &ok);
        CK(ok && p.verdict == "identical");
        CK(p.changes.size() == 1 && p.changes[0].rule == "funk.m_mark_after_length/1" && p.changes[0].line == 13);
        const auto a = splitKeep(crlf), b = splitKeep(p.formatted);
        CK(a.size() == b.size());
        for (std::size_t k = 0; k < a.size(); ++k) {
            CK(b[k].size() >= 2 && b[k].substr(b[k].size() - 2) == "\r\n");
            if (k != 12) CK(a[k] == b[k]);
        }
        CK(b[12] == "M A4\\ 4 B4 4 r 8   // a  comment   \r\n");
    }
    // F1-blocking chart: refused with F1's diagnostics, no changes (FR-009)
    {
        const std::string text = funkChart(kKeys, kLead, kKick) .insert(0, "G x... : A1\n");
        const FormatPreview p = preview(text, Dialect::Funk, &ok);
        const ChartCheck f1 = checkChart(text, Dialect::Funk);
        CK(ok && !f1.accepted && p.verdict == "refused" && p.changes.empty() && p.diff.empty() && !p.refusals.empty());
        CK(toJson(p)["diagnostics"] == checkJson(f1)["findings"]);
        CK(p.formatted == text && p.formattedSha256 == p.sourceSha256);
    }
    // empty text, blank text and a chart that writes no notes: chart.format.nothing
    for (const std::string& text : {std::string(), std::string(" \n\t\n"), std::string("SONG \"T\"\nTEMPO 100\nEND OF SONG\n")}) {
        const FormatPreview p = preview(text, Dialect::Funk, &ok);
        if (!(ok && p.verdict == "refused")) {
            auto r = previewFormat(text, Dialect::Funk);
            std::printf("chart_format_check: note-free case gave %s %s\n", r.ok() ? r.value().verdict.c_str() : r.error().code.c_str(),
                        r.ok() ? "" : r.error().message.c_str());
        }
        CK(ok && p.verdict == "refused" && p.changes.empty());
        const bool nothing = std::find(p.refusals.begin(), p.refusals.end(), "chart.format.nothing") != p.refusals.end();
        if (!nothing) std::printf("chart_format_check: note-free chart refused by F1 with %s\n", p.refusals.empty() ? "" : p.refusals[0].c_str());
        CK(nothing || !p.check.accepted);
        if (text.find("SONG") == std::string::npos) CK(p.refusals == std::vector<std::string>{"chart.format.nothing"});
    }
    // invalid UTF-8: chart.format.encoding
    {
        const std::string text = funkChart(kKeys, kLead, kKick) + "# \xff\xfe\n";
        const FormatPreview p = preview(text, Dialect::Funk, &ok);
        CK(ok && p.verdict == "refused" && p.refusals == std::vector<std::string>{"chart.format.encoding"} && p.changes.empty());
    }
    // the two committed fixtures: identical expansion and idempotent; funk-002 line 74 holds a bracketed N chord
    for (const auto& [file, d] : {std::pair<const char*, Dialect>{"funk-002.mgchart", Dialect::Funk}, {"industrial-035.mgchart", Dialect::Industrial}}) {
        const std::string text = slurp(fixtures / file);
        CK(!text.empty());
        const FormatPreview p = preview(text, d, &ok);
        CK(ok && p.verdict == "identical");
        CK(scoreKey(p.formatted, d) == scoreKey(text, d));
        bool ok2 = false;
        const FormatPreview again = preview(p.formatted, d, &ok2);
        CK(ok2 && appliedCount(again) == 0 && again.formatted == p.formatted);
        int funkRules = 0;
        for (const auto& c : p.changes) {
            if (c.rule.rfind("funk.", 0) == 0) ++funkRules;
            CK(c.kind != "proposal" || c.reason == "mark_ignored_by_builder");  // no demotion on real charts
        }
        if (d == Dialect::Industrial) CK(funkRules == 0);  // FR-004: funk rules only in the funk dialect
        else {
            bool line74 = false;
            for (const auto& c : p.changes) line74 = line74 || (c.line == 74 && c.rule == "funk.n_bracket_chord/1" && c.oldText == "[E3 A3 C#4]");
            CK(line74);
        }
        std::printf("chart_format_check: %s %zu changes, %d applied\n", file, p.changes.size(), appliedCount(p));
    }
    // US3-3: an industrial chart read in the funk dialect reports what the funk reading reports (no dialect guess)
    {
        const std::string text = slurp(fixtures / "industrial-035.mgchart");
        const FormatPreview p = preview(text, Dialect::Funk, &ok);
        CK(ok && p.dialect == Dialect::Funk);
        CK(toJson(p)["diagnostics"] == checkJson(checkChart(text, Dialect::Funk))["findings"]);
    }
    // the object: schema, rules, keys
    {
        const Json j = toJson(got["n_bracket_chord"]);
        CK(j["schema"].asString() == "mg.chart.format/1" && j["rules"].asString() == "mgchart-format/1" && j["verdict"].asString() == "identical");
        CK(j["changes"].size() == 1 && j["changes"].asArray()[0]["old"].asString() == "[E3 A3 C#4]" && !j["changes"].asArray()[0].contains("reason"));
    }
    std::printf("chart_format_check core: OK\n");
    return 0;
}

const mcp::ToolRegistry& registry() {
    static const mcp::ToolRegistry r = mcp::builtinRegistry();
    return r;
}

Json callTool(const Json& args, bool* isError, ws::WorkspaceService* song = nullptr) {
    mcp::ToolContext ctx;
    ctx.songWorkspace = song;
    const auto out = registry().call("chart.format_preview", args, ctx);
    *isError = !out || out->isError;
    return out ? out->structured : Json();
}

Json inlineArgs(const std::string& text, const char* dialect) {
    Json a = Json::object();
    a["text"] = Json(text);
    a["dialect"] = Json(dialect);
    return a;
}

std::vector<Fixture> allFixtures(const fs::path& fixtures) {
    auto v = ruleFixtures();
    v.push_back({"funk-002", slurp(fixtures / "funk-002.mgchart"), Dialect::Funk});
    v.push_back({"industrial-035", slurp(fixtures / "industrial-035.mgchart"), Dialect::Industrial});
    return v;
}

int caseMcp(const fs::path& fixtures) {
    const mcp::ToolSpec* spec = registry().find("chart.format_preview");
    CK(spec && spec->sideEffect == mcp::SideEffect::ReadOnly);
    CK(!spec->inputSchema["properties"].contains("path") && !spec->inputSchema["properties"].contains("file"));
    bool err = true;
    for (const auto& f : allFixtures(fixtures)) {
        const Json viaMcp = callTool(inlineArgs(f.text, dialectName(f.dialect)), &err);
        CK(!err);
        CK(viaMcp.dump() == toJson(previewFormat(f.text, f.dialect).value()).dump());
    }
    // the project form: the bound song workspace's id; its main head keeps the chart source and dialect (MG-3573)
    {
        ws::MemoryWorkspaceStore store;
        auto created = ws::WorkspaceService::create(store, "Format Check");
        CK(created.ok());
        auto svc = std::move(created).take();
        const std::string text = ruleFixtures()[1].text;
        CK(ws::chartproj::importChart(svc, "main", text, Dialect::Funk, "test-writer", ws::Actor::user()).ok());
        const std::string id = svc.snapshot("main").value().workspace.str();
        Json a = Json::object();
        a["project_id"] = Json(id);
        const Json viaProject = callTool(a, &err, &svc);
        CK(!err && viaProject.dump() == toJson(previewFormat(text, Dialect::Funk).value()).dump());
        a["project_id"] = Json("w_not_this_one");
        callTool(a, &err, &svc);
        CK(err);
        a["project_id"] = Json(id);
        callTool(a, &err, nullptr);  // no song workspace bound
        CK(err);
    }
    // exactly one form; a known dialect
    Json both = inlineArgs("SONG \"x\"\n", "funk");
    both["project_id"] = Json("x");
    callTool(both, &err);
    CK(err);
    callTool(Json::object(), &err);
    CK(err);
    callTool(inlineArgs("SONG \"x\"\n", "jazz"), &err);
    CK(err);
    Json noDialect = Json::object();
    noDialect["text"] = Json("SONG \"x\"\n");
    callTool(noDialect, &err);
    CK(err);
    std::printf("chart_format_check mcp: OK\n");
    return 0;
}

struct RunOut {
    int code = -1;
    Json env;
};
RunOut runStudio(const std::vector<std::string>& args) {
    std::ostringstream out, err;
    std::istringstream in;
    studio::Host host;
    host.program = "chart_format_check";
    RunOut r;
    r.code = studio::run(args, host, out, err, in);
    auto j = Json::parse(out.str());
    if (j.ok()) r.env = j.value();
    return r;
}

int caseCli(const fs::path& fixtures) {
    const fs::path dir = fs::temp_directory_path() / ("mg_chart_format_check_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(dir);
    int compared = 0;
    for (const auto& f : allFixtures(fixtures)) {
        const fs::path file = dir / (f.name + ".mgchart");
        {
            std::ofstream o(file, std::ios::binary);
            o << f.text;
        }
        const RunOut r = runStudio({"studio", "chart", "format", file.generic_string(), dialectName(f.dialect), "--json"});
        CK(r.code == 0 && r.env["ok"].asBool());
        const std::string core = toJson(previewFormat(f.text, f.dialect).value()).dump();
        bool err = true;
        const Json viaMcp = callTool(inlineArgs(f.text, dialectName(f.dialect)), &err);
        CK(!err);
        CK(r.env["result"].dump() == core && viaMcp.dump() == core);  // SC-005
        CK(slurp(file) == f.text);  // nothing written
        ++compared;
    }
    // a refused chart still exits 0 (FR-012)
    {
        const fs::path file = dir / "blocked.mgchart";
        {
            std::ofstream o(file, std::ios::binary);
            o << "G x... : A1\n" << ruleFixtures()[0].text;
        }
        const RunOut r = runStudio({"studio", "chart", "format", file.generic_string(), "funk", "--json"});
        CK(r.code == 0 && r.env["result"]["verdict"].asString() == "refused");
    }
    const RunOut noDialect = runStudio({"studio", "chart", "format", (dir / "control.mgchart").generic_string(), "--json"});
    if (noDialect.env["error"]["code"].asString() != "studio.usage.chart") std::printf("chart_format_check: no dialect gave %d %s\n", noDialect.code, noDialect.env.dump().c_str());
    CK(noDialect.code == 2 && noDialect.env["error"]["code"].asString() == "studio.usage.chart");
    const RunOut badDialect = runStudio({"studio", "chart", "format", (dir / "control.mgchart").generic_string(), "jazz", "--json"});
    CK(badDialect.code == 2 && badDialect.env["error"]["code"].asString() == "studio.usage.chart");
    const RunOut missing = runStudio({"studio", "chart", "format", (dir / "none.mgchart").generic_string(), "funk", "--json"});
    CK(missing.code == 3 && missing.env["error"]["code"].asString() == "studio.io.chart");
    std::error_code ec;
    fs::remove_all(dir, ec);
    std::printf("chart_format_check: core, studio and MCP objects equal on %d charts\n", compared);
    std::printf("chart_format_check cli: OK\n");
    return 0;
}

// Development run over the delivered corpus (not a registered test).
int caseCorpus(const fs::path& outDir, const std::vector<std::string>& manifests) {
    std::vector<CorpusManifestRow> rows;
    for (const auto& m : manifests) {
        auto part = readCorpusManifest(m);
        if (!part.ok()) return std::printf("chart_format_check: FAIL manifest %s: %s\n", m.c_str(), part.error().message.c_str()), 1;
        for (auto& r : part.value()) rows.push_back(std::move(r));
    }
    fs::create_directories(outDir);
    std::ofstream table(outDir / "format.tsv", std::ios::binary);
    table << "id\tdialect\tverdict\trefusals\tchanges\tapplied\tvariants\tkept\tproposals\tdemoted\tnormalisations\tidentical\tsecond_pass_applied\tsource_unchanged\tms\n";
    struct Totals {
        int charts = 0, identical = 0, refused = 0, mismatches = 0, secondPassChanged = 0, sourceChanged = 0, applied = 0, kept = 0, proposals = 0, demoted = 0;
        std::map<std::string, int> byRule;
    };
    std::map<std::string, Totals> totals;
    double slowest = 0;
    std::string slowestId;
    for (const auto& row : rows) {
        const auto d = dialectFromName(row.row.dialect);
        if (!d) continue;
        const std::string text = slurp(fs::path(row.row.effectiveSource));
        const std::string before = sha256Hex(text);
        const auto t0 = std::chrono::steady_clock::now();
        auto r = previewFormat(text, *d);
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        if (ms > slowest) slowest = ms, slowestId = row.row.id;
        const bool unchanged = sha256Hex(text) == before;
        for (const std::string& key : {row.row.dialect, std::string("all")}) {
            Totals& t = totals[key];
            ++t.charts;
            if (!unchanged) ++t.sourceChanged;
        }
        if (!r.ok()) {
            table << row.row.id << "\t" << row.row.dialect << "\tfault\t" << r.error().code << "\n";
            continue;
        }
        const FormatPreview& p = r.value();
        int variants = 0, kept = 0, proposals = 0, demoted = 0, norm = 0;
        for (const auto& c : p.changes) {
            if (c.kind == "variant") ++variants;
            else if (c.kind == "kept") ++kept;
            else if (c.kind == "proposal") ++proposals, demoted += c.reason == "expansion_changed";
            else ++norm;
        }
        bool identical = false;
        int second = 0;
        if (p.verdict == "identical") {
            identical = scoreKey(p.formatted, *d) == scoreKey(text, *d);
            auto again = previewFormat(p.formatted, *d);
            second = again.ok() ? appliedCount(again.value()) + (again.value().formatted != p.formatted) : -1;
        }
        std::string refusals;
        for (const auto& x : p.refusals) refusals += (refusals.empty() ? "" : ",") + x;
        table << row.row.id << "\t" << row.row.dialect << "\t" << p.verdict << "\t" << refusals << "\t" << p.changes.size() << "\t" << appliedCount(p)
              << "\t" << variants << "\t" << kept << "\t" << proposals << "\t" << demoted << "\t" << norm << "\t"
              << (p.verdict == "identical" ? (identical ? "yes" : "no") : "-") << "\t" << second << "\t" << (unchanged ? "yes" : "no") << "\t" << ms << "\n";
        for (const std::string& key : {row.row.dialect, std::string("all")}) {
            Totals& t = totals[key];
            if (p.verdict == "identical") {
                ++t.identical;
                if (!identical) ++t.mismatches;
                if (second != 0) ++t.secondPassChanged;
            } else {
                ++t.refused;
            }
            t.applied += appliedCount(p);
            t.kept += kept;
            t.proposals += proposals;
            t.demoted += demoted;
            for (const auto& c : p.changes) ++t.byRule[c.rule + ":" + c.kind];
        }
    }
    for (const auto& [key, t] : totals) {
        std::printf("chart_format_check corpus %s: charts %d identical %d refused %d expansion_mismatches %d second_pass_changed %d "
                    "source_changed %d applied %d kept %d proposals %d demoted %d\n",
                    key.c_str(), t.charts, t.identical, t.refused, t.mismatches, t.secondPassChanged, t.sourceChanged, t.applied, t.kept, t.proposals,
                    t.demoted);
        for (const auto& [rule, n] : t.byRule) std::printf("  %s %s %d\n", key.c_str(), rule.c_str(), n);
    }
    std::printf("chart_format_check corpus: slowest %s %.1f ms\n", slowestId.c_str(), slowest);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(chart_format_check, int argc, char** argv) {
    if (argc < 3) {
        std::printf("chart_format_check: FAIL usage: chart_format_check core|mcp|cli <fixture-dir> | corpus <out-dir> <manifest>...\n");
        return 1;
    }
    const std::string c = argv[1];
    if (c == "core") return caseCore(fs::path(argv[2]));
    if (c == "mcp") return caseMcp(fs::path(argv[2]));
    if (c == "cli") return caseCli(fs::path(argv[2]));
    if (c == "corpus") {
        std::vector<std::string> manifests;
        for (int i = 3; i < argc; ++i) manifests.emplace_back(argv[i]);
        return caseCorpus(fs::path(argv[2]), manifests);
    }
    std::printf("chart_format_check: FAIL unknown case %s\n", c.c_str());
    return 1;
}
