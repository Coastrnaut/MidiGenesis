// MG-3619 (F12): protected source identity of chart_writer requests, on a synthetic two-bar funk chart.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart_writer.h"

#define CK(x) do { if (!(x)) { std::fprintf(stderr, "chart_protection_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (false)

namespace {
using namespace mg;
Json note(int start, int pitch) { return JsonObject{{"start", start}, {"duration", 240}, {"pitch", pitch}, {"velocity", 90}}; }
Json bassNotes() {
    return JsonArray{note(0, 40), note(480, 43), note(960, 45), note(1920, 40), note(2400, 43)};
}
Json sealed(Json p) {
    p.mutObject().erase("sha256");
    p["sha256"] = sha256Hex(p.dump());
    return p;
}
}  // namespace

MG_TEST_MAIN(chart_protection_check) {
    using namespace mg::chart;
    auto created = writeChart(JsonObject{{"dialect", "funk"}, {"lane", "BASS"}, {"bars", 2}, {"notes", bassNotes()}});
    CK(created);
    const std::string first = created.value()["source"].asString();
    auto withKick = writeChart(JsonObject{{"dialect", "funk"}, {"lane", "KICK"}, {"source", first}, {"source_sha256", sha256Hex(first)},
                                          {"section", 1}, {"notes", JsonArray{note(0, 36), note(1920, 36)}}});
    CK(withKick);
    const std::string parent = withKick.value()["source"].asString();
    auto protection = [&](const std::string& src) {
        return sealed(JsonObject{{"parent_sha256", sha256Hex(src)}, {"section", 1}, {"lane", "BASS"},
                                 {"spans", JsonArray{Json(JsonObject{{"start", 0}, {"end", 1920}})}},
                                 {"indices", JsonArray{Json(JsonObject{{"index", 2}, {"note", note(480, 43)}})}},
                                 {"protected", JsonArray{Json(JsonObject{{"lane", "KICK"}, {"note", note(0, 36)}}),
                                                         Json(JsonObject{{"lane", "BASS"}, {"note", note(2400, 43)}})}},
                                 {"branch", "take-a"}, {"sha256", ""}});
    };
    auto request = [&](const std::string& src, Json notes) {
        return Json(JsonObject{{"dialect", "funk"}, {"lane", "BASS"}, {"source", src}, {"source_sha256", sha256Hex(src)}, {"section", 1},
                               {"notes", notes}, {"protection", protection(src)}});
    };
    Json edited = bassNotes();
    edited.mutArray()[1] = note(480, 44);  // a re-pitch inside the authorised span
    auto refuse = [&](const char* what, const Json& req, const std::string& code) {
        const auto r = writeChart(req);
        std::printf("chart_protection_check: %-30s -> %s\n", what, r ? "written" : (r.error().code + ": " + r.error().message).c_str());
        return !r && r.error().code == code;
    };

    // An authorised edit passes with a receipt, and repeats byte for byte.
    const auto ok = writeChart(request(parent, edited));
    if (!ok) std::fprintf(stderr, "%s\n", ok.error().message.c_str());
    CK(ok && ok.value()["receipt"]["parent_sha256"].asString() == sha256Hex(parent) && ok.value()["receipt"]["branch"].asString() == "take-a");
    CK(writeChart(request(parent, edited))->dump() == ok->dump());

    Json r = request(parent, edited);
    r["protection"]["parent_sha256"] = std::string(64, '0');
    r["protection"] = sealed(r["protection"]);
    CK(refuse("parent digest changed", r, "chart.write.stale"));
    r = request(parent, edited);
    r["protection"]["branch"] = "take-b";  // changed after it was hashed
    CK(refuse("record changed after hashing", r, "chart.write.protection_changed"));
    r = request(parent, edited);
    r["protection"]["lane"] = "KICK";
    r["protection"] = sealed(r["protection"]);
    CK(refuse("other lane", r, "chart.write.scope"));
    r = request(parent, edited);
    r["protection"]["indices"].mutArray()[0]["note"] = note(480, 47);
    r["protection"] = sealed(r["protection"]);
    CK(refuse("stale index", r, "chart.write.stale_index"));
    r = request(parent, edited);
    r["protection"]["protected"].mutArray()[0]["note"] = note(480, 36);
    r["protection"] = sealed(r["protection"]);
    CK(refuse("stale protected event", r, "chart.write.stale_protected"));
    r = request(parent, edited);
    r["protection"]["spans"].mutArray().push_back(Json(JsonObject{{"start", 1800}, {"end", 2000}}));
    r["protection"] = sealed(r["protection"]);
    CK(refuse("overlapping spans", r, "chart.write.ambiguous"));
    r = request(parent, edited);
    r["protection"]["protected"].mutArray().push_back(Json(JsonObject{{"lane", "BASS"}, {"note", note(960, 45)}}));
    r["protection"] = sealed(r["protection"]);
    CK(refuse("protected inside a span", r, "chart.write.ambiguous"));
    Json moved = bassNotes();
    moved.mutArray()[4] = note(2400, 45);  // the protected response of the return
    CK(refuse("protected response changed", request(parent, moved), "chart.write.protected"));
    Json ret = bassNotes();
    ret.mutArray()[3] = note(1920, 41);  // the return, outside the declared occurrence
    CK(refuse("edit outside the spans", request(parent, ret), "chart.write.unauthorised"));
    Json sub = bassNotes();
    sub.mutArray()[2] = note(480, 50);  // 960 removed, the 480 slot duplicated
    CK(refuse("same-count substitution", request(parent, sub), "chart.write.substitution"));

    // A comment-only parent: same MIDI, its own receipt.
    const auto cut = parent.find('\n') + 1;
    const std::string commented = parent.substr(0, cut) + "# a comment line\n" + parent.substr(cut);
    const auto ok2 = writeChart(request(commented, edited));
    if (!ok2) std::fprintf(stderr, "%s\n", ok2.error().message.c_str());
    CK(ok2 && ok2.value()["receipt"]["midi_sha256"] == ok.value()["receipt"]["midi_sha256"] &&
       ok2.value()["receipt"]["parent_sha256"] != ok.value()["receipt"]["parent_sha256"] &&
       ok2.value()["receipt"]["source_sha256"] != ok.value()["receipt"]["source_sha256"]);
    std::printf("chart_protection_check: OK\n");
    return 0;
}
