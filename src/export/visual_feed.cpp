// Visualiser feed and projectM driver (MG-296). Pure C++20: no Qt, no network, no library loading.
#include "midigenesis/export/visual_feed.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <system_error>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/visual.h"
#include "midigenesis/midi/smf.h"

namespace mg::exporter {

namespace {
namespace fs = std::filesystem;
using U64 = std::uint64_t;

bool fpsOk(std::int64_t fps) { return fps >= kFeedMinFps && fps <= kFeedMaxFps; }
bool rateOk(std::int64_t r) { return r >= kFeedMinRate && r <= kFeedMaxRate; }

Json cueBase(std::int64_t index, std::int64_t tick, double seconds, int rate, int fps, std::size_t samples) {
    Json c = Json::object();
    const std::size_t s = feedCueSample(seconds, rate, samples);
    c["index"] = index;
    c["tick"] = tick;
    c["seconds"] = seconds;
    c["sample"] = static_cast<std::int64_t>(s);
    c["frame"] = static_cast<std::int64_t>(feedCueFrame(s, rate, fps));
    return c;
}

std::uint16_t rd16(const std::uint8_t* p) { return static_cast<std::uint16_t>(p[0] | (p[1] << 8)); }
std::uint32_t rd32(const std::uint8_t* p) { return static_cast<std::uint32_t>(p[0]) | (static_cast<std::uint32_t>(p[1]) << 8) | (static_cast<std::uint32_t>(p[2]) << 16) | (static_cast<std::uint32_t>(p[3]) << 24); }

const std::vector<std::string> kEntryNames = {
    "projectm_create", "projectm_destroy", "projectm_set_window_size", "projectm_pcm_add_float", "projectm_load_preset_file",
    "projectm_set_preset_locked", "projectm_opengl_render_frame", "projectm_get_version_components", "projectm_pcm_get_max_samples"};
}  // namespace

std::size_t feedFrameStart(std::size_t frame, int sampleRate, int fps) {
    return static_cast<std::size_t>((U64(frame) * U64(sampleRate)) / U64(fps));
}
std::size_t feedFrameCount(std::size_t samples, int sampleRate, int fps) {
    return static_cast<std::size_t>((U64(samples) * U64(fps) + U64(sampleRate) - 1) / U64(sampleRate));
}
std::size_t feedCueSample(double seconds, int sampleRate, std::size_t samples) {
    if (samples == 0 || !(seconds > 0.0)) return 0;
    const long long s = std::llround(seconds * sampleRate);  // half away from zero
    if (s < 0) return 0;
    return std::min<std::size_t>(static_cast<std::size_t>(s), samples - 1);
}
std::size_t feedCueFrame(std::size_t sample, int sampleRate, int fps) {
    return static_cast<std::size_t>(((U64(sample) + 1) * U64(fps) - 1) / U64(sampleRate));
}

Result<Json> visualFeed(const Json& events, const FeedAudio& audio, const std::string& eventsSha256, int fps) {
    using R = Result<Json>;
    if (!fpsOk(fps)) return R::fail("feed.bad_fps", "fps must be in 1..240 (got " + std::to_string(fps) + ")");
    if (!rateOk(audio.sampleRate) || audio.channels < 1 || audio.channels > 2 || audio.samples == 0)
        return R::fail("feed.bad_audio", "audio must have 8000..192000 Hz, 1..2 channels and at least one sample");
    auto ev = validateVisualEvents(events);
    if (!ev) return R::fail("feed.events", "[" + ev.error().code + "] " + ev.error().message);
    const int rate = audio.sampleRate;
    const std::size_t n = audio.samples;

    Json f = Json::object();
    f["schema"] = kVisualFeedSchema;
    f["version"] = kVisualFeedVersion;
    f["fps"] = fps;
    Json a = Json::object();
    a["file"] = audio.file;
    a["sha256"] = audio.sha256;
    a["sampleRate"] = rate;
    a["channels"] = audio.channels;
    a["samples"] = static_cast<std::int64_t>(n);
    f["audio"] = std::move(a);
    Json e = Json::object();
    e["file"] = "visual_events.json";
    e["sha256"] = eventsSha256;
    e["schema"] = kVisualSchema;
    e["version"] = kVisualSchemaVersion;
    f["events"] = std::move(e);
    f["frames"] = static_cast<std::int64_t>(feedFrameCount(n, rate, fps));
    f["frameClock"] = "start(f) = floor(f * sampleRate / fps); end(f) = min(start(f + 1), samples); samples are per channel";
    f["cueRule"] = "sample = round(seconds * sampleRate) (half away from zero) clamped to [0, samples - 1]; "
                   "frame = floor(((sample + 1) * fps - 1) / sampleRate), the frame f with start(f) <= sample < start(f + 1)";

    Json sections = Json::array();
    std::int64_t i = 0;
    for (const auto& s : events["sections"].asArray()) {
        Json c = cueBase(i, s["startTick"].asInt(), s["startSeconds"].asDouble(), rate, fps, n);
        c["label"] = s["label"].asString();
        c["type"] = s["type"].asString();
        c["presetSlot"] = i;
        sections.push(std::move(c));
        ++i;
    }
    f["sectionCues"] = std::move(sections);
    Json beats = Json::array();
    i = 0;
    for (const auto& b : events["beats"].asArray()) {
        Json c = cueBase(i, b["tick"].asInt(), b["seconds"].asDouble(), rate, fps, n);
        c["bar"] = b["bar"].asInt();
        c["beatInBar"] = b["beatInBar"].asInt();
        c["downbeat"] = b["downbeat"].asBool();
        c["energy"] = b["energy"].asDouble();
        beats.push(std::move(c));
        ++i;
    }
    f["beatCues"] = std::move(beats);
    Json integ = Json::object();
    integ["visualcore"] = "not_performed";
    integ["projectm"] = "not performed by this file; observed runs are reported by midigenesis_visualhost (midigenesis.projectm-run)";
    f["integration"] = std::move(integ);
    return f;
}

Result<VisualFeedSummary> validateVisualFeed(const Json& f) {
    using R = Result<VisualFeedSummary>;
    if (!f.isObject()) return R::fail("feed.not_object", "feed must be a JSON object");
    if (f["schema"].asString() != kVisualFeedSchema) return R::fail("feed.schema", "unexpected schema id '" + f["schema"].asString() + "'");
    if (!f["version"].isInt() || f["version"].asInt() != kVisualFeedVersion)
        return R::fail("feed.unsupported_version", "unsupported feed version (supported: 1)");
    if (!f["fps"].isInt() || !fpsOk(f["fps"].asInt())) return R::fail("feed.bad_fps", "fps must be an integer in 1..240");
    const Json& a = f["audio"];
    if (!a.isObject() || !a["sampleRate"].isInt() || !rateOk(a["sampleRate"].asInt()) || !a["channels"].isInt() || a["channels"].asInt() < 1 ||
        a["channels"].asInt() > 2 || !a["samples"].isInt() || a["samples"].asInt() <= 0 || !a["sha256"].isString() || !a["file"].isString())
        return R::fail("feed.bad_audio", "malformed audio block");
    const Json& e = f["events"];
    if (!e.isObject() || !e["sha256"].isString() || !e["file"].isString() || e["version"].asInt() != kVisualSchemaVersion)
        return R::fail("feed.events", "malformed events block");
    VisualFeedSummary s;
    s.fps = static_cast<int>(f["fps"].asInt());
    s.sampleRate = static_cast<int>(a["sampleRate"].asInt());
    s.channels = static_cast<int>(a["channels"].asInt());
    s.samples = static_cast<std::size_t>(a["samples"].asInt());
    if (!f["frames"].isInt() || static_cast<std::size_t>(f["frames"].asInt()) != feedFrameCount(s.samples, s.sampleRate, s.fps))
        return R::fail("feed.frames", "frame count does not match the frame clock");
    s.frames = static_cast<std::size_t>(f["frames"].asInt());
    for (const char* list : {"sectionCues", "beatCues"}) {
        if (!f[list].isArray()) return R::fail("feed.missing_field", std::string("missing array '") + list + "'");
        std::int64_t last = -1;
        for (const auto& c : f[list].asArray()) {
            if (!c["sample"].isInt() || !c["frame"].isInt() || !c["seconds"].isNumber()) return R::fail("feed.cue", "malformed cue");
            const std::int64_t smp = c["sample"].asInt();
            if (smp < 0 || static_cast<std::size_t>(smp) >= s.samples) return R::fail("feed.range", "cue sample outside the audio");
            if (smp < last) return R::fail("feed.order", "cue samples must not decrease");
            last = smp;
            if (static_cast<std::size_t>(c["frame"].asInt()) != feedCueFrame(static_cast<std::size_t>(smp), s.sampleRate, s.fps))
                return R::fail("feed.cue_frame", "cue frame does not contain its sample");
        }
    }
    s.sectionCues = f["sectionCues"].size();
    s.beatCues = f["beatCues"].size();
    return s;
}

Status verifyVisualFeedFiles(const Json& feed, const std::string& dir) {
    for (const char* key : {"audio", "events"}) {
        const std::string name = feed[key]["file"].asString();
        if (name.empty() || name.find_first_of("/\\:") != std::string::npos || name == "." || name == "..")
            return Status::fail("feed.package", std::string("invalid ") + key + " file name");
        auto bytes = midi::readFileBytes(pathToUtf8(pathFromUtf8(dir) / pathFromUtf8(name)), 1024u * 1024u * 1024u);
        if (!bytes) return Status::fail("feed.package", "cannot read " + name + ": " + bytes.error().message);
        if (sha256Hex(bytes.value()) != feed[key]["sha256"].asString()) return Status::fail("feed.hash_mismatch", name + " does not match the feed's SHA-256");
    }
    return okStatus();
}

Result<std::string> exportVisualFeed(const std::string& avDir, int fps) {
    using R = Result<std::string>;
    std::error_code ec;
    const fs::path dir = pathFromUtf8(avDir);
    if (!fs::is_directory(dir, ec)) return R::fail("feed.package", "audiovisual package directory does not exist");
    if (!fpsOk(fps)) return R::fail("feed.bad_fps", "fps must be in 1..240 (got " + std::to_string(fps) + ")");
    const fs::path target = dir / kVisualFeedFile;
    if (fs::exists(target, ec)) return R::fail("feed.exists", std::string(kVisualFeedFile) + " already exists; it is never overwritten");
    auto wav = midi::readFileBytes(pathToUtf8(dir / "preview.wav"), 1024u * 1024u * 1024u);
    if (!wav) return R::fail("feed.package", "cannot read preview.wav: " + wav.error().message);
    auto info = audio::parseWav(wav.value());
    if (!info) return R::fail("feed.package", "preview.wav: " + info.error().message);
    if (info.value().bitsPerSample != 16) return R::fail("feed.package", "preview.wav must be 16-bit PCM");
    auto evText = readText(pathToUtf8(dir / "visual_events.json"));
    if (!evText) return R::fail("feed.package", "cannot read visual_events.json: " + evText.error().message);
    auto ev = Json::parse(evText.value());
    if (!ev) return R::fail("feed.package", "visual_events.json: " + ev.error().message);
    FeedAudio fa;
    fa.sha256 = sha256Hex(wav.value());
    fa.sampleRate = info.value().sampleRate;
    fa.channels = info.value().channels;
    fa.samples = info.value().frames;
    auto feed = visualFeed(ev.value(), fa, sha256Hex(evText.value()), fps);
    if (!feed) return feed.error();
    if (auto v = validateVisualFeed(feed.value()); !v) return v.error();
    if (auto st = writeTextAtomic(pathToUtf8(target), feed.value().dump(2) + "\n", false); !st) return st.error();
    return pathToUtf8(target);
}

Result<audio::Buffer> decodeWav16(const std::vector<std::uint8_t>& b) {
    using R = Result<audio::Buffer>;
    if (b.size() < 12 || std::memcmp(b.data(), "RIFF", 4) != 0 || std::memcmp(b.data() + 8, "WAVE", 4) != 0)
        return R::fail("wav.format", "not a RIFF/WAVE file");
    std::size_t pos = 12;
    int channels = 0, rate = 0, bits = 0, format = 0;
    const std::uint8_t* data = nullptr;
    std::size_t dataLen = 0;
    while (pos + 8 <= b.size()) {
        const std::uint32_t len = rd32(b.data() + pos + 4);
        if (len > b.size() - pos - 8) return R::fail("wav.truncated", "chunk exceeds file size");
        const std::uint8_t* body = b.data() + pos + 8;
        if (std::memcmp(b.data() + pos, "fmt ", 4) == 0 && len >= 16) {
            format = rd16(body);
            channels = rd16(body + 2);
            rate = static_cast<int>(rd32(body + 4));
            bits = rd16(body + 14);
        } else if (std::memcmp(b.data() + pos, "data", 4) == 0) {
            data = body;
            dataLen = len;
        }
        pos += 8 + len + (len & 1u);
    }
    if (format != 1 || bits != 16 || channels < 1 || channels > 2 || rate <= 0) return R::fail("wav.format", "only 16-bit PCM mono/stereo is supported");
    if (!data) return R::fail("wav.format", "missing data chunk");
    audio::Buffer out;
    out.sampleRate = rate;
    out.channels = channels;
    const std::size_t count = dataLen / 2 / static_cast<std::size_t>(channels) * static_cast<std::size_t>(channels);
    out.samples.resize(count);
    for (std::size_t i = 0; i < count; ++i) out.samples[i] = static_cast<float>(static_cast<std::int16_t>(rd16(data + 2 * i))) / 32768.0f;
    return out;
}

const std::vector<std::string>& projectMEntryPointNames() { return kEntryNames; }

std::vector<std::string> missingProjectMEntryPoints(const ProjectMApi& api) {
    const bool present[] = {api.create != nullptr, api.destroy != nullptr, api.setWindowSize != nullptr, api.pcmAddFloat != nullptr,
                            api.loadPresetFile != nullptr, api.setPresetLocked != nullptr, api.renderFrame != nullptr,
                            api.getVersionComponents != nullptr, api.pcmGetMaxSamples != nullptr};
    std::vector<std::string> out;
    for (std::size_t i = 0; i < kEntryNames.size(); ++i)
        if (!present[i]) out.push_back(kEntryNames[i]);
    return out;
}

Result<DriveReport> driveProjectM(const ProjectMApi& api, const Json& feed, const std::vector<float>& pcm, const DriveOptions& opt) {
    using R = Result<DriveReport>;
    if (auto miss = missingProjectMEntryPoints(api); !miss.empty()) {
        std::string names;
        for (const auto& m : miss) names += (names.empty() ? "" : ", ") + m;
        return R::fail("projectm.missing_entry_point", "missing entry points: " + names);
    }
    auto sum = validateVisualFeed(feed);
    if (!sum) return sum.error();
    const VisualFeedSummary& s = sum.value();
    if (opt.width < 16 || opt.width > 8192 || opt.height < 16 || opt.height > 8192)
        return R::fail("projectm.bad_size", "frame size must be within 16..8192");
    const std::size_t ch = static_cast<std::size_t>(s.channels);
    if (pcm.size() != s.samples * ch) return R::fail("projectm.pcm_mismatch", "PCM length does not match the feed's audio");

    // Preset per cue frame: the last section cue in a frame wins.
    std::vector<std::pair<std::size_t, std::size_t>> loads;  // (frame, section)
    for (std::size_t k = 0; k < s.sectionCues; ++k) {
        const std::size_t fr = static_cast<std::size_t>(feed["sectionCues"].asArray()[k]["frame"].asInt());
        if (!loads.empty() && loads.back().first == fr) loads.back().second = k;
        else loads.push_back({fr, k});
    }
    const std::size_t frames = opt.maxFrames == 0 ? s.frames : std::min(opt.maxFrames, s.frames);

    void* h = api.create();
    if (!h) return R::fail("projectm.create_failed", "projectm_create returned no instance (is an OpenGL 3.3 context current?)");
    struct Guard { const ProjectMApi& a; void* h; ~Guard() { a.destroy(h); } } guard{api, h};

    DriveReport rep;
    int major = 0, minor = 0, patch = 0;
    api.getVersionComponents(&major, &minor, &patch);
    rep.version = std::to_string(major) + "." + std::to_string(minor) + "." + std::to_string(patch);
    api.setWindowSize(h, opt.width, opt.height);
    api.setPresetLocked(h, true);
    std::size_t next = 0;
    for (std::size_t f = 0; f < frames; ++f) {
        const std::size_t a = feedFrameStart(f, s.sampleRate, s.fps);
        const std::size_t b = std::min(feedFrameStart(f + 1, s.sampleRate, s.fps), s.samples);
        api.pcmAddFloat(h, pcm.data() + a * ch, static_cast<unsigned int>(b - a), static_cast<int>(ch));
        rep.samplesSubmitted += b - a;
        while (next < loads.size() && loads[next].first < f) ++next;
        if (next < loads.size() && loads[next].first == f && !opt.presets.empty()) {
            const std::size_t sec = loads[next].second;
            const std::string& p = opt.presets[sec % opt.presets.size()];
            api.loadPresetFile(h, p.c_str(), false);
            rep.presetLoads.push_back({f, sec, p});
        }
        api.renderFrame(h);
        ++rep.framesRendered;
        if (opt.afterFrame) {
            if (auto st = opt.afterFrame(f); !st) return st.error();
        }
    }
    return rep;
}

}  // namespace mg::exporter
