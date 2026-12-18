// MG-3686 Qt-free check: the forward provenance record (from a synthetic runner record and run pin; a hand reply with
// every send field unknown; the seal; the anchor and anchor_mismatch; a joined reply; reply_mismatch), the step chain
// (buildStep, provenance_chain, a before pair that is not the parent's), the record check codes and the historical
// V1->V2 record over a four-title synthetic inventory (byte-match transform only, unknown elsewhere, deterministic,
// holdout path refused). Planted data only; no model, network or process.
#include "mg_test_main.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/factory_provenance.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

using namespace mg;
namespace pv = mg::orch::provenance;
namespace fs = std::filesystem;

void write(const fs::path& p, const std::string& text) {
    fs::create_directories(p.parent_path());
    std::ofstream(p, std::ios::binary) << text;
}
bool listed(const Json& rec, const std::string& field) {
    for (const auto& u : rec["unknown"].asArray())
        if (u.asString() == field) return true;
    return false;
}
bool flagged(const Json& rec, const std::string& flag) {
    for (const auto& u : rec["flags"].asArray())
        if (u.asString() == flag) return true;
    return false;
}

}  // namespace

MG_TEST_MAIN(factory_provenance_check) {
    const fs::path root = fs::temp_directory_path() / ("mg-provenance-" + std::to_string(std::rand()) + "-" +
                                                       std::to_string(static_cast<long long>(fs::file_time_type::clock::now().time_since_epoch().count() % 1000000007)));
    fs::remove_all(root);
    const std::string h = std::string(64, 'a');
    const std::string reply = "BEGIN CHART\nchart\nEND CHART\n";
    const std::string replySha = sha256Hex(reply);
    const std::string chartSha = sha256Hex(std::string("chart\n"));
    const std::string midiSha = sha256Hex(std::string("MThd"));

    // A synthetic run: run.json, cells/0001/attempt-1/{record.json, reply.txt}.
    const fs::path run = root / "run";
    const Json arm = Json::parse(R"({"route":"cli","model":"m","cli_version":"2.1.0"})").value();
    Json pin = Json::parse(R"({"schema":"mg.factory.run/1","label":"cli dev","cells":[{"number":1,"title":"funk 058","brief_sha256":")" + h +
                           R"(","request_sha256":")" + h + R"("}]})").value();
    pin["arm"] = arm;
    write(run / "run.json", pin.dump(1));
    const fs::path adir = run / "cells" / "0001" / "attempt-1";
    const std::string anchorChart = std::string(64, 'c');
    Json rec = Json::parse(R"({"schema":"mg.factory.attempt/1","label":"cli dev","cell":1,"title":"funk 058","route_actual":"cli",
        "route_identity":{"cli_version":"2.1.0"},"request_sha256":")" + h + R"("})").value();
    rec["reply_sha256"] = Json(replySha);
    rec["anchor"] = Json(JsonObject{{"title", Json("funk 058")}, {"chart_sha256", Json(anchorChart)}});
    write(adir / "record.json", rec.dump(1));
    write(adir / "reply.txt", reply);

    pv::ForwardInput in;
    in.replyPath = pathToUtf8(adir / "reply.txt");
    in.replySha = replySha;
    in.chartSha = chartSha;
    in.midiSha = midiSha;
    in.credit = "MG Chart";
    in.kind = "first";
    // --- US1-1: every field from the files
    const Json fwd = pv::buildForward(in);
    {
        check(fwd["schema"].asString() == pv::kForwardSchema && fwd["cohort"].asString() == "factory", "schema and cohort factory");
        check(fwd["title"].asString() == "funk 058" && fwd["anchor"]["title"].asString() == "funk 058", "title and anchor carried");
        const Json& s = fwd["send"];
        check(s["brief_sha256"].asString() == h && s["request_sha256"].asString() == h && s["arm_label"].asString() == "cli dev",
              "brief, request and arm label from the pin and record");
        check(s["arm_sha256"].asString() == sha256Hex(arm.dump()), "arm sha256 is the pinned arm's");
        check(s["cli_version"].asString() == "2.1.0" && s["route"].asString() == "cli", "CLI version and route");
        check(s["reply_sha256"].asString() == replySha && s["record_sha256"].asString().size() == 64, "reply and record hashes");
        check(fwd["transformations"].size() == 2 && fwd["transformations"].asArray()[0]["before_sha256"].asString() == replySha &&
                  fwd["transformations"].asArray()[1]["after_sha256"].asString() == midiSha,
              "reply->chart and chart->midi with before and after");
        check(fwd["credited"]["chart_sha256"].asString() == chartSha && fwd["credited"]["midi_sha256"].asString() == midiSha &&
                  fwd["credited"]["credit"].asString() == "MG Chart",
              "the credited export");
        check(fwd["unknown"].size() == 0 && fwd["flags"].size() == 0, "nothing unknown, no flags");
        check(fwd["sha256"].asString() == pv::seal(fwd), "sealed");
        check(pv::buildForward(in).dump() == fwd.dump(), "deterministic");
    }
    // --- the record check codes
    {
        check(pv::checkRecord(fwd, chartSha, midiSha).ok(), "the credited pair checks ok");
        check(pv::checkRecord(fwd, chartSha).ok(), "chart alone checks ok");
        check(pv::checkRecord(fwd, sha256Hex(std::string("chart\n\n"))).code == "provenance_mismatch", "one chart byte: mismatch");
        check(pv::checkRecord(fwd, chartSha, h).code == "provenance_mismatch", "another MIDI: mismatch");
        Json changed = Json::parse(fwd.dump()).value();
        changed["title"] = Json("funk 059");
        check(pv::checkRecord(changed, chartSha).code == "provenance_changed", "an edited record: changed");
        check(pv::checkRecord(Json::object(), chartSha).code == "provenance_changed", "not a record: changed");
    }
    // --- US1-2: a hand reply (no runner record): every send field unknown and listed, nothing defaulted
    {
        pv::ForwardInput hand = in;
        hand.replyPath = pathToUtf8(root / "hand" / "reply.txt");
        write(root / "hand" / "reply.txt", reply);
        const Json r = pv::buildForward(hand);
        bool allUnknown = true;
        for (const char* f : {"brief_sha256", "request_sha256", "arm_label", "arm_sha256", "route", "cli_version", "reply_sha256", "record_sha256"})
            allUnknown = allUnknown && r["send"][f].asString() == pv::kUnknown && listed(r, std::string("send.") + f);
        check(allUnknown, "a hand reply has every send field unknown and listed");
        check(r["title"].asString() == pv::kUnknown && r["anchor"].asString() == pv::kUnknown && listed(r, "title") && listed(r, "anchor"),
              "title and anchor unknown without a runner record");
        check(pv::checkRecord(r, chartSha).ok(), "a hand record still credits its chart");
    }
    // --- US1-3 and edge cases: no anchor, an API route, a joined reply, a reply mismatch, an anchor mismatch
    {
        Json r2 = Json::parse(rec.dump()).value();
        JsonObject o = r2.asObject();
        o.erase("anchor");
        o.erase("route_identity");
        Json noAnchor(o);
        noAnchor["route_actual"] = Json("api");
        write(adir / "record.json", noAnchor.dump(1));
        const Json a = pv::buildForward(in);
        check(a["anchor"].asString() == "none", "no anchor reads none");
        check(a["send"]["cli_version"].asString() == "2.1.0", "the pinned arm's CLI version when the identity has none");

        Json joined = Json::parse(rec.dump()).value();
        const std::string joinedText = "BEGIN CHART\nchart joined\nEND CHART\n";
        joined["joined"] = Json(JsonObject{{"resolved", Json(true)}, {"sha256", Json(sha256Hex(joinedText))}});
        write(adir / "record.json", joined.dump(1));
        pv::ForwardInput ji = in;
        ji.replySha = sha256Hex(joinedText);
        const Json j = pv::buildForward(ji);
        check(!flagged(j, "reply_mismatch") && j["transformations"].size() == 3 &&
                  j["transformations"].asArray()[0]["name"].asString() == "turns->joined",
              "a joined reply is a turns->joined transformation, not a mismatch");

        pv::ForwardInput other = in;
        other.replySha = h;
        const Json m = pv::buildForward(other);
        check(flagged(m, "reply_mismatch") && m["posted_reply_sha256"].asString() == h && m["send"]["reply_sha256"].asString() == replySha,
              "a different posted reply is flagged with both hashes");

        write(adir / "record.json", rec.dump(1));
        pv::ForwardInput withParent = in;
        withParent.parentChartSha = std::string(64, 'd');
        const Json am = pv::buildForward(withParent);
        check(flagged(am, "anchor_mismatch") && am["parent"]["chart_sha256"].asString() == std::string(64, 'd'),
              "a parent chart other than the anchor's is flagged, never refused");
        withParent.parentChartSha = anchorChart;
        check(!flagged(pv::buildForward(withParent), "anchor_mismatch"), "the anchor's own parent chart is not flagged");
    }
    // --- US1-4: later attempts and steps chain to the parent record
    {
        pv::ForwardInput later = in;
        later.kind = "repair";
        later.parentRecordSha = fwd["sha256"].asString();
        const Json l = pv::buildForward(later);
        check(l["cohort"].asString() == "step" && l["parent_record_sha256"].asString() == fwd["sha256"].asString(),
              "a later attempt is a step naming its parent record");
        check(pv::checkRecord(l, chartSha, midiSha, &fwd).ok(), "the chain checks ok");
        later.parentRecordSha = std::string(pv::kUnknown);
        const Json lu = pv::buildForward(later);
        check(lu["parent_record_sha256"].asString() == pv::kUnknown && listed(lu, "parent_record_sha256"),
              "a parent attempt without a record is unknown, never invented");
        check(pv::checkRecord(lu, chartSha, midiSha, &fwd).code == "provenance_chain", "an unknown link fails the chain check");

        const std::string after = std::string(64, 'e'), afterMidi = std::string(64, 'f');
        auto st = pv::buildStep(fwd, "morph", chartSha, after, midiSha, afterMidi);
        check(st.ok(), "a step from the credited pair");
        if (st.ok()) {
            const Json& s = st.value();
            check(s["cohort"].asString() == "step" && s["send"].isNull() && s["parent_record_sha256"].asString() == fwd["sha256"].asString() &&
                      s["credited"]["chart_sha256"].asString() == after && s["title"].asString() == "funk 058",
                  "the step record names its parent and credits the after pair");
            check(pv::checkRecord(s, after, afterMidi, &fwd).ok(), "the step checks against its parent");
            Json otherParent = Json::parse(fwd.dump()).value();
            otherParent["title"] = Json("x");
            otherParent = pv::sealed(otherParent);
            check(pv::checkRecord(s, after, afterMidi, &otherParent).code == "provenance_chain", "another parent: chain");
        }
        check(pv::buildStep(fwd, "morph", h, std::string(64, 'e'), "", "").error().code == "provenance_mismatch",
              "a before chart that is not the parent's credited chart is refused");
        Json broken = Json::parse(fwd.dump()).value();
        broken["title"] = Json("y");
        check(pv::buildStep(broken, "morph", chartSha, h, "", "").error().code == "provenance_changed", "a changed parent is refused");
        check(pv::buildStep(fwd, "", chartSha, h, "", "").error().code == "provenance.usage", "a step names its operation");
        check(pv::buildStep(fwd, "morph", chartSha, h, midiSha, "").error().code == "provenance.usage", "both MIDI files or neither");
    }
    // --- US3: the historical record
    {
        const fs::path inv = root / "hist";
        write(inv / "v1" / "a.mgchart", "a1");
        write(inv / "v2" / "a.mgchart", "a2");
        write(inv / "sub" / "a.mgchart", "a2");  // equals V2: installed unchanged
        write(inv / "v1" / "b.mgchart", "b1");
        write(inv / "v2" / "b.mgchart", "b2");
        write(inv / "sub" / "b.mgchart", "b2 superseded");
        write(inv / "v2" / "c.mgchart", "c2");  // V1 missing
        write(inv / "v2" / "d.mgchart", "d2");
        write(inv / "inventory.tsv",
              "# synthetic\ntitle\tv1_chart\tv1_midi\tv2_chart\tv2_midi\tsubmission\n"
              "funk 001\tv1/a.mgchart\t\tv2/a.mgchart\t\tsub/a.mgchart\n"
              "funk 002\tv1/b.mgchart\t\tv2/b.mgchart\t\tsub/b.mgchart\n"
              "funk 003\tv1/c.mgchart\t\tv2/c.mgchart\t\t\n"
              "funk 004\t\t\tv2/d.mgchart\t\t\n");
        auto r = pv::buildHistorical(pathToUtf8(inv / "inventory.tsv"));
        check(r.ok(), "the historical record builds");
        if (r.ok()) {
            const Json& x = r.value();
            const auto& t = x["titles"].asArray();
            check(x["schema"].asString() == pv::kHistoricalSchema && x["makers"].asString() == pv::kMakersStatement, "schema and makers");
            check(x["counts"]["titles"].asInt() == 4 && x["counts"]["known"].asInt() == 1 && x["counts"]["unknown"].asInt() == 3, "counts 4/1/3");
            check(t.size() == 4 && t[0]["transform"].asString() == "music_b_submission_installed_unchanged" &&
                      t[0]["v2"]["chart_sha256"].asString() == sha256Hex(std::string("a2")),
                  "a matching submission is the only known transform");
            check(t[1]["transform"].asString() == pv::kUnknown && t[1]["submission_sha256"].asString().size() == 64,
                  "a different submission leaves the transform unknown");
            check(t[2]["v1"]["chart_sha256"].asString() == pv::kUnknown && t[2]["submission_sha256"].asString() == "none",
                  "a missing V1 file is unknown; no submission is none");
            check(t[3]["v1"]["chart_sha256"].asString() == pv::kUnknown && t[3]["v2"]["midi_sha256"].asString() == pv::kUnknown &&
                      t[3]["transform"].asString() == pv::kUnknown,
                  "empty cells are unknown");
            check(x["sha256"].asString() == pv::seal(x), "sealed");
            auto again = pv::buildHistorical(pathToUtf8(inv / "inventory.tsv"));
            check(again.ok() && again.value().dump(1) == x.dump(1), "two builds are byte-identical");
        }
        write(inv / "bad.tsv", "funk 001\tv1/a.mgchart\n");
        check(pv::buildHistorical(pathToUtf8(inv / "bad.tsv")).error().code == "provenance.usage", "a short row is refused");
        write(inv / "dup.tsv", "funk 001\t\t\t\t\t\nfunk 001\t\t\t\t\t\n");
        check(pv::buildHistorical(pathToUtf8(inv / "dup.tsv")).error().code == "provenance.usage", "a duplicate title is refused");
        write(inv / "holdout.tsv", "funk 001\t../out/" + std::string("r6-") + "holdout/x.mgchart\t\t\t\t\n");  // never spelled whole
        check(pv::buildHistorical(pathToUtf8(inv / "holdout.tsv")).error().code == "factory.holdout_path", "a holdout row is refused");
        check(pv::buildHistorical(pathToUtf8(inv / "missing.tsv")).error().code == "provenance.io", "a missing inventory is an io error");
    }
    std::error_code ec;
    fs::remove_all(root, ec);
    if (failures == 0) std::printf("factory_provenance_check: OK\n");
    return failures == 0 ? 0 : 1;
}
