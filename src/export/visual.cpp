// Visual interchange (MG-130) and audiovisual export (MG-131). Pure C++20, no Qt.
#include "midigenesis/export/visual.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iterator>
#include <system_error>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"

namespace mg::exporter {

namespace {
namespace fs = std::filesystem;

bool audible(const Track& t, bool anySolo) { return !t.muted && (!anySolo || t.solo); }

struct BeatSlot { Tick tick; int bar; int beatInBar; };

std::vector<BeatSlot> beatGrid(const Composition& c) {
    std::vector<BeatSlot> out;
    const Tick end = c.endTick();
    for (int bar = 0; c.timeMap.barToTick(bar) < end; ++bar) {
        const Tick start = c.timeMap.barToTick(bar);
        const Tick step = c.timeMap.ticksPerBeat(bar);
        const int beats = c.timeMap.meterAtBar(bar).numerator;
        if (step <= 0) break;
        for (int b = 0; b < beats && start + b * step < end; ++b) out.push_back({start + b * step, bar, b});
    }
    return out;
}

Status fail(const std::string& code, const std::string& msg) { return Status::fail(code, msg); }

bool plainName(const std::string& n) {
    if (n.empty() || n.size() > 128 || n == "." || n == "..") return false;
    for (unsigned char ch : n)
        if (ch < 0x20 || std::string_view("<>:\"/\\|?*").find(char(ch)) != std::string_view::npos) return false;
    return n.back() != '.' && n.back() != ' ';
}

Status writeBytes(const fs::path& p, const std::vector<std::uint8_t>& bytes) { return midi::writeFileAtomic(pathToUtf8(p), bytes); }
}  // namespace

Json visualEvents(const Composition& c) {
    const TimeMap& tm = c.timeMap;
    const Tick end = c.endTick();
    Json doc = Json::object();
    doc["schema"] = kVisualSchema;
    doc["version"] = kVisualSchemaVersion;
    doc["generator"] = "midigenesis";
    doc["title"] = c.title;
    doc["ppq"] = tm.ppq();
    doc["endTick"] = end;
    doc["durationSeconds"] = tm.tickToSeconds(end);
    doc["timeBase"] = "seconds = TimeMap.tickToSeconds(tick); audio sample = round(seconds * sampleRate)";

    Json tempo = Json::array();
    for (const auto& t : tm.tempos()) {
        Json e = Json::object();
        e["tick"] = t.tick;
        e["seconds"] = tm.tickToSeconds(t.tick);
        e["microsPerQuarter"] = static_cast<std::int64_t>(t.microsPerQuarter);
        e["bpm"] = t.bpm();
        tempo.push(std::move(e));
    }
    doc["tempoMap"] = std::move(tempo);

    Json meters = Json::array();
    for (const auto& m : tm.meters()) {
        Json e = Json::object();
        Tick t = tm.barToTick(m.bar);
        e["bar"] = m.bar;
        e["tick"] = t;
        e["seconds"] = tm.tickToSeconds(t);
        e["numerator"] = m.numerator;
        e["denominator"] = m.denominator;
        meters.push(std::move(e));
    }
    doc["meters"] = std::move(meters);

    // Energy: sum of onset velocity/127 of audible tracks per beat, normalized by the maximum beat.
    const auto grid = beatGrid(c);
    std::vector<double> raw(grid.size(), 0.0);
    const bool anySolo = std::any_of(c.tracks.begin(), c.tracks.end(), [](const Track& t) { return t.solo; });
    if (!grid.empty()) {
        for (const auto& t : c.tracks) {
            if (!audible(t, anySolo)) continue;
            for (const auto& n : t.notes) {
                auto it = std::upper_bound(grid.begin(), grid.end(), n.start, [](Tick v, const BeatSlot& s) { return v < s.tick; });
                if (it == grid.begin()) continue;
                raw[static_cast<std::size_t>(std::distance(grid.begin(), it) - 1)] += n.velocity / 127.0;
            }
        }
    }
    const double maxRaw = raw.empty() ? 0.0 : *std::max_element(raw.begin(), raw.end());
    Json beats = Json::array();
    for (std::size_t i = 0; i < grid.size(); ++i) {
        Json b = Json::object();
        b["index"] = static_cast<std::int64_t>(i);
        b["tick"] = grid[i].tick;
        b["seconds"] = tm.tickToSeconds(grid[i].tick);
        b["bar"] = grid[i].bar;
        b["beatInBar"] = grid[i].beatInBar;
        b["downbeat"] = grid[i].beatInBar == 0;
        b["energy"] = maxRaw > 0.0 ? raw[i] / maxRaw : 0.0;
        beats.push(std::move(b));
    }
    doc["beats"] = std::move(beats);
    doc["energyModel"] = "per-beat sum of onset velocity/127 over audible tracks, normalized to the maximum beat (0..1)";

    Json sections = Json::array();
    for (const auto& s : c.sections) {
        Json e = Json::object();
        Tick st = tm.barToTick(s.startBar), en = tm.barToTick(s.startBar + s.bars);
        e["label"] = s.label;
        e["type"] = s.type;
        e["startBar"] = s.startBar;
        e["bars"] = s.bars;
        e["startTick"] = st;
        e["endTick"] = en;
        e["startSeconds"] = tm.tickToSeconds(st);
        e["endSeconds"] = tm.tickToSeconds(en);
        e["targetEnergy"] = s.energy;
        e["targetTension"] = s.tension;
        sections.push(std::move(e));
    }
    doc["sections"] = std::move(sections);

    Json tracks = Json::array();
    for (const auto& t : c.tracks) {
        Json jt = Json::object();
        jt["name"] = t.name;
        jt["role"] = roleName(t.role);
        jt["channel"] = t.channel;
        jt["program"] = t.program;
        jt["muted"] = !audible(t, anySolo);
        Json onsets = Json::array();
        for (const auto& n : t.notes) {
            Json o = Json::object();
            o["tick"] = n.start;
            o["seconds"] = tm.tickToSeconds(n.start);
            o["durationSeconds"] = tm.tickToSeconds(n.end()) - tm.tickToSeconds(n.start);
            o["pitch"] = n.pitch;
            o["velocity"] = n.velocity;
            onsets.push(std::move(o));
        }
        jt["onsets"] = std::move(onsets);
        tracks.push(std::move(jt));
    }
    doc["tracks"] = std::move(tracks);
    return doc;
}

Result<VisualEventsSummary> validateVisualEvents(const Json& doc) {
    using R = Result<VisualEventsSummary>;
    if (!doc.isObject()) return R::fail("visual.not_object", "interchange document must be a JSON object");
    if (doc["schema"].asString() != kVisualSchema) return R::fail("visual.schema", "unexpected schema id '" + doc["schema"].asString() + "'");
    if (!doc["version"].isInt()) return R::fail("visual.unsupported_version", "version must be an integer");
    if (doc["version"].asInt() != kVisualSchemaVersion)
        return R::fail("visual.unsupported_version", "unsupported interchange version " + std::to_string(doc["version"].asInt()) + " (supported: 1)");
    for (const char* k : {"tempoMap", "meters", "beats", "sections", "tracks"})
        if (!doc[k].isArray()) return R::fail("visual.missing_field", std::string("missing array '") + k + "'");
    if (!doc["ppq"].isInt() || doc["ppq"].asInt() <= 0) return R::fail("visual.missing_field", "ppq must be a positive integer");
    if (!doc["durationSeconds"].isNumber()) return R::fail("visual.missing_field", "durationSeconds missing");
    VisualEventsSummary s;
    s.version = static_cast<int>(doc["version"].asInt());
    s.ppq = static_cast<int>(doc["ppq"].asInt());
    s.durationSeconds = doc["durationSeconds"].asDouble();
    if (!std::isfinite(s.durationSeconds) || s.durationSeconds < 0) return R::fail("visual.range", "durationSeconds out of range");
    const double eps = 1e-9;

    double last = -1.0;
    for (const auto& t : doc["tempoMap"].asArray()) {
        if (!t["seconds"].isNumber() || !t["bpm"].isNumber() || t["bpm"].asDouble() <= 0) return R::fail("visual.tempo", "malformed tempo entry");
        if (t["seconds"].asDouble() < last) return R::fail("visual.order", "tempo map not ordered");
        last = t["seconds"].asDouble();
    }
    s.tempoChanges = doc["tempoMap"].size();
    last = -1.0;
    for (const auto& b : doc["beats"].asArray()) {
        if (!b["seconds"].isNumber() || !b["energy"].isNumber() || !b["tick"].isInt()) return R::fail("visual.beat", "malformed beat entry");
        double sec = b["seconds"].asDouble(), e = b["energy"].asDouble();
        if (!(sec > last)) return R::fail("visual.order", "beat times must strictly increase");
        if (sec > s.durationSeconds + eps) return R::fail("visual.range", "beat after end of composition");
        if (!(e >= 0.0 && e <= 1.0)) return R::fail("visual.range", "beat energy outside [0, 1]");
        last = sec;
    }
    s.beats = doc["beats"].size();
    for (const auto& sec : doc["sections"].asArray()) {
        if (!sec["startSeconds"].isNumber() || !sec["endSeconds"].isNumber() || !sec["label"].isString())
            return R::fail("visual.section", "malformed section entry");
        if (sec["endSeconds"].asDouble() < sec["startSeconds"].asDouble() || sec["endSeconds"].asDouble() > s.durationSeconds + eps)
            return R::fail("visual.range", "section times out of range");
    }
    s.sections = doc["sections"].size();
    for (const auto& t : doc["tracks"].asArray()) {
        if (!t["onsets"].isArray() || !t["role"].isString()) return R::fail("visual.track", "malformed track entry");
        for (const auto& o : t["onsets"].asArray()) {
            if (!o["seconds"].isNumber() || !o["pitch"].isInt() || !o["velocity"].isInt()) return R::fail("visual.onset", "malformed onset");
            double sec = o["seconds"].asDouble();
            if (!(sec >= 0.0 && sec <= s.durationSeconds + eps)) return R::fail("visual.range", "onset outside composition");
            if (o["pitch"].asInt() < 0 || o["pitch"].asInt() > 127 || o["velocity"].asInt() < 0 || o["velocity"].asInt() > 127)
                return R::fail("visual.range", "onset pitch/velocity out of MIDI range");
            ++s.onsets;
        }
    }
    s.tracks = doc["tracks"].size();
    return s;
}

Result<AvResult> exportAudiovisual(const Composition& c, const std::string& parentDir, const std::string& name, const AvOptions& opt) {
    using R = Result<AvResult>;
    if (!plainName(name)) return R::fail("av.bad_name", "export name must be a plain file name");
    std::error_code ec;
    const fs::path parent = pathFromUtf8(parentDir);
    if (!fs::is_directory(parent, ec)) return R::fail("av.no_parent", "parent directory does not exist");
    const fs::path target = parent / pathFromUtf8(name);
    if (fs::exists(target, ec)) return R::fail("av.exists", "target directory already exists");
    const fs::path stage = parent / pathFromUtf8(name + ".partial");
    fs::remove_all(stage, ec);
    if (!fs::create_directory(stage, ec)) return R::fail("av.io", "cannot create staging directory");
    auto abort = [&](const Error& e) { std::error_code ec2; fs::remove_all(stage, ec2); return R(e); };

    AvResult res;
    JsonObject hashes;
    auto put = [&](const std::string& file, const std::vector<std::uint8_t>& bytes) -> Status {
        if (auto st = writeBytes(stage / file, bytes); !st.ok()) return st;
        hashes[file] = sha256Hex(bytes);
        if (!opt.failAfterFile.empty() && opt.failAfterFile == file) return fail("av.simulated_failure", "simulated failure after " + file);
        return okStatus();
    };

    const auto midiBytes = midi::writeSmf(midi::compositionToSmf(c));
    if (auto st = put("composition.mid", midiBytes); !st.ok()) return abort(st.error());

    auto buf = audio::render(c, opt.audio);
    if (!buf.ok()) return abort(buf.error());
    if (opt.delayFramesForTest > 0)  // MG-2973 test hook: silent frames before the render move the audio, not the onset
        buf.value().samples.insert(buf.value().samples.begin(),
                                   static_cast<std::size_t>(opt.delayFramesForTest) * static_cast<std::size_t>(buf.value().channels), 0.0f);
    const audio::Buffer& b = buf.value();
    if (auto st = put("preview.wav", audio::encodeWav16(b)); !st.ok()) return abort(st.error());

    const Json events = visualEvents(c);
    const std::string eventsText = events.dump(2) + "\n";
    if (auto st = put("visual_events.json", std::vector<std::uint8_t>(eventsText.begin(), eventsText.end())); !st.ok()) return abort(st.error());

    // Alignment report: first audible onset and every section start, mapped to WAV sample indices.
    const int rate = b.sampleRate;
    const std::size_t frames = b.frames();
    const bool anySolo = std::any_of(c.tracks.begin(), c.tracks.end(), [](const Track& t) { return t.solo; });
    Tick first = -1;
    for (const auto& t : c.tracks)
        if (!opt.audio.respectMute || audible(t, anySolo))
            for (const auto& n : t.notes)
                if (first < 0 || n.start < first) first = n.start;
    auto point = [&](std::string kind, std::string label, Tick tick) {
        AlignmentPoint p;
        p.kind = std::move(kind);
        p.label = std::move(label);
        p.tick = tick;
        p.seconds = c.timeMap.tickToSeconds(tick);
        p.sample = static_cast<std::size_t>(std::llround(p.seconds * rate));
        return p;
    };
    if (first >= 0) res.alignment.push_back(point("first_onset", "", first));
    for (const auto& s : c.sections) res.alignment.push_back(point("section_start", s.label, c.timeMap.barToTick(s.startBar)));
    for (const auto& p : res.alignment)
        if (p.sample >= frames) return abort({"av.alignment", "alignment point beyond rendered audio"});

    // Measured check: the first non-silent rendered frame must sit within one sample of the declared onset.
    double maxErr = 0.0;
    Json firstMeasured;
    if (first >= 0) {
        std::size_t nz = frames;
        for (std::size_t i = 0; i < frames; ++i)
            if (b.samples[i * 2] != 0.0f || b.samples[i * 2 + 1] != 0.0f) { nz = i; break; }
        if (nz == frames) return abort({"av.alignment", "rendered audio is silent"});
        const double err = std::abs(double(nz) - double(res.alignment.front().sample));
        res.firstOnsetErrorSamples = err;
        maxErr = err;
        firstMeasured = static_cast<std::int64_t>(nz);
        if (err > 1.0) return abort({"av.alignment", "first onset misaligned by " + std::to_string(err) + " samples"});
    }

    Json man = Json::object();
    man["schema"] = kAvManifestSchema;
    man["version"] = kAvManifestVersion;
    man["title"] = c.title;
    man["files"] = Json(hashes);
    Json a = Json::object();
    a["file"] = "preview.wav";
    a["sampleRate"] = rate;
    a["channels"] = b.channels;
    a["bitsPerSample"] = 16;
    a["frames"] = static_cast<std::int64_t>(frames);
    a["seconds"] = b.seconds();
    a["instrumentSet"] = audio::kInstrumentSetId;
    man["audio"] = std::move(a);
    Json m = Json::object();
    m["file"] = "composition.mid";
    m["ppq"] = c.timeMap.ppq();
    m["endTick"] = c.endTick();
    man["midi"] = std::move(m);
    Json v = Json::object();
    v["file"] = "visual_events.json";
    v["schema"] = kVisualSchema;
    v["version"] = kVisualSchemaVersion;
    man["visual"] = std::move(v);
    Json al = Json::object();
    al["method"] = "sample = round(TimeMap.tickToSeconds(tick) * sampleRate); first onset verified against first non-silent rendered frame";
    al["toleranceSamples"] = 1;
    al["maxErrorSamples"] = maxErr;
    al["firstNonSilentFrame"] = firstMeasured;
    Json pts = Json::array();
    for (const auto& p : res.alignment) {
        Json e = Json::object();
        e["kind"] = p.kind;
        e["label"] = p.label;
        e["tick"] = p.tick;
        e["seconds"] = p.seconds;
        e["sample"] = static_cast<std::int64_t>(p.sample);
        pts.push(std::move(e));
    }
    al["points"] = std::move(pts);
    man["alignment"] = std::move(al);
    Json video = Json::object();
    video["encoded"] = false;
    video["note"] = "No video is encoded. visual_events.json is procedural metadata for an external renderer.";
    man["video"] = std::move(video);
    Json integ = Json::object();
    integ["visualcore"] = "not_performed";
    integ["projectm"] = "not_performed";
    integ["note"] = "Interchange consumed only by the bundled sample adapter (tests/oracles/visual_adapter.py).";
    man["integrations"] = std::move(integ);

    const std::string manText = man.dump(2) + "\n";
    if (auto st = writeBytes(stage / "av_manifest.json", std::vector<std::uint8_t>(manText.begin(), manText.end())); !st.ok()) return abort(st.error());
    res.manifestSha256 = sha256Hex(manText);

    const platform::PersonFileWait wait;  // MG-4859
    if (const auto moved = platform::renameFolder(stage, target); !moved.ok()) return abort({"av.io", "cannot finalize export directory: " + moved.error().message});
    res.directory = pathToUtf8(target);
    res.files = {"av_manifest.json", "composition.mid", "preview.wav", "visual_events.json"};
    return res;
}

}  // namespace mg::exporter
