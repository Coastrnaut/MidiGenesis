// MG-724 (R6-166) core.r6_mgl_grammar_export, in-process part: the generated MGL grammar is deterministic, LF-only, carries
// its id, revision and table sha256 in both forms, and the JSON grammar validates against its own JSON Schema (and a copy
// with one production's `ast` removed does not). The CLI part runs in tests/r6/mgl/grammar/export_cli.cmake.
// mg_core only (Qt-free), offline, no files written.
#include "mg_test_main.h"

#include <cstdio>
#include <string>

#include "midigenesis/core/project.h"
#include "midigenesis/mgl/grammar_export.h"
#include "midigenesis/mgl/schema.h"

namespace {

int failures = 0;
void fail(const std::string& what) {
    ++failures;
    std::fprintf(stderr, "FAIL: %s\n", what.c_str());
}

bool lfOnly(const std::string& s) { return s.find('\r') == std::string::npos && !s.empty() && s.back() == '\n'; }

}  // namespace

MG_TEST_MAIN(r6_mgl_grammar_export_check) {
    using namespace mg;
    using namespace mg::mgl;
    const std::string e1 = mglGrammarEbnf(), e2 = mglGrammarEbnf();
    const std::string j1 = mglGrammarJsonText(), j2 = mglGrammarJsonText();
    const std::string s1 = mglGrammarSchemaText(), s2 = mglGrammarSchemaText();
    if (e1 != e2) fail("EBNF export is not deterministic");
    if (j1 != j2) fail("JSON export is not deterministic");
    if (s1 != s2) fail("schema export is not deterministic");
    if (!lfOnly(e1)) fail("EBNF is empty, has CR or lacks the final LF");
    if (!lfOnly(j1)) fail("JSON is empty, has CR or lacks the final LF");
    if (!lfOnly(s1)) fail("schema is empty, has CR or lacks the final LF");

    const std::string sha = mglGrammarTableSha256();
    if (sha.size() != 64) fail("table sha256 is not 64 hex characters: '" + sha + "'");
    const std::string header = "(* grammar " + std::string(kMglGrammarId) + " revision " + std::to_string(kMglGrammarRevision) +
                               " table_sha256 " + sha + " *)";
    if (e1.find(header) == std::string::npos) fail("EBNF header line missing: " + header);
    if (e1.rfind("(* MGL 1 text grammar", 0) != 0) fail("EBNF does not start with the generated-file comment");

    const Json g = mglGrammarJson();
    if (g["grammar"].asString() != kMglGrammarId) fail("JSON grammar id differs");
    if (g["revision"].asInt() != kMglGrammarRevision) fail("JSON revision differs");
    if (g["table_sha256"].asString() != sha) fail("JSON table_sha256 differs from mglGrammarTableSha256()");
    if (g.dump(2) + "\n" != j1) fail("mglGrammarJsonText is not the canonical dump of mglGrammarJson");
    if (!g["productions"].isArray() || g["productions"].size() == 0) fail("JSON grammar has no productions");
    auto parsed = Json::parse(j1);
    if (!parsed) fail("JSON grammar text does not parse");
    else if (!(parsed.value() == g)) fail("JSON grammar text does not round-trip");

    // sha256 is over the compact dump without the hash field.
    Json noHash = Json::parse(g.dump()).value();  // deep copy (Json shares arrays and objects)
    noHash.mutObject().erase("table_sha256");
    if (sha256Hex(noHash.dump()) != sha) fail("table_sha256 is not sha256 of the compact dump without table_sha256");

    const Json schema = mglGrammarJsonSchema();
    auto sp = Json::parse(s1);
    if (!sp || !(sp.value() == schema)) fail("schema text is not the dump of mglGrammarJsonSchema");
    const auto ds = validateJsonSchema(schema, g);
    for (const auto& d : ds) fail("schema diagnostic " + d.code + " at " + d.path + ": " + d.message);

    // Negative case: a production without `ast` must be refused with mgl.jsonschema.required.
    if (g["productions"].isArray() && g["productions"].size() > 0) {
        Json bad = Json::parse(g.dump()).value();
        bad["productions"].mutArray()[0].mutObject().erase("ast");
        const auto bd = validateJsonSchema(schema, bad);
        if (countCode(bd, "mgl.jsonschema.required") == 0) fail("missing `ast` was not reported as mgl.jsonschema.required");
    }

    if (failures) {
        std::fprintf(stderr, "r6_mgl_grammar_export_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_mgl_grammar_export_check: OK ebnf=%zu json=%zu schema=%zu bytes sha256=%s\n", e1.size(), j1.size(),
                s1.size(), sha.c_str());
    return 0;
}
