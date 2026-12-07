// MG-928 (Round 7 G5b): Qt-free checks of the paraphrase audit, the plan fields and theory key --batch, on committed
// development fixtures (class D) and planted copies (class P) only; never registered evaluation inputs, the theory
// test split or out/r6-holdout. Expected values: tests/r7/validity_sets/fixtures/mg928/goldens.json (written by the
// Python reference, validity.py and e52 `correct`, on these inputs; see the feature's equivalence.md), the committed
// manifest and the single `theory key` call.
//   r7_mg928_check paraphrase <repo>        core.r7_paraphrase_audit
//   r7_mg928_check plan <repo>              core.r7_plan_fields
//   r7_mg928_check keybatch <repo> <work>   core.r7_key_batch
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "studio_core.h"
#include "midigenesis/analysis/paraphrase_audit.h"
#include "midigenesis/analysis/plan_fields.h"
#include "midigenesis/analysis/py_json.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"

namespace pa = mg::analysis::paraphrase;
namespace pf = mg::analysis::planfields;
using mg::Json;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                                    \
    do {                                                                                      \
        if (!(cond)) {                                                                        \
            ++g_failures;                                                                     \
            std::printf("FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                     \
    } while (0)

std::string readLf(const std::filesystem::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return mg::analysis::pyjson::lf(ss.str());
}
Json readJson(const std::filesystem::path& p) { return Json::parse(readLf(p)).value(); }
std::vector<std::string> strings(const Json& a) {
    std::vector<std::string> v;
    for (const auto& x : a.asArray()) v.push_back(x.asString());
    return v;
}

void modeParaphrase(const std::filesystem::path& root) {
    const auto set = root / "tests/r6/metamorphic/briefs";
    const auto briefs = root / "tests/fixtures/r6/main/briefs";
    const auto sidecars = root / "tests/fixtures/r6/main/sidecars";
    std::size_t rows = 0, probs = 0;
    for (int n = 1; n <= 24; ++n) {
        char id[16];
        std::snprintf(id, sizeof id, "main-%02d", n);
        const Json doc = readJson(set / (std::string(id) + ".json"));
        auto a = pa::auditDoc(doc, pa::briefText(readLf(briefs / (std::string(id) + ".md"))), readJson(sidecars / (std::string(id) + ".targets.json")));
        EXPECT(a.ok(), std::string(id) + " audit ran");
        if (!a.ok()) continue;
        rows += a->rows.size();
        probs += a->problems.size();
        for (const auto& p : a->problems) std::printf("  unexpected: %s\n", p.c_str());
    }
    EXPECT(rows == 240 && probs == 0, "the committed set: 240 paraphrases, 0 problems");
    const Json manifest = readJson(set / "manifest.json");
    std::map<std::string, std::string> present;
    for (const auto& [name, h] : manifest["files"].asObject()) {
        (void)h;
        present[name] = readLf(set / name);
    }
    auto sc = pa::setCheck(manifest, present);
    EXPECT(sc.matches && sc.setSha256 == manifest["set_sha256"].asString(), "set sha256 equals the manifest");
    auto planted = present;
    planted["main-01.json"] += " ";
    auto sp = pa::setCheck(manifest, planted);
    EXPECT(!sp.matches && sp.problems.size() == 1 && sp.problems[0] == "manifest hash of main-01.json does not match", "planted file hash reported");
    planted.erase("README.md");
    auto sm = pa::setCheck(manifest, planted);
    EXPECT(!sm.matches && sm.problems.size() == 2 && sm.problems[0] == "missing README.md", "missing listed file reported");

    const Json g = readJson(root / "tests/r7/validity_sets/fixtures/mg928/goldens.json");
    const Json sc0 = readJson(sidecars / "main-01.targets.json");
    const std::string orig = pa::briefText(readLf(briefs / "main-01.md"));
    int cases = 0;
    for (const auto& [name, c] : g["audit"].asObject()) {
        auto r = pa::auditParaphrase(orig, c["text"].asString(), sc0, c["targets"]);
        EXPECT(r.ok() && r.value() == strings(c["problems"]), "audit case " + name);
        if (r.ok()) for (const auto& p : r.value()) std::printf("audit %s -> %s\n", name.c_str(), p.c_str());
        ++cases;
    }
    int m = 0;
    for (const auto& c : g["mentions"].asArray()) {
        EXPECT(pa::mentions(c["text"].asString()) == strings(c["mentions"]), "mentions of text " + std::to_string(m));
        ++m;
    }
    for (const auto& [n, w] : g["number_words"].asObject()) EXPECT(pa::numberWords(std::stoi(n)) == w.asString(), "number words " + n);
    std::printf("paraphrase: 240 rows clean, %d audit cases, %d mention texts equal the Python\n", cases, m);
}

void modePlan(const std::filesystem::path& root) {
    const auto F = root / "tests/r7/validity_sets/fixtures/mg928";
    const Json g = readJson(F / "goldens.json");
    std::map<std::string, Json> fields;
    for (const auto& [name, want] : g["fields"].asObject()) {
        auto f = pf::planFields(readLf(F / (name + ".mgl")), want["genre"]);
        EXPECT(f.ok() && pa::jsonEqual(f.value(), want), "fields of " + name + ": " + (f.ok() ? f.value().dump() : f.error().message));
        if (f.ok()) fields[name] = f.value();
    }
    const Json sc0 = readJson(root / "tests/fixtures/r6/main/sidecars/main-01.targets.json");
    const std::string orig = pa::briefText(readLf(root / "tests/fixtures/r6/main/briefs/main-01.md"));
    Json defaults = Json::object();
    for (const auto& f : pf::fieldNames()) defaults[f] = fields["probe"][f];
    int pairs = 0;
    for (const auto& p : g["pairs"].asArray()) {
        const std::string a = p["a"].asString(), b = p["b"].asString();
        std::vector<std::string> ann = strings(p["announced"]);
        const Json got = pf::compare(fields[a], fields[b], sc0, orig, defaults, ann);
        EXPECT(pa::jsonEqual(got, p["fields"]), "compare " + a + " vs " + b + ": " + got.dump());
        for (const auto& f : pf::fieldNames())
            EXPECT((pf::same(f, fields[a][f], fields[b][f]) ? "same" : "flip") == p["verdicts"][f].asString(), "verdict " + f + " " + a + "/" + b);
        ++pairs;
    }
    for (const auto& [t, want] : g["key_parts"].asObject()) EXPECT(pa::jsonEqual(pf::keyParts(t), want), "key_parts '" + t + "'");
    for (const auto& [t, want] : g["section_name"].asObject()) EXPECT(pf::sectionName(t) == want.asString(), "section_name '" + t + "'");
    auto keyObj = [](const Json& k) {
        if (k.isNull()) return Json();
        Json o = Json::object();
        o["tonic"] = k.asArray()[0];
        o["mode"] = k.asArray()[1];
        return o;
    };
    int hits = 0;
    for (const auto& h : g["hits"].asArray()) {
        Json tied = Json::array();
        for (const auto& t : h["tied"].asArray()) tied.push(keyObj(t));
        EXPECT(pf::acceptableHit(keyObj(h["key"]), tied, tied.size() > 0, h["acceptable"]) == h["hit"].asBool(), "acceptable hit " + std::to_string(hits));
        ++hits;
    }
    auto bad = pf::planFields("TEMPO fast\n", Json());
    EXPECT(!bad.ok() && bad.error().code == "plan_fields.parse", "a TEMPO that is not a number is a parse error");
    std::printf("plan: %zu plans, %d pairs, %d hit cases equal the Python\n", fields.size(), pairs, hits);
}

struct RunOut {
    int code;
    Json env;
};
RunOut runStudio(const std::vector<std::string>& args) {
    mg::studio::Host host;
    host.program = "r7_mg928_check";
    std::ostringstream out, err;
    std::istringstream in;
    const int code = mg::studio::run(args, host, out, err, in);
    auto j = Json::parse(out.str());
    return {code, j.ok() ? j.value() : Json()};
}

void modeKeyBatch(const std::filesystem::path& root, const std::filesystem::path& work) {
    std::error_code ec;
    std::filesystem::remove_all(work, ec);
    std::filesystem::create_directories(work);
    const auto dev = root / "tests/r6/theory/fixtures/dev";
    std::vector<std::string> labels;
    for (const auto& e : std::filesystem::directory_iterator(dev)) {
        const std::string n = e.path().filename().string();
        if ((n.rfind("key-", 0) == 0 || n.rfind("contra-", 0) == 0) && n.size() > 11 && n.substr(n.size() - 11) == ".label.json") labels.push_back(n);
    }
    std::sort(labels.begin(), labels.end());
    Json inputs = Json::array();
    std::size_t taken = 0;
    for (std::size_t i = 0; i < labels.size() && taken < 12; i += labels.size() / 12 + 1, ++taken) {
        const Json lab = readJson(dev / labels[i]);
        Json e = Json::object();
        e["id"] = lab["passage_id"];
        const bool smf = taken % 4 == 3;  // every fourth by its SMF
        e["file"] = (dev / lab["files"][smf ? "smf" : "mgl"].asString()).string();
        e["acceptable"] = lab["expected"].asArray()[0]["evidence"]["acceptable"];
        inputs.push(e);
    }
    Json missing = Json::object();
    missing["id"] = "missing";
    missing["file"] = "no-such-passage.mgl";
    inputs.push(missing);
    Json list = Json::object();
    list["inputs"] = inputs;
    {
        std::ofstream o(work / "list.json", std::ios::binary);
        o << list.dump();
    }
    int compared = 0;
    for (const char* est : {"kk", "temperley"}) {
        auto b = runStudio({"studio", "theory", "key", "--batch", "--inputs", (work / "list.json").string(), "--estimator", est, "--mode", "notes_only",
                            "--bass-weight", "2", "--json"});
        EXPECT(b.code == 0 && b.env["result"]["outcome"].asString() == "scored", std::string("batch ") + est + " ran");
        const Json& rows = b.env["result"]["rows"];
        EXPECT(rows.isArray() && rows.size() == inputs.size(), "one row per input");
        if (!rows.isArray()) continue;
        for (std::size_t i = 0; i < rows.size(); ++i) {
            const Json& r = rows.asArray()[i];
            const Json& in = inputs.asArray()[i];
            auto s = runStudio({"studio", "theory", "key", "--input", (work / in["file"].asString()).string(), "--mode", "notes_only", "--profile", est,
                                "--bass-weight", "2", "--json"});
            EXPECT(r["exit"].asInt() == s.code, "row exit equals the single call: " + in["id"].asString());
            if (s.code == 0) {
                const Json& k = s.env["result"]["key"];
                EXPECT(pa::jsonEqual(r["key"], k["key"]) && pa::jsonEqual(r["tied"], k["tied"]) && pa::jsonEqual(r["tied_keys"], k["tied_keys"]) &&
                           r["outcome"].asString() == s.env["result"]["outcome"].asString(),
                       "row equals the single call: " + in["id"].asString());
                EXPECT(r["acceptable_hit"].asBool() == pf::acceptableHit(k["key"], k["tied_keys"], k["tied"].asBool(), in["acceptable"]),
                       "acceptable hit: " + in["id"].asString());
            } else {
                EXPECT(r["outcome"].asString() == "error" && r["error"]["code"].asString() == s.env["error"]["code"].asString(),
                       "error row keeps the single call's code: " + in["id"].asString());
            }
            ++compared;
        }
        std::printf("batch %s: counts %s\n", est, b.env["result"]["counts"].dump().c_str());
    }
    auto as = runStudio({"studio", "theory", "key", "--batch", "--inputs", (work / "none.json").string(), "--estimator", "as", "--json"});
    EXPECT(as.code == 2 && as.env["error"]["code"].asString() == "key.unknown_option", "as is refused before the list is read");
    auto noList = runStudio({"studio", "theory", "key", "--batch", "--inputs", (work / "none.json").string(), "--estimator", "kk", "--json"});
    EXPECT(noList.code == 3 && noList.env["error"]["code"].asString() == "studio.io.key_batch", "a missing list is studio.io.key_batch");
    auto withInput = runStudio({"studio", "theory", "key", "--batch", "--inputs", (work / "list.json").string(), "--estimator", "kk", "--input",
                                (dev / (labels[0].substr(0, labels[0].size() - 11) + ".mgl")).string(), "--json"});
    EXPECT(withInput.code == 2, "--batch with --input is refused");
    auto noSong = runStudio({"studio", "theory", "key", "--json"});
    EXPECT(noSong.code == 2 && noSong.env["error"]["code"].asString() == "studio.usage.song", "theory key without a song is still studio.usage.song");
    std::printf("keybatch: %d rows equal the single calls\n", compared);
}

}  // namespace

MG_TEST_MAIN_ARGS(r7_mg928_check, int argc, char** argv) {
    if (argc < 3) {
        std::printf("usage: r7_mg928_check paraphrase|plan|keybatch <repo> [work]\n");
        return 2;
    }
    const std::string mode = argv[1];
    const std::filesystem::path root = argv[2];
    if (mode == "paraphrase") modeParaphrase(root);
    else if (mode == "plan") modePlan(root);
    else if (mode == "keybatch" && argc >= 4) modeKeyBatch(root, argv[3]);
    else {
        std::printf("unknown mode %s\n", mode.c_str());
        return 2;
    }
    if (g_failures) {
        std::printf("r7_mg928_check: FAIL %s (%d)\n", mode.c_str(), g_failures);
        return 1;
    }
    std::printf("r7_mg928_check: OK %s\n", mode.c_str());
    return 0;
}
