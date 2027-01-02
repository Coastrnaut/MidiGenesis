// Statements of our own reference texts, each compared with what the program does. Every mode first checks the real texts,
// then the same rule on copies with a planted wrong statement, which it must name. Nothing is written; no network.
//   metric_scope ROOT    MG-2067 docs.metric_scope_text: the metric catalogue names the whole-song melody source of MG-617
//   directives ROOT      MG-4013 docs.mgl_reference_directives: "recorded only" is said of a directive that changes no note
//   decompile ROOT       MG-2343 mgl.decompile.engines_stated: recorded engines are not re-run, as the reference says
//   statistics ROOT      MG-4446 docs.genre_statistics_notice: the notice names every source of the genre statistics
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/decompiler.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/mgl/parser.h"

using namespace mg;
namespace fs = std::filesystem;

namespace {

using Problems = std::vector<std::string>;
int failures = 0;

void check(bool ok, const std::string& what) {
    if (ok) return;
    ++failures;
    std::printf("FAIL: %s\n", what.c_str());
}
void none(const Problems& problems, const std::string& what) {
    for (const auto& p : problems) check(false, what + ": " + p);
}
void names(const Problems& problems, const std::string& word, const std::string& what) {
    const bool hit = std::any_of(problems.begin(), problems.end(), [&](const std::string& p) { return p.find(word) != std::string::npos; });
    check(hit, what + ": the planted mistake was not named (" + word + ")");
}
bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    std::string t = s.str();
    std::erase(t, '\r');
    check(!t.empty(), p.generic_string() + ": missing or empty");
    return t;
}
// The text with every line break and the spaces around it as one space.
std::string oneLine(const std::string& text) {
    std::string out;
    for (const char c : text) {
        const char d = c == '\n' ? ' ' : c;
        if (d != ' ' || out.empty() || out.back() != ' ') out += d;
    }
    return out;
}
// A copy with `from` replaced once; the planted case is void when `from` is not there.
std::string planted(const std::string& text, const std::string& from, const std::string& to) {
    const auto at = text.find(from);
    check(at != std::string::npos, "planted case: the text \"" + from + "\" is not there");
    return at == std::string::npos ? text : text.substr(0, at) + to + text.substr(at + from.size());
}
std::string part(const std::string& text, const std::string& from, const std::string& to) {
    const auto a = text.find(from);
    if (a == std::string::npos) return {};
    const auto b = text.find(to, a + from.size());
    return text.substr(a, b == std::string::npos ? std::string::npos : b - a);
}

// ---------------- MG-2067 ----------------

// Every metric measured on "the melody line" needs the definition of that line, and the definition is the one of MG-617.
Problems scopeProblems(const std::vector<analysis::MetricSpec>& specs) {
    Problems out;
    bool defined = false;
    std::vector<std::string> shortScopes;
    for (const auto& s : specs) {
        const std::string text = s.scope + " " + s.formula;
        const bool full = has(text, "melody line (MG-617: all Lead-role tracks merged, else all non-bass");
        if (s.scope == "melody line") {
            shortScopes.push_back(s.id);
            defined = defined || full;
        } else if (has(s.scope, "melody line (") && !has(s.scope, "MG-617")) {
            out.push_back(s.id + ": the scope names a melody line without its source: " + s.scope);
        }
        if (has(text, "Lead track, else") || (has(text, "whole-song melody line") && !full)) out.push_back(s.id + ": another source than MG-617: " + text);
    }
    if (shortScopes.empty()) out.push_back("no metric has the scope \"melody line\"");
    if (!defined) out.push_back("no metric with the scope \"melody line\" says which notes that line has");
    return out;
}

int metricScope() {
    const auto& specs = analysis::metricRegistry();
    none(scopeProblems(specs), "catalogue");

    // What the text says is what the metrics read: both Lead tracks count, the higher pad does not.
    Composition song;
    const auto add = [&](const std::string& name, TrackRole role, int pitch, Tick start) {
        Track t;
        t.name = name;
        t.role = role;
        Note n;
        n.pitch = pitch;
        n.start = start;
        n.duration = 240;
        t.notes.push_back(n);
        song.tracks.push_back(t);
    };
    add("verse lead", TrackRole::Lead, 60, 0);
    add("chorus lead", TrackRole::Lead, 62, 480);
    add("high pad", TrackRole::Pad, 90, 960);
    const auto line = analysis::melodyNotes(song);
    check(line.size() == 2 && line[0].pitch == 60 && line[1].pitch == 62, "the melody line is not the notes of both Lead tracks");

    // Planted: the source from before MG-617, once in the definition and once in the scope of an interval metric.
    const std::string now = "MG-617: all Lead-role tracks merged, else all non-bass", before = "the Lead track, else the pitched";
    std::size_t definitions = 0, scopes = 0;
    for (std::size_t i = 0; i < specs.size(); ++i) {
        const bool inFormula = specs[i].scope == "melody line" && has(specs[i].formula, now), inScope = has(specs[i].scope, now);
        if (!inFormula && !inScope) continue;
        auto bad = specs;
        std::string& text = inFormula ? bad[i].formula : bad[i].scope;
        text = planted(text, now, before);
        names(scopeProblems(bad), specs[i].id + ": another source", "old source in " + specs[i].id);
        ++(inFormula ? definitions : scopes);
    }
    check(definitions >= 1 && scopes >= 1, "nothing was planted in a definition or in a scope");
    return 0;
}

// ---------------- MG-4013 ----------------

using NoteRow = std::tuple<std::size_t, Tick, int, Tick, int>;

std::vector<NoteRow> notesOf(const std::string& plan, const std::string& what) {
    std::vector<NoteRow> rows;
    const auto parsed = mgl::parseText(plan);
    check(parsed.ok(), what + ": the plan is not read");
    if (!parsed.ok()) return rows;
    const auto made = mgl::compile(*parsed.document);
    check(made.ok(), what + ": the plan does not compile");
    if (!made.ok()) return rows;
    for (std::size_t t = 0; t < made.composition->tracks.size(); ++t)
        for (const auto& n : made.composition->tracks[t].notes) rows.push_back({t, n.start, n.pitch, n.duration, n.velocity});
    std::sort(rows.begin(), rows.end());
    check(!rows.empty(), what + ": the song has no notes");
    return rows;
}

// One short plan; `head` is added to the header and `lead` to the lead track.
std::string plan(const std::string& head, const std::string& lead) {
    return "MGL 1\nCOMPOSITION \"Directive\"\n" + head +
           "PPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nHARMONY { C | Am | F | G }\n"
           "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6" + lead + " }\n"
           "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";
}

// True when one of the forms of the directive changes a note of the short plan; filled once.
const std::map<std::string, bool>& changesNotes() {
    static const std::map<std::string, bool> acts = [] {
        const std::map<std::string, std::vector<std::pair<std::string, std::string>>> forms = {
            {"STYLE", {{"STYLE LOFI\n", ""}}},
            {"FOLLOW", {{"", "; FOLLOW HARMONY main"}, {"", "; FOLLOW TRACK BASS"}}},
            {"VARIATION", {{"", "; VARIATION 0.8"}}},
            {"DENSITY", {{"", "; DENSITY 0.3"}}},
        };
        const auto without = notesOf(plan("", ""), "plan without a directive");
        std::map<std::string, bool> out;
        for (const auto& [word, list] : forms)
            for (const auto& [head, lead] : list) out[word] = notesOf(plan(head, lead), word) != without || out[word];
        return out;
    }();
    return acts;
}

// The sentence (or the part of its line) around `at`.
std::string sentenceAt(const std::string& text, std::size_t at) {
    std::size_t a = text.rfind('\n', at), b = text.find('\n', at);
    a = a == std::string::npos ? 0 : a + 1;
    if (const auto dot = text.rfind(". ", at); dot != std::string::npos && dot + 2 > a) a = dot + 2;
    if (const auto dot = text.find(". ", at); dot != std::string::npos && dot < b) b = dot;
    return text.substr(a, b == std::string::npos ? std::string::npos : b - a);
}

Problems directiveProblems(const std::string& where, const std::string& text) {
    // Words that only say where the directive stands.
    static const std::set<std::string> places = {"ENGINE", "TRACK", "HARMONY", "THEME", "IN", "MG", "MGL"};
    Problems out;
    for (std::size_t at = text.find("recorded only"); at != std::string::npos; at = text.find("recorded only", at + 1)) {
        const std::string said = sentenceAt(text, at);
        if (has(said, "coverage-matrix.md")) continue;  // the pointer to the list of all constructs, generated from the program
        bool named = false;
        std::string word;
        for (const char c : said + " ") {
            if ((c >= 'A' && c <= 'Z') || (c == '_' && !word.empty())) {
                word += c;
                continue;
            }
            const std::string w = std::exchange(word, std::string());
            if (w.size() < 2 || places.count(w)) continue;
            named = true;
            const auto it = changesNotes().find(w);
            if (it == changesNotes().end()) out.push_back(where + ": " + w + " is called recorded only, and this test has no plan for it");
            else if (it->second) out.push_back(where + ": " + w + " is called recorded only, but it changes notes");
        }
        if (!named) out.push_back(where + ": \"recorded only\" without a directive: " + said);
    }
    return out;
}

int directives(const fs::path& root) {
    const std::string readme = readFile(root / "docs/mgl/README.md"), grammar = readFile(root / "docs/mgl/grammar.md");
    none(directiveProblems("README.md", readme), "reference");
    none(directiveProblems("grammar.md", grammar), "reference");
    none(directiveProblems("model reference", mgl::modelReference()), "reference");
    none(directiveProblems("model reference (lint clean)", mgl::modelReferenceLintClean()), "reference");
    check(has(grammar, "recorded only"), "grammar.md calls nothing recorded only any more; take this test's rule back");

    // VARIATION acts, and both texts say how.
    const auto& acts = changesNotes();
    check(acts.at("VARIATION") && acts.at("DENSITY"), "VARIATION or DENSITY changes no note of the short plan");
    check(!acts.at("STYLE") && !acts.at("FOLLOW"), "STYLE or FOLLOW changes a note of the short plan");
    const std::string inReadme = "`VARIATION` (moves a share of the engine notes to neighbouring chord tones";
    check(has(oneLine(readme), inReadme), "README.md does not say what VARIATION does");
    check(has(oneLine(grammar), "`VARIATION v` moves about v/2 of engine notes to neighbouring chord tones"), "grammar.md does not say what VARIATION does");

    // Planted: the old line, another directive that acts, and one that this test does not know.
    names(directiveProblems("README.md", planted(readme, "`VARIATION` (moves a share", "`VARIATION` (recorded only; moves a share")), "VARIATION is called recorded only, but", "old line");
    names(directiveProblems("grammar.md", planted(grammar, "STYLE\" word ;", "DENSITY\" number ;")), "DENSITY is called recorded only, but", "directive that acts");
    names(directiveProblems("grammar.md", planted(grammar, "STYLE\" word ;", "SWING\" number ;")), "no plan for it", "unknown directive");
    return 0;
}

// ---------------- MG-2343 ----------------

const char* const kNotReRun = "recorded engine notes are kept, not re-run";

int decompileEngines(const fs::path& root) {
    const auto statementMissing = [](const std::string& text) { return !has(oneLine(text), kNotReRun); };
    const std::string readme = readFile(root / "docs/mgl/README.md");
    check(!statementMissing(readme), "README.md does not say that recorded engines are not re-run");
    check(statementMissing(planted(oneLine(readme), kNotReRun, "recorded engines are run again")), "a reference with the opposite statement passes");

    const auto parsed = mgl::parseText(plan("", ""));
    const auto made = mgl::compile(*parsed.document);
    check(made.ok(), "the plan does not compile");
    if (!made.ok()) return 0;
    Composition song = *made.composition;
    std::size_t engines = 0, notes = 0;
    for (const auto& t : song.tracks) {
        engines += !t.engine.empty();
        notes += t.notes.size();
    }
    check(engines == 2 && notes > 0, "the song does not name its two engines");

    const auto enginesIn = [](const mgl::Document& d) {
        return std::count_if(d.tracks.begin(), d.tracks.end(), [](const mgl::TrackStmt& t) { return t.engine.has_value(); });
    };
    const auto back = mgl::decompile(song);
    check(back.ok(), "the song is not written back as a plan");
    if (!back.ok()) return 0;
    check(enginesIn(*back.document) == 0, "the plan written back runs an engine again");
    check(enginesIn(*parsed.document) == 2, "the rule does not see the engines of the first plan");
    bool told = false;
    for (const auto& d : back.diagnostics)
        if (d.code == "mgl.decompile.engine") told = d.message.rfind("2 recorded engine(s) are not re-run; their notes are kept exactly", 0) == 0;
    check(told, "the loss of the two engines is not reported with its count");

    const auto again = mgl::compile(*back.document);
    check(again.ok(), "the plan written back does not compile");
    if (!again.ok()) return 0;
    std::size_t notesAgain = 0;
    for (const auto& t : again.composition->tracks) notesAgain += t.notes.size();
    check(notesAgain == notes, "the plan written back has " + std::to_string(notesAgain) + " notes, the song " + std::to_string(notes));
    check(mgl::roundtripProjection(*again.composition) == mgl::roundtripProjection(song), "the plan written back gives other notes");
    song.tracks[0].notes[0].pitch += 1;  // planted: one other note
    check(!(mgl::roundtripProjection(*again.composition) == mgl::roundtripProjection(song)), "one changed note is not seen");
    return 0;
}

// ---------------- MG-4446 ----------------

struct Source {
    const char* name;     // as the notice writes it
    const char* licence;  // its terms, later in the same part
};
const std::map<std::string, Source> kSources = {
    {"S1261", {"Lakh MIDI Dataset", "Creative Commons Attribution 4.0"}},
    {"S1262", {"Million Song Dataset", "licence not stated by the source"}},
    {"S1263", {"tagtraum annotations", "non-commercial research only"}},
    {"S1264", {"Last.fm tags", "non-commercial research only"}},
    {"GigaMIDI", {"GigaMIDI", "Creative Commons Attribution-NonCommercial 4.0"}},
};

Problems noticeProblems(const Json& attribution, std::int64_t songs, const std::string& notices) {
    Problems out;
    const std::string text = oneLine(part(notices, "## Statistics made from research data sets", "\n## "));
    if (text.empty()) return {"the part about the statistics is missing"};
    if (!attribution.isArray() || attribution.asArray().empty()) return {"the statistics file names no source"};
    for (const auto& a : attribution.asArray()) {
        const std::string id = a["id"].asString();
        const auto it = kSources.find(id);
        if (it == kSources.end()) {
            out.push_back("source " + id + " of the statistics file is not known to this test; add it to the notice and here");
            continue;
        }
        const auto at = text.find(it->second.name);
        if (at == std::string::npos) out.push_back(std::string(it->second.name) + ": not named in the notice");
        else if (text.find(it->second.licence, at) == std::string::npos) out.push_back(std::string(it->second.name) + ": no licence in the notice");
    }
    std::string count = std::to_string(songs);
    for (auto i = static_cast<std::ptrdiff_t>(count.size()) - 3; i > 0; i -= 3) count.insert(static_cast<std::size_t>(i), ",");
    if (!has(text, " " + count + " MIDI files")) out.push_back("the notice does not give the number of files, " + count);
    if (!has(text, "genre-statistics.json")) out.push_back("the notice does not name the statistics file");
    return out;
}

Problems packageProblems(const std::string& install, const std::string& packageCheck) {
    Problems out;
    if (!has(install, "install(FILES \"${PROJECT_SOURCE_DIR}/docs/licenses/THIRD_PARTY_NOTICES.md\"")) out.push_back("the package does not install the notices");
    if (!has(packageCheck, "\"share/midigenesis/THIRD_PARTY_NOTICES.md\"")) out.push_back("the package check does not ask for the notices");
    return out;
}

int statistics(const fs::path& root) {
    const std::string file = readFile(root / "resources/analysis/statistics/genre-statistics.json");
    // The file has 12 MB; only its list of sources and its first count by source are read.
    const auto listed = [&](const std::string& from, const std::string& open, const std::string& close) {
        const std::string text = part(file, from, close);
        const auto at = text.find(open);
        auto j = at == std::string::npos ? Result<Json>::fail("test", "missing") : Json::parse(text.substr(at) + close.substr(close.find_first_of("]}"), 1));
        check(j.ok(), "the statistics file has no readable " + from);
        return j.ok() ? j.value() : Json();
    };
    const Json attribution = listed("\n  \"attribution\": [", "[", "\n  ]"), bySource = listed("\"by_source\": {", "{", "}");
    std::int64_t songs = 0;
    if (bySource.isObject())
        for (const auto& [source, n] : bySource.asObject()) songs += n.asInt();
    const std::string notices = readFile(root / "docs/licenses/THIRD_PARTY_NOTICES.md");
    none(noticeProblems(attribution, songs, notices), "notice");
    check(attribution.isArray() && attribution.asArray().size() == kSources.size(), "the statistics file no longer names " + std::to_string(kSources.size()) + " sources");

    const std::string install = readFile(root / "cmake/MidiGenesisInstall.cmake"), packageCheck = readFile(root / "tools/repo_check/checks/check_package.cpp");
    none(packageProblems(install, packageCheck), "package");

    // Planted: the part left out, one source left out, one licence left out, another number, a new source, no source.
    names(noticeProblems(attribution, songs, planted(notices, "## Statistics made from research data sets", "## Other")), "is missing", "part left out");
    const std::string section = part(notices, "## Statistics made from research data sets", "\n## ");
    for (const auto& [id, s] : kSources) {
        std::string without = section;
        for (auto at = without.find(s.name); at != std::string::npos; at = without.find(s.name)) without.erase(at, std::string(s.name).size());
        names(noticeProblems(attribution, songs, without), std::string(s.name) + ": not named", id + " left out");
        without = oneLine(section);
        for (auto at = without.find(s.licence); at != std::string::npos; at = without.find(s.licence)) without.erase(at, std::string(s.licence).size());
        names(noticeProblems(attribution, songs, without), std::string(s.name) + ": no licence", "licence of " + id + " left out");
    }
    names(noticeProblems(attribution, songs + 1, notices), "number of files", "another number of files");
    Json more = attribution;
    Json extra = Json::object();
    extra["id"] = "S9999";
    more.push(extra);
    names(noticeProblems(more, songs, notices), "S9999", "new source");
    names(noticeProblems(Json::array(), songs, notices), "names no source", "no source");
    names(packageProblems(planted(install, "docs/licenses/THIRD_PARTY_NOTICES.md\" DESTINATION", "README.md\" DESTINATION"), packageCheck), "does not install", "notices not installed");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(reference_statements_check, int argc, char** argv) {
    if (argc != 3) {
        std::printf("usage: reference_statements_check metric_scope|directives|decompile|statistics ROOT\n");
        return 2;
    }
    const std::string mode = argv[1];
    const fs::path root = argv[2];
    int code = 2;
    if (mode == "metric_scope") code = metricScope();
    if (mode == "directives") code = directives(root);
    if (mode == "decompile") code = decompileEngines(root);
    if (mode == "statistics") code = statistics(root);
    if (code == 0 && failures == 0) std::printf("reference_statements_check %s: OK\n", mode.c_str());
    return code ? code : failures ? 1 : 0;
}
