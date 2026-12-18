// MG-3698: the review stdio adapter's listing and argument checks (src/orchestration/review_stdio.cpp) on planted cases.
// Inputs are written as Python's json.dumps writes them; expected texts are the old adapter's (morph_stdio.py before
// MG-3698). The byte-identity of whole replies is checked by core.review_stdio_parity.
#include "mg_test_main.h"

#include <cstdio>
#include <string>

#include "midigenesis/orchestration/review_stdio.h"

namespace rs = mg::orch::reviewstdio;

namespace {
int failures = 0;
void expect(bool ok, const std::string& what) {
    if (!ok) {
        ++failures;
        std::printf("FAIL %s\n", what.c_str());
    }
}
const std::string kM = R"("source": "x", "sha256": "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", "dialect": "funk", "weights": "w", "lane": "BASS", "lead": "LEAD", "section": 1)";
const std::string kSel = R"(["lane", "lead", "weights", "dialect"])";
const std::string kR = kM + R"(, "reference_base64": "AAAA", "midi_sha256": "b", "edits": [{"bundle": {}}])";
const std::string kS = R"("source": "x", "sha256": "a", "reference_base64": "AAAA", "midi_sha256": "b", "dialect": "funk", "weights": "w", "lead": "LEAD")";

void is(const char* tool, const std::string& args, int exit, const std::string& text, bool handoff = false,
        const std::string& alnum = kSel) {
    const auto r = rs::check(tool, "{\"arguments\": " + args + ", \"alnum\": " + alnum + "}", handoff);
    expect(r.exit == exit && r.text == text,
           std::string(tool) + " " + args.substr(0, 120) + " -> " + std::to_string(r.exit) + " [" + r.text + "]");
}
std::string obj(const std::string& body) { return "{" + body + "}"; }
}  // namespace

MG_TEST_MAIN(review_stdio_check) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const std::string only = "Only the declared inline arguments are accepted";
    // morph
    is("morph", obj(kM), 0, "");
    is("morph", "[]", 2, only);
    is("morph", "{}", 2, only);
    is("morph", obj(kM + R"(, "extra": 1)"), 2, only);
    is("morph", R"({"source": "", "sha256": "a", "dialect": "funk", "weights": "w", "lane": "B", "lead": "L", "section": 1})", 2, "Invalid source size");
    is("morph", R"({"source": 5, "sha256": "a", "dialect": "funk", "weights": "w", "lane": "B", "lead": "L", "section": 1})", 2, "Invalid source size");
    is("morph", R"({"source": "a\ud800b", "sha256": "a", "dialect": "funk", "weights": "w", "lane": "B", "lead": "L", "section": 1})", 2,
       "'utf-8' codec can't encode character '\\ud800' in position 1: surrogates not allowed");
    is("morph", R"({"source": "\ud83d\ude00\udc00\ud800z", "sha256": "a", "dialect": "funk", "weights": "w", "lane": "B", "lead": "L", "section": 1})", 2,
       "'utf-8' codec can't encode characters in position 1-2: surrogates not allowed");
    {   // 131073 two-byte characters are 262146 bytes
        std::string big;
        for (int i = 0; i < 131073; ++i) big += "\\u00e9";
        is("morph", R"({"source": ")" + big + R"(", "sha256": "a", "dialect": "funk", "weights": "w", "lane": "B", "lead": "L", "section": 1})", 2, "Invalid source size");
        std::string fits;
        for (int i = 0; i < 131072; ++i) fits += "\\u00e9";
        is("morph", R"({"source": ")" + fits + R"(", "sha256": "a", "dialect": "funk", "weights": "w", "lane": "B", "lead": "L", "section": 1})", 0, "");
    }
    is("morph", obj(kM), 2, "Invalid selector", false, R"(["lead", "weights", "dialect"])");
    is("morph", R"({"source": "x", "sha256": "a", "dialect": "funk", "weights": "w", "lane": 5, "lead": "L", "section": 1})", 2, "Invalid selector");
    {
        std::string long65(65, 'x');
        is("morph", R"({"source": "x", "sha256": "a", "dialect": "funk", "weights": "w", "lane": "B", "lead": ")" + long65 + R"(", "section": 1})", 2, "Invalid selector");
    }
    is("morph", R"({"source": "x", "sha256": "a", "dialect": "xx", "weights": "w", "lane": "\u00fc", "lead": "L", "section": 1})", 2, "Invalid dialect");
    for (const char* bad : {"0", "-5", "true", "1.0", "-100000000000000000000000000000"})
        is("morph", R"({"source": "x", "sha256": "a", "dialect": "funk", "weights": "w", "lane": "B", "lead": "L", "section": )" + std::string(bad) + "}", 2, "Invalid section");
    is("morph", R"({"source": "x", "sha256": "a", "dialect": "jazz", "weights": "w", "lane": "B", "lead": "L", "section": 1000000000000000000000000000000})", 2, "Invalid dialect");
    is("morph", obj(kM + R"(, "lead_section": 0)"), 2, "Invalid section");
    is("morph", obj(kM + R"(, "indices": 5)"), 2, "Invalid selection");
    {
        std::string many = "[1";
        for (int i = 0; i < 4096; ++i) many += ", 1";
        is("morph", obj(kM + R"(, "indices": )" + many + "]"), 2, "Invalid selection");
    }
    is("morph", obj(kM + R"(, "plan": [])"), 2, "Use inline protections only");
    is("morph", obj(kM + R"(, "plan": {"locks": 1, "audio": 2})"), 2, "Use inline protections only");
    is("morph", obj(kM + R"(, "plan": {"locks": [[[[[[[[1]]]]]]]], "motion": {"a": {"b": {"c": {}}}}})"), 0, "");
    // morph.opportunities
    const std::string opp = "Expected inline source, SHA, dialect, lead and scopes only";
    is("morph.opportunities", "null", 2, opp);
    is("morph.opportunities", R"({"source": "x", "zzz": 1})", 2, opp);
    is("morph.opportunities", R"({"source": "x"})", 0, "");
    // chart.suggest
    const std::string sug = "Expected inline chart, reference MIDI, both hashes and selectors";
    is("chart.suggest", "[]", 2, sug);
    is("chart.suggest", obj(kS + R"(, "x": 1)"), 2, sug);
    is("chart.suggest", R"({"source": "x"})", 2, sug);
    is("chart.suggest", obj(kS), 0, "");
    is("chart.suggest", obj(kS + R"(, "bar": 0)"), 2, "Invalid bar");
    is("chart.suggest", obj(kS + R"(, "bar": 1.0)"), 2, "Invalid bar");
    is("chart.suggest", obj(kS + R"(, "bar": true)"), 2, "Invalid bar");
    is("chart.suggest", obj(kS + R"(, "bar": 100001)"), 2, "Invalid bar");
    is("chart.suggest", obj(kS + R"(, "bar": 100000, "limit": 4)"), 2, "Invalid limit");
    is("chart.suggest", obj(kS + R"(, "limit": 2, "bar": 10000000000000000000000000000000000000000)"), 2, "Invalid bar");
    is("chart.suggest", obj(kS + R"(, "require_above": NaN)"), 2, "Invalid require_above");
    is("chart.suggest", obj(kS + R"(, "require_above": Infinity)"), 2, "Invalid require_above");
    is("chart.suggest", obj(kS + R"(, "require_above": 1.5)"), 2, "Invalid require_above");
    is("chart.suggest", obj(kS + R"(, "require_above": -0.0, "plan": [])"), 2, "Expected inline protections");
    is("chart.suggest", obj(kS + R"(, "plan": 5, "lane": "")"), 2, "Expected inline protections");
    is("chart.suggest", obj(kS + R"(, "lane": "", "plan": 5)"), 2, "Invalid lane");
    is("chart.suggest", obj(kS + R"(, "prior": 5, "require_above": 1)"), 0, "");
    is("chart.suggest", R"({"source": "", "sha256": "a", "reference_base64": "A", "midi_sha256": "b", "dialect": "d", "weights": "w", "lead": "L"})", 2, "Invalid source");
    is("chart.suggest", R"({"source": "x", "sha256": "a", "reference_base64": "A", "midi_sha256": "b", "dialect": "d", "weights": "w", "lead": 7})", 2, "Invalid lead");
    {
        std::string w;  // 129 astral characters: 129 code points, more than 128
        for (int i = 0; i < 129; ++i) w += "\\ud83d\\ude00";
        is("chart.suggest", R"({"source": "x", "sha256": "a", "reference_base64": "A", "midi_sha256": "b", "dialect": ")" + w + R"(", "weights": "w", "lead": "L"})", 2, "Invalid dialect");
        std::string w128;
        for (int i = 0; i < 128; ++i) w128 += "\\ud83d\\ude00";
        is("chart.suggest", R"({"source": "x", "sha256": "a", "reference_base64": "A", "midi_sha256": "b", "dialect": ")" + w128 + R"(", "weights": "w", "lead": "L"})", 0, "");
    }
    // chart.review / chart.deliver
    const std::string fields = "Supply the listed inline fields only";
    const std::string edits = "Only inline bundles and selected existing-note controls are accepted";
    is("chart.review", obj(kR), 0, "");
    is("chart.review", "null", 2, fields);
    is("chart.review", obj(kR + R"(, "strategy": "x")"), 2, fields);
    is("chart.deliver", "[]", 2, fields);
    is("chart.deliver", obj(kR), 2, "No private delivery root configured");
    is("chart.deliver", obj(kR), 0, "", true);
    is("chart.review", obj(kM + R"(, "reference_base64": "A", "midi_sha256": "b", "edits": [])"), 2, edits);
    is("chart.review", obj(kM + R"(, "reference_base64": "A", "midi_sha256": "b", "edits": [{"bundle": 1, "morph": 2}])"), 2, edits);
    is("chart.review", obj(kM + R"(, "reference_base64": "A", "midi_sha256": "b", "edits": [{}])"), 2, edits);
    is("chart.review", obj(kM + R"(, "reference_base64": "A", "midi_sha256": "b", "edits": [1])"), 2, edits);
    is("chart.review", obj(kM + R"(, "reference_base64": "A", "midi_sha256": "b", "edits": [{"morph": {"deep": [[[{}]]]}}])"), 0, "");
    is("chart.review", obj(kR), 2, "Invalid selector", false, R"(["lane", "lead", "dialect"])");
    is("chart.review", obj(kR + R"(, "lead_section": 1.5)"), 2, "Invalid section");
    is("chart.review", obj(kR + R"(, "plan": "ab")"), 0, "");  // dict(plan) stays in Python
    // chart.experiment
    is("chart.experiment", "{}", 2, "configure --handoff-root to use chart.experiment");
    is("chart.experiment", "null", 2, "unsupported experiment arguments", true);
    is("chart.experiment", R"({"x": 1})", 2, "unsupported experiment arguments", true);
    is("chart.experiment", R"({"action": "run", "run_id": "a"})", 2, "new run needs no ID", true);
    is("chart.experiment", R"({"run_id": 5})", 2, "new run needs no ID", true);
    is("chart.experiment", R"({})", 0, "", true);
    is("chart.experiment", R"({"action": "bogus"})", 2, "invalid action", true);
    is("chart.experiment", R"({"action": null})", 2, "invalid action", true);
    is("chart.experiment", R"({"action": ["run"]})", 2, "invalid action", true);
    is("chart.experiment", R"({"action": "status"})", 2, "supply only action and opaque run_id", true);
    is("chart.experiment", R"({"action": "status", "run_id": "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"})", 2, "supply only action and opaque run_id", true);
    is("chart.experiment", R"({"action": "cancel", "run_id": "0123456789abcdef0123456789abcdef"})", 0, "", true);
    is("chart.experiment", R"({"action": "cancel", "run_id": 5})", 0, "", true);  // Python's TypeError text stays in Python
    is("chart.experiment", R"({"action": "resume", "run_id": "0123456789abcdef0123456789abcdef", "plan": {}})", 2, "supply only action and opaque run_id", true);
    // usage errors
    expect(rs::check("nope", R"({"arguments": {}, "alnum": []})", false).exit == 1, "unknown tool is a usage error");
    expect(rs::check("morph", "not json", false).exit == 1, "unreadable JSON is a usage error");
    expect(rs::check("morph", R"({"arguments": {}})", false).exit == 1, "missing alnum is a usage error");

    // tools
    const std::string native =
        R"([{"name": "engines.search", "description": "E", "inputSchema": {"type": "object", "x": 1.5}}, {"name": "zzz", "description": "Z", "inputSchema": {}}, )"
        R"({"name": "generator.describe", "description": "D", "inputSchema": {"a": 1}, "extra": true}, {"name": "chart.check", "description": "C", "inputSchema": {}}, )"
        R"({"name": "chart.extract", "description": "X", "inputSchema": {"b": [1, 2]}}, {"name": "chart.analyze", "description": "A\u00e9", "inputSchema": {}}])";
    const auto plain = rs::tools(native, false);
    expect(plain.exit == 0, "tools: listing");
    const auto pos = [&](const std::string& s, const std::string& what) { return s.find(what); };
    const auto& t = plain.text;
    expect(pos(t, R"({"name":"morph",)") == 1, "tools: morph first");
    expect(pos(t, R"({"name":"morph.opportunities")") < pos(t, R"({"name":"chart.suggest")") &&
               pos(t, R"({"name":"chart.suggest")") < pos(t, R"({"name":"engines.search")") &&
               pos(t, R"({"name":"engines.search")") < pos(t, R"({"name":"generator.describe")") &&
               pos(t, R"({"name":"chart.analyze")") < pos(t, R"({"name":"chart.review")"),
           "tools: order");
    expect(pos(t, R"({"name":"engines.search","description":"E","inputSchema":{"type": "object", "x": 1.5}})") != std::string::npos,
           "tools: native entries re-emitted from their raw spans");
    expect(pos(t, R"({"name":"generator.describe","description":"Registry metadata only. No seed or musical probes.","inputSchema":{"type":"object","required":["strategy"],"additionalProperties":false,"properties":{"strategy":{"type":"string","maxLength":128}}}})") != std::string::npos,
           "tools: generator.describe override");
    expect(pos(t, "zzz") == std::string::npos && pos(t, "chart.deliver") == std::string::npos &&
               pos(t, "chart.experiment") == std::string::npos,
           "tools: no other tools without the handoff root");
    const auto withRoot = rs::tools(native, true);
    expect(withRoot.exit == 0 && pos(withRoot.text, R"({"name":"chart.deliver")") > pos(withRoot.text, R"({"name":"chart.review")") &&
               pos(withRoot.text, R"({"name":"chart.experiment")") > pos(withRoot.text, R"({"name":"chart.deliver")"),
           "tools: handoff tools follow chart.review");
    const auto missing = rs::tools(R"([{"name": "engines.search", "description": "E", "inputSchema": {}}])", false);
    expect(missing.exit == 2 && missing.text == "native tool discovery incomplete", "tools: missing native tool");
    expect(rs::tools("{}", false).exit == 1, "tools: not an array");

    if (failures == 0) std::printf("review_stdio_check: OK\n");
    return failures == 0 ? 0 : 1;
}
