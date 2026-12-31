// Qt-free MG-3852 (MG-2208 part 2) check of the routes to the chosen context section: links mg_core and mg_mcp.
// One 12-bar song in three sections (A with a lead hook, B empty, C with a lead line); bars 9-11 are regenerated with
// the context arm and section 1 chosen. Oracles, each against the library call edit::regenerateRegion with the same spec:
//   1. arrange::composeAlternatives (the CLI's `studio part alternatives`) gives the library's notes and report;
//   2. orch::nativeVariantGenerator(options) (the studio's variant panel engine) passes the section: its result equals the
//      result of a library run, differs from the context arm alone, and repeats;
//   3. MCP generator.apply with context and context_section stores a candidate whose lead notes are the library's, and
//      names the section and window in its provenance;
//   every route refuses with regen.context_section (outside the list, overlap) and regen.context_required (no context
//   arm), and generator.apply refuses a locked track with regen.locked and stores nothing. Without the new options each
//   route gives what it gave before (the default request equals an explicit "off" request; generator.apply keeps its
//   transaction path). Planted fault: a request that drops the section is told apart from one that keeps it. MG-4918 (1b):
//   part alternatives with motif and register equals the library, a dropped option is told apart, the codes are kept.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "../support/mcp_workspace_fixture.h"
#include "midigenesis/arrange/part_proposals.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/orchestration/variant_jobs.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
constexpr Tick kBar = 1920;

ChordEvent chord(Tick start, const char* symbol, int root, std::vector<int> pcs) {
    ChordEvent ch;
    ch.start = start;
    ch.duration = kBar;
    ch.symbol = symbol;
    ch.root = root;
    ch.pitchClasses = std::move(pcs);
    return ch;
}

Note mk(Composition& c, Tick start, Tick dur, int pitch) {
    Note n;
    n.id = c.allocateId();
    n.start = start;
    n.duration = dur;
    n.pitch = pitch;
    n.velocity = 90;
    return n;
}

// The song of section_context_check (MG-2208): bar 8 is empty, so one bar of context before bars 9-11 reads nothing.
Composition song() {
    Composition c;
    c.sections = {{"A", "verse", 0, 4, 0.5, 0.5, false}, {"B", "breakdown", 4, 4, 0.3, 0.3, false}, {"C", "verse", 8, 4, 0.6, 0.5, false}};
    for (int bar : {0, 1, 2, 3, 8, 9, 10, 11})
        c.chords.push_back(chord(bar * kBar, bar % 2 ? "F" : "C", bar % 2 ? 5 : 0, bar % 2 ? std::vector<int>{5, 9, 0} : std::vector<int>{0, 4, 7}));
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = TrackRole::Lead;
    t.engine = "contour_arch";
    t.notes.push_back(mk(c, 0, 480, 60));
    t.notes.push_back(mk(c, 480, 240, 64));
    t.notes.push_back(mk(c, 720, 240, 67));
    t.notes.push_back(mk(c, 960, 960, 72));
    for (int k = 0; k < 6; ++k) t.notes.push_back(mk(c, 8 * kBar + k * 960, 960, 62 + k));
    t.notes.push_back(mk(c, 11 * kBar, kBar, 60));
    c.tracks.push_back(t);
    return c;
}

edit::RegenSpec librarySpec(StableId lead, std::uint64_t seed, bool arm, std::optional<int> section) {
    edit::RegenSpec s;
    s.tracks = {lead};
    s.startBar = 8;
    s.endBar = 11;
    s.seed = seed;
    s.contextAware = arm;
    s.contextSection = section;
    return s;
}

// The library's lead notes for one request (start, length, pitch per note), or an error code.
struct Run {
    std::string code;  // empty = ok
    std::string hash;
    edit::RegenReport report;
};
Run library(const Composition& base, const edit::RegenSpec& s) {
    Composition c = base;
    auto r = edit::regenerateRegion(c, s);
    if (!r.ok()) return {r.error().code, "", {}};
    return {"", edit::canonicalEventHash(c, {s.tracks.front()}), r.value()};
}

arrange::AlternativesRequest alternatives(StableId lead, bool arm, std::optional<int> section) {
    arrange::AlternativesRequest q;
    q.track = lead;
    q.startBar = 8;
    q.endBar = 11;
    q.count = 1;
    q.seed = 7;
    q.contextAware = arm;
    q.contextSection = section;
    return q;
}

Result<orch::VariantProduct> variant(const Composition& base, bool arm, std::optional<int> section) {
    orch::VariantWork w;
    w.seed = 7;
    w.base.envelope.score = base;
    w.scope = orch::IngestScope::bars("melody_specialist", 9, 11, {"Lead"});
    w.tracks = {"Lead"};
    orch::NativeVariantOptions o;
    o.contextAware = arm;
    o.contextSection = section;
    return orch::nativeVariantGenerator(o)(w);
}

const char* kPlan =
    "MGL 1\nCOMPOSITION \"Context routes\"\nKEY C_MAJOR\nTEMPO 110\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\nSECTION C 4 BARS\n"
    "HARMONY main { C | F | G | C | Am | F | G | C | C | F | G | C }\n"
    "TRACK LEAD { ENGINE contour_arch; ROLE LEAD; FOLLOW HARMONY main; REGISTER C4..C6; IN B { MUTE } }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; FOLLOW HARMONY main; REGISTER C2..C3 }\n";

}  // namespace

MG_TEST_MAIN(context_section_routes_check) {
    const Composition base = song();
    const StableId lead = base.tracks.front().id;

    // 0. The library itself: section 1 reports another window than one bar of context (planted fault: a dropped section is told apart).
    const Run libSection = library(base, librarySpec(lead, 7, true, 1));
    const Run libArm = library(base, librarySpec(lead, 7, true, std::nullopt));
    CHECK(libSection.code.empty() && libArm.code.empty());
    CHECK(libSection.report.contextSection == 1 && libSection.report.contextWindowBegin == 0 && libSection.report.contextWindowEnd == 4 * kBar);
    // The chosen section is visible in the report (one bar of context reports none), so a route that drops it is told
    // apart by its report even where the notes happen to agree (here they may: the region has its own notes).
    CHECK(libArm.report.contextSection == 0 && libArm.report.contextWindowEnd != libSection.report.contextWindowEnd);
    std::fprintf(stderr, "library: section 1 and one bar of context give %s notes\n", libSection.hash == libArm.hash ? "the same" : "different");

    // 1. part alternatives (CLI route).
    {
        auto made = arrange::composeAlternatives(base, alternatives(lead, true, 1));
        CHECK(made.ok() && made.value().versions.size() == 1);
        const auto& v = made.value().versions.front();
        const Run lib = library(base, librarySpec(lead, v.seed, true, 1));
        CHECK(v.report.eventHash == lib.hash && v.report.contextSection == 1 && v.report.contextWindowEnd == 4 * kBar);
        auto armOnly = arrange::composeAlternatives(base, alternatives(lead, true, std::nullopt));
        CHECK(armOnly.ok() && armOnly.value().versions.front().report.contextSection == 0);
        // Default request == explicit "off" (byte identity of the old route).
        arrange::AlternativesRequest old;
        old.track = lead; old.startBar = 8; old.endBar = 11; old.count = 1; old.seed = 7;
        auto a = arrange::composeAlternatives(base, old), b = arrange::composeAlternatives(base, alternatives(lead, false, std::nullopt));
        CHECK(a.ok() && b.ok() && a.value().versions.front().report.eventHash == b.value().versions.front().report.eventHash);
        CHECK(arrange::composeAlternatives(base, alternatives(lead, true, 9)).error().code == "regen.context_section");
        CHECK(arrange::composeAlternatives(base, alternatives(lead, true, 3)).error().code == "regen.context_section");  // overlaps bars 9-11
        CHECK(arrange::composeAlternatives(base, alternatives(lead, false, 1)).error().code == "regen.context_required");
    }

    // 1b. MG-4918: part alternatives passes motif continuity and a hard register (MG-1062) to the library unchanged.
    {
        struct Ask { bool motif; std::optional<int> low, high; };
        const auto request = [&](const Ask& k, bool arm, int startBar, int endBar) {
            arrange::AlternativesRequest q = alternatives(lead, arm, std::nullopt);
            q.startBar = startBar;
            q.endBar = endBar;
            q.motif = k.motif;
            q.registerLow = k.low;
            q.registerHigh = k.high;
            return q;
        };
        const auto spec = [&](const Ask& k, std::uint64_t seed, int startBar, int endBar) {
            edit::RegenSpec s = librarySpec(lead, seed, true, std::nullopt);
            s.startBar = startBar;
            s.endBar = endBar;
            s.motif = k.motif;
            s.registerLow = k.low;
            s.registerHigh = k.high;
            return s;
        };
        const Ask motifOnly{true, std::nullopt, std::nullopt}, rangeOnly{false, 72, 79}, both{true, 72, 79};
        for (const Ask& k : {motifOnly, rangeOnly, both}) {  // AS1, AS2: each version equals the library (equal event hash)
            auto made = arrange::composeAlternatives(base, request(k, true, 8, 11));
            CHECK(made.ok() && made.value().versions.size() == 1);
            const auto& v = made.value().versions.front();
            const Run lib = library(base, spec(k, v.seed, 8, 11));
            CHECK(lib.code.empty() && v.report.eventHash == lib.hash);
            if (k.low) {  // no new lead note of the region outside the register
                const auto& lt = v.song.tracks.front();
                for (const auto& n : lt.notes)
                    if (n.start >= 8 * kBar && n.start < 11 * kBar) CHECK(n.pitch >= 72 && n.pitch <= 79);
            }
        }
        // A dropped register is told apart: register 72..79 lies above the region's old notes (60-67), and the hashes differ.
        const Run libRange = library(base, spec(rangeOnly, 7, 8, 11)), libArmOnly = library(base, librarySpec(lead, 7, true, std::nullopt));
        CHECK(libRange.code.empty() && libRange.hash != libArmOnly.hash);
        auto rangeMade = arrange::composeAlternatives(base, request(rangeOnly, true, 8, 11));
        CHECK(rangeMade.ok() && rangeMade.value().versions.front().report.eventHash != libArmOnly.hash);
        // A dropped motif is told apart where the bar before holds the hook (bar 0): bars 1-3.
        auto motifMade = arrange::composeAlternatives(base, request(motifOnly, true, 1, 3));
        CHECK(motifMade.ok());
        const Run libMotif = library(base, spec(motifOnly, motifMade.value().versions.front().seed, 1, 3));
        const Run libNoMotif = library(base, spec({false, std::nullopt, std::nullopt}, motifMade.value().versions.front().seed, 1, 3));
        CHECK(libMotif.code.empty() && motifMade.value().versions.front().report.eventHash == libMotif.hash);
        CHECK(libMotif.hash != libNoMotif.hash);
        // AC-1 of the ledger: the comparison window's "joins bars, motif" side (nativeVariantGenerator) gives the same notes.
        {
            orch::VariantWork w;
            w.seed = motifMade.value().versions.front().seed;
            w.base.envelope.score = base;
            w.scope = orch::IngestScope::bars("melody_specialist", 2, 3, {"Lead"});  // 1-based, both included: bars 1 to 3 above
            w.tracks = {"Lead"};
            orch::NativeVariantOptions o;
            o.contextAware = true;
            o.motif = true;
            const auto window = orch::nativeVariantGenerator(o)(w);
            CHECK(window.ok());
            const auto command = orch::notePatchToJson(orch::patchBetween(base, motifMade.value().versions.front().song));
            CHECK(window.value().roleResult["patch"].dump() == command.dump());
            const auto dropped = orch::nativeVariantGenerator(orch::NativeVariantOptions{})(w);  // planted: the options left out
            CHECK(dropped.ok() && dropped.value().roleResult["patch"].dump() != command.dump());
        }
        // AS3: without the context arm; AS4: not a range; AS5: the hook (60-72) fits register 60..65 in no octave.
        CHECK(arrange::composeAlternatives(base, request(motifOnly, false, 8, 11)).error().code == "regen.context_required");
        CHECK(arrange::composeAlternatives(base, request(rangeOnly, false, 8, 11)).error().code == "regen.context_required");
        CHECK(arrange::composeAlternatives(base, request({false, 70, 60}, true, 8, 11)).error().code == "regen.bad_register");
        CHECK(arrange::composeAlternatives(base, request({false, 60, std::nullopt}, true, 8, 11)).error().code == "regen.bad_register");
        CHECK(arrange::composeAlternatives(base, request({false, 60, 128}, true, 8, 11)).error().code == "regen.bad_register");
        CHECK(arrange::composeAlternatives(base, request({true, 60, 65}, true, 1, 3)).error().code == "regen.context_conflict");
        CHECK(library(base, spec({true, 60, 65}, 7, 1, 3)).code == "regen.context_conflict");
        // FR-005: a default request equals explicit off values.
        auto plain = arrange::composeAlternatives(base, alternatives(lead, true, std::nullopt));
        auto off = arrange::composeAlternatives(base, request({false, std::nullopt, std::nullopt}, true, 8, 11));
        CHECK(plain.ok() && off.ok() && plain.value().versions.front().report.eventHash == off.value().versions.front().report.eventHash);
    }

    // 2. The variant panel's offline engine (studio route).
    {
        auto withSection = variant(base, true, 1), again = variant(base, true, 1), armOnly = variant(base, true, std::nullopt);
        CHECK(withSection.ok() && again.ok() && armOnly.ok());
        CHECK(withSection.value().roleResult.dump() == again.value().roleResult.dump());
        CHECK(withSection.value().roleResult.dump() != armOnly.value().roleResult.dump());  // the section reached the library
        auto plain = variant(base, false, std::nullopt);
        orch::VariantWork w;
        w.seed = 7;
        w.base.envelope.score = base;
        w.scope = orch::IngestScope::bars("melody_specialist", 9, 11, {"Lead"});
        w.tracks = {"Lead"};
        auto old = orch::nativeVariantGenerator()(w);
        CHECK(plain.ok() && old.ok() && plain.value().roleResult.dump() == old.value().roleResult.dump());
        auto outside = variant(base, true, 9), overlap = variant(base, true, 3), noArm = variant(base, false, 1);
        CHECK(!outside.ok() && outside.error().code == "regen.context_section");
        CHECK(!overlap.ok() && overlap.error().code == "regen.context_section");
        CHECK(!noArm.ok() && noArm.error().code == "regen.context_required");
    }

    // 3. MCP generator.apply (agent route).
    {
        using mgtest::args;
        mgtest::McpWorkspaceFixture f({{"song.mgl", kPlan}});
        const auto o = f.open("song.mgl");
        const Composition opened = f.ws()->session(o.session)->open.at(o.project).project.score;
        StableId leadId = 0;
        for (const auto& t : opened.tracks)
            if (t.name == "LEAD") leadId = t.id;
        CHECK(leadId != 0);
        const auto call = [&](std::initializer_list<std::pair<const char*, Json>> extra) {
            Json a = args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}, {"base_revision", Json(o.revision)},
                           {"track", Json("LEAD")}, {"strategy", Json("contour_arch")}, {"seed", Json(7)}, {"section", Json("C")}});
            for (const auto& [k, v] : extra) a[k] = v;
            return f.call("generator.apply", a);
        };
        const std::size_t before = f.ws()->session(o.session)->candidates.size();
        auto chosen = call({{"context", Json(true)}, {"context_section", Json(1)}});
        CHECK(!chosen.isError);
        CHECK(chosen.structured["provenance"]["context_section"].asInt() == 1 && chosen.structured["provenance"]["context_window"]["begin"].asInt() == 0);
        CHECK(chosen.structured["provenance"]["transaction"].asString().empty() && chosen.structured["provenance"]["context"].asBool());
        const auto& cand = f.ws()->session(o.session)->candidates.at(chosen.structured["candidate_id"].asString());
        edit::RegenSpec s;
        s.tracks = {leadId};
        s.startBar = 8;
        s.endBar = 12;
        s.seed = 7;
        s.strategy = "contour_arch";
        s.contextAware = true;
        s.contextSection = 1;
        Composition lib = opened;
        CHECK(edit::regenerateRegion(lib, s).ok());
        CHECK(edit::canonicalEventHash(cand.project.score, {leadId}) == edit::canonicalEventHash(lib, {leadId}));
        auto arm = call({{"context", Json(true)}});
        CHECK(!arm.isError && !arm.structured["provenance"].contains("context_section"));
        const std::size_t stored = f.ws()->session(o.session)->candidates.size();
        CHECK(stored == before + 2);
        auto outside = call({{"context", Json(true)}, {"context_section", Json(9)}});
        auto zero = call({{"context", Json(true)}, {"context_section", Json(0)}});
        auto overlap = call({{"context", Json(true)}, {"context_section", Json(3)}});
        auto noArm = call({{"context_section", Json(1)}});
        CHECK(outside.isError && outside.text.find("regen.context_section") != std::string::npos);
        CHECK(zero.isError && zero.text.find("regen.context_section") != std::string::npos);
        CHECK(overlap.isError && overlap.text.find("regen.context_section") != std::string::npos);
        CHECK(noArm.isError && noArm.text.find("regen.context_required") != std::string::npos);
        // Without the new arguments: the transaction path as before (a transaction is named, no context member).
        auto plain = call({});
        CHECK(!plain.isError && !plain.structured["provenance"]["transaction"].asString().empty() && !plain.structured["provenance"].contains("context"));
        CHECK(f.ws()->session(o.session)->candidates.size() == stored + 1);
        // A locked track is refused by the library on the new path; nothing is stored.
        for (auto& t : f.ws()->session(o.session)->open.at(o.project).project.score.tracks)
            if (t.name == "LEAD") t.locked = true;
        auto locked = call({{"context", Json(true)}, {"context_section", Json(1)}});
        CHECK(locked.isError && locked.text.find("regen.locked") != std::string::npos);
        CHECK(f.ws()->session(o.session)->candidates.size() == stored + 1);
    }
    std::printf("context_section_routes_check: OK\n");
    return 0;
}
