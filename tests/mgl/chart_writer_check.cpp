#include "mg_test_main.h"
#include "midigenesis/generators/performance_edit.h"
#include <iostream>
#include "midigenesis/core/project.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/chart_writer.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/workspace/chart_project.h"
#include <cstdio>
#include <tuple>

#define CHECK_WRITE(x) do { if (!(x)) { std::fprintf(stderr, "chart writer failed at %d: %s\n", __LINE__, #x); return 1; } } while (false)

MG_TEST_MAIN_ARGS(chart_writer_check, int argc, char** argv) {
    using namespace mg;
    using namespace mg::chart;
    CHECK_WRITE(argc == 2);
    const auto tools = mcp::builtinRegistry();
    const auto* tool = tools.find("chart.write");
    CHECK_WRITE(tool && tool->sideEffect == mcp::SideEffect::ReadOnly);
    for (const auto dialect : {Dialect::Funk, Dialect::Industrial}) {
        const auto path = std::string(argv[1]) + (dialect == Dialect::Funk ? "/funk-002.mgchart" : "/industrial-035.mgchart");
        const auto source = readText(path);
        CHECK_WRITE(source);
        auto fixture = compileChart(source.value(), dialect);
        CHECK_WRITE(fixture);
        const auto score = toComposition(fixture->song, fixture->doc);
        // Copy one existing attack, including its actual timing, without invoking an engine.
        const auto& drums = score.tracks.front().notes;
        CHECK_WRITE(!drums.empty());
        const auto& first = drums.front();
        Json event = JsonObject{{"start",first.start},{"duration",first.duration},{"pitch",first.pitch},
                                {"velocity",first.velocity},{"end",first.end()}};
        Json req = JsonObject{{"dialect",dialectName(dialect)},{"lane","KICK"},{"bars",200},{"notes",JsonArray{event}}};
        auto created = writeChart(req);
        if (!created) std::fprintf(stderr, "%s\n", created.error().message.c_str());
        CHECK_WRITE(created);
        mcp::ToolContext ctx;
        const auto reply = tools.call("chart.write", req, ctx);
        CHECK_WRITE(reply && !reply->isError && reply->structured.dump() == created->dump());
        if (dialect == Dialect::Funk) {
            Json query = JsonObject{{"source",source.value()},{"dialect","funk"},{"lane","BASS"},{"section",3}};
            auto denied = extractChart(query);
            CHECK_WRITE(!denied && denied.error().code == "chart.extract.straddle");
            query["boundary_policy"] = "preserve";
            auto part = tools.call("chart.extract", query, ctx);
            CHECK_WRITE(part && !part->isError);
            auto request = part->structured["request"];
            const auto locked = request["locked_notes"];
            CHECK_WRITE(locked.size() == 2 && locked.asArray().front()["start"].asInt() < part->structured["begin_tick"].asInt());
            CHECK_WRITE(locked.asArray().back()["start"].asInt() + locked.asArray().back()["duration"].asInt() >
                        part->structured["end_tick"].asInt());
            request["source"] = source.value();
            auto same = tools.call("chart.write", request, ctx);
            CHECK_WRITE(same && !same->isError && same->structured["midi_tracks"].asInt() == 28);
            auto identical = compileChart(same->structured["source"].asString(), dialect);
            CHECK_WRITE(identical && identical->smf == fixture->smf);
            auto invalid = request;
            invalid["locked_notes"] = JsonArray{};
            CHECK_WRITE(!writeChart(invalid));
            invalid.mutObject().erase("scope_sha256");
            CHECK_WRITE(!writeChart(invalid));
            for (const auto& [op, value, pitch] : std::vector<std::tuple<std::string, Json, int>>{
                     {"transpose",-12,21}, {"transpose_degrees",1,35}, {"pitch_range",JsonArray{60,71},69}}) {
                auto shift = request;
                shift[op] = value;
                shift["note_indices"] = JsonArray{1};
                auto shifted = tools.call("chart.write", shift, ctx);
                CHECK_WRITE(shifted && !shifted->isError);
                const auto& delta = shifted->structured;
                CHECK_WRITE(delta["removed"].size() == 1 && delta["added"].size() == 1);
                auto expectedNote = request["notes"].asArray().front();
                CHECK_WRITE(delta["removed"].asArray().front().dump() == expectedNote.dump());
                expectedNote["pitch"] = pitch;
                CHECK_WRITE(delta["added"].asArray().front().dump() == expectedNote.dump());
                auto readback = query;
                readback["source"] = delta["source"];
                auto checkLocks = extractChart(readback);
                CHECK_WRITE(checkLocks && checkLocks.value()["request"]["locked_notes"].dump() == locked.dump());
            }
            auto catalogue = tools.call("chart.morph", JsonObject{{"catalog",true}}, ctx);
            CHECK_WRITE(catalogue && !catalogue->isError);
            int compatible = 0;
            for (const auto& entry : catalogue->structured["catalog"].asArray()) {
                if (!entry["enabled"].asBool() || !entry["accepts_shape_notes"].asBool()) continue;
                ++compatible;
                auto transform = request;
                transform["morph"] = JsonObject{{"strategy",entry["id"]},{"seed",7}};
                const auto id = entry["id"].asString();
                const bool drumsOnly = gen::percussionEditor(id);
                if (!id.starts_with("ex_") && !id.starts_with("gv_"))
                    transform["morph"]["indices"] = JsonArray{id == "motif_metric_displacement" ? 2 : 1};
                // Each request gets the same per-call deadline as the stdio server.
                mcp::ToolContext requestContext;
                auto answer = tools.call("chart.morph", transform, requestContext);
                if (drumsOnly) {
                    auto refused = morphChart(transform);
                    CHECK_WRITE(answer && answer->isError && !refused && refused.error().code == "chart.morph.role");
                    continue;
                }
                if (!answer || answer->isError) std::cerr << "editor " << id << " failed\n";
                CHECK_WRITE(answer && !answer->isError && answer->structured["midi_tracks"].asInt() == 28);
                auto againMorph = morphChartEdit(transform);  // MG-4141 FR-001, FR-004: the edit path, as the tool
                CHECK_WRITE(againMorph && answer->structured.dump() == againMorph.value().dump());
            }
            CHECK_WRITE(compatible >= 122);
            auto duplicate = request;
            auto& repeated = duplicate["notes"].mutArray();
            const auto duplicatedEvent = repeated.front();
            repeated.push_back(duplicatedEvent);
            const auto collision = writeChart(duplicate);
            CHECK_WRITE(!collision && collision.error().code == "chart.write.overlap");
            auto ghost = request;
            ghost["morph"] = JsonObject{{"strategy","gv_ghost_variation"},{"seed",7}};
            auto existingGhost=morphChart(ghost);
            CHECK_WRITE(existingGhost && existingGhost.value()["note_count"].asInt()==static_cast<int>(ghost["notes"].size()));
            auto manual = request;
            manual["morph"] = JsonObject{{"changes",JsonArray{JsonObject{{"index",1},{"start",1},{"duration",106},
                                                                         {"pitch",33},{"velocity",110}}}}};
            auto manualResult = morphChart(manual);
            CHECK_WRITE(manualResult && manualResult.value()["added"].size() == 1);
            manual["morph"]["changes"].mutArray().front()["duration"] = 999999;
            CHECK_WRITE(!morphChart(manual));
            manual["morph"] = JsonObject{{"strategy","cnf_fugal_exposition"},{"seed",7}};
            CHECK_WRITE(!morphChart(manual));
            manual["morph"] = JsonObject{{"strategy","ex_accent_shaping"},{"seed",7},{"indices",JsonArray{1,1}}};
            CHECK_WRITE(!morphChart(manual));
            manual["morph"]["indices"] = JsonArray{1};
            manual["locked_notes"] = JsonArray{};
            CHECK_WRITE(!morphChart(manual));
            auto badShift = request;
            badShift["transpose"] = -48;
            CHECK_WRITE(!writeChart(badShift));
            badShift["transpose"] = 12;
            badShift["note_indices"] = JsonArray{1,1};
            CHECK_WRITE(!writeChart(badShift));
            badShift["note_indices"] = JsonArray{1};
            badShift["transpose_degrees"] = 1;
            CHECK_WRITE(!writeChart(badShift));
            badShift.mutObject().erase("transpose_degrees");
            badShift["notes"].mutArray().front()["pitch"] = 60;
            CHECK_WRITE(!writeChart(badShift));
            auto& attack = request["notes"].mutArray().front();
            attack["velocity"] = attack["velocity"].asInt() == 90 ? 91 : 90;
            auto changed = writeChart(request);
            CHECK_WRITE(changed && changed.value()["added"].size() == 1 && changed.value()["removed"].size() == 1);
            query["source"] = changed.value()["source"];
            auto again = extractChart(query);
            CHECK_WRITE(again && again.value()["request"]["locked_notes"].dump() == locked.dump());
            CHECK_WRITE(again.value()["request"]["notes"].dump() == request["notes"].dump());
            request["source"] = query["source"];
            CHECK_WRITE(!writeChart(request));
        }
        const auto text = created.value()["source"].asString();
        auto built = compileChart(text, dialect);
        CHECK_WRITE(built);
        auto file = midi::readSmf(built->smf);
        CHECK_WRITE(file && file->tracks.size() == score.tracks.size() + 1);
        const auto roundTrip = toComposition(built->song, built->doc);
        const auto& saved = roundTrip.tracks.front().notes;
        CHECK_WRITE(saved.size() == 1 && saved[0].velocity == first.velocity && saved[0].pitch == first.pitch &&
                    saved[0].start == first.start && saved[0].duration == first.duration);
        // On an actual legacy chart, deleting the single proposal line recovers every original byte.
        auto legacy = req;
        legacy.mutObject().erase("bars");
        legacy["source"] = source.value();
        legacy["source_sha256"] = sha256Hex(source.value());
        JsonArray introNotes;
        int bar = 0;
        const auto& sections = fixture->doc.sections;
        for (std::size_t si = 0; si < sections.size() && introNotes.empty(); ++si) {
            const auto start = score.timeMap.barToTick(bar);
            bar += sections[si].bars;
            const auto finish = score.timeMap.barToTick(bar);
            for (const auto& n : drums) {
                if (n.start >= start && n.end() <= finish)
                    introNotes.emplace_back(JsonObject{{"start",n.start-start},{"duration",n.duration},{"pitch",n.pitch},{"velocity",n.velocity}});
            }
            legacy["section"] = static_cast<int>(si + 1);
        }
        CHECK_WRITE(!introNotes.empty());
        legacy["notes"] = std::move(introNotes);
        const auto edit = writeChart(legacy);
        if (!edit) std::fprintf(stderr, "%s\n", edit.error().message.c_str());
        CHECK_WRITE(edit);
        Json extraction = JsonObject{{"source",source.value()},{"section",legacy["section"]},
                                     {"track",score.tracks.front().name},{"dialect",dialectName(dialect)}};
        const auto read = extractChart(extraction);
        CHECK_WRITE(read && read.value()["track"].asString() == score.tracks.front().name);
        mcp::ToolContext extractContext;
        auto extracted = tools.call("chart.extract", extraction, extractContext);
        CHECK_WRITE(extracted && !extracted->isError && extracted->structured.dump() == read.value().dump());
        auto byId = extraction;
        byId["track"] = "id:" + std::to_string(score.tracks.front().id);
        mcp::ToolContext idContext;
        auto resolved = tools.call("chart.extract", byId, idContext);
        CHECK_WRITE(resolved && !resolved->isError && resolved->structured.dump() == read.value().dump());
        byId["track"] = "id:0";
        CHECK_WRITE(!extractChart(byId));
        auto round = read.value()["request"];
        round["source"] = source.value();
        const auto same = writeChart(round);
        CHECK_WRITE(same && same.value()["source"].asString() == edit.value()["source"].asString());
        const auto identical = compileChart(same.value()["source"].asString(), dialect);
        CHECK_WRITE(identical && identical->smf == fixture->smf);
        CHECK_WRITE(same.value()["removed"].size() == 0 && same.value()["added"].size() == 0);
        CHECK_WRITE(read.value()["context"]["tempos"].size() && read.value()["context"]["metres"].size());
        auto handEdit = round;
        auto& note = handEdit["notes"].mutArray().front();
        CHECK_WRITE(note.size() == 4);
        const auto velocity = note["velocity"].asInt();
        note["velocity"] = velocity == 127 ? 126 : velocity + 1;
        auto revised = writeChart(handEdit);
        CHECK_WRITE(revised && revised.value()["removed"].size() == 1 && revised.value()["added"].size() == 1);
        CHECK_WRITE(revised.value()["removed"].asArray().front()["velocity"].asInt() == velocity);
        note["duration"] = read.value()["end_tick"].asInt() + 1;
        CHECK_WRITE(!writeChart(handEdit));
        round["lane"] = "SNARE";
        CHECK_WRITE(!writeChart(round));
        extraction["lane"] = "KICK";
        CHECK_WRITE(!extractChart(extraction));
        const auto& proposedSource = edit.value()["source"].asString();
        const auto workspace = ws::chartproj::chartEnvelope(proposedSource, dialect, "offline fixture");
        CHECK_WRITE(workspace && ws::chartproj::chartSourceOf(workspace->score).value() == proposedSource);
        CHECK_WRITE(workspace->score.tracks.size() == score.tracks.size());
        auto restored = edit.value()["source"].asString();
        const auto at = restored.find("TAKE KICK ");
        CHECK_WRITE(at != std::string::npos);
        restored.erase(at, restored.find('\n', at) + 1 - at);
        CHECK_WRITE(restored == source.value());
        // Replacing a lane twice must update the same line and preserve the other section byte-for-byte.
        const std::string tail = "SECTION \"Again\" bars=200\r\n# retained\r\nEND OF SONG\r\n";
        std::string base = "SECTION \"First\" bars=200\r\n" + tail;
        req.mutObject().erase("bars");
        req["source"] = base;
        req["section"] = 2;
        req["source_sha256"] = sha256Hex(base);
        auto result = writeChart(req);
        CHECK_WRITE(result && result.value()["line"].asInt() == 3);
        auto proposed = result.value()["source"].asString();
        auto slice = extractChart(JsonObject{{"source",proposed},{"dialect",dialectName(dialect)},{"lane","KICK"},{"section",2}});
        CHECK_WRITE(slice && slice.value()["begin_tick"].asInt() == 200 * 1920 && slice.value()["has_take"].asBool());
        CHECK_WRITE(slice.value()["request"]["notes"].asArray()[0]["start"].asInt() == first.start);
        CHECK_WRITE(proposed.starts_with("SECTION \"First\" bars=200\r\nSECTION \"Again\" bars=200\r\n"));
        CHECK_WRITE(proposed.ends_with("\r\n# retained\r\nEND OF SONG\r\n"));
        req["source"] = proposed;
        CHECK_WRITE(!writeChart(req));
        req["source_sha256"] = sha256Hex(proposed);
        auto repeated = writeChart(req);
        CHECK_WRITE(repeated && repeated.value()["source"].asString() == proposed && repeated.value()["replaced"].asInt() == 1);
        req["section"] = 3;
        CHECK_WRITE(!writeChart(req));
        req["section"] = 2;
        req["notes"] = JsonArray{event, event};
        CHECK_WRITE(!writeChart(req));
        event["duration"] = 0;
        req["notes"] = JsonArray{event};
        CHECK_WRITE(!writeChart(req));
    }
    return 0;
}
