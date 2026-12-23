// MG-3654: prompt sheets and request assembly in the Qt-free core. Golden hashes per built-in sheet for a fixed brief;
// determinism; switching the sheet changes only the sheet and assembled hashes; one planted refusal per code; every
// built-in example chart reads cleanly with the product reader at its chart version; MG-3589 Create bytes are pinned.
// Synthetic data only; no file, no model. Run with "print" to list the current hashes.
#include "mg_test_main.h"

#include <cstdio>
#include <cstring>
#include <map>
#include <string>

#include "midigenesis/ai/verbs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/orchestration/factory_prompt.h"

using namespace mg;
using namespace mg::factory;

namespace {

#define CHECK(x) do { if (!(x)) { std::printf("factory_prompt_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

// Golden user-text and system-text hashes for the fixed brief of each profile (SC-001).
const std::map<std::string, std::pair<std::string, std::string>>& golden() {
    static const std::map<std::string, std::pair<std::string, std::string>> g = {
        {"funk-legacy@1",
         {"508097fffb6070ec5c6a16a57b4c97da2ea47f3272ee55661fd0e9bc7b827d17",
          "472705cc65222018b93c795d4359172b42882ed333c23fcaab84e75ccbc8059d"}},
        {"funk-chart2@1",
         {"a519595f8fe278a5b3e59009bbd8d25f0daef43047856f0ec69e2f301dcebca3",
          "472705cc65222018b93c795d4359172b42882ed333c23fcaab84e75ccbc8059d"}},
        {"funk-chart3@1",
         {"2a29bc5ab5d6c9812d94cce899c7ae38021cbc3eba75b45236c64e8bea25377f",
          "472705cc65222018b93c795d4359172b42882ed333c23fcaab84e75ccbc8059d"}},
        {"industrial-legacy@1",
         {"c190205a0a17c52c5a9e9b76538a6a0cd086b50be2953b7020d8143dd75b33ea",
          "472705cc65222018b93c795d4359172b42882ed333c23fcaab84e75ccbc8059d"}},
        {"industrial-chart2@1",
         {"b9f1737f870b0dfc1df8f67d3d999516bea34cca97668b7d5ed75fbfa9e07a42",
          "472705cc65222018b93c795d4359172b42882ed333c23fcaab84e75ccbc8059d"}},
        {"industrial-chart3@1",
         {"f1fe808d0d1698dd5d8f3b6b167431211343618e9e6042974ae02b525beb6202",
          "472705cc65222018b93c795d4359172b42882ed333c23fcaab84e75ccbc8059d"}},
    };
    return g;
}
const char* kCreatePin = "885b0d05f0df4af5fbb9d123c260c6c8e3390f092e0e6b74ea97310c56eb24c1";  // sha256 of the MG-3589 Create text for the fixed sentence (FR-010)

FactoryBrief fixedBrief(const char* profile) {
    BriefRequest q;
    q.profile = profile;
    q.seed = 20261217;
    return buildBrief(q).value();
}

std::string createText() {
    ai::verbs::VerbInput in;
    in.privateMarks = [] { return mg::PrivateMarks{}; };
    in.verb = ai::verbs::Verb::Create;
    in.sentence = "a short song with a steady groove";
    auto p = ai::verbs::buildVerbRequest(in);
    return p && p.value().request ? p.value().request->textSha256 : std::string("none");
}

int caseGolden(bool print) {
    for (const auto& s : builtinSheets()) {
        const auto b = fixedBrief(s.dialect == "funk" ? "funk" : "industrial_metal");
        auto a = assemblePrompt(s, b);
        CHECK(a);
        const std::string u = a.value().manifest["user"]["sha256"].asString();
        const std::string y = a.value().manifest["system"]["sha256"].asString();
        CHECK(u == sha256Hex(a.value().user) && y == sha256Hex(a.value().system));
        if (print) {
            std::printf("{\"%s\", {\"%s\", \"%s\"}},\n", s.name().c_str(), u.c_str(), y.c_str());
            continue;
        }
        const auto& g = golden().at(s.name());
        CHECK(g.first == u && g.second == y);
        // The parts the template names are all present.
        CHECK(a.value().user.find("Every field below is binding.") != std::string::npos);
        CHECK(a.value().user.find(s.format) != std::string::npos);
        CHECK(a.value().user.find(s.example) != std::string::npos);
        CHECK(a.value().user.find(s.dialect == "funk" ? "08 BASS" : "01 KICK") != std::string::npos);
    }
    const std::string c = createText();
    if (print) std::printf("create %s\n", c.c_str());
    else CHECK(c == kCreatePin);
    return 0;
}

int caseDeterminismAndSwitch() {
    const auto b = fixedBrief("funk");
    auto s3 = findSheet("funk-chart3@1");
    auto s1 = findSheet("funk-legacy@1");
    CHECK(s3 && s1);
    const std::string first = assemblePrompt(s3.value(), b).value().manifest["sha256"].asString();
    for (int i = 0; i < 100; ++i) CHECK(assemblePrompt(s3.value(), b).value().manifest["sha256"].asString() == first);
    const Json m3 = assemblePrompt(s3.value(), b).value().manifest;
    const Json m1 = assemblePrompt(s1.value(), b).value().manifest;
    CHECK(m3["generated"].dump() == m1["generated"].dump());     // SC-004
    CHECK(m3["sheet_parts"]["format"].asString() != m1["sheet_parts"]["format"].asString());
    CHECK(m3["user"]["sha256"].asString() != m1["user"]["sha256"].asString());
    CHECK(m3["brief_sha256"].asString() == b.sha256);
    // Placement user: the system text leads the user text and nothing is sent as system.
    PromptSheet u = s3.value();
    u.id = "funk-user";
    u.placement = "user";
    auto au = assemblePrompt(u, b);
    CHECK(au && au.value().system.empty() && au.value().user.rfind(u.system + "\n", 0) == 0);
    // JSON round trip keeps the hash; a stored wrong hash is refused.
    auto back = sheetFromJson(Json::parse(sheetToJson(s3.value()).dump()).value());
    CHECK(back && sheetHash(back.value()) == sheetHash(s3.value()));
    Json wrong = sheetToJson(s3.value());
    wrong["sha256"] = std::string(64, '0');
    auto w = sheetFromJson(wrong);
    CHECK(!w && w.error().code == "factory.sheet_schema");
    return 0;
}

int caseGenerated() {
    FactoryBrief b = fixedBrief("industrial_metal");
    b.metre = "7/8";
    CHECK(metreText(b).find("14 sixteenth steps") != std::string::npos);
    CHECK(metreText(b).find("2+2+3") != std::string::npos);
    b.metre = "12/8";
    b.tempo = 100;
    CHECK(metreText(b).find("TEMPO 150") != std::string::npos);
    CHECK(metreText(b).find("1..... 2..... 3..... 4.....") != std::string::npos);
    b.metre = "4/4+3/4";
    CHECK(metreText(b).find("28 sixteenth steps") != std::string::npos);
    b.tonic = "F";
    b.mode = "minor";
    CHECK(tuningText(b, "industrial").find("F1") != std::string::npos);
    b.tonic = "E";
    CHECK(tuningText(b, "industrial").find("E2") != std::string::npos);
    CHECK(scaleText(b).find("E F# G A B C D") != std::string::npos);
    CHECK(laneText("funk").rfind("01 KICK Kick\n", 0) == 0);
    // Imported briefs print their hook and form text.
    FactoryBrief imp = fixedBrief("funk");
    imp.hook = {};
    imp.hook.text = "Clav plays A3 C4 E4";
    imp.form = {};
    imp.form.density = "medium";
    imp.form.text = "Medium density: intro 4, groove 8";
    CHECK(briefBlock(imp).find("Hook: Clav plays A3 C4 E4\n") != std::string::npos);
    CHECK(briefBlock(imp).find("Form: Medium density: intro 4, groove 8\n") != std::string::npos);
    return 0;
}

int caseExamplesRead() {
    for (const auto& s : builtinSheets()) {
        const auto doc = chart::readChart(s.example, s.dialect == "funk" ? chart::Dialect::Funk : chart::Dialect::Industrial);
        if (!doc.problems.empty() || !doc.fatal.empty() || !doc.finished || doc.version != s.chartVersion) {
            std::printf("factory_prompt_check: example of %s: %s %s\n", s.name().c_str(), doc.fatal.c_str(),
                        doc.problems.empty() ? "" : doc.problems.front().message.c_str());
            return 1;
        }
    }
    return 0;
}

int caseRefusals() {
    const auto b = fixedBrief("funk");
    const PromptSheet base = findSheet("funk-chart2@1").value();
    auto code = [&](const PromptSheet& s, const FactoryBrief& br) {
        auto a = assemblePrompt(s, br);
        return a ? std::string("ok") : a.error().code;
    };
    PromptSheet x = base;
    x.dialect = "jazz";
    CHECK(code(x, b) == "factory.sheet_dialect");
    x = base;
    x.chartVersion = 4;
    CHECK(code(x, b) == "factory.sheet_dialect");
    x = base;
    x.templ = "no brief here <<FORMAT>>";
    CHECK(code(x, b) == "factory.sheet_slot");
    x = base;
    x.templ = "<<BRIEF>> <<MOOD>>";
    CHECK(code(x, b) == "factory.sheet_slot");
    x = base;
    x.system = std::string(kMaxSystemBytes + 1, 'a');
    CHECK(code(x, b) == "factory.sheet_too_long");
    x = base;
    x.example = std::string(kMaxUserBytes, 'a');
    CHECK(code(x, b) == "factory.sheet_too_long");
    x = base;
    x.format = "line\r\n";
    CHECK(code(x, b) == "factory.sheet_schema");
    x = base;
    x.id = "Bad Id";
    CHECK(code(x, b) == "factory.sheet_schema");
    CHECK(code(base, fixedBrief("industrial_metal")) == "factory.sheet_profile");
    CHECK(!findSheet("funk-chart9@1"));
    CHECK(!sheetFromJson(Json::parse("{\"schema\":\"mg.factory.sheet/1\"}").value()));
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(factory_prompt_check, int argc, char** argv) {
    const bool print = argc > 1 && std::strcmp(argv[argc - 1], "print") == 0;
    if (int rc = caseGolden(print)) return rc;
    if (print) return 0;
    if (int rc = caseDeterminismAndSwitch()) return rc;
    if (int rc = caseGenerated()) return rc;
    if (int rc = caseExamplesRead()) return rc;
    if (int rc = caseRefusals()) return rc;
    std::printf("factory_prompt_check: OK\n");
    return 0;
}
