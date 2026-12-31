// MG-3677 occurrence sidecar on the committed synthetic chart tests/fixtures/chart/funk-002.mgchart. Qt-free, offline.
// Usage: occurrences_check CHART_DIR
//   sidecar  one row per note of the MIDI file, unique note-on, note-off, events and logical ids, the MIDI sha256, every
//            row traced with a source line, two runs byte-identical, an empty export has no rows.
//   lineage  a chart-write that removes, re-pitches, moves, shortens and adds CLAV notes: re-pitched, moved and shortened
//            notes keep their logical ids, the added note gets a new one, the removed note's id is gone, unchanged notes
//            keep theirs; byte-identical twice.
//   reuse    a planted trace that removes a note and adds the same note back: the added note gets a fresh id.
//   refuse   a trace naming a note the previous sidecar lacks (lineage_missing); two notes linked to one (duplicate).
//   join     the write trace joined with the two sidecars: changed notes have one logical id on both sides.
#include "mg_test_main.h"

#include <cstdio>
#include <map>
#include <set>
#include <string>

#include "midigenesis/core/project.h"
#include "midigenesis/midi/note_events.h"
#include "midigenesis/mgl/chart_writer.h"
#include "midigenesis/mgl/occurrences.h"

namespace {
using namespace mg;

int failures = 0;
void fail(const std::string& what) {
    std::printf("FAIL %s\n", what.c_str());
    ++failures;
}

Result<Json> sidecarOf(const std::string& source, const std::optional<chart::Lineage>& lineage = std::nullopt) {
    auto built = chart::compileChart(source, chart::Dialect::Funk);
    if (!built) return built.error();
    return chart::occurrenceSidecar(built.value(), source, chart::Dialect::Funk, lineage);
}

std::map<std::string, std::string> logicalByMidi(const Json& s) {
    std::map<std::string, std::string> m;
    for (const auto& r : s["rows"].asArray()) m[r["midi_id"].asString()] = r["logical_id"].asString();
    return m;
}

chart::Lineage lineageOf(const Json& previous, const Json& traceFile) {
    chart::Lineage l;
    l.previous = previous;
    l.previousText = previous.dump();
    l.traces = chart::tracesOf(traceFile).value();
    l.traceText = traceFile.dump();
    return l;
}

int run(const std::string& dir) {
    const auto source = readText(dir + "/funk-002.mgchart");
    if (!source) {
        fail("fixture unreadable");
        return 1;
    }
    // sidecar
    auto a = sidecarOf(source.value());
    if (!a) {
        fail("sidecar refused " + a.error().code + " " + a.error().message);
        return 1;
    }
    const Json& sa = a.value();
    {
        auto built = chart::compileChart(source.value(), chart::Dialect::Funk);
        auto events = midi::noteEvents(built->smf);
        if (sa["rows"].size() != events.value().size()) fail("sidecar: rows " + std::to_string(sa["rows"].size()));
        if (sa["midi_sha256"].asString() != sha256Hex(built->smf)) fail("sidecar: midi sha256");
        std::set<std::string> on, off, midi, logical;
        std::int64_t lastTrack = -1, lastIndex = -1;
        for (const auto& r : sa["rows"].asArray()) {
            if (!on.insert(r["note_on"].asString()).second) fail("sidecar: note_on twice");
            if (!r["note_off"].asString().empty() && !off.insert(r["note_off"].asString()).second) fail("sidecar: note_off twice");
            if (!midi.insert(r["midi_id"].asString()).second) fail("sidecar: midi id twice");
            if (!r["logical_id"].isString() || !logical.insert(r["logical_id"].asString()).second) fail("sidecar: logical id " + r.dump());
            if (!r["occurrence"].isString() || !r["source"].isObject() || r["source"]["first_line"].asInt() < 1) fail("sidecar: untraced row " + r.dump());
            const auto t = r["stream"]["track"].asInt(), i = r["stream"]["index"].asInt();
            if (t < lastTrack || (t == lastTrack && i != lastIndex + 1)) fail("sidecar: stream order " + r["stream"].dump());
            if (t != lastTrack) lastIndex = -1;
            lastTrack = t;
            lastIndex = i;
        }
        auto again = sidecarOf(source.value());
        if (!again || again.value().dump() != sa.dump()) fail("sidecar: not byte-identical");
        auto empty = built.value();
        empty.smf.clear();
        auto none = chart::occurrenceSidecar(empty, source.value(), chart::Dialect::Funk);
        if (!none || none.value()["rows"].size() != 0 || !none.value()["midi_sha256"].isNull()) fail("sidecar: empty export");
        std::printf("sidecar: %s\n", sa["counts"].dump().c_str());
    }

    // SC-003 on the other synthetic chart: each note of the export is in the sidecar once.
    if (const auto other = readText(dir + "/industrial-035.mgchart")) {
        const auto built = chart::compileChart(other.value(), chart::Dialect::Industrial);
        const auto sidecar = built ? chart::occurrenceSidecar(built.value(), other.value(), chart::Dialect::Industrial) : Result<Json>(built.error());
        if (!sidecar) fail("industrial sidecar refused " + sidecar.error().message);
        else {
            const auto notes = midi::noteEvents(built->smf);
            std::set<std::string> on;
            for (const auto& row : sidecar.value()["rows"].asArray()) on.insert(row["note_on"].asString());
            if (!notes || notes.value().empty() || on.size() != notes.value().size() || sidecar.value()["rows"].size() != notes.value().size())
                fail("industrial sidecar: rows " + std::to_string(sidecar.value()["rows"].size()));
        }
    } else {
        fail("fixture unreadable");
    }

    // lineage through a chart-write on CLAV section 2.
    Json query = JsonObject{{"source", source.value()}, {"dialect", "funk"}, {"lane", "CLAV"}, {"section", 2}, {"boundary_policy", "preserve"}};
    auto part = chart::extractChart(query);
    if (!part) {
        fail("extract " + part.error().message);
        return 1;
    }
    Json w = part.value()["request"];
    w["source"] = source.value();
    const auto& notes = w["notes"].asArray();
    JsonArray out;
    for (std::size_t i = 0; i < notes.size(); ++i) {
        Json x = notes[i];
        if (i == 1) continue;                                                  // removed
        if (i == 3) x["pitch"] = x["pitch"].asInt() + 2;                       // re-pitched
        if (i == 5) x["start"] = x["start"].asInt() + 1;                       // moved
        if (i == 6) x["duration"] = std::max<std::int64_t>(1, x["duration"].asInt() / 2);  // shortened
        out.push_back(x);
    }
    out.push_back(JsonObject{{"start", 7}, {"duration", 60}, {"pitch", 33}, {"velocity", 77}});  // added
    w["notes"] = Json(std::move(out));
    auto written = chart::writeChart(w);
    if (!written) {
        fail("write refused " + written.error().message);
        return 1;
    }
    const Json& result = written.value();
    const std::string edited = result["source"].asString();
    auto b = sidecarOf(edited, lineageOf(sa, result));
    if (!b) {
        fail("lineage refused " + b.error().code + " " + b.error().message);
        return 1;
    }
    const Json& sb = b.value();
    {
        const auto before = logicalByMidi(sa), after = logicalByMidi(sb);
        std::set<std::string> beforeIds;
        for (const auto& [m, l] : before) beforeIds.insert(l);
        int changed = 0, added = 0, removed = 0;
        for (const auto& o : result["edit_trace"]["occurrences"].asArray()) {
            const std::string kind = o["kind"].asString(), mb = o["ids"]["midi_before"].asString(), ma = o["ids"]["midi_after"].asString();
            if (kind == "changed") {
                ++changed;
                if (after.at(ma) != before.at(mb)) fail("lineage: changed note lost its id " + o.dump());
            } else if (kind == "added") {
                ++added;
                if (beforeIds.count(after.at(ma))) fail("lineage: added note reuses an id");
            } else if (kind == "removed") {
                ++removed;
                for (const auto& [m, l] : after)
                    if (l == before.at(mb)) fail("lineage: removed note's id reappears");
            }
        }
        if (changed != 3 || added != 1 || removed != 1) fail("lineage: trace counts " + result["edit_trace"]["counts"].dump());
        if (sb["counts"]["new"].asInt() != 1 || sb["counts"]["inherited"].asInt() + 1 != static_cast<std::int64_t>(sb["rows"].size()))
            fail("lineage: counts " + sb["counts"].dump());
        auto again = sidecarOf(edited, lineageOf(sa, result));
        if (!again || again.value().dump() != sb.dump()) fail("lineage: not byte-identical");
        std::printf("lineage: %s\n", sb["counts"].dump().c_str());
    }

    // reuse: remove a note and add the same note back in an unchanged chart.
    {
        const std::string x = sa["rows"].asArray()[0]["midi_id"].asString();
        Json trace = Json::parse(R"({"schema":"mg.edit.trace/1","lane":"X","section":1,"occurrences":[
            {"kind":"removed","ids":{"midi_before":"@"}},{"kind":"added","ids":{"midi_after":"@"}}]})").value();
        Json occ = trace["occurrences"];
        Json o0 = occ.asArray()[0], o1 = occ.asArray()[1];
        o0["ids"]["midi_before"] = x;
        o1["ids"]["midi_after"] = x;
        trace["occurrences"] = Json(JsonArray{o0, o1});
        auto c = sidecarOf(source.value(), lineageOf(sa, trace));
        if (!c) fail("reuse: refused " + c.error().message);
        else if (logicalByMidi(c.value()).at(x) == logicalByMidi(sa).at(x)) fail("reuse: the removed id came back");
        else std::printf("reuse: fresh id\n");
    }

    // refusals.
    {
        Json missing = Json::parse(R"({"schema":"mg.edit.trace/1","occurrences":[{"kind":"changed","ids":{"midi_before":"0000000000000000","midi_after":"0000000000000000"}}]})").value();
        auto r = sidecarOf(source.value(), lineageOf(sa, missing));
        if (r || r.error().code != "occurrences.lineage_missing") fail("refuse: missing note not refused");
        const auto& rows = sa["rows"].asArray();
        // Known before, unknown in the new export: refused for the after side.
        missing["occurrences"].mutArray()[0]["ids"]["midi_before"] = rows[0]["midi_id"];
        r = sidecarOf(source.value(), lineageOf(sa, missing));
        if (r || r.error().code != "occurrences.lineage_missing" || r.error().message.find("this export has no note") == std::string::npos)
            fail("refuse: a note missing from the new export not refused");
        Json twice = Json::parse(R"({"schema":"mg.edit.trace/1","occurrences":[]})").value();
        JsonArray occ;
        for (int k = 0; k < 2; ++k) {
            Json o = Json::parse(R"({"kind":"changed","ids":{}})").value();
            o["ids"]["midi_before"] = rows[static_cast<std::size_t>(k)]["midi_id"];
            o["ids"]["midi_after"] = rows[2]["midi_id"];
            occ.push_back(o);
        }
        twice["occurrences"] = Json(std::move(occ));
        auto d = sidecarOf(source.value(), lineageOf(sa, twice));
        if (d || d.error().code != "occurrences.lineage_duplicate") fail("refuse: two notes linked to one not refused");
        std::printf("refuse: missing and duplicate\n");
    }

    // join.
    {
        auto j = chart::joinTrace(chart::tracesOf(result).value(), result.dump(), sa, sa.dump(), sb, sb.dump());
        if (!j) fail("join: refused " + j.error().message);
        else {
            for (const auto& o : j.value()["occurrences"].asArray()) {
                const std::string kind = o["kind"].asString();
                if (kind == "changed" && o["logical_before"].dump() != o["logical_after"].dump()) fail("join: changed ids differ");
                if (kind == "added" && (!o["logical_before"].isNull() || !o["logical_after"].isString())) fail("join: added");
                if (kind == "removed" && (!o["logical_before"].isString() || !o["logical_after"].isNull())) fail("join: removed");
            }
            auto again = chart::joinTrace(chart::tracesOf(result).value(), result.dump(), sa, sa.dump(), sb, sb.dump());
            if (!again || again.value().dump() != j.value().dump()) fail("join: not byte-identical");
            auto bad = chart::joinTrace(chart::tracesOf(result).value(), result.dump(), sb, sb.dump(), sb, sb.dump());
            if (bad) fail("join: a sidecar without the before notes was accepted");
            std::printf("join: %zu occurrences\n", j.value()["occurrences"].size());
        }
    }
    if (failures) return 1;
    std::printf("occurrences_check: OK\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(occurrences_check, int argc, char** argv) {
    if (argc != 2) {
        std::printf("usage: occurrences_check CHART_DIR\n");
        return 2;
    }
    return run(argv[1]);
}
