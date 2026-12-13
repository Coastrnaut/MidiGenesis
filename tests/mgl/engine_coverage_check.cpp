// MG-2232: every engine of a track is listed with its bars, from the plan or from the record that the plan tools keep.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/engine_record.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/engine_coverage.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/transaction.h"

using namespace mg;

#define EC_CHECK(x) do { if (!(x)) { std::printf("engine_coverage_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

using Bars = std::vector<mgl::EngineBars>;

// 12 bars in three sections: the bass plays in all of them, the lead has another engine in the second one.
const char* const kPlan = R"(MGL 1
COMPOSITION "Engines"
TEMPO 120
KEY C_MAJOR
METER 4/4
SECTION START 4 BARS { ENERGY 0.4 }
SECTION MIDDLE 4 BARS { ENERGY 0.8 }
SECTION FINISH 4 BARS { ENERGY 0.6 }
HARMONY { C | F | G | C }
TRACK BASS { ENGINE bass_root_fifth; ROLE bass; REGISTER C2..C3 }
TRACK LEAD { ENGINE contour_arch; ROLE lead; IN MIDDLE { ENGINE contour_wave } }
)";

const Track* trackNamed(const Composition& c, const std::string& name) {
    for (const Track& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}

mgl::TxReceipt changeBars(mgl::Project& p, const std::string& engine, int from, int to) {
    mgl::TxOp adjust;
    adjust.kind = mgl::TxOpKind::AdjustTrack;
    adjust.track = "BASS";
    adjust.engine = engine;
    mgl::TxOp write;
    write.kind = mgl::TxOpKind::RegeneratePhrase;
    write.track = "BASS";
    write.from = from;
    write.to = to;
    write.seed = 5;
    mgl::Transaction tx;
    tx.baseRevision = mgl::revisionOf(p);
    tx.ops = {adjust, write};
    return mgl::applyTransaction(p, tx);
}

int listIsJoined() {
    const Bars one = {{"a", 1, 12}};
    EC_CHECK(mgl::overlayEngineBars(one, 5, 8, {{"b", 5, 8}}) == (Bars{{"a", 1, 4}, {"b", 5, 8}, {"a", 9, 12}}));
    EC_CHECK(mgl::overlayEngineBars(one, 5, 8, {{"a", 5, 8}}) == one);
    EC_CHECK(mgl::overlayEngineBars(one, 1, 12, {{"b", 1, 12}}) == (Bars{{"b", 1, 12}}));
    EC_CHECK(mgl::overlayEngineBars({{"a", 1, 4}, {"b", 5, 8}}, 3, 6, {{"c", 3, 6}}) == (Bars{{"a", 1, 2}, {"c", 3, 6}, {"b", 7, 8}}));
    return 0;
}

int songsKeepTheirEngines() {
    const auto parsed = mgl::parseText(kPlan);
    for (const auto& d : parsed.diagnostics) std::printf("%s\n", mgl::formatDiagnostic(d).c_str());
    EC_CHECK(parsed.ok());
    mgl::Project p;
    p.plan = *parsed.document;
    const auto compiled = mgl::compile(p.plan, {});
    for (const auto& d : compiled.diagnostics) std::printf("%s\n", mgl::formatDiagnostic(d).c_str());
    EC_CHECK(compiled.ok());
    p.score = *compiled.composition;
    const StableId bassId = trackNamed(p.score, "BASS")->id;
    const auto bars = [&](const char* name) { return mgl::engineBars(p.plan, p.score, *trackNamed(p.score, name)); };
    const auto list = [&](const char* name) { return mgl::engineListJson(p.plan, p.score, *trackNamed(p.score, name)); };

    // From the plan: one engine gives no list, two give one.
    EC_CHECK(bars("BASS") == (Bars{{"bass_root_fifth", 1, 12}}) && !list("BASS"));
    EC_CHECK(bars("LEAD") == (Bars{{"contour_arch", 1, 4}, {"contour_wave", 5, 8}, {"contour_arch", 9, 12}}));
    const auto lead = list("LEAD");
    EC_CHECK(lead && lead->size() == 2);
    const Json first = lead->asArray()[0];
    EC_CHECK(first["engine"].asString() == "contour_arch" && first["bars"].size() == 2);
    EC_CHECK(first["bars"].asArray()[1]["from"].asInt() == 9 && first["bars"].asArray()[1]["to"].asInt() == 12);
    EC_CHECK(p.score.metadata.count(engineRecordKey(bassId)) == 0);

    // Bars 5 to 8 with another engine.
    const mgl::Project before = p;
    const auto changed = changeBars(p, "bass_walking", 5, 8);
    for (const auto& d : changed.diagnostics) std::printf("%s\n", mgl::formatDiagnostic(d).c_str());
    EC_CHECK(changed.ok);
    EC_CHECK(bars("BASS") == (Bars{{"bass_root_fifth", 1, 4}, {"bass_walking", 5, 8}, {"bass_root_fifth", 9, 12}}));
    EC_CHECK(list("BASS") && list("BASS")->size() == 2);
    EC_CHECK(p.score.metadata.at(engineRecordKey(bassId)) == "1-4=bass_root_fifth;5-8=bass_walking;9-12=bass_root_fifth");

    // Undo takes the record back; writing the whole part again leaves one engine and no record.
    mgl::Project undone = p;
    EC_CHECK(mgl::undoTransaction(undone, changed).ok && undone.score.metadata == before.score.metadata);
    EC_CHECK(changeBars(p, "bass_walking", 1, 12).ok);
    EC_CHECK(!list("BASS") && p.score.metadata.count(engineRecordKey(bassId)) == 0);

    // A record that cannot be read gives no list, and is left alone.
    for (const char* damaged : {"1-4", "4-1=a", "1-4=a;3-8=b", "x-4=a", "1-4=", "1-4=a;;"}) {
        p.score.metadata[engineRecordKey(bassId)] = damaged;
        const bool unread = !bars("BASS") && !list("BASS");
        if (!unread) std::printf("read although damaged: %s\n", damaged);
        EC_CHECK(unread);
    }
    p.score.metadata[engineRecordKey(bassId)] = "4-1=a";
    EC_CHECK(changeBars(p, "bass_root_fifth", 1, 4).ok && p.score.metadata.at(engineRecordKey(bassId)) == "4-1=a");
    return 0;
}

}  // namespace

MG_TEST_MAIN(engine_coverage_check) {
    if (listIsJoined() != 0 || songsKeepTheirEngines() != 0) return 1;
    std::printf("engine_coverage_check: OK\n");
    return 0;
}
