// MG-1109 evolution.scoped_request: the scoped paid request builder (study400 3.3 tests 2, 4 and 11, the T_S and T_W
// goldens, the repair-text equality). Offline: two synthetic dev briefs, no provider, no transport, no workspace.
//   scoped_request_test <repo root>            check
//   scoped_request_test <repo root> --write    write the goldens of kGoldenVersion under tests/fixtures/scoped (review the diff)
// Golden versions: a change of the template writes a NEW version beside the old files, which stay with their pins.
// v1 = T_S.golden ... (MG-1109); v2 = T_S.v2.golden ... (system turn after the MGL language revisions MG-1393..1409,
// MG-1465, MG-1478, MG-1519 and the shorter model reference rules of the gate f52ec5600 fix); v3 = T_S.v3.golden ...
// (the model reference states MGL schema revision 7 and its SHA-256, MG-3756/3759/3760); v4 = T_S.v4.golden ... (merged
// schema revision 7 text with the MG-3763 GENRE rule); v5 = T_S.v5.golden ... (MG-1959: schema revision 8, STYLE in the
// statement order and the STYLE rule line of the model reference, trimmed in integ/batch-1220d); v6 = T_S.v6.golden ...
// (MG-1424: schema revision 9, TUNING in the statement order); v7 = T_S.v7.golden ... (MG-3812: schema revision 10; MG-3829:
// the rule that VOICING shapes the chords).
#include "midigenesis/core/project.h"
#include "midigenesis/evolution/comparative_benchmark.h"
#include "midigenesis/evolution/scoped_request.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "mg_test_main.h"

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

using namespace mg;
using namespace mg::bench;

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        ++failures;
        std::printf("FAIL: %s\n", what.c_str());
    }
}

std::string readFile(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}
void writeFile(const std::string& path, const std::string& bytes) {
    std::ofstream f(path, std::ios::binary);
    f << bytes;
}

struct Dev {
    ScopedBrief brief;
    Json raw;
};

std::optional<Composition> compileBase(const std::string& plan, std::uint64_t seed) {
    auto load = mgl::loadPlanSource(plan);
    if (!load.document) return std::nullopt;
    mgl::CompileOptions o;
    o.seed = seed;
    auto c = mgl::compile(*load.document, o);
    return c.composition;
}

std::optional<Dev> loadDev(const std::string& root, const std::string& id) {
    auto j = Json::parse(readFile(root + "/tests/fixtures/scoped/briefs/" + id + ".json"));
    if (!j.ok()) return std::nullopt;
    Dev d;
    d.raw = j.value();
    const Json& r = d.raw;
    d.brief.prompt = r["prompt"].asString();
    d.brief.description = r["description"].asString();
    if (r["hints"].contains("genre")) d.brief.genreHint = r["hints"]["genre"].asString();
    if (r["hints"].contains("tempo")) d.brief.tempoHint = static_cast<double>(r["hints"]["tempo"].asInt());
    d.brief.basePlan = r["base_plan"].asString();
    d.brief.baseSha256 = sha256Hex(d.brief.basePlan);
    const auto base = compileBase(d.brief.basePlan, static_cast<std::uint64_t>(r["seed"].asInt()));
    if (!base) return std::nullopt;
    orch::RegionInstruction ins;
    ins.text = r["scope"]["text"].asString();
    ins.fromBar = static_cast<int>(r["scope"]["from_bar"].asInt());
    ins.toBar = static_cast<int>(r["scope"]["to_bar"].asInt());
    for (const auto& t : r["scope"]["tracks"].asArray()) ins.tracks.push_back(t.asString());
    auto p = scopedScopePayload(*base, ins, d.brief.baseSha256);
    if (!p.ok()) {
        std::printf("scope payload: %s %s\n", p.error().code.c_str(), p.error().message.c_str());
        return std::nullopt;
    }
    d.brief.scope = p.value();
    return d;
}

std::string firstLine(const std::string& s) { return s.substr(0, s.find('\n')); }

}  // namespace

MG_TEST_MAIN_ARGS(scoped_request_test, int argc, char** argv) {
    if (argc < 2) {
        std::printf("usage: scoped_request_test <repo root> [--write]\n");
        return 2;
    }
    const std::string root = argv[1];
    const bool write = argc > 2 && std::string(argv[2]) == "--write";
    const std::string gdir = root + "/tests/fixtures/scoped/";
    const std::string kGoldenVersion = ".v7";  // "" was v1, ".v2" v2, ".v3" schema revision 7 (MG-3756..3760) before the MG-3763 GENRE rule, ".v4" the merged revision 7 text, ".v5" schema revision 8 (MG-1959 STYLE)
    auto b1 = loadDev(root, "b1"), b2 = loadDev(root, "b2");
    check(b1.has_value() && b2.has_value(), "the two dev briefs load, compile and give a scope payload");
    if (!b1 || !b2) return 1;

    auto s1 = buildScopedRequest(b1->brief, ScopedMode::S), s1b = buildScopedRequest(b1->brief, ScopedMode::S);
    auto n1 = buildScopedRequest(b1->brief, ScopedMode::S_nolock);
    auto w1 = buildScopedRequest(b1->brief, ScopedMode::W);
    auto s2 = buildScopedRequest(b2->brief, ScopedMode::S), w2 = buildScopedRequest(b2->brief, ScopedMode::W);
    check(s1.ok() && s1b.ok() && n1.ok() && w1.ok() && s2.ok() && w2.ok(), "every mode builds");
    if (failures) return 1;
    const auto& S = s1.value();
    const auto& W = w1.value();

    if (write) {
        writeFile(gdir + "T_S" + kGoldenVersion + ".golden", S.templateBytes);
        writeFile(gdir + "T_W" + kGoldenVersion + ".golden", W.templateBytes);
        writeFile(gdir + "T_S" + kGoldenVersion + ".sha256", S.requestTemplateSha256 + "\n");
        writeFile(gdir + "T_W" + kGoldenVersion + ".sha256", W.requestTemplateSha256 + "\n");
        std::printf("scoped_request_test: goldens written\n");
        return 0;
    }

    // test 2 (S part) and test 11: golden, determinism, one template for both briefs
    const std::string ts = readFile(gdir + "T_S" + kGoldenVersion + ".golden"), tw = readFile(gdir + "T_W" + kGoldenVersion + ".golden");
    check(S.templateBytes == ts, "S template bytes of b1 equal the T_S golden");
    check(s2.value().templateBytes == ts, "S template bytes of b2 equal the T_S golden");
    check(S.requestTemplateSha256 == sha256Hex(ts) && readFile(gdir + "T_S" + kGoldenVersion + ".sha256") == S.requestTemplateSha256 + "\n",
          "request_template_sha256 of S is the recorded T_S sha256");
    check(S.firstRequestBytes == s1b.value().firstRequestBytes && S.firstRequestSha256 == s1b.value().firstRequestSha256,
          "the same brief builds the same bytes twice");
    check(S.firstRequestSha256 != s2.value().firstRequestSha256, "two briefs give two first requests under one template");
    check(S.firstRequestSha256 == sha256Hex(S.firstRequestBytes) && S.systemPromptSha256 == sha256Hex(S.systemText),
          "the hashes are the sha256 of the bytes they name");
    {  // two branches of one base: the scope is built from the locked base content and the base_sha256 label only
        auto again = loadDev(root, "b1");
        check(again && buildScopedRequest(again->brief, ScopedMode::S).value().firstRequestBytes == S.firstRequestBytes,
              "a second compile of the same base (another branch) gives the same bytes");
    }
    {  // the bench template is not T_S
        Json u = Json::object();
        u["system"] = realArmSystemPrompt();
        Prompt p;
        p.text = "";
        u["user"] = realArmUserText(p);
        check(sha256Hex(u.dump()) != S.requestTemplateSha256 && realArmSystemPrompt() != S.systemText,
              "the bench route's system turn and template differ from T_S (template_mismatch on a record carrying it)");
    }
    {  // errors
        ScopedBrief nob = b1->brief;
        nob.basePlan.clear();
        auto e = buildScopedRequest(nob, ScopedMode::S);
        check(!e.ok() && e.error().code == "base_plan_missing", "a brief without a base plan is base_plan_missing");
        ScopedBrief nos = b1->brief;
        nos.scope = Json();
        auto e2 = buildScopedRequest(nos, ScopedMode::S);
        check(!e2.ok() && e2.error().code == "scope_invalid", "S without a scope payload is scope_invalid");
        check(buildScopedRequest(nos, ScopedMode::W).ok(), "W needs no scope payload");
    }
    check(S.userBytes.find("\"scope\":{") != std::string::npos && S.userBytes.find("mg.region.instruction.payload/1") != std::string::npos,
          "the S user turn holds the MG-453 scope payload object");
    check(ts.find("ws.service.locked") != std::string::npos && tw.find("ws.service.locked") == std::string::npos,
          "the lock-refusal line is part of T_S and absent from T_W");

    // test 2 (W part) and test 4: W = S without scope
    check(W.templateBytes == tw && W.requestTemplateSha256 == sha256Hex(tw) && readFile(gdir + "T_W" + kGoldenVersion + ".sha256") == W.requestTemplateSha256 + "\n",
          "W template bytes equal the T_W golden and its recorded sha256");
    {
        std::string l1 = firstLine(ts);
        const std::string member = ",\"scope\":\"\"";
        const auto at = l1.find(member);
        check(at != std::string::npos, "blanked T_S holds the member ,\"scope\":\"\"");
        if (at != std::string::npos) l1.erase(at, member.size());
        check(l1 == firstLine(tw), "T_W request line = T_S request line minus its \"scope\":\"\" member, byte for byte");
    }
    check(W.systemText == S.systemText && W.systemPromptSha256 == S.systemPromptSha256, "S and W share the system turn");
    check(W.firstRequestSha256 == S.scopeStrippedRequestSha256 && w2.value().firstRequestSha256 == s2.value().scopeStrippedRequestSha256,
          "W's first_request_sha256 equals S's scope_stripped_request_sha256 (both briefs)");
    check(W.scopeStrippedRequestSha256.empty(), "W records no scope-stripped hash");
    {
        Json su = Json::parse(S.userBytes).value(), wu = Json::parse(W.userBytes).value();
        Json stripped = Json::object();
        for (const auto& [k, v] : su.asObject())
            if (k != "scope") stripped[k] = v;
        check(stripped == wu, "the user turns differ only in scope");
    }
    {  // planted differences break the pairing (request_differs)
        ScopedBrief ins = b1->brief;
        ins.prompt += " Also change the drums.";
        ScopedBrief drop = b1->brief;
        drop.basePlan = "MGL 1\n";
        ScopedBrief hint = b1->brief;
        hint.tempoHint = 91;
        for (const auto& [name, b] : {std::pair<std::string, ScopedBrief>{"planted instruction", ins}, {"changed base_plan", drop}, {"changed hints", hint}})
            check(buildScopedRequest(b, ScopedMode::W).value().firstRequestSha256 != S.scopeStrippedRequestSha256,
                  "a W request with a " + name + " fails the pairing (request_differs)");
        Json other = Json::parse(W.firstRequestBytes).value();
        other["system"] = W.systemText + " ";
        check(sha256Hex(other.dump()) != S.scopeStrippedRequestSha256, "a W request with a different system turn fails the pairing (request_differs)");
        check(S.requestTemplateSha256 != W.requestTemplateSha256, "a W request built with a scope carries T_S, not T_W (template_mismatch)");
    }

    // S-nolock sends S's bytes
    check(n1.value().firstRequestBytes == S.firstRequestBytes && n1.value().requestTemplateSha256 == S.requestTemplateSha256,
          "S_nolock builds the same first request and template as S");

    // T025: the pre-send check against the registered digest (the committed .sha256 files stand in for the study
    // profile's frozen values); a guarded spy counts the requests that reach a transport, and every refusal sends none.
    {
        const auto line = [](std::string s) { return s.substr(0, s.find_first_of("\r\n")); };
        const std::string regS = line(readFile(gdir + "T_S" + kGoldenVersion + ".sha256")), regW = line(readFile(gdir + "T_W" + kGoldenVersion + ".sha256"));
        int sent = 0;
        const auto guardedSend = [&](const ScopedRequest& r, const std::string& reg, const ScopedRequest* stored) {
            auto st = checkScopedBeforeSend(r, reg, stored);
            if (st.ok()) ++sent;  // the only place a request would reach a transport
            return st.ok() ? std::string("ok") : st.error().code;
        };
        check(guardedSend(S, regS, nullptr) == "ok" && guardedSend(n1.value(), regS, &S) == "ok" && guardedSend(W, regW, &S) == "ok",
              "S, S_nolock and W pass the pre-send check against the registered digests");
        check(sent == 3, "the three checked requests reach the transport");
        sent = 0;
        const std::string olderPin = line(readFile(gdir + "T_S.v6.sha256"));
        check(guardedSend(S, olderPin, nullptr) == "template_mismatch", "a changed pin (an older registered T_S) fails template_mismatch");
        check(guardedSend(S, "", nullptr) == "template_mismatch", "no registered digest fails template_mismatch");
        check(guardedSend(W, regS, &S) == "template_mismatch", "W checked against T_S fails template_mismatch");
        ScopedRequest tampered = S;
        tampered.templateBytes += " ";
        check(guardedSend(tampered, regS, nullptr) == "template_mismatch", "template bytes that do not hash to the recorded value fail template_mismatch");
        ScopedRequest oneByte = n1.value();
        oneByte.firstRequestBytes.back() = oneByte.firstRequestBytes.back() == '}' ? ']' : '}';
        check(guardedSend(oneByte, regS, &S) == "request_differs", "an S_nolock request one byte off the stored S fails request_differs");
        ScopedBrief ins = b1->brief;
        ins.prompt += " Also change the drums.";
        check(guardedSend(buildScopedRequest(ins, ScopedMode::W).value(), regW, &S) == "request_differs", "a W request with a planted instruction fails request_differs");
        check(guardedSend(W, regW, nullptr) == "request_differs" && guardedSend(n1.value(), regS, nullptr) == "request_differs",
              "W and S_nolock without a stored S fail request_differs");
        check(sent == 0, "no refused request reaches the transport (spy count 0)");
    }

    // repair text equality with the bench source (FR-009, FR-011: the bench file is read, never changed)
    {
        const std::string bench = readFile(root + "/src/evolution/comparative_benchmark.cpp");
        const std::string rep = scopedCompileRepairText({"x"});
        check(rep == "The plan was not accepted by the MGL compiler. Diagnostics:\n- x\nAnswer again with the complete corrected MGL 1 document only.",
              "the compile repair text has the bench layout");
        for (const char* lit : {"\"The plan was not accepted by the MGL compiler. Diagnostics:\\n\"", "msg += \"- \" + d + \"\\n\";",
                                "\"Answer again with the complete corrected MGL 1 document only.\""})
            check(bench.find(lit) != std::string::npos, std::string("the bench source holds the literal ") + lit);
    }

    if (failures) {
        std::printf("scoped_request_test: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("scoped_request_test: OK\n");
    return 0;
}
