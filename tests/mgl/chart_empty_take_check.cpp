// MG-3673: explicit empty TAKE (silence and hook-deletion edits) on a synthetic three-section funk chart.
#include "mg_test_main.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <string>
#include <vector>
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/chart_writer.h"

#define CK(x) do { if (!(x)) { std::fprintf(stderr, "chart_empty_take_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (false)

namespace {
using namespace mg;
using namespace mg::chart;
using Rows = std::vector<std::array<int, 4>>;
Rows events(const Track& t) {
    Rows rows;
    for (const auto& n : t.notes)
        rows.push_back({static_cast<int>(n.start), static_cast<int>(n.duration), n.pitch, n.velocity});
    std::stable_sort(rows.begin(), rows.end());
    return rows;
}
// Section A's E1 rings into B (a locked note of B); B and C play G1 and A1; KICK has its own takes in every section.
const std::string kBody =
    "SONG \"t\"\nTEMPO 100\nMETRE 4/4\nSWING 50\nKEY C D E F G A B\nPAT a BASS\nN 13:8:E1:100\n"
    "PAT b BASS\nN 3:2:G1:90 9:2:A1:90\n"
    "SECTION \"A\" bars=1\n1 a\nTAKE KICK 0 120 36 100 960 120 36 100\n"
    "SECTION \"B\" bars=1\n1 b\nTAKE KICK 0 120 36 100 960 120 36 100\n"
    "SECTION \"C\" bars=1\n1 b\nTAKE KICK 0 120 36 100\nEND OF SONG\n";
bool readsClean(const std::string& text) {
    const auto r = compileChart(text, Dialect::Funk);
    if (!r.ok()) return false;
    for (const auto& d : r.value().doc.problems)
        if (d.severity == Severity::Error) return false;
    return true;
}
Rows laneRows(const std::string& text, const char* lane) {
    const auto r = compileChart(text, Dialect::Funk);
    const auto score = toComposition(r.value().song, r.value().doc);
    return events(score.tracks.at(static_cast<std::size_t>(dialectInfo(Dialect::Funk).laneIndex(lane))));
}
Json sealed(Json p) {
    p.mutObject().erase("sha256");
    p["sha256"] = sha256Hex(p.dump());
    return p;
}
}  // namespace

MG_TEST_MAIN(chart_empty_take_check) {
    const std::string base = "CHART 3\n" + kBody;
    CK(readsClean(base));
    auto refuse = [&](const char* what, const Json& req, const std::string& code) {
        const auto r = writeChart(req);
        std::printf("chart_empty_take_check: %-34s -> %s\n", what, r ? "written" : (r.error().code + ": " + r.error().message).c_str());
        return !r && r.error().code == code;
    };
    auto extract = [&](const std::string& src) {
        return extractChart(Json(JsonObject{{"dialect", "funk"}, {"lane", "BASS"}, {"source", src}, {"section", 2},
                                            {"boundary_policy", "preserve"}}));
    };
    auto ex = extract(base);
    CK(ex.ok());
    Json req = ex.value()["request"];
    CK(req["locked_notes"].size() == 1 && req["notes"].size() == 2);
    const Json lockedNote = req["locked_notes"].asArray()[0];
    req["source"] = base;
    Json empty = Json::parse(req.dump()).value();
    empty["empty"] = true;
    empty["notes"] = JsonArray{};

    // US1: the empty write
    const auto w = writeChart(empty);
    if (!w) std::fprintf(stderr, "%s: %s\n", w.error().code.c_str(), w.error().message.c_str());
    CK(w.ok());
    const std::string text = w.value()["source"].asString();
    CK(text.find("\nTAKE BASS preserve empty\n") != std::string::npos);
    CK(w.value()["note_count"].asInt() == 0 && w.value()["removed"].size() == 2 && w.value()["emptied"].size() == 2);
    for (std::size_t i = 0; i < 2; ++i) {
        const auto& e = w.value()["emptied"].asArray()[i];
        const auto& n = req["notes"].asArray()[i];
        CK(e["index"].asInt() == static_cast<std::int64_t>(i + 1) && e["start"].asInt() == n["start"].asInt() &&
           e["pitch"].asInt() == n["pitch"].asInt() && e["duration"].asInt() == n["duration"].asInt() &&
           e["velocity"].asInt() == n["velocity"].asInt());
    }
    const Rows before = laneRows(base, "BASS"), after = laneRows(text, "BASS");
    Rows expected;
    for (const auto& r : before)
        if (!(r[0] >= 1920 && r[0] + r[1] <= 3840)) expected.push_back(r);
    CK(after == expected && after.size() == before.size() - 2);
    bool keptLock = false;  // the locked note keeps start, length, pitch and velocity
    for (const auto& r : after)
        keptLock = keptLock || (r[0] == lockedNote["start"].asInt() && r[1] == lockedNote["duration"].asInt() && r[2] == 28);
    CK(keptLock);
    CK(laneRows(text, "KICK") == laneRows(base, "KICK"));
    CK(compileChart(text, Dialect::Funk).value().smf == compileChart(text, Dialect::Funk).value().smf);
    const auto again = extract(text);
    CK(!again.ok() && again.error().code == "chart.extract.notes");
    // writing the same empty request on the emptied chart's own extraction is impossible; rewriting B with notes restores it
    Json restore = Json::parse(req.dump()).value();
    restore["source"] = text;
    restore["source_sha256"] = sha256Hex(text);
    restore.mutObject().erase("scope_sha256");
    restore.mutObject().erase("boundary_policy");
    restore.mutObject().erase("locked_notes");
    CK(refuse("non-preserve write over a locked note", restore, "chart.write.straddle"));

    // US3: the reader's version gate
    const auto at = text.find("TAKE BASS preserve empty");
    auto withLine = [&](const std::string& head, const std::string& line) {
        std::string t = head + text.substr(std::string("CHART 3\n").size());
        const auto p = t.find("TAKE BASS preserve empty");
        return t.replace(p, std::string("TAKE BASS preserve empty").size(), line);
    };
    CK(at != std::string::npos);
    CK(readsClean(withLine("CHART 3\n", "TAKE BASS preserve empty")));
    CK(readsClean(withLine("CHART 3\n", "TAKE BASS preserve order 2 28 31 empty")));
    CK(!readsClean(withLine("CHART 2\n", "TAKE BASS preserve empty")));
    CK(!readsClean(withLine("", "TAKE BASS preserve empty")));
    CK(!readsClean(withLine("CHART 3\n", "TAKE BASS empty")));
    CK(!readsClean(withLine("CHART 3\n", "TAKE BASS preserve empty 0 240 31 90")));
    CK(!readsClean(withLine("CHART 3\n", "TAKE NOPE preserve empty")));

    // US2: accidental or malformed empty writes are refused
    Json r = Json::parse(req.dump()).value();
    r["notes"] = JsonArray{};
    CK(refuse("empty list without empty", r, "chart.write.notes"));
    r.mutObject().erase("notes");
    CK(refuse("missing notes without empty", r, "chart.write.notes"));
    r = Json::parse(req.dump()).value();
    r["empty"] = true;
    CK(refuse("empty with notes", r, "chart.write.empty"));
    r = Json::parse(empty.dump()).value();
    r["empty"] = false;
    CK(refuse("empty false", r, "chart.write.empty"));
    r = Json::parse(empty.dump()).value();
    r.mutObject().erase("boundary_policy");
    r.mutObject().erase("locked_notes");
    r.mutObject().erase("scope_sha256");
    CK(refuse("empty without preserve", r, "chart.write.empty"));
    r = Json::parse(empty.dump()).value();
    r["transpose"] = 2;
    CK(refuse("empty with a pitch edit", r, "chart.write.empty"));
    CK(refuse("empty on a new chart", Json(JsonObject{{"dialect", "funk"}, {"lane", "BASS"}, {"bars", 2}, {"empty", true}, {"notes", JsonArray{}}}),
              "chart.write.empty"));
    const std::string v2 = "CHART 2\n" + kBody;
    auto ex2 = extract(v2);
    CK(ex2.ok());
    r = ex2.value()["request"];
    r["source"] = v2;
    r["empty"] = true;
    r["notes"] = JsonArray{};
    CK(refuse("empty on a CHART 2 source", r, "chart.write.version"));
    r = Json::parse(empty.dump()).value();
    r["notes"] = JsonArray{};
    r["locked_notes"] = JsonArray{};
    CK(refuse("empty with changed locked notes", r, "chart.write.policy") || refuse("(locked)", r, "chart.write.scope"));

    // Protection (MG-3619): authorised spans must cover every removal; protected events elsewhere must stay
    auto guarded = [&](int spanEnd) {
        Json g = Json::parse(empty.dump()).value();
        const Json kick(JsonObject{{"start", 960}, {"duration", 120}, {"pitch", 36}, {"velocity", 100}});
        const Json held(JsonObject{{"lane", "KICK"}, {"note", kick}});
        const Json span(JsonObject{{"start", 0}, {"end", spanEnd}});
        JsonObject p;
        p["parent_sha256"] = sha256Hex(base);
        p["section"] = 2;
        p["lane"] = "BASS";
        p["spans"] = JsonArray{span};
        p["protected"] = JsonArray{held};
        p["sha256"] = "";
        g["protection"] = sealed(Json(std::move(p)));
        return g;
    };
    const auto ok = writeChart(guarded(1920));
    if (!ok) std::fprintf(stderr, "%s: %s\n", ok.error().code.c_str(), ok.error().message.c_str());
    CK(ok.ok() && ok.value()["receipt"]["parent_sha256"].asString() == sha256Hex(base) && ok.value()["source"].asString() == text);
    CK(refuse("removal outside the authorised span", guarded(400), "chart.write.unauthorised"));

    // An existing ordered preserve take is replaced in place, keeping its order clause (FR-005, edge case).
    std::string ordered = base;
    const std::string anchor = "SECTION \"B\" bars=1\n1 b\n";
    ordered.insert(ordered.find(anchor) + anchor.size(), "TAKE BASS preserve order 2 31 33 128 240 31 90 512 240 33 90\n");
    CK(readsClean(ordered));
    auto exo = extract(ordered);
    CK(exo.ok());
    Json eo = exo.value()["request"];
    eo["source"] = ordered;
    eo["empty"] = true;
    eo["notes"] = JsonArray{};
    const auto wo = writeChart(eo);
    if (!wo) std::fprintf(stderr, "%s: %s\n", wo.error().code.c_str(), wo.error().message.c_str());
    CK(wo.ok());
    const std::string ot = wo.value()["source"].asString();
    CK(ot.find("\nTAKE BASS preserve order 2 31 33 empty\n") != std::string::npos && ot.find("128 240 31 90") == std::string::npos);
    CK(wo.value()["emptied"].size() == 2 && laneRows(ot, "KICK") == laneRows(ordered, "KICK"));

    std::printf("chart_empty_take_check: OK\n");
    return 0;
}
