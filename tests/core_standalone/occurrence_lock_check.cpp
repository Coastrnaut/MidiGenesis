// MG-3687 occurrence lock on synthetic MG-3677 sidecars and joins. Qt-free, offline.
//   lock   a valid lock (sorted hooks, lanes recorded, sidecar hash), refusals for an unknown, duplicate or missing hook,
//          a bad lead lane, a hook outside the lead lane, a non-sidecar, anchors phrases (missing, wrong role) and a quote
//          phrase that frees the lane rule; byte-identical twice.
//   check  changed, removed and trimmed locked notes are refused (occurrence_changed, listed); an unlocked lead-lane note,
//          an unlocked lane and an added note pass; a stale first join and a broken chain are refused (stale); a
//          two-join chain passes; malformed input is invalid; byte-identical twice.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/mgl/occurrence_lock.h"

namespace {
using namespace mg;

int failures = 0;
void expect(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

Json row(const char* lane, const char* midi, const char* logical) {
    return JsonObject{{"lane", Json(lane)}, {"midi_id", Json(midi)}, {"logical_id", Json(logical)}, {"origin", Json("new")}};
}

const char* kA = "L000000000000000a";
const char* kB = "L000000000000000b";
const char* kC = "L000000000000000c";
const char* kD = "L000000000000000d";

Json sidecar() {
    Json rows = Json::array();
    rows.push(row("Lead", "e1", kA));
    rows.push(row("Lead", "e2", kB));
    rows.push(row("Lead", "e3", kC));
    rows.push(row("Bass", "e4", kD));
    return JsonObject{{"schema", Json("mg.export.occurrences/1")}, {"rows", rows}};
}

Json occ(const char* kind, const char* lane, const Json& before, const Json& after) {
    return JsonObject{{"occurrence_id", Json(std::string("o-") + kind)}, {"kind", Json(kind)}, {"lane", Json(lane)},
                      {"section", Json(1)}, {"logical_before", before}, {"logical_after", after}};
}

Json join(const std::string& before, const std::string& after, std::vector<Json> occs) {
    Json list = Json::array();
    for (auto& o : occs) list.push(o);
    return JsonObject{{"schema", Json("mg.occurrences.join/1")}, {"before_sha256", Json(before)}, {"after_sha256", Json(after)},
                      {"trace_sha256", Json(std::string(64, '0'))}, {"occurrences", list}};
}

Json anchors(const char* role) {
    auto j = Json::parse(std::string(R"({"schema":"mg.chart.identity-anchors/1","dialect":"funk","phrases":[)"
        R"({"id":"hook-1","lane":"LEAD","start":0,"end":960,"fields":["pitch"],"link":"hook","role":"hook","anchors":[{"kind":"entry","tick":0}]},)"
        R"({"id":"other","lane":"GTR","start":0,"end":960,"fields":["pitch"],"link":"o","role":")") + role +
        R"(","anchors":[{"kind":"entry","tick":0}]}]})");
    return j ? j.value() : Json();
}

void lockCases() {
    const Json s = sidecar();
    const std::string text = s.dump();
    auto lock = chart::makeLock(s, text, "Lead", {kB, kA});
    expect(lock.ok(), "valid lock");
    if (!lock) return;
    const Json& l = lock.value();
    expect(l["schema"].asString() == "mg.chart.occurrence-lock/1" && l["id_scheme"].asString() == "mg.occurrence.id/1",
           "lock schema and id scheme");
    expect(l["sidecar_sha256"].asString() == sha256Hex(text) && l["lead"].asString() == "Lead", "lock sidecar hash, lead");
    expect(l["hooks"].asArray().size() == 2 && l["hooks"].asArray()[0]["logical_id"].asString() == kA &&
               l["hooks"].asArray()[0]["lane"].asString() == "Lead" && l["anchors"].isNull(),
           "hooks sorted with lanes, no anchors");
    expect(chart::makeLock(s, text, "Lead", {kB, kA}).value().dump() == l.dump(), "lock byte-identical");
    auto code = [&](const std::string& lead, std::vector<std::string> hooks, const std::optional<chart::LockAnchors>& an = std::nullopt) {
        auto r = chart::makeLock(s, text, lead, hooks, an);
        return r ? std::string("ok") : r.error().code;
    };
    expect(code("Lead", {"L0000000000000099"}) == "chart.lock.invalid", "unknown hook");
    expect(code("Lead", {kA, kA}) == "chart.lock.invalid", "duplicate hook");
    expect(code("Lead", {}) == "chart.lock.invalid", "no hooks");
    expect(code("Keys", {kA}) == "chart.lock.invalid", "lead lane not in sidecar");
    expect(code("Lead", {kD}) == "chart.lock.invalid", "hook outside the lead lane");
    expect(chart::makeLock(Json::object(), "{}", "Lead", {kA}).error().code == "chart.lock.invalid", "not a sidecar");
    const Json an = anchors("answer");
    expect(code("Lead", {kA}, chart::LockAnchors{an, an.dump(), {"hook-1"}}) == "ok", "anchors hook phrase");
    expect(code("Lead", {kA}, chart::LockAnchors{an, an.dump(), {"missing"}}) == "chart.lock.invalid", "missing phrase");
    const Json dbl = anchors("doubling");
    expect(dbl.isObject(), "doubling anchors parse");
    auto withDoubling = chart::makeLock(s, text, "Lead", {kA}, chart::LockAnchors{Json(dbl), dbl.dump(), {"other"}});
    expect(!withDoubling.ok() && withDoubling.error().code == "chart.lock.invalid", "doubling phrase role refused");
    expect(code("Lead", {kD}, chart::LockAnchors{an, an.dump(), {"hook-1"}}) == "chart.lock.invalid", "hook phrase keeps lane rule");
    const Json quote = anchors("quote");
    auto quoted = chart::makeLock(s, text, "Lead", {kD}, chart::LockAnchors{quote, quote.dump(), {"other", "hook-1"}});
    expect(quoted.ok(), "quote phrase allows any lane");
    if (quoted)
        expect(quoted.value()["anchors"]["sha256"].asString() == sha256Hex(quote.dump()) &&
                   quoted.value()["anchors"]["phrases"].asArray()[0].asString() == "hook-1",
               "anchors link hash and sorted phrases");
}

void checkCases() {
    const Json s = sidecar();
    const Json l = chart::makeLock(s, s.dump(), "Lead", {kA, kB}).value();
    const std::string lt = l.dump(), s0 = sha256Hex(s.dump()), s1(64, '1'), s2(64, '2');
    auto run = [&](std::vector<Json> joins) { return chart::checkLock(l, lt, joins); };
    auto r = run({join(s0, s1, {occ("changed", "LEAD", Json(kA), Json(kA)), occ("removed", "LEAD", Json(kB), Json()),
                                occ("changed", "LEAD", Json(kC), Json(kC)), occ("changed", "BASS", Json(kD), Json(kD))})});
    expect(r.ok() && r.value()["status"].asString() == "refused" &&
               r.value()["code"].asString() == "chart.lock.occurrence_changed" && r.value()["changed"].asArray().size() == 2 &&
               r.value()["changed"].asArray()[1]["kind"].asString() == "removed",
           "changed and removed locked notes refused and listed");
    expect(r.value()["lock_sha256"].asString() == sha256Hex(lt) && r.value()["schema"].asString() == "mg.chart.lock-check/1",
           "check record schema and lock hash");
    auto t = run({join(s0, s1, {occ("trimmed", "LEAD", Json(kB), Json(kB))})});
    expect(t.ok() && t.value()["code"].asString() == "chart.lock.occurrence_changed", "trimmed locked note refused");
    auto p = run({join(s0, s1, {occ("changed", "LEAD", Json(kC), Json(kC)), occ("changed", "BASS", Json(kD), Json(kD)),
                                occ("added", "LEAD", Json(), Json("L00000000000000ee"))})});
    expect(p.ok() && p.value()["status"].asString() == "pass" && p.value()["code"].isNull() && p.value()["changed"].asArray().empty(),
           "unlocked lead note, unlocked lane and added note pass");
    auto stale = run({join(s1, s2, {})});
    expect(stale.ok() && stale.value()["code"].asString() == "chart.lock.stale", "stale first join");
    auto broken = run({join(s0, s1, {}), join(s2, s1, {occ("changed", "LEAD", Json(kA), Json(kA))})});
    expect(broken.ok() && broken.value()["code"].asString() == "chart.lock.stale" && broken.value()["changed"].asArray().empty(),
           "broken chain");
    auto chain = run({join(s0, s1, {occ("changed", "LEAD", Json(kC), Json(kC))}), join(s1, s2, {})});
    expect(chain.ok() && chain.value()["status"].asString() == "pass" && chain.value()["joins"].asInt() == 2, "two-join chain passes");
    auto late = run({join(s0, s1, {}), join(s1, s2, {occ("reverted", "LEAD", Json(kA), Json(kA))})});
    expect(late.ok() && late.value()["code"].asString() == "chart.lock.occurrence_changed", "a locked change in step 2");
    expect(run({join(s0, s1, {occ("changed", "LEAD", Json(kA), Json(kA))})}).value().dump() ==
               run({join(s0, s1, {occ("changed", "LEAD", Json(kA), Json(kA))})}).value().dump(),
           "check byte-identical");
    expect(!run({}).ok() && run({}).error().code == "chart.lock.invalid", "no joins");
    expect(run({Json::object()}).error().code == "chart.lock.invalid", "malformed join");
    expect(chart::checkLock(Json::object(), "{}", {join(s0, s1, {})}).error().code == "chart.lock.invalid", "malformed lock");
}
}  // namespace

MG_TEST_MAIN(occurrence_lock_check) {
    lockCases();
    checkCases();
    if (failures) return 1;
    std::printf("occurrence_lock_check: OK\n");
    return 0;
}
