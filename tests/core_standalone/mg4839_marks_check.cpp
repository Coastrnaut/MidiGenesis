// MG-4839 (specs/4839-mg-4839-marks-are-for-the-score): STACCATO, LEGATO, ACCENT, TENUTO and MARCATO in a PATCH are marks. Argument:
// sound | note | texts, then the repository root. Made-up plans only. Prints "mg4839_marks_check <case>: OK".
//   sound  plans that differ only in the mark have the same notes, lengths, velocities and MIDI file
//   note   compile says it once, for the first mark, and not at all without a mark
//   texts  the coverage page, the grammar export and docs/mgl/grammar.md say what a mark is and promise no other sound
#include "mg_test_main.h"

#include <cstdio>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/coverage.h"
#include "midigenesis/mgl/directives.h"
#include "midigenesis/mgl/grammar_export.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/midi/smf.h"

#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;

namespace {
const char* const kMarks[] = {"STACCATO", "LEGATO", "ACCENT", "TENUTO", "MARCATO"};

// One note with its own mark, two notes marked as a region.
std::string plan(const std::string& mark) {
    const std::string own = mark.empty() ? "" : " ARTICULATION " + mark, region = mark.empty() ? "" : "ARTICULATION " + mark + "; ";
    return "MGL 1\nTEMPO 100\nSECTION A 2 BARS\nTRACK L { ROLE LEAD; PROGRAM 73 }\n"
           "PATCH TRACK L BAR 1 { NOTE C5 AT BAR 1 LENGTH 1/4 VELOCITY 80" + own + "; NOTE E5 AT BAR 1 BEAT 2 LENGTH 1/8 }\n"
           "PATCH TRACK L BAR 2 { NOTE G5 AT BAR 2 LENGTH 1/2 VELOCITY 70; NOTE A5 AT BAR 2 BEAT 3 LENGTH 1/4; " + region + "CC 64 = 0 AT BAR 2 }\n";
}

std::optional<mgl::CompileResult> build(const std::string& text) {
    auto p = mgl::parseText(text);
    if (!p.document) return std::nullopt;
    auto r = mgl::compile(*p.document);
    if (!r.composition) return std::nullopt;
    return r;
}

std::vector<mgl::Diagnostic> markNotes(const mgl::CompileResult& r) {
    std::vector<mgl::Diagnostic> out;
    for (const auto& d : r.diagnostics)
        if (d.code == mgl::kMarkOnlyCode) out.push_back(d);
    return out;
}

// Whether the marks change no length, velocity, pitch or start, in the song and in the exported file.
bool marksAreSilent() {
    const auto plain = build(plan(""));
    if (!plain || plain->composition->tracks[0].notes.size() != 4) return false;
    const auto file = midi::writeSmf(midi::compositionToSmf(*plain->composition));
    for (const char* mark : kMarks) {
        const auto marked = build(plan(mark));
        if (!marked || marked->composition->tracks[0].notes.size() != 4) return false;
        int labels = 0;
        for (std::size_t i = 0; i < 4; ++i) {
            const Note &a = plain->composition->tracks[0].notes[i], &b = marked->composition->tracks[0].notes[i];
            if (a.start != b.start || a.duration != b.duration || a.pitch != b.pitch || a.velocity != b.velocity) return false;
            labels += b.articulation != Articulation::Normal;
        }
        if (labels != 3 || midi::writeSmf(midi::compositionToSmf(*marked->composition)) != file) return false;
    }
    return true;
}

int sound() {
    CHECK_MSG(marksAreSilent(), "a mark changed a note or the MIDI file");
    return 0;
}

int noteOnce() {
    for (const char* mark : kMarks) {
        const auto r = build(plan(mark));
        CHECK_MSG(r, mark);
        const auto notes = markNotes(*r);
        CHECK_MSG(notes.size() == 1, std::string(mark) + ": " + std::to_string(notes.size()) + " notes");
        CHECK_MSG(notes[0].severity == mgl::Severity::Note, mark);
        CHECK_MSG(notes[0].message == std::string("ARTICULATION ") + mark + " is " + mgl::kMarkOnlyText, notes[0].message);
        CHECK_MSG(notes[0].location.line == 5, std::to_string(notes[0].location.line));
    }
    for (const char* none : {"", "NORMAL"}) {
        const auto r = build(plan(none));
        CHECK_MSG(r && markNotes(*r).empty(), "a plan without a mark");
    }
    return 0;
}

int texts(const std::string& root) {
    const std::string text = mgl::kMarkOnlyText;
    CHECK_MSG(text.find("doesn't change length or velocity") != std::string::npos && text.find("shorter LENGTH") != std::string::npos &&
                  text.find("higher VELOCITY") != std::string::npos, text);
    if (!marksAreSilent()) {  // the day a mark sounds, these texts are to be written anew
        std::fprintf(stderr, "a mark changes the sound now: write the texts of MG-4839 anew\n");
        return 1;
    }
    for (const char* value : {"staccato", "legato", "accent", "tenuto", "marcato"}) {
        const mgl::ConstructInfo* e = mgl::findConstruct(std::string("articulation.") + value);
        CHECK_MSG(e && e->semantics.find(text) != std::string::npos, value);
        for (const char* promise : {"shortened", "Emphasized", "Strongly", "Held", "Connected", "Detached"})
            CHECK_MSG(e->semantics.find(promise) == std::string::npos, std::string(value) + ": " + promise);
    }
    const mgl::ConstructInfo* region = mgl::findConstruct("patch_op.articulation");
    CHECK_MSG(region && region->semantics.find(text) != std::string::npos, "patch_op.articulation");
    CHECK_MSG(mgl::mglGrammarEbnf().find(text) != std::string::npos, "grammar export");
    std::ifstream in(root + "/docs/mgl/grammar.md", std::ios::binary);
    std::stringstream page;
    page << in.rdbuf();
    std::string words;  // the page as one line without backquotes
    for (const char ch : page.str())
        if (ch != '`' && ch != '\r') words += ch == '\n' ? ' ' : ch;
    CHECK_MSG(words.find(text) != std::string::npos, "docs/mgl/grammar.md");
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(mg4839_marks_check, int argc, char** argv) {
    const std::string name = argc > 1 ? argv[1] : "";
    const int rc = name == "sound" ? sound() : name == "note" ? noteOnce() : name == "texts" && argc > 2 ? texts(argv[2]) : 2;
    if (rc == 0) std::printf("mg4839_marks_check %s: OK\n", name.c_str());
    return rc;
}
