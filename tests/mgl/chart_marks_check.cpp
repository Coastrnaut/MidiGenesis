// MG-4187: chart marks and options the format teaches either change the MIDI or get a remark. Argument 1 is the mode,
// argument 2 the fixture root (tests/fixtures). Modes:
//   remarks  every chart of chart_marks/expected.tsv gives exactly its MG-4187 findings (code, line, severity), stays
//            accepted, and each finding names its line ("line N: "); the KIT-over and LAYER notes name the right patterns,
//            lanes and note counts, the late-@ line is listed;
//   bytes    compiling every chart of chart_marks/midi-golden.tsv gives the SHA-256 of the MIDI that midi-export wrote
//            before MG-4187: the remarks change no note, no controller and no byte;
//   taught   one row per mark and option of research R30's table (funk, no version line): the mark changes the MIDI, or
//            the chart gets the row's remark (ledger AC-1);
//   counts   every chart of the test data (tests/fixtures, read as funk and as industrial) is accepted or refused as by the
//            check without MG-4187's notes (CheckOptions::marks off), with the same counts of errors and warnings, the
//            same unplayed authored controls and so the same exit codes and --strict-warnings result (lead's decision 1
//            of 23 December: a new remark on existing charts is a note);
//   planted  each check above catches its planted fault: a count that also counts KIT notes, a LAYER note for a played
//            LAYER, each note made also without its mark, the late-@ line not listed, the taught table without
//            chart.mark.short_ignored (the short mark on a G line without CHART 3), and one remark back to a warning.
// Reads only. No provider, no network.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/chart_check.h"

namespace fs = std::filesystem;
using namespace mg;
using namespace mg::chart;

#define CK(x) do { if (!(x)) { std::printf("chart_marks_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

std::string slurp(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

std::vector<std::vector<std::string>> rows(const fs::path& p) {
    std::vector<std::vector<std::string>> out;
    std::istringstream in(slurp(p));
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        std::vector<std::string> cols;
        std::string cell;
        std::istringstream ls(line);
        while (std::getline(ls, cell, '\t')) cols.push_back(cell);
        out.push_back(cols);
    }
    return out;
}

const std::set<std::string> kCodes = {"chart.note.over_kit",      "chart.note.layer_skipped", "chart.mark.exact_ignored",
                                      "chart.option.len_unused",  "chart.option.copy_unused", "chart.swing.compound_metre",
                                      "chart.velocity.not_carried", "chart.velocity.late_at"};

// The line as a person sees it: reader warnings carry "line N: " in the message, the expander's notes get it from text().
std::string shown(const Diagnostic& d) { return d.message.rfind("line ", 0) == 0 ? d.message : d.text(); }

bool hasCode(const std::vector<Diagnostic>& fs, const std::string& code) {
    return std::any_of(fs.begin(), fs.end(), [&](const Diagnostic& d) { return d.code == code; });
}

const Diagnostic* findCode(const std::vector<Diagnostic>& fs, const std::string& code) {
    for (const auto& d : fs)
        if (d.code == code) return &d;
    return nullptr;
}

// "" when the findings are exactly the row's MG-4187 findings, else what is wrong.
std::string rowProblem(const std::string& want, const std::vector<Diagnostic>& findings) {
    std::multiset<std::string> got, wanted;
    for (const auto& f : findings) {
        if (!kCodes.count(f.code)) continue;
        got.insert(f.code + "@" + std::to_string(f.span.line) + ":" + severityName(f.severity));
        if (shown(f).rfind("line " + std::to_string(f.span.line) + ": ", 0) != 0) return f.code + " does not start with its line";
    }
    if (want != "-") {
        std::istringstream ws(want);
        std::string one;
        while (std::getline(ws, one, ',')) wanted.insert(one);
    }
    if (got == wanted) return {};
    std::string g;
    for (const auto& x : got) g += x + " ";
    return "findings differ: got " + (g.empty() ? std::string("none") : g);
}

bool contains(const Diagnostic* d, const std::string& part) { return d && d->message.find(part) != std::string::npos; }

// "" when the named notes and lines are right, else what is wrong (the fixtures' own counts).
std::string detailProblem(const std::string& file, const std::vector<Diagnostic>& findings) {
    const auto exactly = [](const Diagnostic* d, const std::vector<std::string>& parts) {
        if (!d) return false;
        std::size_t named = 0;
        for (std::size_t at = 0; (at = d->message.find(" note(s) of pattern ", at)) != std::string::npos; ++at) ++named;
        const auto patterns = std::count_if(parts.begin(), parts.end(), [](const std::string& p) { return p.find(" note(s) of pattern ") != std::string::npos; });
        if (named != static_cast<std::size_t>(patterns)) return false;  // no pattern besides the expected ones
        return std::all_of(parts.begin(), parts.end(), [&](const std::string& p) { return d->message.find(p) != std::string::npos; });
    };
    if (file == "funk.over_kit.fire.mgchart")
        return exactly(findCode(findings, "chart.note.over_kit"), {"4 note(s) of pattern hand on CONGA", "8 note(s) of pattern shake on PERC", "in bar 1"})
                   ? ""
                   : "over_kit names the wrong patterns or counts";
    if (file == "funk.over_kit_steps.fire.mgchart")
        return exactly(findCode(findings, "chart.note.over_kit"), {"1 note(s) of pattern hand on CONGA", "in bar 2"}) ? "" : "over_kit steps count";
    if (file == "funk.layer_skipped.fire.mgchart") {
        const Diagnostic* d = findCode(findings, "chart.note.layer_skipped");
        return contains(d, "LAYER into SAX on line 6") && contains(d, "section \"B\"") && contains(d, "pattern alto (its use on line 14, bar 1)")
                   ? ""
                   : "layer note names the wrong place";
    }
    if (file == "funk.at_late.fire.mgchart") {
        const Diagnostic* d = findCode(findings, "chart.velocity.late_at");
        return contains(d, "line(s) 8 have their @ after their first note") && contains(d, "last @60 on line 7") ? "" : "late @ line not listed";
    }
    if (file == "funk.copy_unused.fire.mgchart")
        return contains(findCode(findings, "chart.option.copy_unused"), "Write vel= on the section's use") ? "" : "copy remark says nothing to do";
    return {};
}

using Tamper = std::function<void(const std::string& file, std::vector<Diagnostic>&)>;

// Runs the remarks rows; returns the number of rows with a problem (printed when loud).
int remarkRows(const fs::path& root, const Tamper& tamper, bool loud, int& fires, int& cleans) {
    int bad = 0;
    fires = cleans = 0;
    for (const auto& r : rows(root / "chart_marks" / "expected.tsv")) {
        if (r.size() != 3) return 1000;
        const auto dialect = dialectFromName(r[1]);
        if (!dialect) return 1000;
        const ChartCheck c = checkChart(slurp(root / "chart_marks" / r[0]), *dialect);
        std::vector<Diagnostic> findings = c.findings;
        if (tamper) tamper(r[0], findings);
        std::string why = rowProblem(r[2], findings);
        if (why.empty()) why = detailProblem(r[0], findings);
        if (why.empty() && !c.accepted) why = "not accepted";  // no remark of MG-4187 is an error
        if (!why.empty()) {
            ++bad;
            if (loud) std::printf("chart_marks_check: %s: %s\n", r[0].c_str(), why.c_str());
        }
        ++(r[2] == "-" ? cleans : fires);
    }
    return bad;
}

// ---- counts (lead's decision 1): the notes change no count, no exit code, no --strict-warnings result ----
// Returns the charts whose acceptance, counts or unplayed controls differ; `plant` turns one note back into a warning.
int countDiffs(const fs::path& root, bool plant, int& charts, int& notesAdded) {
    std::vector<fs::path> files;
    for (const auto& e : fs::recursive_directory_iterator(root))
        if (e.is_regular_file() && e.path().extension() == ".mgchart") files.push_back(e.path());
    std::sort(files.begin(), files.end());
    int bad = 0;
    charts = notesAdded = 0;
    for (const auto& f : files)
        for (const auto d : {Dialect::Funk, Dialect::Industrial}) {
            const std::string text = slurp(f);
            CheckOptions before;
            before.marks = false;
            const ChartCheck a = checkChart(text, d, before);
            ChartCheck b = checkChart(text, d);
            if (plant)
                for (auto& x : b.findings)
                    if (isMarksNoteCode(x.code) && x.severity == Severity::Note) {
                        x.severity = Severity::Warning;
                        ++b.warnings;
                        --b.notes;
                        break;
                    }
            std::size_t ua = 0, ub = 0;
            if (auto built = compileChart(text, d, {}); built.ok()) {
                ua = unplayedControls(readerDiagnostics(built.value().doc, false)).size();
                ub = unplayedControls(readerDiagnostics(built.value().doc, true)).size();
            }
            const auto strict = [](const ChartCheck& c) { return !c.accepted ? 4 : c.warnings > 0 ? 5 : 0; };
            if (a.accepted != b.accepted || a.errors != b.errors || a.warnings != b.warnings || ua != ub || strict(a) != strict(b)) {
                ++bad;
                if (!plant)
                    std::printf("chart_marks_check: %s (%s): accepted %d/%d errors %d/%d warnings %d/%d unplayed %zu/%zu\n", f.filename().string().c_str(),
                                dialectName(d), a.accepted, b.accepted, a.errors, b.errors, a.warnings, b.warnings, ua, ub);
            }
            notesAdded += b.notes - a.notes;
            ++charts;
        }
    return bad;
}

// ---- taught marks (ledger AC-1) ----
std::string song(const std::string& body, const std::string& metre = "4/4", const std::string& swing = "50", const std::string& head = "") {
    return "SONG \"t\"\nTEMPO 100\nMETRE " + metre + "\nSWING " + swing + "\nKEY C D E F G A B\n" + head + body + "END OF SONG\n";
}
const std::string kRun16 = "C4 1 D4 1 E4 1 F4 1 G4 1 A4 1 B4 1 C5 1 D5 1 E5 1 F5 1 G5 1 A5 1 B5 1 C6 1 D6 1";
const std::string kRun12 = "C4 1 D4 1 E4 1 F4 1 G4 1 A4 1 B4 1 C5 1 D5 1 E5 1 F5 1 G5 1";
const std::string kS16 = "C4 D4 E4 F4 G4 A4 B4 C5 C4 D4 E4 F4 G4 A4 B4 C5";
const std::string kOne = "SECTION \"A\" bars=1\n1 a\n";
const std::string kTwo = "SECTION \"A\" bars=2\n1-2 a\n";

enum class Kind {
    Effect,   // the mark changes the MIDI against the chart without it, or `written` has the remark and `other` has not
    Meaning,  // `written` plays as `other` (the meaning spelled out), or `written` has the remark
    Refused,  // the chart is refused (an error names the line)
};
struct Taught {
    const char* name;
    Kind kind;
    std::string written, other, code;
    bool soundPrograms = false;
};

std::vector<Taught> taughtRows() {
    const std::string hand = "PAT hand CONGA\nconga x... x... x... x...\nPAT beat KIT\nkick x... .... x... ....\n";
    const std::string copyBase = "PAT a EP\nM " + kRun16 + "\n";
    return {
        {"! on M", Kind::Effect, song("PAT a EP\nM C4! 4 E4 4 G4 8\n" + kOne), song("PAT a EP\nM C4 4 E4 4 G4 8\n" + kOne), ""},
        {"' on M", Kind::Effect, song("PAT a EP\nM C4' 4 E4 4 G4 8\n" + kOne), song("PAT a EP\nM C4 4 E4 4 G4 8\n" + kOne), ""},
        {"! on G", Kind::Effect, song("PAT a BASS\nG x.x.x.x. ........ : E1! E1 E1 E1\n" + kOne),
         song("PAT a BASS\nG x.x.x.x. ........ : E1 E1 E1 E1\n" + kOne), ""},
        {"' on G", Kind::Effect, song("PAT a BASS\nG x.x.x.x. ........ : E1' E1 E1 E1\n" + kOne),
         song("PAT a BASS\nG x.x.x.x. ........ : E1 E1 E1 E1\n" + kOne), "chart.mark.short_ignored"},
        {"! on S", Kind::Effect, song("PAT a EP\nS C4! D4 E4 F4 G4 A4 B4 C5 C4 D4 E4 F4 G4 A4 B4 C5\n" + kOne),
         song("PAT a EP\nS C4 D4 E4 F4 G4 A4 B4 C5 C4 D4 E4 F4 G4 A4 B4 C5\n" + kOne), ""},
        {"' on S", Kind::Effect, song("PAT a EP\nS C4' D4 E4 F4 G4 A4 B4 C5 C4 D4 E4 F4 G4 A4 B4 C5\n" + kOne),
         song("PAT a EP\nS C4 D4 E4 F4 G4 A4 B4 C5 C4 D4 E4 F4 G4 A4 B4 C5\n" + kOne), "chart.mark.short_ignored"},
        {"! on N", Kind::Effect, song("PAT a EP\nN 1:2:C4!:80 9:4:G4:80\n" + kOne), song("PAT a EP\nN 1:2:C4:80 9:4:G4:80\n" + kOne),
         "chart.mark.exact_ignored"},
        {"' on N", Kind::Effect, song("PAT a EP\nN 1:2:C4':80 9:4:G4:80\n" + kOne), song("PAT a EP\nN 1:2:C4:80 9:4:G4:80\n" + kOne),
         "chart.mark.exact_ignored"},
        {"@ sets the loudness from there on", Kind::Meaning, song("PAT a EP\nM @60 C4 8 E4 8\nM G4 8 C5 8\n" + kTwo),
         song("PAT a EP\nM @60 C4 8 E4 8\nM @60 G4 8 C5 8\n" + kTwo), "chart.velocity.not_carried"},
        {"@ later in the line", Kind::Meaning, song("PAT a EP\nM @60 C4 8 E4 8\nM G4 4 @60 C5 4 E5 8\n" + kTwo),
         song("PAT a EP\nM @60 C4 8 E4 8\nM @60 G4 4 C5 4 E5 8\n" + kTwo), "chart.velocity.late_at"},  // the code the check gives here
        {"over replaces what this lane plays", Kind::Meaning, song(hand + "SECTION \"A\" bars=1\n1 hand\n1 beat over\n"),
         song(hand + "SECTION \"A\" bars=1\n1 beat over\n1 hand\n"), "chart.note.over_kit"},
        {"len= on S lines", Kind::Effect, song("PAT a EP len=0.5\nS " + kS16 + "\n" + kOne),
         song("PAT a EP\nS " + kS16 + "\n" + kOne), ""},
        {"len= on G hits", Kind::Effect, song("PAT a BASS len=0.5\nG x.x.x.x. ........ : E1 E1 E1 E1\n" + kOne),
         song("PAT a BASS\nG x.x.x.x. ........ : E1 E1 E1 E1\n" + kOne), ""},
        {"len= on M lines", Kind::Effect, song("PAT a SYNB len=0.5\nM C2 4 E2 4 G2 8\n" + kOne), song("PAT a SYNB\nM C2 4 E2 4 G2 8\n" + kOne),
         "chart.option.len_unused"},
        {"len= on drum rows", Kind::Effect, song("PAT a KIT len=0.5\nkick x... x... x... x...\n" + kOne),
         song("PAT a KIT\nkick x... x... x... x...\n" + kOne), "chart.option.len_unused"},
        {"vel= on a pattern", Kind::Effect, song("PAT a EP vel=-8\nM C4 16\n" + kOne), song("PAT a EP\nM C4 16\n" + kOne), ""},
        {"vel= on a copy", Kind::Effect, song(copyBase + "PAT b = a vel=-8\nSECTION \"A\" bars=2\n1 a\n2 b\n"),
         song(copyBase + "PAT b = a\nSECTION \"A\" bars=2\n1 a\n2 b\n"), "chart.option.copy_unused"},
        {"len= on a copy", Kind::Effect, song("PAT a EP\nS " + kS16 + "\nPAT b = a len=0.5\nSECTION \"A\" bars=2\n1 a\n2 b\n"),
         song("PAT a EP\nS " + kS16 + "\nPAT b = a\nSECTION \"A\" bars=2\n1 a\n2 b\n"), "chart.option.copy_unused"},
        {"swing= on a copy", Kind::Effect, song(copyBase + "PAT b = a swing=60\nSECTION \"A\" bars=2\n1 a\n2 b\n"),
         song(copyBase + "PAT b = a\nSECTION \"A\" bars=2\n1 a\n2 b\n"), ""},
        {"late= on a copy", Kind::Effect, song(copyBase + "PAT b = a late=20\nSECTION \"A\" bars=2\n1 a\n2 b\n"),
         song(copyBase + "PAT b = a\nSECTION \"A\" bars=2\n1 a\n2 b\n"), ""},
        {"swing= on a pattern", Kind::Effect, song("PAT a EP swing=60\nM " + kRun16 + "\n" + kOne), song("PAT a EP\nM " + kRun16 + "\n" + kOne), ""},
        {"late= on a pattern", Kind::Effect, song("PAT a EP late=20\nM " + kRun16 + "\n" + kOne), song("PAT a EP\nM " + kRun16 + "\n" + kOne), ""},
        {"SWING in 4/4", Kind::Effect, song("PAT a EP\nM " + kRun16 + "\n" + kOne, "4/4", "60"), song("PAT a EP\nM " + kRun16 + "\n" + kOne), ""},
        {"SWING in 3/4", Kind::Effect, song("PAT a EP\nM " + kRun12 + "\n" + kOne, "3/4", "60"), song("PAT a EP\nM " + kRun12 + "\n" + kOne, "3/4"), ""},
        {"SWING in 6/8", Kind::Effect, song("PAT a EP\nM " + kRun12 + "\n" + kOne, "6/8", "60"), song("PAT a EP\nM " + kRun12 + "\n" + kOne, "6/8"),
         "chart.swing.compound_metre"},
        {"LAYER", Kind::Effect, song("PAT horn TPT\nM C5 4 E5 4 G5 8\nSECTION \"A\" bars=1\n1 horn\n", "4/4", "50", "LAYER SAX from TPT up=-12\n"),
         song("PAT horn TPT\nM C5 4 E5 4 G5 8\nSECTION \"A\" bars=1\n1 horn\n"), ""},
        {"LAYER where the lane has a pattern", Kind::Effect,
         song("PAT horn TPT\nM C5 4 E5 4 G5 8\nPAT alto SAX\nM E4 16\nSECTION \"A\" bars=1\n1 horn, alto\n", "4/4", "50", "LAYER SAX from TPT up=-12\n"),
         song("PAT horn TPT\nM C5 4 E5 4 G5 8\nPAT alto SAX\nM E4 16\nSECTION \"A\" bars=1\n1 horn, alto\n"), "chart.note.layer_skipped"},
        {"mute", Kind::Effect, song("PAT a EP\nM " + kRun16 + "\nSECTION \"A\" bars=1\n1 a\n1:9-16 mute EP\n"), song("PAT a EP\nM " + kRun16 + "\n" + kOne), ""},
        {"SOUND (exported with --sound-programs)", Kind::Effect, song("PAT a EP\nM C4 16\n" + kOne, "4/4", "50", "SOUND EP 5\n"),
         song("PAT a EP\nM C4 16\n" + kOne), "", true},
        {"X' in a grid", Kind::Refused, song("PAT a BASS\nG X'x.x.x. ........ : E1 E1 E1 E1\n" + kOne), "", ""},
    };
}

using Filter = std::function<void(std::vector<Diagnostic>&)>;

// "" when the row holds, else why not.
std::string taughtProblem(const Taught& t, const Filter& filter) {
    ExpandOptions o;
    o.soundPrograms = t.soundPrograms;
    ChartCheck cw = checkChart(t.written, Dialect::Funk);
    if (filter) filter(cw.findings);
    if (t.kind == Kind::Refused) return cw.accepted ? "accepted, so the mark is silent" : "";
    auto w = compileChart(t.written, Dialect::Funk, o);
    auto x = compileChart(t.other, Dialect::Funk, o);
    if (!w.ok() || !x.ok() || !cw.accepted || !checkChart(t.other, Dialect::Funk).accepted) return "a chart of the row does not compile";
    const bool same = w.value().smf == x.value().smf;
    const bool remark = !t.code.empty() && hasCode(cw.findings, t.code);
    if (t.kind == Kind::Meaning) return same || remark ? "" : "plays otherwise than the sheet says, with no remark";
    if (!same) return "";
    ChartCheck co = checkChart(t.other, Dialect::Funk);
    if (filter) filter(co.findings);
    return remark && !hasCode(co.findings, t.code) ? "" : "no effect and no remark";
}

int taughtFails(const Filter& filter, bool loud) {
    int bad = 0;
    for (const auto& t : taughtRows()) {
        const std::string why = taughtProblem(t, filter);
        if (why.empty()) continue;
        ++bad;
        if (loud) std::printf("chart_marks_check: taught '%s': %s\n", t.name, why.c_str());
    }
    return bad;
}

}  // namespace

MG_TEST_MAIN_ARGS(chart_marks_check, int argc, char** argv) {
    CK(argc >= 3);
    const std::string mode = argv[1];
    const fs::path root = argv[2];
    if (mode == "remarks") {
        int fires = 0, cleans = 0;
        CK(remarkRows(root, {}, true, fires, cleans) == 0);
        CK(fires >= 11 && cleans >= 13);
        // the JSON of a check names the new codes with their severities and the new rules versions
        const ChartCheck c = checkChart(slurp(root / "chart_marks" / "funk.over_kit.fire.mgchart"), Dialect::Funk);
        bool note = false;
        const Json report = checkJson(c);
        for (const Json& f : report["findings"].asArray())
            note = note || (f["code"].asString() == "chart.note.over_kit" && f["severity"].asString() == "note");
        CK(note && checkJson(c)["rules"].asString() == std::string("mgchart-check/16"));
        const ChartCheck v3 = checkChart(slurp(root / "chart_marks" / "funk.exact_marks_v3.fire.mgchart"), Dialect::Funk);
        CK(checkJson(v3)["rules"].asString() == std::string("mgchart-check/18"));
        // the seven notes are notes and no unplayed authored control (lead's decision 1 of 23 December)
        for (const char* code : {"chart.note.over_kit", "chart.note.layer_skipped", "chart.mark.exact_ignored", "chart.option.len_unused",
                                 "chart.option.copy_unused", "chart.swing.compound_metre", "chart.velocity.late_at"})
            CK(isMarksNoteCode(code) && !isUnplayedControlCode(code));
        CK(isMarksNoteCode("chart.note.louder_hit_lost") && !isUnplayedControlCode("chart.note.louder_hit_lost"));  // MG-4221
        CK(!isMarksNoteCode("chart.velocity.not_carried") && isUnplayedControlCode("chart.velocity.not_carried"));
        std::printf("chart_marks_check remarks: %d fire, %d no-fire\nchart_marks_check remarks: OK\n", fires, cleans);
        return 0;
    }
    if (mode == "counts") {
        int charts = 0, added = 0;
        CK(countDiffs(root, false, charts, added) == 0);
        CK(charts >= 100 && added > 0);  // the notes do appear, and change no count
        std::printf("chart_marks_check counts: %d charts, %d notes added, no count changed\nchart_marks_check counts: OK\n", charts, added);
        return 0;
    }
    if (mode == "bytes") {
        int golden = 0;
        for (const auto& r : rows(root / "chart_marks" / "midi-golden.tsv")) {
            CK(r.size() == 3);
            const auto dialect = dialectFromName(r[1]);
            CK(dialect.has_value());
            ExpandOptions o;
            o.credit = "MG Chart";  // midi-export's credit for a standalone chart
            auto out = compileChart(slurp(root / "chart_marks" / r[0]), *dialect, o);
            CK(out.ok());
            const std::string sha = sha256Hex(out.value().smf);
            if (sha != r[2]) std::printf("chart_marks_check: MIDI of %s changed: %s\n", r[0].c_str(), sha.c_str());
            CK(sha == r[2]);
            ++golden;
        }
        CK(golden >= 24);
        std::printf("chart_marks_check bytes: %d charts, the MIDI bytes stay as before MG-4187\nchart_marks_check bytes: OK\n", golden);
        return 0;
    }
    if (mode == "taught") {
        CK(taughtFails({}, true) == 0);
        // reader V 4187-8: a LAYER whose source lane is silent in the section loses nothing, so it gets no note; with the
        // source lane playing, the same section gets it
        const std::string busy = "PAT alto SAX\nM E4 16\n";
        const std::string layer = "LAYER SAX from TPT up=-12\n";
        const ChartCheck silent = checkChart(song(busy + "SECTION \"A\" bars=1\n1 alto\n", "4/4", "50", layer), Dialect::Funk);
        CK(silent.accepted && !hasCode(silent.findings, "chart.note.layer_skipped"));
        const ChartCheck plays =
            checkChart(song("PAT horn TPT\nM C5 4 E5 4 G5 8\n" + busy + "SECTION \"A\" bars=1\n1 horn, alto\n", "4/4", "50", layer), Dialect::Funk);
        CK(plays.accepted && hasCode(plays.findings, "chart.note.layer_skipped"));
        std::printf("chart_marks_check taught: %zu rows, each changes the MIDI or has its remark\nchart_marks_check taught: OK\n",
                    taughtRows().size());
        return 0;
    }
    if (mode == "planted") {
        int fires = 0, cleans = 0;
        const auto add = [](std::vector<Diagnostic>& fs, const char* code, int line, Severity s) {
            Diagnostic d;
            d.code = code;
            d.severity = s;
            d.span.line = line;
            d.message = "line " + std::to_string(line) + ": planted";
            fs.push_back(d);
        };
        // 1. a KIT-over count that also counts the KIT pattern's own notes
        CK(remarkRows(root, [](const std::string& f, std::vector<Diagnostic>& fs) {
               if (f != "funk.over_kit.fire.mgchart") return;
               for (auto& d : fs)
                   if (d.code == "chart.note.over_kit") d.message += ", 2 note(s) of pattern beat on KICK";
           }, false, fires, cleans) == 1);
        // 2. a LAYER note for a LAYER that plays
        CK(remarkRows(root, [&](const std::string& f, std::vector<Diagnostic>& fs) {
               if (f == "funk.layer_skipped.clean.mgchart") add(fs, "chart.note.layer_skipped", 6, Severity::Note);
           }, false, fires, cleans) == 1);
        // 3. each note made also without its mark
        const std::vector<std::pair<const char*, const char*>> without = {{"funk.exact_marks.clean.mgchart", "chart.mark.exact_ignored"},
                                                                          {"funk.len_unused.clean.mgchart", "chart.option.len_unused"},
                                                                          {"funk.copy_unused.clean.mgchart", "chart.option.copy_unused"},
                                                                          {"funk.swing_compound.clean.mgchart", "chart.swing.compound_metre"}};
        for (const auto& [file, code] : without)
            CK(remarkRows(root, [&](const std::string& f, std::vector<Diagnostic>& fs) {
                   if (f == file) add(fs, code, 6, Severity::Note);
               }, false, fires, cleans) == 1);
        // 4. the late-@ line not listed
        CK(remarkRows(root, [](const std::string& f, std::vector<Diagnostic>& fs) {
               if (f == "funk.at_late.fire.mgchart") std::erase_if(fs, [](const Diagnostic& d) { return d.code == "chart.velocity.late_at"; });
           }, false, fires, cleans) == 1);
        // 5. the taught table without the short-mark warning: the ' rows on G and S lines fail
        const int dropped = taughtFails([](std::vector<Diagnostic>& fs) {
            std::erase_if(fs, [](const Diagnostic& d) { return d.code == "chart.mark.short_ignored"; });
        }, false);
        CK(dropped == 2);
        // 6. the taught table without the over_kit note: the over row fails
        CK(taughtFails([](std::vector<Diagnostic>& fs) {
               std::erase_if(fs, [](const Diagnostic& d) { return d.code == "chart.note.over_kit"; });
           }, false) == 1);
        // 7. one remark back to a warning: a count changes
        int charts = 0, added = 0;
        CK(countDiffs(root, true, charts, added) > 0);
        std::printf("chart_marks_check planted: every planted fault is caught\nchart_marks_check planted: OK\n");
        return 0;
    }
    std::printf("chart_marks_check: unknown mode %s\n", mode.c_str());
    return 2;
}
