// Qt-free MGL development fold diagnostic check (MG-1071 US5): links only mg_core.
// A THEME with DEVELOPMENT SEQUENTIAL whose second statement moves both G9 notes a scale step above 127: with the option
// off the notes and diagnostics equal the no-option compile; with it on there is exactly one mgl.compile.development_fold
// warning (count 2, theme, statement 2, development, location of the theme). DEVELOPMENT NONE and a theme that never
// folds give none. Notes never change with the option.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <initializer_list>
#include <string>

#include "midigenesis/core/project.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;

std::string plan(const char* motif, const char* development) {
    return std::string("MGL 1\nKEY C_MAJOR\nTEMPO 100\nMETER 4/4\nSECTION A 2 BARS\nHARMONY { C | C }\nTHEME T { MOTIF ") + motif +
           "; RHYTHM 1/2 1/2; DEVELOPMENT " + development + " }\nTRACK LEAD { THEME T }\n";
}

std::size_t folds(const mgl::CompileResult& r, const mgl::Diagnostic** first) {
    std::size_t n = 0;
    for (const auto& d : r.diagnostics)
        if (d.code == "mgl.compile.development_fold") {
            if (n == 0 && first) *first = &d;
            ++n;
        }
    return n;
}

std::string diagText(const mgl::CompileResult& r) {
    std::string o;
    for (const auto& d : r.diagnostics) o += d.code + "|" + d.message + "|" + d.path + "\n";
    return o;
}

}  // namespace

MG_TEST_MAIN(mgl_fold_core_check) {
    auto doc = mgl::parseText(plan("G9 G9", "SEQUENTIAL"));
    if (!doc.ok()) for (const auto& d : doc.diagnostics) std::fprintf(stderr, "%s: %s\n", d.code.c_str(), d.message.c_str());
    CHECK(doc.ok());
    mgl::CompileOptions off;
    const auto plain = mgl::compile(*doc.document);
    const auto r0 = mgl::compile(*doc.document, off);
    if (!r0.ok()) std::fprintf(stderr, "%s", diagText(r0).c_str());
    CHECK(r0.ok() && plain.ok());
    CHECK(folds(r0, nullptr) == 0);
    CHECK(diagText(r0) == diagText(plain) && projectText(*r0.composition) == projectText(*plain.composition));
    mgl::CompileOptions on;
    on.developmentFoldDiagnostics = true;
    const auto r1 = mgl::compile(*doc.document, on);
    CHECK(r1.ok());
    const mgl::Diagnostic* d = nullptr;
    CHECK(folds(r1, &d) == 1);
    std::printf("fold warning: %s (%s, line %d)\n", d->message.c_str(), d->path.c_str(), d->location.line);
    CHECK(d->severity == mgl::Severity::Warning);
    CHECK(d->message == "theme T statement 2: DEVELOPMENT SEQUENTIAL folded 2 pitch(es) by octaves into 0..127" ||
          d->message == "theme T statement 2: DEVELOPMENT sequential folded 2 pitch(es) by octaves into 0..127");
    CHECK(d->path == "/themes/0/development" && d->location.line == doc.document->themes[0].loc.line);
    CHECK(projectText(*r1.composition) == projectText(*r0.composition));  // notes unchanged by the option
    for (const char* p : std::initializer_list<const char*>{"NONE", nullptr}) {
        auto other = mgl::parseText(p ? plan("G9 G9", p) : plan("C5 E5", "SEQUENTIAL"));
        CHECK(other.ok());
        const auto r = mgl::compile(*other.document, on);
        CHECK(r.ok() && folds(r, nullptr) == 0);
    }
    std::printf("mgl_fold_check: OK\n");
    return 0;
}
