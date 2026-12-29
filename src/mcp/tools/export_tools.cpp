// MG-195 audio and export tools (see music_tools.h and specs/195-mg-195-audio-and-export-tools/contracts/export-tools.md).
// Exports are returned as bounded content (base64 or text) in the tool result; no tool accepts a destination or writes a file.
// Rendering uses only the original oscillator synthesizer (no samples, SoundFonts or external players). Every export tool needs
// the export permission the user grants when launching the server (ToolContext::exportAllowed); otherwise it refuses with
// mcp.export.not_confirmed and nothing is rendered.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/export/audio.h"
#include "midigenesis/export/export_planned.h"
#include "midigenesis/export/lane_export.h"
#include "midigenesis/export/package.h"
#include "midigenesis/mcp/music_tools.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/midi/smf.h"
#include "tool_support.h"

namespace mg::mcp {

std::string base64Encode(const std::vector<std::uint8_t>& bytes) {
    static const char* k = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    out.reserve((bytes.size() + 2) / 3 * 4);
    std::size_t i = 0;
    for (; i + 2 < bytes.size(); i += 3) {
        const std::uint32_t v = (std::uint32_t(bytes[i]) << 16) | (std::uint32_t(bytes[i + 1]) << 8) | bytes[i + 2];
        out += k[(v >> 18) & 63];
        out += k[(v >> 12) & 63];
        out += k[(v >> 6) & 63];
        out += k[v & 63];
    }
    if (i + 1 == bytes.size()) {
        const std::uint32_t v = std::uint32_t(bytes[i]) << 16;
        out += k[(v >> 18) & 63];
        out += k[(v >> 12) & 63];
        out += "==";
    } else if (i + 2 == bytes.size()) {
        const std::uint32_t v = (std::uint32_t(bytes[i]) << 16) | (std::uint32_t(bytes[i + 1]) << 8);
        out += k[(v >> 18) & 63];
        out += k[(v >> 12) & 63];
        out += k[(v >> 6) & 63];
        out += '=';
    }
    return out;
}

namespace {

using namespace support;

ToolOutcome notConfirmed() {
    return fail("mcp.export.not_confirmed",
                "export is off for this server; the user enables it when starting the server (midigenesis_mcp --grant export.render). "
                "Nothing was rendered.");
}

// MG-4292: each muted part written into the returned file, or nothing when no part is muted (no option hint: these
// tools have no exclude_muted).
void addMutedParts(Json& r, const Composition& c, const std::string& where) {
    JsonArray m;
    for (const auto& line : exporter::mutedPartLines(c, false, false, where)) m.emplace_back(line);
    if (!m.empty()) r["muted_parts"] = Json(std::move(m));
}

Json provenance(const Target& t) {
    Json p = Json::object();
    p["revision"] = Json(t.revision);
    p["source"] = Json(t.candidate ? "candidate" : "project");
    p["written_to_disk"] = Json(false);
    return p;
}

std::int64_t noteCount(const Composition& c) {
    std::int64_t n = 0;
    for (const auto& t : c.tracks) n += static_cast<std::int64_t>(t.notes.size());
    return n;
}

ToolOutcome exportMidi(const Json& args, ToolContext& ctx) {
    if (!ctx.exportAllowed) return notConfirmed();
    auto t = resolveTarget(args, ctx);
    if (!t.ok()) return fail(t.error());
    const Composition& c = t.value().project->score;
    // MG-3591: the channel plan places every lane (export/export_planned.h); a song that fits its document channels is
    // returned byte-identically to before. With more than one port each port's file is returned in `files`.
    exporter::PlannedExportOptions po;
    po.ports = static_cast<int>(args["ports"].asInt(1));
    if (args.contains("keep_source_routes")) po.keepSourceRoutes = args["keep_source_routes"].asBool();
    const auto planned = exporter::exportMidiPlanned(c, exporter::safeFileName(c.title.empty() ? std::string("song") : c.title) + ".mid", po);
    if (!planned.ok()) return fail(planned.error());
    std::size_t total = 0;
    for (const auto& f : planned.value().files) total += f.bytes.size();
    if (total > kMaxExportBytes)
        return fail("mcp.export.too_large", "the Standard MIDI File exceeds " + std::to_string(kMaxExportBytes) + " bytes; export it from the studio");
    const auto& first = planned.value().files.front();
    const auto& bytes = first.bytes;
    const midi::SmfExportReport& midiReport = first.midiReport;  // MG-830: returned as export_report (the lines every CLI MIDI path prints)
    Json files = Json::array();
    for (const auto& f : planned.value().files) {
        Json x = Json::object();
        x["name"] = Json(f.name);
        x["port"] = Json(f.port + 1);
        x["bytes"] = Json(static_cast<std::int64_t>(f.bytes.size()));
        x["sha256"] = Json(f.sha256);
        x["base64"] = Json(base64Encode(f.bytes));
        x["tracks"] = Json(static_cast<std::int64_t>(f.song.tracks.size()));
        files.push(std::move(x));
    }
    Json r = Json::object();
    r["format"] = Json("smf");
    r["mime_type"] = Json("audio/midi");
    r["bytes"] = Json(static_cast<std::int64_t>(bytes.size()));
    r["sha256"] = Json(sha256Hex(bytes));
    r["base64"] = Json(base64Encode(bytes));
    r["tracks"] = Json(static_cast<std::int64_t>(c.tracks.size()));
    r["notes"] = Json(noteCount(c));
    r["ppq"] = Json(static_cast<std::int64_t>(c.timeMap.ppq()));
    r["export_report"] = exporter::midiExportReportJson(midiReport);
    r["channel_plan"] = exporter::plannedExportReportJson(planned.value());
    r["files"] = std::move(files);
    addMutedParts(r, c, "the MIDI files");
    r["provenance"] = provenance(t.value());
    return ok(std::move(r));
}

// MG-3540: the same export as `midigenesis lanes export --out`, returned as content.
ToolOutcome exportLanes(const Json& args, ToolContext& ctx) {
    if (!ctx.exportAllowed) return notConfirmed();
    auto t = resolveTarget(args, ctx);
    if (!t.ok()) return fail(t.error());
    const std::string layoutText = args["layout"].asString();
    const auto layout = layoutText.find('{') == std::string::npos ? exporter::shippedLayout(layoutText) : exporter::parseLayout(layoutText);
    if (!layout.ok()) return fail(layout.error());
    exporter::LaneOptions options;
    options.keepEmpty = args["keep_empty"].asBool(false);
    options.keepSounds = args["keep_sounds"].asBool(false);
    options.excludeMuted = args["exclude_muted"].asBool(false);
    if (args["assign"].isArray()) {
        const Composition& song = t.value().project->score;
        for (const auto& a : args["assign"].asArray()) {
            // MG-3591 (FR-006): "id:<n>" names one part by its stable id, passed on as its index so that no part's name
            // (a part named "3", say) can take it; lane.unknown when no part holds it. A name keeps its meaning here:
            // every part with that name goes to the lane (MG-3540).
            exporter::LaneAssignment item{a["part"].asString(), static_cast<int>(a["lane"].asInt()), std::nullopt};
            if (item.part.rfind("id:", 0) == 0) {
                const auto lane = resolveLaneRef(song, item.part);
                if (!lane.ok()) return fail(lane.error());
                item.index = lane.value();
            }
            options.assign.push_back(std::move(item));
        }
    }
    const auto lanes = exporter::buildLaneSong(t.value().project->score, layout.value(), options);
    if (!lanes.ok()) return fail(lanes.error());
    const auto built = exporter::buildProductionSmf(lanes.value().song, exporter::laneProductionOptions(lanes.value()));
    if (!built.ok()) return fail(built.error());
    const auto bytes = midi::writeSmf(built.value().song);
    if (bytes.size() > kMaxExportBytes)
        return fail("mcp.export.too_large", "the Standard MIDI File exceeds " + std::to_string(kMaxExportBytes) + " bytes; export it with the command line");
    Json r = Json::object();
    r["format"] = Json("smf");
    r["mime_type"] = Json("audio/midi");
    r["bytes"] = Json(static_cast<std::int64_t>(bytes.size()));
    r["sha256"] = Json(sha256Hex(bytes));
    r["base64"] = Json(base64Encode(bytes));
    r["tracks"] = Json(static_cast<std::int64_t>(lanes.value().song.tracks.size()));
    r["notes"] = Json(lanes.value().notesOut);
    r["lane_report"] = exporter::laneReportJson(lanes.value());
    r["export_report"] = exporter::midiExportReportJson(built.value().midiReport);
    r["provenance"] = provenance(t.value());
    return ok(std::move(r));
}

ToolOutcome exportMusicXml(const Json& args, ToolContext& ctx) {
    if (!ctx.exportAllowed) return notConfirmed();
    auto t = resolveTarget(args, ctx);
    if (!t.ok()) return fail(t.error());
    auto x = exporter::toMusicXml(t.value().project->score);
    if (!x.ok()) return fail(x.error());
    const auto& rep = x.value();
    if (rep.xml.size() > kMaxExportBytes)
        return fail("mcp.export.too_large", "the MusicXML document exceeds " + std::to_string(kMaxExportBytes) + " bytes; export it from the studio");
    Json r = Json::object();
    r["format"] = Json("musicxml");
    r["version"] = Json("4.0");
    r["mime_type"] = Json("application/vnd.recordare.musicxml+xml");
    r["bytes"] = Json(static_cast<std::int64_t>(rep.xml.size()));
    r["sha256"] = Json(sha256Hex(rep.xml));
    r["xml"] = Json(rep.xml);
    r["parts"] = Json(static_cast<std::int64_t>(rep.parts));
    r["measures"] = Json(static_cast<std::int64_t>(rep.measures));
    JsonArray un;
    for (const auto& u : rep.unsupported) un.emplace_back(clip(u, 256));
    r["unsupported"] = Json(std::move(un));
    JsonArray st;
    for (const auto& s : exporter::checkMusicXmlStructure(rep.xml)) st.emplace_back(clip(s, 256));
    r["structure_issues"] = Json(std::move(st));
    JsonArray mistakes;  // MG-1529: named only when there are any
    const auto notation = exporter::scoreNotation(rep.xml);
    for (std::size_t i = 0; i < notation.size() && i < 100; ++i) mistakes.emplace_back(clip(notation[i].text(), 256));
    if (notation.size() > 100) mistakes.emplace_back(std::to_string(notation.size() - 100) + " more");
    if (!mistakes.empty()) r["notation"] = Json(std::move(mistakes));
    addMutedParts(r, t.value().project->score, "the score");
    r["provenance"] = provenance(t.value());
    return ok(std::move(r));
}

// Notes that start before `seconds`, shortened to end by then (tempo map respected).
Composition excerpt(const Composition& c, double seconds) {
    Composition e = c;
    e.sections.clear();  // sections would extend the render to the full length
    const Tick end = e.timeMap.secondsToTick(seconds);
    for (auto& tr : e.tracks) {
        std::vector<Note> kept;
        for (const auto& n : tr.notes) {
            if (n.start >= end) continue;
            Note m = n;
            if (m.start + m.duration > end) m.duration = std::max<Tick>(1, end - m.start);
            kept.push_back(m);
        }
        tr.notes = std::move(kept);
    }
    return e;
}

ToolOutcome audioPreview(const Json& args, ToolContext& ctx) {
    if (!ctx.exportAllowed) return notConfirmed();
    auto t = resolveTarget(args, ctx);
    if (!t.ok()) return fail(t.error());
    const double seconds = static_cast<double>(args["seconds"].asInt(8));
    const bool wantWav = args["include_wav"].asBool(false);
    if (wantWav && seconds > kMaxPreviewWavSeconds)
        return fail("mcp.export.too_large", "include_wav is limited to " + std::to_string(kMaxPreviewWavSeconds) + " seconds", "/seconds");
    const Composition part = excerpt(t.value().project->score, seconds);
    audio::RenderOptions opt;
    opt.sampleRate = kPreviewSampleRate;
    opt.tailSeconds = 0.25;
    opt.maxSeconds = seconds + 2.0;
    auto rendered = audio::render(part, opt);
    if (!rendered.ok()) return fail(rendered.error());
    audio::Buffer& b = rendered.value();
    // mono mix-down, trimmed to the requested window
    audio::Buffer mono;
    mono.sampleRate = b.sampleRate;
    mono.channels = 1;
    const std::size_t frames = std::min<std::size_t>(b.frames(), static_cast<std::size_t>(seconds * b.sampleRate));
    mono.samples.resize(frames);
    for (std::size_t i = 0; i < frames; ++i) {
        double s = 0;
        for (int ch = 0; ch < b.channels; ++ch) s += b.samples[i * static_cast<std::size_t>(b.channels) + static_cast<std::size_t>(ch)];
        mono.samples[i] = static_cast<float>(s / std::max(1, b.channels));
    }
    // audio::describe reads interleaved stereo frames, so it is given the mono signal on both channels (identical figures).
    audio::Buffer dual;
    dual.sampleRate = mono.sampleRate;
    dual.channels = 2;
    dual.samples.reserve(frames * 2);
    for (float s : mono.samples) {
        dual.samples.push_back(s);
        dual.samples.push_back(s);
    }
    const auto d = audio::describe(dual);
    Json r = Json::object();
    r["renderer"] = Json(audio::kInstrumentSetId);
    r["sample_rate"] = Json(static_cast<std::int64_t>(mono.sampleRate));
    r["channels"] = Json(std::int64_t{1});
    r["frames"] = Json(static_cast<std::int64_t>(mono.frames()));
    r["seconds"] = Json(mono.seconds());
    r["peak_dbfs"] = Json(d.peakDbfs);
    r["rms_dbfs"] = Json(d.rmsDbfs);
    r["clipped_samples"] = Json(static_cast<std::int64_t>(d.clippedSamples));
    r["onsets"] = Json(static_cast<std::int64_t>(d.onsetsSeconds.size()));
    r["notes_rendered"] = Json(noteCount(part));
    if (wantWav) {
        const auto wav = audio::encodeWav16(mono);
        Json w = Json::object();
        w["mime_type"] = Json("audio/wav");
        w["bytes"] = Json(static_cast<std::int64_t>(wav.size()));
        w["sha256"] = Json(sha256Hex(wav));
        w["base64"] = Json(base64Encode(wav));
        r["wav"] = std::move(w);
    }
    r["provenance"] = provenance(t.value());
    return ok(std::move(r));
}

}  // namespace

void registerExportTools(ToolRegistry& r) {
    const Json sid = parse(kSessionIdSchema), pid = parse(kProjectIdSchema), cid = parse(kCandidateIdSchema);
    const Json prov = parse(R"({"type":"object","required":["revision","source","written_to_disk"],"properties":{"revision":{"type":"string"},
        "source":{"type":"string","enum":["project","candidate"]},"written_to_disk":{"type":"boolean","enum":[false]}}})");
    const std::vector<std::string> caps{"export.render", "score.read"};

    Json midiOut = parse(R"({"type":"object","required":["format","mime_type","bytes","sha256","base64","tracks","notes","ppq","export_report","provenance"],"properties":{
        "format":{"type":"string","enum":["smf"]},"mime_type":{"type":"string"},"bytes":{"type":"integer","minimum":0,"maximum":180000},
        "sha256":{"type":"string"},"base64":{"type":"string"},"tracks":{"type":"integer"},"notes":{"type":"integer"},"ppq":{"type":"integer"}}})");
    midiOut["properties"]["export_report"] = parse(kExportReportSchema);  // MG-830
    midiOut["properties"]["provenance"] = prov;
    // MG-3591: the channel plan of the export and one entry per written port (file).
    midiOut["properties"]["channel_plan"] = parse(R"({"type":"object","required":["schema","version","ports_allowed","ports_used","source_routes_kept","files","routes","shares"],"properties":{
        "schema":{"type":"string","enum":["mg.planned_export"]},"version":{"type":"integer"},"ports_allowed":{"type":"integer","minimum":1},"ports_used":{"type":"integer","minimum":1},
        "source_routes_kept":{"type":"boolean"},"files":{"type":"array","items":{"type":"string"}},
        "routes":{"type":"array","items":{"type":"object","required":["lane","index","port","channel","shared","replayed"],"properties":{"lane":{"type":"integer"},"index":{"type":"integer"},
          "port":{"type":"integer","minimum":1},"channel":{"type":"integer","minimum":1,"maximum":16},"shared":{"type":"boolean"},"replayed":{"type":"boolean"}}}},
        "shares":{"type":"array","items":{"type":"string"}}},"description":"the port and channel of every lane, the shared channels and whether source routes were replayed"})");
    midiOut["properties"]["files"] = parse(R"({"type":"array","minItems":1,"items":{"type":"object","required":["name","port","bytes","sha256","base64","tracks"],"properties":{
        "name":{"type":"string"},"port":{"type":"integer","minimum":1},"bytes":{"type":"integer","minimum":0},"sha256":{"type":"string"},"base64":{"type":"string"},"tracks":{"type":"integer"}}},
        "description":"one Standard MIDI File per used port; the top-level fields describe the first"})");
    midiOut["required"].push(Json("channel_plan"));
    midiOut["required"].push(Json("files"));
    Json ports = Json::object();
    ports["type"] = Json("integer");
    ports["minimum"] = Json(1);
    ports["maximum"] = Json(32);
    ports["description"] = Json("ports (files) the lanes may use, default 1; lanes that need more are refused with export.channels.needs_ports");
    Json keepRoutes = Json::object();
    keepRoutes["type"] = Json("boolean");
    keepRoutes["description"] = Json("replay each imported lane's source port and channel (default: on when a lane has one)");
    addTool(r, "export.midi", "Export a Standard MIDI File",
            "Returns the Standard MIDI File of an opened project or candidate as base64 content in the result (at most about 98,000 bytes) "
            "with its SHA-256. Every lane gets a port and channel from the channel plan (channel_plan); with ports above 1 a song "
            "that needs more than 16 channels is returned as one file per port (files). Nothing is written to disk; the file is "
            "only in the answer. Requires the export permission the user grants when starting the server.",
            objectSchema({{"session_id", sid}, {"project_id", pid}, {"candidate_id", cid}, {"ports", ports}, {"keep_source_routes", keepRoutes}},
                         {"session_id", "project_id"}),
            withPlanNotice(std::move(midiOut)), caps, SideEffect::Export, exportMidi);

    Json lanesOut = parse(R"({"type":"object","required":["format","mime_type","bytes","sha256","base64","tracks","notes","lane_report","export_report","provenance"],"properties":{
        "format":{"type":"string","enum":["smf"]},"mime_type":{"type":"string"},"bytes":{"type":"integer","minimum":0,"maximum":180000},
        "sha256":{"type":"string"},"base64":{"type":"string"},"tracks":{"type":"integer"},"notes":{"type":"integer"},
        "lane_report":{"type":"object","required":["layout","parts","lanes","not_written"],"properties":{"layout":{"type":"string"},"parts":{"type":"array","items":{"type":"object"}},"lanes":{"type":"array","items":{"type":"object"}},"not_written":{"type":"array","items":{"type":"string"}}},"description":"where every part went, what every lane holds and what is not written"}}})");
    lanesOut["properties"]["export_report"] = parse(kExportReportSchema);
    lanesOut["properties"]["provenance"] = prov;
    const auto flag = [](const std::string& description) {
        Json s = Json::object();
        s["type"] = Json("boolean");
        s["description"] = Json(description);
        return s;
    };
    Json assignment = objectSchema({{"part", stringSchema(1, 200, std::string("the part's name, or its number in the song counted from 1, ") + kLaneRefHint)},
                                    {"lane", intSchema(1, exporter::kMaxLaneNumber, "the lane's number")}}, {"part", "lane"});
    Json assign = Json::object();
    assign["type"] = Json("array");
    assign["maxItems"] = Json(64);
    assign["items"] = std::move(assignment);
    assign["description"] = Json("parts that go to a lane of your choice; the others are placed by name, drum group and role");
    addTool(r, "export.lanes", "Export a Standard MIDI File for a DAW lane layout",
            "Returns an opened project or candidate as a Standard MIDI File with one named track per lane of a DAW layout (as base64 content, "
            "at most 180000 bytes), and a report of where every part went. Drum parts are divided by drum group; a part that no lane takes has "
            "its own track. Nothing is written to disk. Requires the export permission the user grants when starting the server.",
            objectSchema({{"session_id", sid}, {"project_id", pid}, {"candidate_id", cid},
                          {"layout", stringSchema(1, 20000, "a shipped layout (industrial-26, general-14), or the JSON text of a layout file")},
                          {"keep_empty", flag("also a track for every lane without music (default false)")},
                          {"keep_sounds", flag("keep program changes and a fixed start volume and pan; at most 15 lanes besides the drums (default false)")},
                          {"exclude_muted", flag("leave out muted parts (default false)")}, {"assign", std::move(assign)}},
                         {"session_id", "project_id", "layout"}),
            std::move(lanesOut), caps, SideEffect::Export, exportLanes);

    Json xmlOut = parse(R"({"type":"object","required":["format","version","mime_type","bytes","sha256","xml","parts","measures","unsupported","structure_issues","provenance"],"properties":{
        "format":{"type":"string","enum":["musicxml"]},"version":{"type":"string"},"mime_type":{"type":"string"},
        "bytes":{"type":"integer","minimum":0,"maximum":180000},"sha256":{"type":"string"},"xml":{"type":"string"},
        "parts":{"type":"integer"},"measures":{"type":"integer"},"unsupported":{"type":"array","items":{"type":"string"}},"notation":{"type":"array","items":{"type":"string"}},
        "structure_issues":{"type":"array","items":{"type":"string"}}}})");
    xmlOut["properties"]["provenance"] = prov;
    addTool(r, "export.musicxml", "Export MusicXML",
            "Returns an uncompressed MusicXML 4.0 partwise document of an opened project or candidate as text in the result (at most "
            "180000 bytes), with unsupported material listed (percussion parts are not exported). Nothing is written to disk. "
            "Requires the export permission the user grants when starting the server.",
            objectSchema({{"session_id", sid}, {"project_id", pid}, {"candidate_id", cid}}, {"session_id", "project_id"}),
            std::move(xmlOut), caps, SideEffect::Export, exportMusicXml);

    Json audioOut = parse(R"({"type":"object","required":["renderer","sample_rate","channels","frames","seconds","peak_dbfs","rms_dbfs","clipped_samples","onsets","notes_rendered","provenance"],"properties":{
        "renderer":{"type":"string"},"sample_rate":{"type":"integer"},"channels":{"type":"integer"},"frames":{"type":"integer","minimum":0},
        "seconds":{"type":"number","minimum":0},"peak_dbfs":{"type":"number"},"rms_dbfs":{"type":"number"},"clipped_samples":{"type":"integer","minimum":0},
        "onsets":{"type":"integer","minimum":0},"notes_rendered":{"type":"integer","minimum":0},
        "wav":{"type":"object","required":["mime_type","bytes","sha256","base64"],"properties":{"mime_type":{"type":"string"},"bytes":{"type":"integer"},"sha256":{"type":"string"},"base64":{"type":"string"}}}}})");
    audioOut["properties"]["provenance"] = prov;
    addTool(r, "export.audio_preview", "Render a local audio preview",
            "Renders the first seconds (1..30, default 8) of an opened project or candidate with the built-in original oscillator "
            "synthesizer (no samples or external players) at 16 kHz mono and returns preview metadata: duration, peak and RMS level, "
            "clipped samples and onsets. With include_wav (at most 3 seconds) the 16-bit WAV is returned as base64. Nothing is "
            "written to disk or played. Requires the export permission the user grants when starting the server.",
            objectSchema({{"session_id", sid}, {"project_id", pid}, {"candidate_id", cid},
                          {"seconds", intSchema(1, 30, "length of the preview from the start, in seconds (default 8)")},
                          {"include_wav", parse(R"({"type":"boolean","description":"also return the rendered 16-bit mono WAV (at most 3 seconds) as base64"})")}},
                         {"session_id", "project_id"}),
            std::move(audioOut), caps, SideEffect::Export, audioPreview);
}

}  // namespace mg::mcp
