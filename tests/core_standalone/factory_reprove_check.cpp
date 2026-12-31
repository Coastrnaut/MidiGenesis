// MG-3680 Qt-free check: the re-proof comparison rule (numbers within 1e-12 of their size, everything else exact,
// catalogue inputs by hash), the plan refusals (schema, ids, kinds, required fields, holdout-free paths, unknown
// attempts), item failures that quarantine one item without stopping the run (missing song folder, missing step files),
// the write-once report folder and the counts. Song and step re-runs on the funk-002 dev fixture are in
// tests/cli/factory_reprove.cmake. Amendment 001: re-export, census and record items, and (lead addition) harness
// items and harness lists over planted harness folders. Planted data only.
#include "mg_test_main.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <optional>
#include <set>
#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/factory_post.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/orchestration/factory_provenance.h"
#include "midigenesis/orchestration/factory_record.h"
#include "midigenesis/orchestration/factory_reprove.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

using namespace mg;
namespace fp = mg::orch::factory;
namespace fs = std::filesystem;

Json parse(const std::string& text) { return Json::parse(text).value(); }

void write(const fs::path& p, const std::string& text) {
    fs::create_directories(p.parent_path());
    std::ofstream(p, std::ios::binary) << text;
}

Json build() { return parse(R"({"id":"0.0.0-test@0000000","program_sha256":"unknown"})"); }

}  // namespace

MG_TEST_MAIN_ARGS(factory_reprove_check, int argc, char** argv) {
    // --- MG-3676 amendment 001: rule versions are separate, named by rule 128-142's (and chain_revoked's) code hash
    {
        auto verdictWith = [](const std::string& main, const std::string& chain) {
            return parse(R"({"rule_hashes":{"rules":[{"id":"128-142","code_sha256":")" + main +
                         R"("},{"id":"chain_revoked","code_sha256":")" + chain + R"("}]}})");
        };
        const std::string v3676 = "6e6dd77c264273f8e206ed13fb0420410d150626808c32e0553ebff0b8e85653",
                          c3676 = "638b614750ffa35d8f7bb70311e14b4b54671995e93610fb3b740608453f0fe6",
                          v3678 = "47f9e17ca0574006e2f98a02639c2abd5059c150b80143d6585d3e135c7f3269",
                          c3678 = "c06bf6c92f8f96b33273bbbc1beb0ccf1a5531c4c0a174273bce8f5af7619cc3",
                          vPre = "851e406cad382b7b13d5083e9a57fe3a31fe60dc9c4d533d6b43288da71e833e";
        check(std::size(fp::kRuleVersions) == 4, "four 128-142 versions are known");
        check(fp::ruleVersionOf(verdictWith("ddf3b79d40f18f7f12f1dc5ebbcf624508adbfa8a82bddae35e5c4dbcf9b7e6c",
                                            "8ab51a768e3c70bf9ce8434eb7368ddd6811223fd10ea3c4ae709be1c0336b14")) == "MG-3628",
              "the MG-3628 pair names version MG-3628 (amendment 006)");
        check(fp::ruleVersionOf(verdictWith(v3676, c3676)) == "MG-3676", "the MG-3676 pair names version MG-3676");
        check(fp::ruleVersionOf(verdictWith(v3678, c3678)) == "MG-3678", "the MG-3678 pair names version MG-3678");
        check(fp::ruleVersionOf(verdictWith(vPre, std::string(64, 'a'))) == "pre-MG-3678", "pre-MG-3678 by 128-142 alone");
        check(fp::ruleVersionOf(verdictWith(v3676, c3678)) == "unknown", "a mixed pair is no version (never an equivalent)");
        check(fp::ruleVersionOf(verdictWith(std::string(64, 'b'), c3676)) == "unknown", "an unlisted 128-142 hash is unknown");
        check(fp::ruleVersionOf(parse(R"({"rule_hashes":{"constants_sha256":"x"}})")) == "none", "no rule list is none");
        check(fp::compareRecords(verdictWith(v3678, c3678), verdictWith(v3676, c3676)).decisionDiffers(),
              "a re-proof under another version still differs");
    }
    // --- the comparison rule
    {
        const Json a = parse(R"({"state":"held","judge":{"value":0.5,"n":3},"reasons":[{"code":"x"}]})");
        check(fp::compareRecords(a, a).differences.empty(), "a record equals itself");
        Json b = parse(R"({"state":"held","judge":{"value":0.500000000000001,"n":3},"reasons":[{"code":"x"}]})");
        {
            const auto d = fp::compareRecords(a, b);
            check(d.differences.empty() && d.drift.size() == 1 && d.drift[0].path == "/judge/value",
                  "1e-15 drift is a match and is disclosed as drift");
            check(fp::compareRecords(a, a).drift.empty(), "no drift between equal records");
        }
        b = parse(R"({"state":"held","judge":{"value":0.500001,"n":3},"reasons":[{"code":"x"}]})");
        auto c = fp::compareRecords(a, b);
        check(c.scoreDiffers() && !c.decisionDiffers() && c.differences.size() == 1 && c.differences[0].path == "/judge/value",
              "1e-6 drift is a score difference at /judge/value");
        b = parse(R"({"state":"ready","judge":{"value":0.5,"n":3},"reasons":[{"code":"x"}]})");
        c = fp::compareRecords(a, b);
        check(c.decisionDiffers() && !c.scoreDiffers() && c.differences[0].path == "/state", "a changed state is a decision difference");
        b = parse(R"({"state":"held","judge":{"value":0.5,"n":3},"reasons":[{"code":"y"}]})");
        check(fp::compareRecords(a, b).differences.at(0).path == "/reasons/0/code", "a changed reason code is named by its path");
        b = parse(R"({"state":"held","judge":{"value":0.5},"reasons":[{"code":"x"}],"new":1})");
        c = fp::compareRecords(a, b);
        bool missing = false, extra = false;
        for (const auto& d : c.differences) {
            missing |= d.kind == "missing" && d.path == "/judge/n";
            extra |= d.kind == "extra" && d.path == "/new";
        }
        check(missing && extra && c.decisionDiffers(), "a missing and an extra key are decision differences");
        b = parse(R"({"state":"held","judge":{"value":0.5,"n":3},"reasons":[]})");
        check(fp::compareRecords(a, b).differences.at(0).path == "/reasons#length", "a list length change is a decision difference");
        b = parse(R"({"state":"held","judge":{"value":"0.5","n":3},"reasons":[{"code":"x"}]})");
        check(fp::compareRecords(a, b).decisionDiffers(), "a number turned text is a decision difference");
        check(fp::compareRecords(parse(R"({"n":3})"), parse(R"({"n":3.0})")).differences.empty(), "integer 3 equals 3.0");
        check(fp::compareRecords(parse(R"({"n":1e12})"), parse(R"({"n":1000000000000.0001})")).differences.empty(),
              "large values compare relative to their size");
        // Catalogue inputs compare by hash, whatever the path text.
        const Json ia = parse(R"({"inputs":{"reply":"r","catalogue:C:/x/cat.json":"h1","catalogue:other":"h2"}})");
        const Json ib = parse(R"({"inputs":{"reply":"r","catalogue:./cat.json":"h1","catalogue:o2":"h2"}})");
        check(fp::compareRecords(ia, ib).differences.empty(), "catalogue keys compare by their hashes");
        const Json ic = parse(R"({"inputs":{"reply":"r","catalogue:./cat.json":"h1"}})");
        c = fp::compareRecords(ia, ic);
        check(c.differences.size() == 1 && c.differences[0].path == "/inputs/catalogue:*", "a missing catalogue hash differs");
    }

    const fs::path root = fs::temp_directory_path() /
                          ("mg_reprove_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(root);
    auto run = [&](const std::string& planText, const std::string& outName) {
        write(root / "plan.json", planText);
        fp::ReproveOptions o;
        o.plan = (root / "plan.json").string();
        o.out = (root / outName).string();
        o.reprovedBy = build();
        return fp::reprove(o);
    };
    auto usage = [&](const std::string& planText, const std::string& what) {
        auto r = run(planText, "out-usage");
        check(!r.ok() && r.error().code == "factory.usage", what);
        check(!fs::exists(root / "out-usage"), what + ": nothing written");
    };

    // --- plan refusals
    usage(R"({"schema":"other","items":[{"id":"a","kind":"song","dir":"s"}]})", "wrong schema");
    usage(R"({"schema":"mg.factory.reprove.plan/1","items":[]})", "empty items");
    usage(R"({"schema":"mg.factory.reprove.plan/1","items":[{"id":"a","kind":"song","dir":"s"},{"id":"a","kind":"song","dir":"t"}]})",
          "duplicate ids");
    usage(R"({"schema":"mg.factory.reprove.plan/1","items":[{"id":"a","kind":"tune","dir":"s"}]})", "unknown kind");
    usage(R"({"schema":"mg.factory.reprove.plan/1","items":[{"id":"a","kind":"song"}]})", "song without dir");
    usage(R"({"schema":"mg.factory.reprove.plan/1","items":[{"id":"a","kind":"step","dialect":"funk","chart":"c","midi":"m","binding":"b"}]})",
          "step without made_build");
    usage(R"({"schema":"mg.factory.reprove.plan/1","items":[{"id":"a","kind":"step","dialect":"jazz","chart":"c","midi":"m","binding":"b","made_build":{"id":"x"}}]})",
          "unknown dialect");
    fs::create_directories(root / "songs" / "s1" / "attempt-1");
    usage(R"({"schema":"mg.factory.reprove.plan/1","items":[{"id":"a","kind":"song","dir":"songs/s1","attempt":2}]})", "unknown attempt");

    // --- item failures quarantine the item; the run goes on
    {
        auto r = run(R"({"schema":"mg.factory.reprove.plan/1","items":[
            {"id":"gone","kind":"song","dir":"songs/none"},
            {"id":"empty","kind":"song","dir":"songs/s1","scored_build":{"id":"other@1","program_sha256":"x"}},
            {"id":"t","kind":"step","dialect":"funk","chart":"t/final.mgchart","midi":"t/final.mid","binding":"t/binding.json",
             "made_build":{"id":"0.0.0-test@0000000","program_sha256":"unknown"},"purpose":"dev"}]})",
                     "out1");
        check(r.ok(), "a plan with failing items still writes a report");
        if (r.ok()) {
            const Json& rep = r.value().report;
            check(rep["schema"].asString() == "mg.factory.reprove/1" && rep["purpose_changed"].asBool(true) == false, "report schema");
            check(r.value().quarantined == 3 && r.value().reproved == 0, "three quarantined results");
            check(rep["results"].asArray().at(0)["codes"].asArray().at(0)["code"].asString() == "reprove.input_mismatch", "missing folder");
            check(rep["results"].asArray().at(2)["codes"].asArray().at(0)["code"].asString() == "reprove.input_mismatch" &&
                      rep["results"].asArray().at(2)["purpose"].asString() == "dev",
                  "missing step files, purpose kept");
            check(rep["build_splits"].size() == 1 && rep["build_splits"].asArray().at(0)["item"].asString() == "empty",
                  "a song scored on another build is listed as a split");
            check(rep["results"].asArray().at(1)["builds"]["reproved"]["id"].asString() == "0.0.0-test@0000000",
                  "the re-proving build is recorded");
            check(fs::exists(root / "out1" / "reprove.json") && !fs::exists(root / "out1" / "reprove.json.tmp"), "report in place");
        }
        // MG-4250 FR-016: a joined song names the BAR rule version it was judged by, as its record says; the record stays as it is.
        const std::string header = R"({"purpose":"dev","from_cell":{"text":{"warnings":["repeated lines taken out before line 9 of joined.txt, not yet accepted by a person: x",)"
                                   R"("joined at a line end after line 4 of joined.txt, accepted by the BAR rule, version 2, not by a person"]}}})";
        write(root / "songs" / "judged" / "record.json", header);
        write(root / "songs" / "earlier" / "record.json", R"({"purpose":"dev","from_cell":{"text":{"warnings":["joined at line 4 of joined.txt, accepted by the BAR rule, not by a person"]}}})");
        write(root / "songs" / "person" / "record.json", R"({"purpose":"dev","from_cell":{"text":{"bar_rule_version":2,"accepted_by":"Tester","warnings":["joined at line 4 of joined.txt, accepted by Tester"]}}})");
        auto judged = run(R"({"schema":"mg.factory.reprove.plan/1","items":[{"id":"j","kind":"song","dir":"songs/judged"},{"id":"e","kind":"song","dir":"songs/earlier"},{"id":"p","kind":"song","dir":"songs/person"}]})", "outBar");
        check(judged.ok() && judged.value().report["results"].asArray().at(0)["bar_rule_version"].asInt() == 2 &&
                  !judged.value().report["results"].asArray().at(1).contains("bar_rule_version"),
              "a result names version 2, and a record without a number gets none");
        check(judged.ok() && judged.value().report["results"].asArray().at(2)["bar_rule_version"].asInt() == 2,
              "a song that the rule held and a person accepted names the version, too");
        std::ifstream kept(root / "songs" / "judged" / "record.json", std::ios::binary);
        check(std::string((std::istreambuf_iterator<char>(kept)), std::istreambuf_iterator<char>()) == header, "the song record is not rewritten");
        // The same folder again is refused; so is a folder inside a song folder.
        auto again = run(R"({"schema":"mg.factory.reprove.plan/1","items":[{"id":"gone","kind":"song","dir":"songs/none"}]})", "out1");
        check(!again.ok() && again.error().code == "factory.usage", "an existing report folder is refused");
        auto inside = run(R"({"schema":"mg.factory.reprove.plan/1","items":[{"id":"s","kind":"song","dir":"songs/s1"}]})", "songs/s1/report");
        check(!inside.ok() && inside.error().code == "factory.usage" && !fs::exists(root / "songs" / "s1" / "report"),
              "a report folder inside a song folder is refused");
    }

    // --- amendment 001: re-export of a credited V2 sheet, census labels, record items, census.tsv
    if (argc < 2) {
        check(false, "the funk fixture chart path is the first argument");
    } else {
        std::ifstream cf(argv[1], std::ios::binary);
        const std::string chartText((std::istreambuf_iterator<char>(cf)), std::istreambuf_iterator<char>());
        auto smfOf = [&](const std::string& credit) {
            chart::ExpandOptions eo;
            eo.credit = credit;
            auto c = chart::compileChart(chartText, chart::Dialect::Funk, eo);
            return c.ok() ? std::string(c.value().smf.begin(), c.value().smf.end()) : std::string();
        };
        const std::string v1 = smfOf("V1 credit"), other = smfOf("Other credit");
        check(!v1.empty() && v1 != other, "the fixture chart builds, and the credit changes the bytes");
        // Byte edits of the last track: insert an event at its start (delta 0 or 1), or change the first note-on pitch.
        auto lastTrack = [](const std::string& b) {
            std::size_t pos = 14, last = 0;
            while (pos + 8 <= b.size() && b.compare(pos, 4, "MTrk") == 0) {
                last = pos;
                const std::size_t len = (std::size_t(static_cast<unsigned char>(b[pos + 4])) << 24) | (std::size_t(static_cast<unsigned char>(b[pos + 5])) << 16) |
                                        (std::size_t(static_cast<unsigned char>(b[pos + 6])) << 8) | static_cast<unsigned char>(b[pos + 7]);
                pos += 8 + len;
            }
            return last;
        };
        auto insertAtStart = [&](std::string b, const std::string& ev) {
            const std::size_t t = lastTrack(b);
            std::size_t len = (std::size_t(static_cast<unsigned char>(b[t + 4])) << 24) | (std::size_t(static_cast<unsigned char>(b[t + 5])) << 16) |
                              (std::size_t(static_cast<unsigned char>(b[t + 6])) << 8) | static_cast<unsigned char>(b[t + 7]);
            len += ev.size();
            for (int k = 0; k < 4; ++k) b[t + 4 + k] = static_cast<char>((len >> (24 - 8 * k)) & 0xff);
            b.insert(t + 8, ev);
            return b;
        };
        auto changeFirstNote = [&](std::string b) {
            for (std::size_t i = lastTrack(b) + 8; i + 2 < b.size(); ++i) {
                const unsigned char s0 = static_cast<unsigned char>(b[i]), p = static_cast<unsigned char>(b[i + 1]),
                                    v = static_cast<unsigned char>(b[i + 2]);
                if ((s0 & 0xf0) == 0x90 && p < 0x7f && v > 0 && v < 0x80) {
                    b[i + 1] = static_cast<char>(p + 1);
                    break;
                }
            }
            return b;
        };
        const std::string withControl = insertAtStart(v1, std::string("\x00\xb0\x07\x64", 4));
        const std::string moved = insertAtStart(v1, std::string("\x01\xff\x01\x00", 4));
        const std::string notePitch = changeFirstNote(v1);
        check(notePitch != v1, "a note pitch was changed");
        write(root / "v2" / "sheet.mgchart", chartText);
        write(root / "v2" / "same.mid", v1);
        write(root / "v2" / "other.mid", other);
        write(root / "v2" / "control.mid", withControl);
        write(root / "v2" / "moved.mid", moved);
        write(root / "v2" / "pitch.mid", notePitch);
        write(root / "v2" / "silent.mgchart", "not a chart\n");
        auto rx = [](const std::string& id, const std::string& chartPath, const std::string& midi, const std::string& extra) {
            return R"({"id":")" + id + R"(","kind":"reexport","dialect":"funk","chart":")" + chartPath + R"(","midi":")" + midi +
                   R"(","credit":"V1 credit")" + extra + "}";
        };
        // Refusals: nothing written.
        const std::string head = R"({"schema":"mg.factory.reprove.plan/1","items":[)";
        usage(head + rx("a", "v2/sheet.mgchart", "v2/same.mid", R"(,"census":["copy","bogus"])") + "]}", "unknown census label");
        usage(head + rx("a", "v2/sheet.mgchart", "v2/same.mid", R"(,"census":["copy","copy"])") + "]}", "repeated census label");
        usage(head + rx("a", "v2/sheet.mgchart", "v2/same.mid", R"(,"census":"copy")") + "]}", "census not a list");
        usage(head + R"({"id":"r","kind":"record"}]})", "record without reason");
        usage(head + R"({"id":"a","kind":"reexport","dialect":"funk","chart":"v2/sheet.mgchart","midi":"v2/same.mid"}]})", "reexport without credit");
        usage(head + rx("../x", "v2/sheet.mgchart", "v2/same.mid", "") + "]}", "unsafe reexport id");
        usage(head + rx("a", "v2/sheet.mgchart", "v2/same.mid", R"(,"historical":{"maker":1})") + "]}", "historical maker not a string");

        const std::string plan = head + rx("same", "v2/sheet.mgchart", "v2/same.mid", R"(,"census":["copy","cited"],"purpose":"dev")") + "," +
                                 rx("credit", "v2/sheet.mgchart", "v2/other.mid", R"(,"census":["mismatch"])") + "," +
                                 rx("control", "v2/sheet.mgchart", "v2/control.mid", R"(,"census":["broad"])") + "," +
                                 rx("moved", "v2/sheet.mgchart", "v2/moved.mid", R"(,"census":["pending"])") + "," +
                                 rx("pitch", "v2/sheet.mgchart", "v2/pitch.mid", R"(,"census":["revoked"])") + "," +
                                 rx("silent", "v2/silent.mgchart", "v2/same.mid", R"(,"census":["invalid"])") + "," +
                                 rx("nomidi", "v2/sheet.mgchart", "v2/none.mid", "") + "," +
                                 R"({"id":"r1","kind":"record","reason":"no source kept","census":["historical","invalid"],"historical":{"maker":"inferred mwbin","scorer":null}},)" +
                                 rx("hist", "v2/sheet.mgchart", "v2/same.mid", R"(,"historical":{"maker":"P5 ee3ad3226","scorer":"unstated"})") + "]}";
        auto r = run(plan, "out-rx");
        check(r.ok(), "the re-export plan runs");
        if (r.ok()) {
            const Json& rep = r.value().report;
            std::map<std::string, Json> res;
            for (const auto& x : rep["results"].asArray()) res[x["item"].asString()] = x;
            auto code = [&](const std::string& id) { return res[id]["codes"].size() ? res[id]["codes"].asArray().at(0)["code"].asString() : std::string(); };
            const Json& same = res["same"]["reexport"];
            check(res["same"]["state"].asString() == "reproved" && same["bytes_equal"].asBool() && same["conductor"].asString() == "equal" &&
                      same["events"]["differing"].asInt() == 0 && same["controls"]["differing"].asInt() == 0,
                  "SC-A01: the sheet rebuilt with its credit is reproved with 0 differences");
            std::ifstream rf(root / "out-rx" / "reexport" / "same.mid", std::ios::binary);
            check(std::string((std::istreambuf_iterator<char>(rf)), std::istreambuf_iterator<char>()) == v1, "the re-export file equals the archive");
            const Json& cr = res["credit"]["reexport"];
            check(code("credit") == "reprove.reexport_differs" && cr["conductor"].asString() == "credit only" && cr["events"]["differing"].asInt() >= 1 &&
                      cr["controls"]["differing"].asInt() == 0,
                  "credit only: conductor differs only in its text, no control differs");
            const Json& ct = res["control"]["reexport"];
            check(code("control") == "reprove.reexport_differs" && ct["controls"]["differing"].asInt() >= 1 && ct["events"]["differing"].asInt() >= 1 &&
                      ct["conductor"].asString() == "equal" && ct["controls"]["first"]["archived"].asString() == "b00764",
                  "one extra control event is counted and named");
            const Json& mv = res["moved"]["reexport"];
            check(code("moved") == "reprove.reexport_differs" && mv["events"]["differing"].asInt() >= 1 && mv["conductor"].asString() == "equal",
                  "events moved by a tick differ in the ordered comparison");
            const Json& pt = res["pitch"]["reexport"];
            check(code("pitch") == "reprove.reexport_differs" && pt["events"]["differing"].asInt() >= 1 && pt["controls"]["differing"].asInt() == 0 &&
                      pt["conductor"].asString() == "equal" && pt["tracks"]["archived"].asInt() == pt["tracks"]["reexported"].asInt(),
                  "a changed note differs in events only");
            check(code("silent") == "reprove.reexport_differs" && res["silent"]["reexport"]["file"].isNull() &&
                      !res["silent"]["reexport"]["why"].asString().empty() && !fs::exists(root / "out-rx" / "reexport" / "silent.mid"),
                  "a chart that builds nothing: quarantined with why, no file");
            check(code("nomidi") == "reprove.input_mismatch", "a missing archived MIDI quarantines with input_mismatch");
            check(code("r1") == "reprove.not_reprovable" && res["r1"]["reason"].asString() == "no source kept", "a record item gets its disposition");
            check(res["r1"]["historical"]["maker"].asString() == "inferred mwbin" && res["r1"]["historical"]["scorer"].isNull() &&
                      res["hist"]["historical"]["maker"].asString() == "P5 ee3ad3226" && !res["hist"]["builds"].contains("scored") &&
                      res["hist"]["builds"]["reproved"]["id"].asString() == "0.0.0-test@0000000",
                  "SC-A04: historical text verbatim, apart from the replay builds");
            check(res["same"]["purpose"].asString() == "dev" && res["credit"]["purpose"].asString() == "unstated", "purpose kept or unstated");
            check(rep["totals"]["reexports"].asInt() == 8 && rep["totals"]["reexports_differ"].asInt() == 6 && rep["totals"]["records"].asInt() == 1,
                  "totals count re-exports, differing ones and records");
            bool sums = true;
            for (const auto& [label, c] : rep["census"].asObject())
                sums = sums && c["reproved"].asInt() + c["quarantined"].asInt() == c["items"].asInt();
            check(sums && rep["census"]["invalid"]["items"].asInt() == 2 && rep["census"]["copy"]["reproved"].asInt() == 1 &&
                      rep["census"].size() == 8,
                  "SC-A03: every label counted, reproved + quarantined = items");
            std::ifstream tf(root / "out-rx" / "census.tsv", std::ios::binary);
            const std::string tsv((std::istreambuf_iterator<char>(tf)), std::istreambuf_iterator<char>());
            check(tsv.rfind("item\tkind\tlabels\tstate\tcodes\tmade\tscored\treproved\thistorical_maker\thistorical_scorer\tpurpose\n", 0) == 0 &&
                      std::count(tsv.begin(), tsv.end(), '\n') == 10,
                  "census.tsv has its header and one row per result");
            check(tsv.find("r1\trecord\thistorical,invalid\tquarantined\treprove.not_reprovable\t-\t-\t0.0.0-test@0000000\tinferred mwbin\t-\tunstated\n") !=
                      std::string::npos,
                  "a census row carries labels, codes, builds and historical text");
            // FR-A12a: the same plan again gives byte-identical outputs.
            auto again = run(plan, "out-rx2");
            auto bytes = [](const fs::path& p) {
                std::ifstream f(p, std::ios::binary);
                return std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
            };
            check(again.ok() && bytes(root / "out-rx" / "reprove.json") == bytes(root / "out-rx2" / "reprove.json") &&
                      bytes(root / "out-rx" / "census.tsv") == bytes(root / "out-rx2" / "census.tsv") &&
                      bytes(root / "out-rx" / "reexport" / "credit.mid") == bytes(root / "out-rx2" / "reexport" / "credit.mid"),
                  "FR-A12a: the same plan gives byte-identical outputs");
            check(bytes(root / "v2" / "same.mid") == v1 && bytes(root / "v2" / "sheet.mgchart") == chartText, "SC-A05: archived inputs unchanged");
        }

        // --- amendment 001, lead addition (US4): planted harness folders (source, MIDI, prompt; no song record).
        auto postMidi = [&](const std::string& credit, const std::string& rules, std::string& state, std::string& reasons) {
            fp::PostOptions o;
            o.dialect = chart::Dialect::Funk;
            o.rules = rules;
            o.credit = credit;
            o.joinedReply = false;
            auto c = fp::computeAttempt(o, chartText, 1, std::nullopt, "h");
            std::string midi;
            if (!c.ok()) return midi;
            for (const auto& [n, b] : c.value().files)
                if (n == "song.mid") midi = b;
            state = c.value().record["state"].asString();
            std::set<std::string> codes;
            for (const auto& x : c.value().record["reasons"].asArray()) codes.insert(x.isObject() ? x["code"].asString(x["rule"].asString()) : x.asString());
            for (const auto& x : codes) reasons += (reasons.empty() ? "" : ",") + x;
            return midi;
        };
        std::string st400, rs400, stOther, rsOther, stStrict, rsStrict;
        const std::string hMidi = postMidi("MG Chart", "judge-400", st400, rs400);
        const std::string hOther = postMidi("Other credit", "judge-400", stOther, rsOther);
        postMidi("MG Chart", "judge-strict", stStrict, rsStrict);
        check(!hMidi.empty() && hMidi != hOther, "the post-step builds the planted harness MIDI, and the credit changes it");
        const std::string prompt = "planted prompt\n";
        const std::string pSha = sha256Hex(prompt), mSha = sha256Hex(hMidi), oSha = sha256Hex(hOther);
        for (const char* f : {"exact", "nomidi", "nohash", "badprompt", "credit", "state"}) {
            write(root / "h" / f / "source.txt", chartText);
            write(root / "h" / f / "prompt.txt", prompt);
            if (std::string(f) != "nomidi") write(root / "h" / f / "song.mid", std::string(f) == "credit" ? hOther : hMidi);
        }
        auto snapshot = [&]() {
            std::map<std::string, std::string> m;
            for (const auto& e : fs::recursive_directory_iterator(root / "h"))
                if (e.is_regular_file()) {
                    std::ifstream f(e.path(), std::ios::binary);
                    m[e.path().string()] = std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
                }
            return m;
        };
        const auto before = snapshot();
        const std::string flipped = st400 == "ready" ? "held" : "ready";
        const std::string listHead = "id\tkind\tfolder\tmidi\tmidi_sha256\tprompt_sha256\tarm\tchart\tcredit\tstate\treasons\tcensus\tmaker\n";
        auto row = [](std::initializer_list<std::string> cells) {
            std::string l;
            for (const auto& c : cells) l += (l.empty() ? "" : "\t") + c;
            return l + "\n";
        };
        write(root / "h.tsv", listHead + row({"exact", "", "h/exact", "song.mid", mSha, pSha, "funk-harness-used-001-200@1", "", "", st400, rs400, "copy", "harness 1212"}) +
                                  row({"nomidi", "harness", "h/nomidi", "song.mid", mSha, pSha, "a", "", "", "", "", "", ""}) +
                                  row({"nohash", "harness", "h/nohash", "song.mid", mSha, "", "a", "", "", "", "", "", ""}) +
                                  row({"badprompt", "harness", "h/badprompt", "song.mid", mSha, std::string(64, '0'), "a", "", "", "", "", "", ""}) +
                                  row({"credit", "harness", "h/credit", "song.mid", oSha, pSha, "a", "", "", "", "", "", ""}) +
                                  row({"state", "harness", "h/state", "song.mid", mSha, pSha, "a", "", "", flipped, rs400, "", ""}) +
                                  row({"v2row", "reexport", "v2", "same.mid", sha256Hex(v1), "", "", "sheet.mgchart", "V1 credit", "", "", "cited", ""}) +
                                  row({"v2bad", "reexport", "v2", "same.mid", std::string(64, 'a'), "", "", "sheet.mgchart", "V1 credit", "", "", "", ""}));
        write(root / "h-nocol.tsv", "id\tfolder\tmidi\tmidi_sha256\tarm\n");
        const std::string lists = R"({"schema":"mg.factory.reprove.plan/1","harness_lists":[{"file":"h.tsv","dialect":"funk"}])";
        usage(R"({"schema":"mg.factory.reprove.plan/1","harness_lists":[{"file":"h-nocol.tsv","dialect":"funk"}]})", "a harness list without prompt_sha256");
        usage(lists + R"(,"items":[{"id":"exact","kind":"record","reason":"x"}]})", "a list row repeats an item id");
        usage(R"({"schema":"mg.factory.reprove.plan/1","items":[{"id":"h","kind":"harness","dialect":"funk","folder":"h/exact","midi":"song.mid"}]})",
              "a harness item without arm");
        usage(R"({"schema":"mg.factory.reprove.plan/1","items":[{"id":"h","kind":"harness","dialect":"funk","folder":"h/exact","midi":"song.mid","arm":"a","current_rules":"judge-9"}]})",
              "a harness item with an unknown rule set");
        auto hr = run(lists + R"(,"items":[{"id":"r2","kind":"record","reason":"lost"}]})", "out-h");
        check(hr.ok(), "the harness plan runs");
        if (hr.ok()) {
            const Json& rep = hr.value().report;
            std::map<std::string, Json> res;
            for (const auto& x : rep["results"].asArray()) res[x["item"].asString()] = x;
            auto codes = [&](const std::string& id) {
                std::string c;
                for (const auto& x : res[id]["codes"].asArray()) c += (c.empty() ? "" : ",") + x["code"].asString();
                return c;
            };
            const Json& ex = res["exact"];
            check(ex["state"].asString() == "reproved" && ex["archived_judge"]["rules"].asString() == "judge-400" &&
                      ex["current_judge"]["rules"].asString() == "judge-strict" && ex["archived_judge"]["midi_sha256"].asString() == mSha &&
                      ex["arm"].asString() == "funk-harness-used-001-200@1" && ex["harness_files"]["prompt"]["sha256"].asString() == pSha &&
                      ex["census"].size() == 1 && ex["historical"]["maker"].asString() == "harness 1212",
                  "SC-A07: an exact harness folder is reproved with both rule sets recorded");
            check(ex["rule_change"].asBool() == (st400 != stStrict || rs400 != rsStrict), "rule_change discloses a rule-set difference");
            check(codes("nomidi") == "reprove.harness_missing" && res["nomidi"]["codes"].asArray().at(0)["message"].asString().find("midi file") != std::string::npos,
                  "a missing MIDI file: harness_missing naming it");
            check(codes("nohash") == "reprove.harness_missing" && res["nohash"]["codes"].asArray().at(0)["message"].asString().find("prompt_sha256") != std::string::npos,
                  "a missing prompt hash: harness_missing naming it");
            check(codes("badprompt") == "reprove.harness_hash" && !res["badprompt"].contains("archived_judge"), "a different prompt hash: harness_hash, no re-judge");
            check(codes("credit") == "reprove.midi_differs", "a MIDI built with another credit: midi_differs");
            check(codes("state") == "reprove.decision_differs" && res["state"]["differences"].size() == 1, "a different archived state: decision_differs");
            check(res["v2row"]["state"].asString() == "reproved" && codes("v2bad") == "reprove.harness_hash", "reexport rows: folder-relative, hash checked");
            check(rep["totals"]["harness"].asInt() == 6 && rep["totals"]["reexports"].asInt() == 2 && rep["totals"]["records"].asInt() == 1 &&
                      rep["totals"]["results"].asInt() == 9,
                  "harness, reexport and record totals");
            std::ifstream tf(root / "out-h" / "census.tsv", std::ios::binary);
            const std::string tsv((std::istreambuf_iterator<char>(tf)), std::istreambuf_iterator<char>());
            check(std::count(tsv.begin(), tsv.end(), '\n') == 10 && tsv.find("exact\tharness\tcopy\treproved\t") != std::string::npos,
                  "SC-A08: one census.tsv row per result, harness rows included");
        }
        check(snapshot() == before, "SC-A08: every planted harness folder is byte-identical after the run");
    }

    // --- MG-4847: a record from before the mark for the lane rules stays without it, and a different sound result says what changed
    {
        const std::string sixty4(64, 'a');
        const std::string header = R"({"schema":"mg.factory.song/1","run_id":"run-lanes","cell":1,"purpose":"dev","mock":true,"build":{"version":"0.0.0-test","commit":"0000000"},"brief":{"sha256":")" +
                                   sixty4 + R"(","seed":"7"},"prompt":{"schema":"mg.factory.prompt/1","sha256":")" + sixty4 +
                                   R"("},"arm":{"label":"api dev","route":"api","model":"test-model","effort":"default","tools":"none"},"api":{"model_id":"test-model","key_label":"dev"},"consent":"consent-dev"})";
        std::ifstream in(argv[1], std::ios::binary);
        const std::string chart((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        write(root / "lanes" / "reply.txt", "BEGIN CHART\n" + chart + "\nEND CHART\n");
        write(root / "lanes" / "kit.json", R"({"schema":"mg.kit.keymap/1","lanes":{"01":{"keys":[]}}})");
        for (const bool marked : {false, true}) {
            const std::string song = marked ? "lanes/002" : "lanes/001";
            fs::create_directories(root / song);
            check(mg::factory::writeHeader((root / song).string(), parse(header)).ok(), "a song record for " + song);
            fp::PostOptions o;
            o.reply = (root / "lanes" / "reply.txt").string();
            o.songDir = (root / song).string();
            o.keymap = (root / "lanes" / "kit.json").string();
            o.laneRulesMark = marked;
            const auto made = fp::postReply(o);
            check(made.ok() && made.value().record["sound"].contains("lane_rules") == marked && made.value().record["sound"]["silent"].asInt() > 0,
                  song + ": " + (made.ok() ? made.value().record["sound"].dump() : made.error().message));
            const auto out = run(R"({"schema":"mg.factory.reprove.plan/1","items":[{"id":"s","kind":"song","dir":")" + song + R"(","keymap":"lanes/kit.json"}]})",
                                 marked ? "out-lanes-2" : "out-lanes-1");
            check(out.ok() && out.value().reproved == 1 && !out.value().report["results"].asArray().at(0).contains("lane_rules_note"),
                  song + ": re-proved without a difference: " + (out.ok() ? out.value().report.dump() : out.error().message));
        }
        const Json old = parse(R"({"sound":{"keymap_sha256":"k","status":"fail","silent":4}})"), now = parse(R"({"sound":{"keymap_sha256":"k","status":"pass","silent":0}})");
        const Json newer = parse(R"({"sound":{"keymap_sha256":"k","lane_rules":"mg.keymap.lanes/1","status":"fail","silent":4}})");
        check(fp::olderLaneRulesNote(old, fp::compareRecords(old, now)).find("no longer by words") != std::string::npos, "an older record with another sound result is explained");
        check(fp::olderLaneRulesNote(newer, fp::compareRecords(newer, now)).empty(), "a marked record is not explained away");
        check(fp::olderLaneRulesNote(old, fp::compareRecords(old, old)).empty(), "no difference, no note");
    }

    // --- MG-3686: the provenance part of a re-proved attempt (planted records)
    {
        namespace pv = mg::orch::provenance;
        const fs::path pd = root / "prov";
        fs::create_directories(pd / "old");
        const std::string chart = std::string(64, '1'), midi = std::string(64, '2'), parentChart = std::string(64, '3');
        auto recordFor = [](const std::string& c, const std::string& m) {
            return pv::sealed(Json(JsonObject{{"schema", Json(pv::kForwardSchema)}, {"cohort", Json("factory")},
                                              {"credited", Json(JsonObject{{"chart_sha256", Json(c)}, {"midi_sha256", Json(m)}})}}));
        };
        auto codesOf = [](const Json& r) {
            std::string out;
            for (const auto& c : r["codes"].asArray()) out += (out.empty() ? "" : ",") + c["code"].asString();
            return out;
        };
        Json r = parse(R"({"codes":[]})");
        fp::addAttemptProvenance(pathToUtf8(pd / "old"), chart, midi, "", "", r);
        check(r["provenance"].asString() == "absent" && codesOf(r).empty(), "an attempt without a record is absent, not quarantined");
        write(pd / "a" / "provenance.json", recordFor(chart, midi).dump(1));
        r = parse(R"({"codes":[]})");
        fp::addAttemptProvenance(pathToUtf8(pd / "a"), chart, midi, "", "", r);
        check(r["provenance"].asString() == "ok" && codesOf(r).empty(), "a record that credits the re-run is ok");
        r = parse(R"({"codes":[]})");
        fp::addAttemptProvenance(pathToUtf8(pd / "a"), chart, std::string(64, '9'), "", "", r);
        check(r["provenance"].asString() == "provenance_mismatch" && codesOf(r) == "reprove.provenance_mismatch",
              "a record that disagrees with the re-run is quarantined");
        r = parse(R"({"codes":[]})");
        fp::addAttemptProvenance(pathToUtf8(pd / "a"), chart, midi, parentChart, "", r);
        check(r["parent_provenance"].asString() == "refused" && codesOf(r) == "reprove.parent_provenance",
              "a parent chart without parent_provenance is quarantined");
        write(pd / "parent.json", recordFor(parentChart, midi).dump(1));
        r = parse(R"({"codes":[]})");
        fp::addAttemptProvenance(pathToUtf8(pd / "a"), chart, midi, parentChart, pathToUtf8(pd / "parent.json"), r);
        check(r["parent_provenance"].asString() == "ok" && codesOf(r).empty(), "a parent record that credits the parent chart is ok");
        r = parse(R"({"codes":[]})");
        fp::addAttemptProvenance(pathToUtf8(pd / "a"), chart, midi, std::string(64, '4'), pathToUtf8(pd / "parent.json"), r);
        check(codesOf(r) == "reprove.parent_provenance", "a parent record for another chart is quarantined");
    }

    std::error_code ec;
    fs::remove_all(root, ec);
    if (failures == 0) std::printf("factory_reprove_check: OK\n");
    return failures == 0 ? 0 : 1;
}
