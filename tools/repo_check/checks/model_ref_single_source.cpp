// model-ref-single-source (CTest governance.r6_model_ref_single_source; MG-651 User Story 2, ported from
// tests/r6/goldens/test_model_ref_single_source.py by MG-859).
//   mg_repo_check model-ref-single-source [--root DIR] [--files LIST] [--with-planted]
//  1. the literal values of kModelReferenceSha256, kModelReferenceLintCleanSha256 (the served reference, MG-3809) and
//     kMglSchemaSha256 occur in exactly one repository file under
//     tests/, include/ and src/ each (their header); the MCP goldens carry @MODEL_REF_SHA@ / @SCHEMA_SHA@ instead;
//  2. (--with-planted) a planted model-reference text edit needs exactly one checked-in file changed (the header);
//  3. (--with-planted) a planted fixture that copies the hash literally is detected and named;
//  4. the composed planner prompt pins in songwriter_guide_check.cpp are taken over the composition with the model
//     reference masked, and the composition order check still embeds the full model reference.
// Prints `governance.r6_model_ref_single_source: OK` (exit 0) or `... : FAIL <text>` (exit 1), the former test's lines.
#include <iostream>
#include <regex>

#include "checks/golden_util.h"

namespace mg::repo_check {
namespace {

const std::string kName = "governance.r6_model_ref_single_source";
const std::string kExamples = "include/midigenesis/mgl/examples.h";
const std::string kSchema = "include/midigenesis/mgl/schema.h";
const std::string kSongwriter = "tests/core_standalone/songwriter_guide_check.cpp";
const std::vector<std::string> kGoldens = {"tests/fixtures/mcp/interop/legacy_2025-11-25.expected.jsonl",
                                           "tests/fixtures/mcp/interop/resources_2026-07-28.expected.jsonl"};

// The published model reference is the output of `midigenesis mgl examples` (compared byte for byte by CTest
// cli.mgl_examples_drift and the r6_model_reference_pickup program), so it states the schema hash as the program prints it; nobody copies it
// by hand. It lived under docs/ (not scanned) until the generated-pages move of MG-1112.
const std::string kGeneratedReference = "tests/resources/generated/reference/mgl/model-reference.md";

struct Failure {
    std::string text;
};

void check(bool cond, const std::string& msg) {
    if (!cond) throw Failure{msg};
}

std::string constant(const fs::path& root, const std::string& rel, const std::string& name) {
    const std::string text = readText(root / pathFromUtf8(rel)).value_or("");
    std::smatch m;
    const std::regex re(name + "\\s*=\\s*\"([0-9a-f]{64})\"");
    check(std::regex_search(text, m, re), name + " not found in " + rel);
    return m[1].str();
}

std::vector<std::string> holders(const fs::path& root, const std::vector<std::string>& files, const std::string& value) {
    std::vector<std::string> out;
    for (const auto& rel : files) {
        if (!goldenutil::startsWith(rel, "tests/") && !goldenutil::startsWith(rel, "include/") && !goldenutil::startsWith(rel, "src/")) continue;
        if (rel == kGeneratedReference) continue;
        const auto text = readText(root / pathFromUtf8(rel));
        if (text && text->find(value) != std::string::npos) out.push_back(rel);
    }
    std::sort(out.begin(), out.end());
    return out;
}

std::pair<std::vector<std::string>, std::vector<std::string>> singleSource(const fs::path& root,
                                                                           const std::vector<std::string>& files) {
    return {holders(root, files, constant(root, kExamples, "kModelReferenceSha256")),
            holders(root, files, constant(root, kSchema, "kMglSchemaSha256"))};
}

void realTree(const fs::path& root, const std::vector<std::string>& files) {
    const auto [model, schema] = singleSource(root, files);
    check(model == std::vector<std::string>{kExamples}, "model reference hash copied: " + goldenutil::reprList(model));
    const auto served = holders(root, files, constant(root, kExamples, "kModelReferenceLintCleanSha256"));
    check(served == std::vector<std::string>{kExamples}, "served reference hash copied: " + goldenutil::reprList(served));
    check(schema == std::vector<std::string>{kSchema}, "schema hash copied: " + goldenutil::reprList(schema));
    for (const auto& rel : kGoldens) {
        const std::string text = readText(root / pathFromUtf8(rel)).value_or("");
        check(text.find("@MODEL_REF_SHA@") != std::string::npos && text.find("@SCHEMA_SHA@") != std::string::npos,
              rel + " must carry the hash tokens");
    }
    const std::string sw = readText(root / pathFromUtf8(kSongwriter)).value_or("");
    check(sw.find("\"@MODEL_REFERENCE@\"") != std::string::npos && sw.find("maskedComposed") != std::string::npos,
          kSongwriter + " must pin the composition with the model reference masked");
    check(sw.find("mgl::modelReference() + \"\\n\\n\"") != std::string::npos,
          kSongwriter + " must keep the composition order check");
}

// The planted copy cases; `source` is the repository holding the files to copy.
void planted(const fs::path& source) {
    TempTree t("modelref");
    const fs::path sub = t.root();
    std::vector<std::string> copy = {kExamples, kSchema, kSongwriter, "src/mcp/resources.cpp"};
    copy.insert(copy.end(), kGoldens.begin(), kGoldens.end());
    for (const auto& rel : copy) {
        const auto data = readText(source / pathFromUtf8(rel));
        check(data.has_value(), "cannot copy " + rel);
        writeText(sub / pathFromUtf8(rel), *data);
    }
    const std::string served = constant(sub, kExamples, "kModelReferenceLintCleanSha256");
    t.write("tests/fixtures/served.json", "{\"served_reference_sha256\": \"" + served + "\"}\n");
    const auto servedCopies = holders(sub, walkFiles(sub), served);
    check(servedCopies == std::vector<std::string>{kExamples, "tests/fixtures/served.json"},
          "the planted copy of the served hash must be detected and named: " + goldenutil::reprList(servedCopies));
    const std::string old = constant(sub, kExamples, "kModelReferenceSha256");
    const std::string now(64, 'e');
    const auto mustChange = holders(sub, walkFiles(sub), old);
    check(mustChange == std::vector<std::string>{kExamples},
          "a model-reference edit must touch exactly 1 file, would touch " + goldenutil::reprList(mustChange));
    std::string ex = readText(sub / pathFromUtf8(kExamples)).value_or("");
    for (std::size_t p; (p = ex.find(old)) != std::string::npos;) ex.replace(p, old.size(), now);
    writeText(sub / pathFromUtf8(kExamples), ex);
    check(holders(sub, walkFiles(sub), old).empty() && holders(sub, walkFiles(sub), now) == std::vector<std::string>{kExamples},
          "after the planted edit the header alone holds the new hash");
    t.write("tests/fixtures/copy.json", "{\"model_reference_sha256\": \"" + now + "\"}\n");
    const auto found = singleSource(sub, walkFiles(sub)).first;
    check(found == std::vector<std::string>{kExamples, "tests/fixtures/copy.json"},
          "the planted copy must be detected and named: " + goldenutil::reprList(found));
}

int run(const Context& ctx) {
    try {
        realTree(ctx.root, listFiles(ctx.root, ctx.files));
        if (goldenutil::flag(ctx.args, "--with-planted")) planted(ctx.root);
    } catch (const Failure& f) {
        std::cout << kName << ": FAIL " << f.text << "\n";
        return kExitDefects;
    }
    std::cout << kName << ": OK\n";
    return kExitOk;
}

void selfTest(Cases& cs, const Context& ctx) {
    std::string why;
    try {
        planted(ctx.root);
    } catch (const Failure& f) {
        why = f.text;
    }
    cs.expect("planted_copies", why.empty(), why);
    // A copied literal in a planted tree is named.
    TempTree t("modelref_copy");
    const std::string h(64, '7');
    t.write(kExamples, "inline constexpr const char* kModelReferenceSha256 = \"" + h + "\";\n");
    t.write(kSchema, "inline constexpr const char* kMglSchemaSha256 = \"" + std::string(64, '8') + "\";\n");
    t.write("src/copy.cpp", "// " + h + "\n");
    const auto found = singleSource(t.root(), walkFiles(t.root())).first;
    cs.expect("copy_named", found == std::vector<std::string>{kExamples, "src/copy.cpp"});
}

}  // namespace

MG_REPO_CHECK(model_ref_single_source, "model-ref-single-source",
              "model reference and schema hashes live only in their headers (MG-651)", run, selfTest);

}  // namespace mg::repo_check
