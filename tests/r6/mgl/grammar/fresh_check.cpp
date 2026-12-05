// MG-724 (R6-166) governance.r6_mgl_grammar_fresh: the committed MGL grammar files equal the export byte for byte, and the
// superseded MG-149 contract EBNF and the hand-written reference page point to the generated grammar.
//   mg_core_tests r6_mgl_grammar_fresh ROOT
// A self-check plants a one-byte difference and a missing pointer in memory and expects both to be detected.
// mg_core only (Qt-free), offline, reads files under ROOT only, writes nothing.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/mgl/grammar_export.h"

namespace {

namespace fs = std::filesystem;

std::optional<std::string> readFile(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    if (!f) return std::nullopt;
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

struct Generated {
    const char* path;
    const char* flag;
    std::string text;
};

constexpr const char* kPointer = "docs/mgl/grammar/mgl-1.ebnf";

// Empty when fresh, else the defect line.
std::string staleDefect(const Generated& g, const std::optional<std::string>& committed) {
    if (!committed) return std::string("missing ") + g.path + ": generate with midigenesis mgl grammar " + g.flag + "--out " + g.path;
    if (*committed != g.text)
        return std::string("stale ") + g.path + ": regenerate with midigenesis mgl grammar " + g.flag + "--out " + g.path;
    return {};
}

std::string pointerDefect(const char* path, const std::optional<std::string>& text) {
    if (!text) return std::string("missing ") + path;
    if (text->find(kPointer) == std::string::npos) return std::string("no pointer to ") + kPointer + " in " + path;
    return {};
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_mgl_grammar_fresh, int argc, char** argv) {
    using namespace mg::mgl;
    if (argc < 2) {
        std::fprintf(stderr, "usage: r6_mgl_grammar_fresh ROOT\n");
        return 2;
    }
    const fs::path root = argv[1];
    int failures = 0;
    auto fail = [&](const std::string& s) {
        ++failures;
        std::fprintf(stderr, "FAIL: %s\n", s.c_str());
    };
    const std::vector<Generated> files = {
        {"docs/mgl/grammar/mgl-1.ebnf", "", mglGrammarEbnf()},
        {"docs/mgl/grammar/mgl-1.grammar.json", "--json ", mglGrammarJsonText()},
        {"docs/mgl/grammar/mgl-1.grammar.schema.json", "--schema ", mglGrammarSchemaText()},
    };
    int fresh = 0;
    for (const auto& g : files) {
        const auto d = staleDefect(g, readFile(root / g.path));
        if (d.empty()) ++fresh;
        else fail(d);
    }
    const char* const pointers[] = {"specs/149-mg-149-parser-and-ast/contracts/text-grammar.md", "docs/mgl/grammar.md"};
    int pointed = 0;
    for (const char* p : pointers) {
        const auto d = pointerDefect(p, readFile(root / p));
        if (d.empty()) ++pointed;
        else fail(d);
    }

    // Self-check: planted in memory.
    int planted = 0, detected = 0;
    {
        ++planted;
        std::string changed = files[0].text;
        if (!changed.empty()) changed[changed.size() / 2] = changed[changed.size() / 2] == 'x' ? 'y' : 'x';
        if (staleDefect(files[0], changed).rfind("stale ", 0) == 0) ++detected;
        else fail("planted one-byte difference not detected");
    }
    {
        ++planted;
        if (pointerDefect("planted.md", std::string("# no pointer here\n")).rfind("no pointer", 0) == 0) ++detected;
        else fail("planted missing pointer not detected");
    }

    if (failures) {
        std::fprintf(stderr, "r6_mgl_grammar_fresh: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_mgl_grammar_fresh: OK fresh %d/%zu pointers %d/2 planted %d/%d\n", fresh, files.size(), pointed, detected, planted);
    return 0;
}
