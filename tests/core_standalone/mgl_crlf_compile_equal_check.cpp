// MG-1979: mgl.crlf_compile_equal (specs/1979-mg-1979-mgl-plan-and-diagnostics-system-persist-part-2).
//   mgl_crlf_compile_equal_check <plan folder>...
// Every plan of the folders (*.mgl; *.json of a folder take part in the song case only) is read in four line-ending
// forms: LF, CRLF (every "\n" -> "\r\n"), CR (every "\n" -> "\r") and mixed (line i ends with "\n", "\r\n", "\r" in turn).
// Cases: song (same composition hash and SMF bytes as LF), format (same canonical text), ai_reply (a fenced and a
// header-line reply extract to text that compiles to the LF song and keeps its carriage returns), diagnostics (same
// code, severity, message, line and column from checkPlan and lintPlan), fixes (each offered fix, applied and turned to
// LF, equals the LF result), fix_line_ending (a fix in a CRLF text writes CRLF, also where a block is closed at the
// end of the text; the LF fixes are byte-equal to the goldens). Qt-free, offline; the folders are only read.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/analysis/transform_suite.h"
#include "midigenesis/core/paths.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/fixits.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/lint.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/llm_song_plan.h"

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

std::string readText(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

std::string toLf(std::string t) {
    std::string out;
    for (std::size_t i = 0; i < t.size(); ++i) {
        if (t[i] == '\r') {
            out += '\n';
            if (i + 1 < t.size() && t[i + 1] == '\n') ++i;
        } else {
            out += t[i];
        }
    }
    return out;
}

// form: 0 LF, 1 CRLF, 2 CR, 3 mixed.
std::string inForm(const std::string& lf, int form) {
    if (form == 0) return lf;
    std::string out;
    int line = 0;
    for (char c : lf) {
        if (c != '\n') {
            out += c;
            continue;
        }
        const int kind = form == 3 ? line % 3 : form == 1 ? 1 : 2;
        out += kind == 0 ? "\n" : kind == 1 ? "\r\n" : "\r";
        ++line;
    }
    return out;
}
const char* const kForms[] = {"LF", "CRLF", "CR", "mixed"};

struct Plan {
    std::string name, lf;
    bool json = false, planted = false;
};

struct Song {
    bool ok = false;
    std::string hash;
    std::vector<std::uint8_t> smf;
};

Song songOf(const std::string& text) {
    Song s;
    auto p = mgl::parseAny(text);
    if (!p.ok()) return s;
    mgl::CompileOptions o;
    o.seed = 1;
    auto r = mgl::compile(*p.document, o);
    if (!r.ok()) return s;
    s.ok = true;
    s.hash = analysis::compositionSha256(*r.composition);
    s.smf = midi::writeSmf(midi::compositionToSmf(*r.composition));
    return s;
}

using DiagKey = std::tuple<std::string, int, std::string, int, int>;
std::vector<DiagKey> diagnosticsOf(const std::string& text) {
    std::vector<DiagKey> out;
    const auto c = mgl::checkPlan(text);
    for (const auto& d : c.diagnostics) out.emplace_back(d.code, static_cast<int>(d.severity), d.message, d.location.line, d.location.column);
    if (c.document)
        for (const auto& f : mgl::lintPlan(*c.document).findings)
            out.emplace_back(f.rule, static_cast<int>(f.severity), f.message, f.location.line, f.location.column);
    return out;
}

// The fixes offered for a text, in diagnostic order.
std::vector<mgl::Fix> fixesOf(const std::string& text) {
    auto c = mgl::checkPlan(text);
    mgl::attachFixes(c.diagnostics, text);
    std::vector<mgl::Fix> out;
    for (const auto& d : c.diagnostics)
        for (const auto& f : d.fixes) out.push_back(f);
    return out;
}

std::string applied(const std::string& text, const mgl::Fix& f) {
    auto r = mgl::applyFix(text, f);
    return r.ok() ? r.value() : std::string();
}

bool noBareLf(const std::string& t) {
    for (std::size_t i = 0; i < t.size(); ++i)
        if (t[i] == '\n' && (i == 0 || t[i - 1] != '\r')) return false;
    return true;
}
}  // namespace

MG_TEST_MAIN_ARGS(mgl_crlf_compile_equal_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("usage: mgl_crlf_compile_equal_check <plan folder>...\n");
        return 2;
    }
    std::vector<Plan> plans;
    for (int a = 1; a < argc; ++a) {
        const fs::path dir = pathFromUtf8(argv[a]);
        const bool planted = dir.filename() == "mg1979";
        std::vector<fs::path> files;
        for (const auto& e : fs::directory_iterator(dir))
            if (e.is_regular_file() && (e.path().extension() == ".mgl" || (e.path().extension() == ".json" && e.path().filename() != "manifest.json" &&
                                                                         e.path().filename() != "cases.json" && e.path().filename() != "oracle.json")))
                files.push_back(e.path());
        std::sort(files.begin(), files.end());
        for (const auto& f : files) {
            Plan p{pathToUtf8(f.filename()), toLf(readText(f)), f.extension() == ".json", planted};
            plans.push_back(std::move(p));
        }
    }

    // song: every plan that compiles in LF compiles to the same song in every form.
    int compiled = 0;
    for (const auto& p : plans) {
        const Song lf = songOf(p.lf);
        if (!lf.ok) continue;
        ++compiled;
        for (int f = 1; f < 4; ++f) {
            const Song s = songOf(inForm(p.lf, f));
            check(s.ok && s.hash == lf.hash && s.smf == lf.smf, "song: " + p.name + " " + kForms[f] + " gives the LF song");
        }
    }
    std::printf("song: %d plans compiled\n", compiled);
    check(compiled >= 12, "song: at least 12 plans compiled (SC-001)");

    // format: the canonical text of every text plan is the same in every form.
    for (const auto& p : plans) {
        if (p.json) continue;
        const auto lf = mgl::formatSource(p.lf, mgl::OutputForm::Text);
        if (!lf.ok()) continue;
        for (int f = 1; f < 4; ++f) {
            const auto r = mgl::formatSource(inForm(p.lf, f), mgl::OutputForm::Text);
            check(r.ok() && *r.text == *lf.text, "format: " + p.name + " " + kForms[f]);
        }
    }

    // ai_reply: a fenced and a header-line reply in each line ending.
    {
        const Plan* ref = nullptr;
        for (const auto& p : plans)
            if (!p.json && songOf(p.lf).ok) {
                ref = &p;
                break;
            }
        check(ref != nullptr, "ai_reply: a compiling text plan");
        if (ref) {
            const Song lf = songOf(ref->lf);
            for (const std::string& lfReply : {"Here is the plan:\n```mgl\n" + ref->lf + "```\nEnjoy.\n", "Here is the plan:\n" + ref->lf}) {
                for (int f = 0; f < 4; ++f) {
                    const std::string reply = inForm(lfReply, f);
                    const auto text = orch::extractMgl(reply);
                    check(text.has_value(), std::string("ai_reply: extracted in ") + kForms[f]);
                    if (!text) continue;
                    const Song s = songOf(*text);
                    check(s.ok && s.hash == lf.hash, std::string("ai_reply: compiles to the LF song in ") + kForms[f]);
                    if (f == 1 || f == 2) check(text->find('\r') != std::string::npos, std::string("ai_reply: the text keeps its carriage returns in ") + kForms[f]);
                }
            }
        }
    }

    // diagnostics: the planted plans give the same diagnostics in every form.
    int withDiagnostics = 0;
    for (const auto& p : plans) {
        if (!p.planted || p.json) continue;
        const auto lf = diagnosticsOf(p.lf);
        if (!lf.empty()) ++withDiagnostics;
        for (int f = 1; f < 4; ++f) {
            const auto ds = diagnosticsOf(inForm(p.lf, f));
            check(ds == lf, "diagnostics: " + p.name + " " + kForms[f] + " (" + std::to_string(ds.size()) + " against " + std::to_string(lf.size()) + ")");
        }
    }
    std::printf("diagnostics: %d planted plans gave diagnostics\n", withDiagnostics);
    check(withDiagnostics >= 8, "diagnostics: at least 8 planted plans gave diagnostics (SC-002)");

    // fixes: each fix offered in LF, applied in each form and turned to LF, equals the LF result.
    int fixes = 0;
    for (const auto& p : plans) {
        if (!p.planted || p.json) continue;
        const auto lfFixes = fixesOf(p.lf);
        for (int f = 1; f < 4; ++f) {
            const std::string text = inForm(p.lf, f);
            const auto formFixes = fixesOf(text);
            check(formFixes.size() == lfFixes.size(), "fixes: " + p.name + " " + kForms[f] + " offers as many fixes as LF");
            for (std::size_t i = 0; i < lfFixes.size() && i < formFixes.size(); ++i) {
                const auto a = mgl::applyFix(p.lf, lfFixes[i]);
                const auto b = mgl::applyFix(text, formFixes[i]);
                check(a.ok() && b.ok() && toLf(b.value()) == a.value(), "fixes: " + p.name + " fix " + std::to_string(i) + " in " + kForms[f]);
                if (f == 1 && b.ok()) check(noBareLf(b.value()), "fix_line_ending: " + p.name + " fix " + std::to_string(i) + " keeps CRLF");
                if (f == 1) ++fixes;
            }
        }
    }
    std::printf("fixes: %d fixes compared in CRLF\n", fixes);
    check(fixes >= 3, "fixes: the planted plans offer fixes");

    // fix_line_ending: the LF fixes are byte-equal to the result before this feature.
    for (const auto& p : plans) {
        if (!p.planted) continue;
        if (p.name == "missing_header.mgl") {
            const auto fx = fixesOf(p.lf);
            check(!fx.empty() && applied(p.lf, fx.front()) == "MGL 1\n" + p.lf, "fix_line_ending: missing header golden (LF)");
        }
        if (p.name == "unclosed_block.mgl") {
            const auto fx = fixesOf(p.lf);
            const std::string golden =
                "MGL 1\nKEY C_MAJOR\nTEMPO 100\nSECTION A 4 BARS\nHARMONY main { C | F | G | C }\nTRACK LEAD { ENGINE contour_arch; ROLE LEAD; REGISTER C4..C6\n}\nSECTION B 4 BARS\n";
            check(!fx.empty() && applied(p.lf, fx.front()) == golden, "fix_line_ending: unclosed block golden (LF)");
        }
    }

    // fix_line_ending: a block that is still open at the end of the text is closed there, with the line ending of FR-004
    // (CRLF in a CRLF text, else LF; T011 F3). Once with a line break at the end of the text and once without.
    for (const bool lastBreak : {true, false}) {
        const std::string lf = std::string("MGL 1\nKEY C_MAJOR\nTEMPO 100\nSECTION A 4 BARS\nTRACK LEAD {\n  ENGINE contour_arch") + (lastBreak ? "\n" : "");
        for (int f = 0; f < 3; ++f) {
            const std::string text = inForm(lf, f), eol = f == 1 ? "\r\n" : "\n";
            const std::string want = text + (lastBreak ? "}" + eol : eol + "}");
            bool closed = false;
            for (const auto& fix : fixesOf(text)) closed = closed || applied(text, fix) == want;
            check(closed, std::string("fix_line_ending: a block open at the end of the text is closed in ") + kForms[f] +
                              (lastBreak ? ", with a last line break" : ", without a last line break"));
        }
    }

    if (failures) return 1;
    std::printf("mgl_crlf_compile_equal_check: OK\n");
    return 0;
}
