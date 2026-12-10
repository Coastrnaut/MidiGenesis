// evidence.r8_call_provenance (MG-1015, R8F31-AC03): a recorded studio call whose configuration or program differs
// from the expected call is reported by the recorded call-log difference (mgevidence::entries::callLogDifference,
// the comparison behind `mg_evidence run step call-log`) and never accepted as a match.
// Inputs are hand-written synthetic call lists in the shape of E17 (studio reproduce + studio analyze) and E43
// (studio lab plant); expected outcomes are written by hand, not computed by the product. No run folder, no studio,
// no recorded run and never the holdout. Prints "r8_call_provenance: OK" when every check passes; exit 1 otherwise.
// Mutation evidence (FR-012): with "config" removed from the comparison key the config-only case fails
// (specs/1015-mg-1015-42-entry-crosswalk/evidence/mutation-config-blind.txt).
#include "entries/recorded.h"

#include "midigenesis/core/json.h"

#include <initializer_list>
#include <iostream>
#include <string>
#include <vector>

namespace ent = mgevidence::entries;
using mg::Json;
using mg::JsonArray;
using mg::JsonObject;

namespace {

int failures = 0;

void expect(bool ok, const std::string& what) {
    if (!ok) {
        ++failures;
        std::cout << "FAIL: " << what << "\n";
    }
}

Json args(std::initializer_list<const char*> a) {
    JsonArray v;
    for (const char* s : a) v.emplace_back(s);
    return Json(std::move(v));
}

// One recorded or expected call: {program, config, argv} plus a listing-only field the comparison must ignore.
Json call(const char* program, Json config, Json argv, const char* path) {
    JsonObject o;
    o["program"] = Json(program);
    o["config"] = std::move(config);
    o["argv"] = std::move(argv);
    o["path"] = Json(path);
    return Json(std::move(o));
}

Json cfg(const char* key, const char* value) {
    JsonObject o;
    o[key] = Json(value);
    return Json(std::move(o));
}

// The E17 shape: a boundary-aware reproduce, then an analyze of the kept file.
std::vector<Json> e17(const char* analyzeConfig = "default", const char* reproduceProgram = "studio",
                      const char* analyzeArg = "song.mid") {
    return {call(reproduceProgram, cfg("engine_mode", "boundary-aware"), args({"reproduce", "--engine-mode", "boundary-aware"}),
                 "recorded/call-0001.json"),
            call("studio", cfg("params", analyzeConfig), args({"analyze", analyzeArg}), "recorded/call-0002.json")};
}

// The E43 shape: one lab plant call.
std::vector<Json> e43(const char* program = "studio") {
    return {call(program, cfg("plant", "construct-levels"), args({"lab", "plant"}), "recorded/call-0001.json")};
}

void configOnly() {
    // Recorded run: the second call ran with another analyze configuration.
    const Json d = ent::callLogDifference(e17(), e17("other"));
    expect(d.isObject(), "config-only (E17): a difference is reported");
    expect(d["position"] == Json(1), "config-only (E17): position 1, got " + d["position"].dump());
    expect(d["kind"] == Json("changed"), "config-only (E17): kind changed, got " + d["kind"].dump());
    expect(d["expected"]["config"] == cfg("params", "default"), "config-only (E17): expected config is the hand-written one");
    expect(d["actual"]["config"] == cfg("params", "other"), "config-only (E17): actual config is the recorded one");
    expect(d["expected"]["program"] == Json("studio") && d["actual"]["program"] == Json("studio"),
           "config-only (E17): programs equal on both sides");
}

void programOnly() {
    // Recorded run: the plant call ran under another program.
    const Json d = ent::callLogDifference(e43(), e43("midigenesis"));
    expect(d.isObject(), "program-only (E43): a difference is reported");
    expect(d["position"] == Json(0), "program-only (E43): position 0, got " + d["position"].dump());
    expect(d["kind"] == Json("changed"), "program-only (E43): kind changed, got " + d["kind"].dump());
    expect(d["expected"]["program"] == Json("studio") && d["actual"]["program"] == Json("midigenesis"),
           "program-only (E43): both programs named");
    expect(d["expected"]["config"] == d["actual"]["config"], "program-only (E43): configs equal");
    // Same check on the E17 shape, first call.
    const Json d17 = ent::callLogDifference(e17(), e17("default", "midigenesis"));
    expect(d17["position"] == Json(0) && d17["kind"] == Json("changed"), "program-only (E17): changed at position 0");
}

void argvOnly() {
    const Json d = ent::callLogDifference(e17(), e17("default", "studio", "other.mid"));
    expect(d.isObject() && d["position"] == Json(1) && d["kind"] == Json("changed"),
           "argv-only (E17): changed at position 1, got " + d.dump());
    expect(d["expected"]["argv"] == args({"analyze", "song.mid"}) && d["actual"]["argv"] == args({"analyze", "other.mid"}),
           "argv-only (E17): both argument lists named");
}

void equalLists() {
    expect(ent::callLogDifference(e17(), e17()).isNull(), "equal (E17): no difference");
    expect(ent::callLogDifference(e43(), e43()).isNull(), "equal (E43): no difference");
    // A listing-only field (the recorded path) is not part of the comparison.
    auto moved = e43();
    moved[0]["path"] = Json("recorded/call-0009.json");
    expect(ent::callLogDifference(e43(), moved).isNull(), "equal (E43): recorded path is not compared");
}

}  // namespace

int main() {
    configOnly();
    programOnly();
    argvOnly();
    equalLists();
    if (failures != 0) {
        std::cout << "r8_call_provenance: " << failures << " check(s) failed\n";
        return 1;
    }
    std::cout << "r8_call_provenance: OK\n";
    return 0;
}
