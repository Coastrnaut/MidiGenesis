// MG-2238 (specs/2238-mg-2238-mgl-plan-and-diagnostics-musician-create-part-1-of-2-continu): a musician's plan
// handling. Usage: mgl_musician_check <recognise|quote|range> <fixture folder>. Prints "mgl_musician_check: OK".
//   recognise  classifyInput by content: a plan as .txt, with no extension, as JSON, after a BOM and a comment -> MGL;
//              a .txt whose header does not parse and a song-text file -> song text; MIDI (also with "MGL 1" bytes) -> MIDI;
//              the metrics reader refuses a plan with input.mgl_plan.
//   quote      diagnosticQuote over planted lexer, parser, semantic, arrangement and lint diagnostics.
//   range      every seeded text fix (tests/r6/mgl/fixits/fixit_seeds.h): applyFix keeps the text outside the edit ranges
//              byte-equal and holds each replacement; overlapping edits give fix.overlap. The undo half of AC-4 belongs
//              to the studio window split.
// Qt-free, offline; fixtures are only read.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "../r6/mgl/fixits/fixit_seeds.h"
#include "midigenesis/analysis/metrics_batch.h"
#include "midigenesis/core/paths.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/diagnostic.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/fixits.h"
#include "midigenesis/mgl/input_kind.h"
#include "midigenesis/mgl/lint.h"
#include "midigenesis/mgl/parser.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
using namespace mg;
namespace fs = std::filesystem;

std::string readText(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

void recognise(const fs::path& dir) {
    struct Case {
        const char* file;
        mgl::InputKind kind;
    };
    const Case cases[] = {{"plan.txt", mgl::InputKind::MglText},           {"plan_no_extension", mgl::InputKind::MglText},
                          {"plan.json", mgl::InputKind::MglJson},          {"bom_comment.txt", mgl::InputKind::MglText},
                          {"block_comment.txt", mgl::InputKind::MglText},
                          {"broken_header.txt", mgl::InputKind::SongText}, {"mgl_bytes.mid", mgl::InputKind::Midi}};
    for (const auto& c : cases) {
        const fs::path p = dir / c.file;
        const auto k = mgl::classifyInput(readText(p), pathToUtf8(p));
        check(k == c.kind, std::string("recognise: ") + c.file + " is " + mgl::inputKindName(k) + ", expected " + mgl::inputKindName(c.kind));
        check(mgl::classifyFile(pathToUtf8(p)) == c.kind, std::string("recognise: classifyFile ") + c.file);
    }
    const fs::path songText = dir / "../../../midi/song_text/cold_press.txt";
    check(mgl::classifyFile(pathToUtf8(songText)) == mgl::InputKind::SongText, "recognise: a song-text file is song text");
    const fs::path midi = dir / "../../r6/smf_plausibility/tempo_1us.mid";
    check(mgl::classifyFile(pathToUtf8(midi)) == mgl::InputKind::Midi, "recognise: a MIDI file is MIDI");
    check(mgl::classifyFile(pathToUtf8(dir / "missing.txt")) == mgl::InputKind::Unknown, "recognise: an unreadable file is unknown");
    std::ostringstream notes;
    for (const char* f : {"plan.txt", "plan_no_extension", "plan.json"}) {
        auto r = analysis::openSongForAnalysis(pathToUtf8(dir / f), notes);
        check(!r.ok() && r.error().code == mgl::kInputMglPlanCode && r.error().message == mgl::kInputMglPlanMessage,
              std::string("recognise: openSongForAnalysis refuses ") + f);
    }
    auto song = analysis::openSongForAnalysis(pathToUtf8(songText), notes);
    check(song.ok() || song.error().code != mgl::kInputMglPlanCode, "recognise: a song-text file is read as before");
}

const char* kHead = "MGL 1\nCOMPOSITION \"Quote\"\nKEY C_MAJOR\nTEMPO 100\nSECTION A 4 BARS\nHARMONY main { C | F | G | C }\n";

std::vector<mgl::Diagnostic> allDiagnostics(const std::string& text) {
    auto c = mgl::checkPlan(text);
    std::vector<mgl::Diagnostic> out = c.diagnostics;
    if (c.document)
        for (const auto& f : mgl::lintPlan(*c.document).findings) {
            mgl::Diagnostic d;
            d.code = f.rule;
            d.severity = f.severity;
            d.message = f.message;
            d.location = f.location;
            d.path = f.path;
            out.push_back(d);
        }
    return out;
}

std::string lineOf(const std::string& t, int line) {
    std::istringstream in(t);
    std::string l;
    for (int i = 1; std::getline(in, l); ++i)
        if (i == line) return l;
    return {};
}

const mgl::Diagnostic* find(const std::vector<mgl::Diagnostic>& ds, const std::string& code, const std::string& what) {
    for (const auto& d : ds)
        if (d.code == code) return &d;
    std::string got;
    for (const auto& d : ds) got += " " + d.code;
    check(false, what + ": no " + code + " (got" + got + ")");
    return nullptr;
}

int planted = 0;
// "*" = a non-empty token of the diagnostic's line (or "end of file").
void expectQuote(const std::string& what, const std::string& text, const std::string& code, const std::string& expected) {
    const auto ds = allDiagnostics(text);
    const auto* d = find(ds, code, what);
    if (!d) return;
    ++planted;
    const std::string q = mgl::diagnosticQuote(*d, text);
    if (expected == "*")
        check(!q.empty() && (q == "end of file" || lineOf(text, d->location.line).find(q) != std::string::npos),
              "quote: " + what + " gives '" + q + "', a token of line " + std::to_string(d->location.line));
    else
        check(q == expected, "quote: " + what + " gives '" + q + "', expected '" + expected + "'");
}

void quote(const fs::path& dir) {
    const std::string pianno = readText(dir / "pianno.mgl");
    expectQuote("unknown instrument at 7:15", pianno, "mgl.arr.unknown_instrument", "pianno");
    {
        const auto ds = allDiagnostics(pianno);
        const auto* d = find(ds, "mgl.arr.unknown_instrument", "pianno location");
        check(d && d->location.line == 7 && d->location.column == 15, "quote: pianno is at 7:15");
    }
    expectQuote("unterminated string", "MGL 1\nCOMPOSITION \"Unterminated\nKEY C_MAJOR\n", "mgl.lex.unterminated_string", "\"Unterminated");
    expectQuote("unknown engine", std::string(kHead) + "TRACK LEAD { ENGINE contour_arc; ROLE LEAD; REGISTER C4..C6 }\n", "mgl.sem.unknown_engine",
                "contour_arc");
    expectQuote("unknown keyword", std::string(kHead) + "FOOBAR 3\n", "mgl.parse.unexpected_token", "*");
    expectQuote("bad number", "MGL 1\nCOMPOSITION \"Q\"\nTEMPO 1x0\n", "mgl.parse.expected", "*");
    expectQuote("end of file", "MGL 1\nCOMPOSITION", "mgl.parse.expected", "end of file");
    {
        const std::string longName(60, 'q');
        const std::string t = std::string(kHead) + "TRACK LEAD { ENGINE " + longName + "; ROLE LEAD; REGISTER C4..C6 }\n";
        const auto ds = allDiagnostics(t);
        if (const auto* d = find(ds, "mgl.sem.unknown_engine", "long name")) {
            ++planted;
            const std::string q = mgl::diagnosticQuote(*d, t);
            check(q.size() <= 40 && q.size() >= 4 && q.compare(q.size() - 3, 3, "...") == 0 && q.rfind("qqqq", 0) == 0,
                  "quote: a 60-byte name is clipped to 40 bytes with '...': '" + q + "'");
        }
    }
    {
        const std::string t = "MGL 1\nCOMPOSITION \"Q\"\n\x01 KEY C_MAJOR\n";
        const auto ds = allDiagnostics(t);
        bool any = false;
        for (const auto& d : ds)
            if (d.location.known() && d.location.line == 3) {
                const std::string q = mgl::diagnosticQuote(d, t);
                check(q.find('\x01') == std::string::npos, "quote: a control character is escaped: '" + q + "'");
                any = any || q == "\\x01";
            }
        check(any, "quote: the control character is quoted as \\x01");
        if (any) ++planted;
    }
    expectQuote("after UTF-8 text",
                std::string(kHead) + "TRACK LEAD { ENGINE contour_arch; ROLE LEAD; REGISTER C4..C6 }\n// caf\xC3\xA9\nTRACK BASS { ENGINE nope_bass; ROLE BASS }\n",
                "mgl.sem.unknown_engine", "nope_bass");
    expectQuote("a UTF-8 name", std::string(kHead) + "TRACK LEAD { ENGINE contour_arch; ROLE LEAD; INSTRUMENT caf\xC3\xA9_pianno; REGISTER C4..C6 }\n",
                "mgl.lex.non_ascii", "*");
    expectQuote("lint finding", std::string(kHead) + "TRACK LEAD { ENGINE contour_arch; ROLE LEAD }\n", "lint.register.missing", "*");
    {
        auto p = mgl::parseText(std::string(kHead) + "TRACK LEAD { ENGINE contour_arch; ROLE LEAD; INSTRUMENT piano; REGISTER C4..C6 }\n");
        check(p.document.has_value(), "quote: the JSON source plan parses");
        if (p.document) {
            std::string json = mgl::toJson(*p.document).dump();
            const auto at = json.find("\"piano\"");
            check(at != std::string::npos, "quote: the JSON plan names piano");
            if (at != std::string::npos) json.replace(at, 7, "\"pianno\"");
            const auto ds = allDiagnostics(json);
            if (const auto* d = find(ds, "mgl.arr.unknown_instrument", "JSON pointer")) {
                ++planted;
                const std::string q = mgl::diagnosticQuote(*d, json);
                check(!d->path.empty() && (d->location.known() ? !q.empty() : q == "\"pianno\""),
                      "quote: the JSON pointer " + d->path + " gives '" + q + "'");
            }
        }
    }
    {
        mgl::Diagnostic song;
        song.code = "mgl.sem.contradiction";
        song.message = "the song as a whole";
        check(mgl::diagnosticQuote(song, pianno).empty(), "quote: a song-level diagnostic has no quote");
        ++planted;
    }
    std::printf("quote: %d planted diagnostics\n", planted);
    check(planted >= 10, "quote: at least 10 planted diagnostics");
}

void range() {
    int fixes = 0;
    for (const auto& seed : fixtest::seededPlans()) {
        auto c = mgl::checkPlan(seed.text);
        auto ds = c.diagnostics;
        mgl::attachFixes(ds, seed.text);
        for (const auto& d : ds)
            for (const auto& f : d.fixes) {
                bool textFix = !f.edits.empty();
                for (const auto& e : f.edits) textFix = textFix && e.pointer.empty();
                if (!textFix) continue;
                auto r = mgl::applyFix(seed.text, f);
                if (!r.ok()) {
                    check(r.error().code == "fix.overlap", "range: " + seed.origin + ": applyFix fails only on overlap (" + r.error().code + ")");
                    continue;
                }
                ++fixes;
                std::vector<mgl::FixEdit> edits = f.edits;
                std::sort(edits.begin(), edits.end(), [](const mgl::FixEdit& a, const mgl::FixEdit& b) { return a.start < b.start; });
                const std::string& in = seed.text;
                const std::string& out = r.value();
                std::size_t inAt = 0, outAt = 0;
                bool same = true;
                for (const auto& e : edits) {
                    const std::size_t keep = e.start - inAt;
                    same = same && in.compare(inAt, keep, out, outAt, keep) == 0;
                    outAt += keep;
                    same = same && out.compare(outAt, e.replacement.size(), e.replacement) == 0;
                    outAt += e.replacement.size();
                    inAt = e.end;
                }
                same = same && in.compare(inAt, std::string::npos, out, outAt, std::string::npos) == 0;
                check(same, "range: " + seed.origin + " (" + seed.code + "): text outside the edits is unchanged");
            }
    }
    std::printf("range: %d text fixes checked\n", fixes);
    check(fixes >= 20, "range: the seeded plans offer text fixes");
    mgl::Fix overlap;
    overlap.rationale = "planted overlap";
    overlap.edits.push_back(mgl::FixEdit{2, 6, "x", {}, {}});
    overlap.edits.push_back(mgl::FixEdit{4, 8, "y", {}, {}});
    auto r = mgl::applyFix("0123456789", overlap);
    check(!r.ok() && r.error().code == "fix.overlap", "range: overlapping edits give fix.overlap");
    std::printf("undo: studio window split (MG-2238 notes)\n");
}
}  // namespace

MG_TEST_MAIN_ARGS(mgl_musician_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("usage: mgl_musician_check <recognise|quote|range> [fixture folder]\n");
        return 2;
    }
    const std::string mode = argv[1];
    const fs::path dir = argc > 2 ? pathFromUtf8(argv[2]) : fs::path();
    if (mode == "recognise") recognise(dir);
    else if (mode == "quote") quote(dir);
    else if (mode == "range") range();
    else {
        std::printf("unknown mode %s\n", mode.c_str());
        return 2;
    }
    if (failures) return 1;
    std::printf("mgl_musician_check: OK\n");
    return 0;
}
