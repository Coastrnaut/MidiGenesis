// Qt-free MG-3026 check of generator.preview: links mg_core and mg_mcp. A 12-bar song (lead, bass, drums); the lead's section C
// is rerolled. Each case asks for the preview first and then runs generator.apply with the same arguments:
//   A plan route, a PARAM of the lead in use, one note locked; B the context route with context_section, the PARAM not in use;
//   C the plan route with the pad and bass guard.
// The sums over the note families and the totals equal apply's counts, every setting of the engine is listed with its value and
// origin, a left-out count that the route does not make is absent, and nothing is stored. Refusals have apply's codes; a full
// candidate store does not stop a preview.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "../support/mcp_workspace_fixture.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/mcp/write_class.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using Extra = std::vector<std::pair<const char*, Json>>;

std::string plan(const std::string& leadParam) {
    return "MGL 1\nCOMPOSITION \"Reroll preview\"\nKEY C_MAJOR\nTEMPO 110\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\nSECTION C 4 BARS\n"
           "HARMONY main { C | F | G | C | Am | F | G | C | C | F | G | C }\n"
           "TRACK LEAD { ENGINE contour_arch; ROLE LEAD; FOLLOW HARMONY main; REGISTER C4..C6; PARAM " + leadParam + " }\n"
           "TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; FOLLOW HARMONY main; REGISTER C2..C3 }\n"
           "TRACK KIT { ENGINE drums_rock; ROLE DRUMS }\n";
}

// The entry of a setting; null when it is not listed.
Json parameter(const Json& preview, const std::string& name) {
    for (const auto& p : preview["active_parameters"].asArray())
        if (p["name"].asString() == name) return p;
    return Json();
}

std::string codeOf(const mgtest::ToolCall& c) {  // the "area.name" word of the refusal text
    const auto at = c.text.find_first_not_of("[ ");
    const auto end = c.text.find_first_of("]: ", at);
    return c.text.substr(at, end - at);
}

// The preview and the apply that follows agree; says which count does not.
bool sameCounts(const Json& preview, const Json& applied) {
    for (const auto& [mine, theirs] : {std::pair{"removed", "notes_removed"}, {"added", "notes_added"}, {"modified", "notes_modified"}}) {
        std::int64_t families = 0;
        for (const auto& f : preview["families"].asArray()) families += f[mine].asInt();
        const std::int64_t total = preview["totals"][mine].asInt();
        if (!applied.contains(theirs) || total != applied[theirs].asInt() || families != total) {
            std::fprintf(stderr, "%s: families %lld, total %lld, apply %s\n", mine, static_cast<long long>(families), static_cast<long long>(total), applied[theirs].dump().c_str());
            return false;
        }
    }
    return true;
}
}  // namespace

MG_TEST_MAIN(reroll_preview_check) {
    const auto info = gen::GeneratorRegistry::builtin().info("contour_arch");
    CHECK(info.ok() && !info.value().params.empty());
    const auto& p0 = info.value().params.front();
    const double recorded = p0.def == p0.max ? p0.min : p0.max;
    const std::string setting = "settings." + p0.name;

    mgtest::McpWorkspaceFixture f({{"song.mgl", plan(p0.name + " = " + Json(recorded).dump())}});
    const auto o = f.open("song.mgl");
    auto& session = *f.ws()->session(o.session);
    auto& song = session.open.at(o.project).project;
    const auto call = [&](const char* tool, const Extra& extra) {
        Json a = mgtest::args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}, {"base_revision", Json(o.revision)},
                               {"track", Json("LEAD")}, {"strategy", Json("contour_arch")}, {"seed", Json(7)}, {"section", Json("C")}});
        for (const auto& [k, v] : extra) a[k] = v;
        return f.call(tool, a);
    };
    CHECK(mcp::writeClassOf(*f.registry().find("generator.preview")).produces == mcp::Produces::DryRun);

    const std::vector<std::pair<const char*, Extra>> cases{
        {"A", {}},
        {"B", {{"context", Json(true)}, {"context_section", Json(1)}}},
        {"C", {{"guard_pad_bass", Json(true)}}},
        {"D", {{"guard_pad_bass", Json(false)}}},
    };
    for (const auto& [name, extra] : cases) {
        const std::size_t stored = session.candidates.size();
        const std::string before = mgl::revisionOf(song);
        const auto preview = call("generator.preview", extra);
        if (preview.isError) std::fprintf(stderr, "case %s: %s\n", name, preview.text.c_str());
        CHECK(!preview.isError && preview.structured["schema"].asString() == "mg.reroll.preview/1");
        CHECK(session.candidates.size() == stored && mgl::revisionOf(song) == before);
        CHECK(call("generator.preview", extra).structured.dump() == preview.structured.dump());
        const auto applied = call("generator.apply", extra);
        CHECK(!applied.isError && session.candidates.size() == stored + 1);
        CHECK(sameCounts(preview.structured, applied.structured));
        CHECK(preview.structured["totals"]["added"].asInt() > 0);

        // Families: bass and drums are listed and unchanged.
        CHECK(preview.structured["families"].asArray().size() == 3);
        for (const auto& fam : preview.structured["families"].asArray())
            CHECK(fam["changed"].asBool() == (fam["family"].asString() == "lead") && fam["tracks"].asArray().size() == 1);

        // Settings: every argument given, and every setting the engine declares.
        CHECK(parameter(preview.structured, "strategy")["origin"].asString() == "given" && parameter(preview.structured, "seed")["value"].asInt() == 7);
        CHECK(parameter(preview.structured, "section")["text"].asString() == "C");
        for (const auto& [k, v] : extra) CHECK(parameter(preview.structured, k)[v.isBool() ? "on" : v.isString() ? "text" : "value"].dump() == v.dump());
        for (const auto& p : info.value().params) CHECK(parameter(preview.structured, "settings." + p.name).isObject());
        const Json own = parameter(preview.structured, setting);
        const bool context = std::string(name) == "B";
        if (context) {
            CHECK(own["origin"].asString() == "default" && own["value"].asDouble() == p0.def && own["recorded_value"].asDouble() == recorded);
            CHECK(own["note"].asString() == "recorded, not used with context");
        } else {
            CHECK(own["origin"].asString() == "recorded" && own["value"].asDouble() == recorded);
            CHECK(parameter(preview.structured, "context").isNull() && parameter(preview.structured, "context_section").isNull());
        }
        // Left out: only what the route counts.
        const Json& left = preview.structured["left_out"];
        CHECK(left.contains("same_pitch_overlap") == !context && left.contains("collision") == context && left.contains("register") == context);
        for (const auto& fam : preview.structured["families"].asArray()) CHECK(fam.contains("left_out_for_locks") == context);
        // An opened plan has the pad and bass guard (MG-4889), so only D, which turns it off, lists no repairs; as apply.
        const Json &shown = preview.structured, &stored_as = applied.structured;
        CHECK(shown.contains("pad_bass_repairs") == (std::string(name) != "D"));
        CHECK(stored_as["pad_bass_repairs"].dump() == shown["pad_bass_repairs"].dump());
        if (context || std::string(name) == "A") CHECK(parameter(shown, "guard_pad_bass")["origin"].asString() == "recorded");
    }

    // A locked note that the reroll writes again stays, and is left out of the added notes on the plan route.
    {
        const auto free = call("generator.preview", {});
        const auto made = call("generator.apply", {});
        const Composition& next = session.candidates.at(made.structured["candidate_id"].asString()).project.score;
        Note same{};
        for (const auto& t : next.tracks)
            if (t.name == "LEAD")
                for (const auto& n : t.notes)
                    if (n.start >= 8 * 1920) { same = n; break; }
        CHECK(same.duration > 0);
        for (auto& t : song.score.tracks)
            if (t.name == "LEAD") {
                std::erase_if(t.notes, [&](const Note& n) { return n.start >= 8 * 1920; });
                same.id = song.score.allocateId();
                same.locked = true;
                t.notes.push_back(same);
            }
        session.open.at(o.project).revision = mgl::revisionOf(song);
        const Extra now{{"base_revision", Json(mgl::revisionOf(song))}};
        const auto preview = call("generator.preview", now);
        const auto applied = call("generator.apply", now);
        if (preview.isError) std::fprintf(stderr, "locked note: %s\n", preview.text.c_str());
        CHECK(!preview.isError && !applied.isError && sameCounts(preview.structured, applied.structured));
        CHECK(preview.structured["left_out"]["same_pitch_overlap"].asInt() == 1);
        CHECK(preview.structured["totals"]["added"].asInt() == free.structured["totals"]["added"].asInt() - 1);
    }

    // Refusals: apply's code, nothing stored.
    const std::size_t stored = session.candidates.size();
    const Json base(mgl::revisionOf(song));
    const auto refusedAlike = [&](Extra extra) {
        if (std::string(extra.empty() ? "" : extra.front().first) != "base_revision") extra.insert(extra.begin(), {"base_revision", base});
        const auto preview = call("generator.preview", extra), applied = call("generator.apply", extra);
        if (!preview.isError || !applied.isError || codeOf(preview) != codeOf(applied)) {
            std::fprintf(stderr, "preview: %s\napply: %s\n", preview.text.c_str(), applied.text.c_str());
            return false;
        }
        return session.candidates.size() == stored;
    };
    CHECK(refusedAlike({{"base_revision", Json(std::string(64, '0'))}}));
    CHECK(refusedAlike({{"strategy", Json("no_such_engine")}}));
    CHECK(refusedAlike({{"section", Json("Z")}}));
    CHECK(refusedAlike({{"context_section", Json(1)}}));
    CHECK(refusedAlike({{"one_note_riff", Json(true)}}));
    for (auto& t : song.score.tracks)
        if (t.name == "LEAD") t.locked = true;
    session.open.at(o.project).revision = mgl::revisionOf(song);
    const Json lockedBase(mgl::revisionOf(song));
    CHECK(refusedAlike({{"base_revision", lockedBase}}));
    CHECK(refusedAlike({{"base_revision", lockedBase}, {"context", Json(true)}}));
    for (auto& t : song.score.tracks) t.locked = false;
    session.open.at(o.project).revision = mgl::revisionOf(song);

    // A full store: apply is refused, the preview answers and says so.
    const Extra free{{"base_revision", Json(mgl::revisionOf(song))}};
    for (int i = 0; i < 1000 && f.ws()->candidateRoom(o.session).ok(); ++i) CHECK(!call("generator.apply", free).isError);
    const auto full = call("generator.apply", free), still = call("generator.preview", free);
    CHECK(full.isError && !still.isError && still.structured["apply_refused_now"].asString().rfind(codeOf(full), 0) == 0);

    std::printf("reroll_preview_check: OK\n");
    return 0;
}
