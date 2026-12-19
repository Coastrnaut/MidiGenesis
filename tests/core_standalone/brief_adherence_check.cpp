// Qt-free brief adherence check (research mismatch item 11a): links mg_mcp (and through it mg_core) and runs in every
// preset including core-only. The MG-084 prompt adherence and the MG-271 structure adherence are reachable from the
// product: the brief parser (JSON midigenesis.brief/1 and MGL plans; strict fields, typed errors), the adherence
// document on a composed song (matching and mismatching briefs, structure items with regions), and the read-only MCP
// tool evaluate.adherence in the built-in registry (strict schema, project and candidate targets, nothing changed).
// No provider, no network.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "../support/mcp_workspace_fixture.h"
#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/mcp/tool_registry.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::analysis;

const char* kPlan = "MGL 1\nCOMPOSITION \"Adherence study\"\nKEY C_MAJOR\nTEMPO 120\nMETER 4/4\nSECTION A 4 BARS { TYPE VERSE; HARMONY h }\n"
                    "HARMONY h { C | F | G | C }\nTRACK BASS { ROLE bass; ENGINE bass_octave; FOLLOW HARMONY h; REGISTER C2..C3 }\n";

Composition song() {
    gen::ComposeRequest r;
    r.preset = "progressive_trance";
    r.tempo = 128;
    r.key = KeySignature{2, "minor"};
    r.seed = 7;
    return gen::composeSong(r).value();
}

const Json* item(const Json& part, const std::string& constraint) {
    for (const auto& i : part["items"].asArray())
        if (i["constraint"].asString() == constraint) return &i;
    return nullptr;
}

int checkParser() {
    auto empty = adherenceBriefFromJson(Json::object());
    CHECK(!empty.ok() && empty.error().code == "adherence.brief.empty");
    auto unknown = adherenceBriefFromText(R"({"tempo":120,"actor":"user"})");
    CHECK(!unknown.ok() && unknown.error().code == "adherence.brief.field");
    auto badKey = adherenceBriefFromText(R"({"key":"H minor"})");
    CHECK(!badKey.ok() && badKey.error().code == "adherence.brief.value");
    auto badMeter = adherenceBriefFromText(R"({"meter":"5/5"})");
    CHECK(!badMeter.ok() && badMeter.error().code == "adherence.brief.value");
    auto badRole = adherenceBriefFromText(R"({"required_roles":["kazoo"]})");
    CHECK(!badRole.ok() && badRole.error().code == "adherence.brief.value");
    auto badSchema = adherenceBriefFromText(R"({"schema":"other/1","tempo":100})");
    CHECK(!badSchema.ok() && badSchema.error().code == "adherence.brief.schema");
    auto badSection = adherenceBriefFromText(R"({"sections":[{"label":"A","colour":"red"}]})");
    CHECK(!badSection.ok() && badSection.error().code == "adherence.brief.field");
    auto notJson = adherenceBriefFromText("{nope");
    CHECK(!notJson.ok() && notJson.error().code == "adherence.brief.type");
    auto badMgl = adherenceBriefFromText("MGL 1\nTEMPO fast\n");
    CHECK(!badMgl.ok() && badMgl.error().code == "adherence.brief.mgl");

    // Explicit fields override the prompt's words; the prompt is compiled offline.
    auto b = adherenceBriefFromText(R"({"schema":"midigenesis.brief/1","prompt":"jazz at 90 bpm in F# major","tempo":128,"meter":"4/4"})");
    CHECK(b.ok() && b.value().prompt && !b.value().structure && b.value().source == "json");
    CHECK(*b.value().prompt->tempo == 128 && b.value().prompt->key->tonic == 6 && b.value().prompt->meter->first == 4);

    auto m = adherenceBriefFromText(kPlan);
    CHECK(m.ok() && m.value().source == "mgl" && m.value().prompt && m.value().structure);
    CHECK(*m.value().prompt->tempo == 120 && m.value().prompt->key->tonic == 0 && m.value().prompt->key->scale == "major");
    CHECK(m.value().structure->sections.size() == 1 && *m.value().structure->sections[0].bars == 4);
    CHECK(m.value().structure->requiredRoles.size() == 1 && m.value().structure->requiredRoles[0] == TrackRole::Bass);
    return 0;
}

int checkReport() {
    const Composition c = song();
    auto match = briefAdherenceJson(adherenceBriefFromText(R"({"tempo":128,"key":"D minor","meter":"4/4"})").value(), c);
    CHECK(match.ok());
    const Json& j = match.value();
    CHECK(j["schema"].asString() == kAdherenceSchema && j["structure"].isNull());
    CHECK(!j["prompt"]["hard_violations"].asBool(true) && j["prompt"]["score"].asDouble() == 1.0);
    CHECK(item(j["prompt"], "tempo") && (*item(j["prompt"], "tempo"))["satisfied"].asBool());
    CHECK(item(j["prompt"], "key") && (*item(j["prompt"], "key"))["actual"].asString().find("estimated from the notes") != std::string::npos);

    auto miss = briefAdherenceJson(adherenceBriefFromText(R"({"prompt":"jazz at 90 bpm in F# major, with guitar"})").value(), c);
    CHECK(miss.ok() && miss.value()["prompt"]["hard_violations"].asBool());
    CHECK(item(miss.value()["prompt"], "tempo") && !(*item(miss.value()["prompt"], "tempo"))["satisfied"].asBool(true));
    CHECK(miss.value()["prompt"]["score"].asDouble() < 0.5);

    // Structure: the song's own sections are met; an excluded role present is a hard violation with its region.
    Json sections = Json::array();
    for (const auto& s : c.sections) {
        Json o = Json::object();
        o["label"] = Json(s.label);
        o["bars"] = Json(s.bars);
        sections.push(o);
    }
    Json brief = Json::object();
    brief["sections"] = sections;
    auto st = briefAdherenceJson(adherenceBriefFromJson(brief).value(), c);
    CHECK(st.ok() && st.value()["prompt"].isNull() && st.value()["structure"]["hard_violations"].asInt() == 0);
    brief["excluded_roles"] = Json(JsonArray{Json("drums")});
    auto ex = briefAdherenceJson(adherenceBriefFromJson(brief).value(), c);
    CHECK(ex.ok() && ex.value()["structure"]["hard_violations"].asInt() >= 1);
    const Json* e = item(ex.value()["structure"], "song.excluded_role");
    CHECK(e && !(*e)["satisfied"].asBool(true) && (*e)["region"]["track"].asInt() >= 0 && !(*e)["region"]["note_ids"].asArray().empty());
    // A request the MG-271 evaluator refuses is an error, not a report.
    auto bad = briefAdherenceJson(adherenceBriefFromText(R"({"excluded_pitch_classes":[12]})").value(), c);
    CHECK(!bad.ok() && bad.error().code == "adherence.bad_request");
    return 0;
}

int checkMcpTool() {
    mgtest::McpWorkspaceFixture f({{"study.mgl", kPlan}});
    const auto* def = f.registry().find("evaluate.adherence");
    CHECK(def != nullptr);
    const auto o = f.open("study.mgl");
    const Json target = mgtest::args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}});

    // MGL brief: the plan itself is met.
    Json a = target;
    a["mgl"] = Json(std::string(kPlan));
    auto r = f.call("evaluate.adherence", a);
    CHECK(!r.isError);
    CHECK(r.structured["adherence"]["source"].asString() == "mgl");
    // MG-2040: the plan's tempo is met; its key is judged from the bass notes alone (C F G C), so the key item is met
    // only when those notes give C major untied, and the hard-violation flag follows that item alone.
    const Json& pr = r.structured["adherence"]["prompt"];
    const Json* tempoItem = item(pr, "tempo");
    const Json* keyItem = item(pr, "key");
    CHECK(tempoItem && (*tempoItem)["satisfied"].asBool());
    CHECK(keyItem && (*keyItem)["actual"].asString().find("from the notes") != std::string::npos);
    CHECK(pr["hard_violations"].asBool() == !(*keyItem)["satisfied"].asBool());
    CHECK(r.structured["adherence"]["structure"]["hard_violations"].asInt() == 0);
    CHECK(r.structured["revision"].asString() == o.revision);
    CHECK(!r.structured["assessment"]["aesthetic_judgement"].asBool(true));

    // JSON brief: tempo and key mismatch are hard violations.
    Json b = target;
    b["brief"] = mgtest::args({{"tempo", Json(90)}, {"key", Json("F# major")}, {"required_roles", Json(JsonArray{Json("lead")})}});
    auto r2 = f.call("evaluate.adherence", b);
    CHECK(!r2.isError && r2.structured["adherence"]["prompt"]["hard_violations"].asBool());
    CHECK(r2.structured["adherence"]["structure"]["hard_violations"].asInt() == 1);

    // Strict input: unknown fields, both or neither brief form, bad brief values are refused.
    Json extra = b;
    extra["path"] = Json("C:/x.mid");
    CHECK(f.call("evaluate.adherence", extra).isError);
    Json extraBrief = target;
    extraBrief["brief"] = mgtest::args({{"tempo", Json(90)}, {"actor", Json("user")}});
    CHECK(f.call("evaluate.adherence", extraBrief).isError);
    CHECK(f.call("evaluate.adherence", target).isError);
    Json both = a;
    both["brief"] = mgtest::args({{"tempo", Json(90)}});
    CHECK(f.call("evaluate.adherence", both).isError);
    Json badKey = target;
    badKey["brief"] = mgtest::args({{"key", Json("H minor")}});
    auto rk = f.call("evaluate.adherence", badKey);
    CHECK(rk.isError && rk.text.find("adherence.brief.value") != std::string::npos);

    // Read only: the project revision is unchanged.
    Json sa = mgtest::args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}});
    auto summary = f.call("score.summary", sa);
    CHECK(!summary.isError && summary.structured["revision"].asString() == o.revision);
    return 0;
}

}  // namespace

MG_TEST_MAIN(brief_adherence_check) {
    if (int rc = checkParser()) return rc;
    if (int rc = checkReport()) return rc;
    if (int rc = checkMcpTool()) return rc;
    std::printf("brief_adherence_check: OK\n");
    return 0;
}
