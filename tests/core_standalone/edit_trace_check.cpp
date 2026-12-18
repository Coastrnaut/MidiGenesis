// MG-3649 mg.edit.trace/1 on planted edits of the committed synthetic chart tests/fixtures/chart/funk-002.mgchart.
// Qt-free, offline. Usage: edit_trace_check CHART_DIR
//   write    chart-write on CLAV section 2 removes one note, adds one, repitches one and moves one by a tick: each is
//            traced with its kind (removed, added, changed pitch, changed onset) under the `write` directive.
//   morph    chart-morph with two explicit changes: two `changed` occurrences, one directive each, in request order.
//   planted  editTrace in index mode with a planted revert and a planted trim: `reverted` (attempted pitch, reason
//            locked_overlap, not counted as changed) and `trimmed` (same_pitch_trim).
//   ids      every listed id resolves: scope_index in the extraction, midi ids in the events of the bytes, trace keys set.
//   bytes    every trace repeats byte-identically.
#include "mg_test_main.h"

#include <cstdio>
#include <set>
#include <string>

#include "midigenesis/core/project.h"
#include "midigenesis/midi/note_events.h"
#include "midigenesis/mgl/chart_writer.h"
#include "midigenesis/mgl/edit_trace.h"

namespace {
using namespace mg;

int failures = 0;
void fail(const std::string& what) {
    std::printf("FAIL %s\n", what.c_str());
    ++failures;
}

int count(const Json& trace, const std::string& kind) { return static_cast<int>(trace["counts"][kind].asInt()); }

const Json* find(const Json& trace, const std::string& kind, const std::string& field = "") {
    for (const auto& o : trace["occurrences"].asArray()) {
        if (o["kind"].asString() != kind) continue;
        if (field.empty()) return &o;
        for (const auto& f : o["changed_fields"].asArray())
            if (f.asString() == field) return &o;
    }
    return nullptr;
}

std::set<std::string> midiIds(const std::string& source) {
    std::set<std::string> ids;
    auto built = chart::compileChart(source, chart::Dialect::Funk);
    if (!built) return ids;
    auto events = midi::noteEvents(built->smf);
    if (events)
        for (const auto& e : events.value()) ids.insert(e.id);
    return ids;
}

void checkIds(const std::string& tag, const Json& trace, const std::string& before, const std::string& after, std::size_t scopeSize) {
    const auto b = midiIds(before), a = midiIds(after);
    for (const auto& o : trace["occurrences"].asArray()) {
        const auto& ids = o["ids"];
        if (ids["scope_index"].isInt() && (ids["scope_index"].asInt() < 1 || static_cast<std::size_t>(ids["scope_index"].asInt()) > scopeSize))
            fail(tag + ": scope_index out of range");
        if (ids["midi_before"].isString() && !b.contains(ids["midi_before"].asString())) fail(tag + ": midi_before unresolved " + ids["midi_before"].asString());
        if (ids["midi_after"].isString() && !a.contains(ids["midi_after"].asString())) fail(tag + ": midi_after unresolved " + ids["midi_after"].asString());
        if (!ids["trace_key"].isString()) fail(tag + ": no trace key");
        if (!o["occurrence_id"].isString()) fail(tag + ": no occurrence id");
    }
}

int run(const std::string& dir) {
    const auto source = readText(dir + "/funk-002.mgchart");
    if (!source) {
        fail("fixture unreadable");
        return 1;
    }
    Json query = JsonObject{{"source", source.value()}, {"dialect", "funk"}, {"lane", "CLAV"}, {"section", 2}, {"boundary_policy", "preserve"}};
    auto part = chart::extractChart(query);
    if (!part) {
        fail("extract " + part.error().message);
        return 1;
    }
    const Json base = part.value()["request"];
    const auto& notes = base["notes"].asArray();
    if (notes.size() < 8) {
        fail("fixture lane too small");
        return 1;
    }
    const std::size_t n = notes.size();

    // write: remove note 2, repitch note 4 by +2, move note 6 by 1 tick, add one note at the section start + 7 ticks.
    {
        Json w = base;
        w["source"] = source.value();
        JsonArray out;
        for (std::size_t i = 0; i < n; ++i) {
            Json x = notes[i];
            if (i == 1) continue;
            if (i == 3) x["pitch"] = x["pitch"].asInt() + 2;
            if (i == 5) x["start"] = x["start"].asInt() + 1;
            out.push_back(x);
        }
        out.push_back(JsonObject{{"start", 7}, {"duration", 60}, {"pitch", 33}, {"velocity", 77}});
        w["notes"] = Json(std::move(out));
        auto r = chart::writeChart(w);
        if (!r) fail("write: refused " + r.error().code + " " + r.error().message);
        else {
            const auto& t = r.value()["edit_trace"];
            if (t["schema"].asString() != "mg.edit.trace/1") fail("write: no trace");
            if (t["directives"].asArray()[0]["op"].asString() != "write") fail("write: directive op");
            // MG-3676: an event-paired trace names mg.match/1 edit-2tick version 1; MG-3677 names the id scheme.
            if (t["matcher"]["schema"].asString() != "mg.match/1" || t["matcher"]["mode"].asString() != "edit-2tick" ||
                t["matcher"]["version"].asInt() != 1 || t["matcher"]["tolerance_ticks"].asInt() != 2 ||
                t["id_scheme"]["schema"].asString() != "mg.occurrence.id/1")
                fail("write: markers " + t["matcher"].dump() + t["id_scheme"].dump());
            if (count(t, "removed") != 1 || count(t, "added") != 1 || count(t, "changed") != 2)
                fail("write: counts " + t["counts"].dump());
            if (!find(t, "changed", "pitch") || !find(t, "changed", "onset")) fail("write: repitch or move not traced");
            if (count(t, "unchanged") != static_cast<int>(n) - 3) fail("write: unchanged " + t["counts"].dump());
            checkIds("write", t, source.value(), r.value()["source"].asString(), n);
            auto again = chart::writeChart(w);
            if (!again || again.value()["edit_trace"].dump() != t.dump()) fail("write: trace not byte-identical");
            std::printf("write: %s\n", t["counts"].dump().c_str());
        }
    }
    // morph: two explicit changes.
    std::string morphed;
    {
        Json m = base;
        m["source"] = source.value();
        m["morph"] = JsonObject{{"changes", Json::parse(R"([{"index":3,"pitch":40},{"index":1,"velocity":31}])").value()}};
        auto r = chart::morphChart(m);
        if (!r) fail("morph: refused " + r.error().code + " " + r.error().message);
        else {
            const auto& t = r.value()["edit_trace"];
            morphed = r.value()["source"].asString();
            if (t["directives"].size() != 2) fail("morph: directives " + t["directives"].dump());
            if (t["matcher"]["schema"].asString() != "mg.edit.pair/1" || t["matcher"]["mode"].asString() != "index")
                fail("morph: matcher " + t["matcher"].dump());
            if (count(t, "changed") != 2) fail("morph: counts " + t["counts"].dump());
            const Json* p = find(t, "changed", "pitch");
            const Json* v = find(t, "changed", "velocity");
            if (!p || (*p)["directive"].asInt() != 0 || (*p)["ids"]["scope_index"].asInt() != 3) fail("morph: repitch directive");
            if (!v || (*v)["directive"].asInt() != 1 || (*v)["ids"]["scope_index"].asInt() != 1) fail("morph: velocity directive");
            checkIds("morph", t, source.value(), morphed, n);
            auto again = chart::morphChart(m);
            if (!again || again.value()["edit_trace"].dump() != t.dump()) fail("morph: trace not byte-identical");
            std::printf("morph: %s\n", t["counts"].dump().c_str());
        }
    }
    // planted revert and trim: the morph result's note 1 velocity change reported as a trim; note 5 reverted.
    if (!morphed.empty()) {
        chart::TraceRequest q;
        q.dialect = chart::Dialect::Funk;
        q.lane = "CLAV";
        q.section = 2;
        q.before = source.value();
        q.after = morphed;
        q.scopeSha256 = base["scope_sha256"].asString();
        q.indexed = true;
        q.directives = Json::parse(R"([{"op":"vl_register_aware","request_index":0}])").value();
        for (std::size_t i = 0; i < n; ++i) {
            const auto& x = notes[i];
            std::array<int, 4> row{static_cast<int>(x["start"].asInt()), static_cast<int>(x["duration"].asInt()),
                                   static_cast<int>(x["pitch"].asInt()), static_cast<int>(x["velocity"].asInt())};
            if (i == 0) row[3] = 31;
            if (i == 2) row[2] = 40;
            q.afterOf.push_back(row);
        }
        q.trimmed[1] = JsonObject{{"index", 1}, {"duration_before", 1}, {"duration_after", 1}};
        q.reverted[5] = JsonObject{{"index", 5}, {"from", notes[4]["pitch"]}, {"to", notes[4]["pitch"].asInt() + 1}, {"reason", "locked_overlap"}};
        auto t = chart::editTrace(q);
        if (!t) fail("planted: " + t.error().message);
        else {
            const Json* rv = find(t.value(), "reverted");
            const Json* tr = find(t.value(), "trimmed");
            if (!rv || (*rv)["reason"].asString() != "locked_overlap" || (*rv)["after"]["pitch"].asInt() != notes[4]["pitch"].asInt() + 1)
                fail("planted: revert " + t.value().dump());
            if (!tr || (*tr)["reason"].asString() != "same_pitch_trim") fail("planted: trim");
            if (count(t.value(), "reverted") != 1 || count(t.value(), "trimmed") != 1 || count(t.value(), "changed") != 1)
                fail("planted: counts " + t.value()["counts"].dump());
            auto again = chart::editTrace(q);
            if (!again || again.value().dump() != t.value().dump()) fail("planted: not byte-identical");
            std::printf("planted: %s\n", t.value()["counts"].dump().c_str());
        }
    }
    if (!failures) std::printf("edit_trace_check: OK\n");
    return failures ? 1 : 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(edit_trace_check, int argc, char** argv) {
    if (argc != 2) {
        std::printf("usage: edit_trace_check CHART_DIR\n");
        return 2;
    }
    return run(argv[1]);
}
