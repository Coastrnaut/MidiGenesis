// MG-294 runtime-loaded FluidSynth backend (through a function table) and instrument preview. Pure C++20.
#include "midigenesis/export/fluidsynth.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <map>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"

namespace mg::exporter {

namespace fs = std::filesystem;

// ---------------- table binding ----------------
const std::vector<std::string>& requiredFluidSymbols() {
    static const std::vector<std::string> names = {
        "new_fluid_settings", "delete_fluid_settings", "fluid_settings_setnum", "fluid_settings_setint",
        "new_fluid_synth", "delete_fluid_synth", "fluid_synth_sfload", "fluid_synth_program_change",
        "fluid_synth_bank_select", "fluid_synth_noteon", "fluid_synth_noteoff", "fluid_synth_cc",
        "fluid_synth_pitch_bend", "fluid_synth_write_float", "fluid_version_str"};
    return names;
}

namespace {
template <typename F>
void bindOne(F& slot, const std::function<void*(const char*)>& resolve, const char* name) {
    void* p = resolve(name);
    slot = p ? reinterpret_cast<F>(p) : nullptr;
}
}  // namespace

void bindFluidApi(FluidApi& a, const std::function<void*(const char*)>& r) {
    bindOne(a.newSettings, r, "new_fluid_settings");
    bindOne(a.deleteSettings, r, "delete_fluid_settings");
    bindOne(a.settingsSetnum, r, "fluid_settings_setnum");
    bindOne(a.settingsSetint, r, "fluid_settings_setint");
    bindOne(a.newSynth, r, "new_fluid_synth");
    bindOne(a.deleteSynth, r, "delete_fluid_synth");
    bindOne(a.sfload, r, "fluid_synth_sfload");
    bindOne(a.programChange, r, "fluid_synth_program_change");
    bindOne(a.bankSelect, r, "fluid_synth_bank_select");
    bindOne(a.noteon, r, "fluid_synth_noteon");
    bindOne(a.noteoff, r, "fluid_synth_noteoff");
    bindOne(a.cc, r, "fluid_synth_cc");
    bindOne(a.pitchBend, r, "fluid_synth_pitch_bend");
    bindOne(a.writeFloat, r, "fluid_synth_write_float");
    bindOne(a.versionStr, r, "fluid_version_str");
}

std::vector<std::string> FluidApi::missing() const {
    const bool bound[] = {newSettings != nullptr, deleteSettings != nullptr, settingsSetnum != nullptr,
                          settingsSetint != nullptr, newSynth != nullptr, deleteSynth != nullptr, sfload != nullptr,
                          programChange != nullptr, bankSelect != nullptr, noteon != nullptr, noteoff != nullptr,
                          cc != nullptr, pitchBend != nullptr, writeFloat != nullptr, versionStr != nullptr};
    std::vector<std::string> out;
    const auto& names = requiredFluidSymbols();
    for (std::size_t i = 0; i < names.size(); ++i)
        if (!bound[i]) out.push_back(names[i]);
    return out;
}

int fluidMajorVersion(const std::string& v) {
    std::size_t i = 0;
    int major = 0;
    while (i < v.size() && std::isdigit(static_cast<unsigned char>(v[i])) && i < 6) major = major * 10 + (v[i++] - '0');
    return i == 0 ? -1 : major;
}

// ---------------- SoundFont inspection and approval ----------------
Result<SoundFontInfo> inspectSoundFont(const std::string& path, std::uint64_t maxBytes) {
    using R = Result<SoundFontInfo>;
    std::error_code ec;
    fs::path p = pathFromUtf8(path);
    if (path.empty() || !fs::exists(p, ec)) return R::fail("soundfont.missing", "SoundFont file not found: " + path);
    if (!fs::is_regular_file(p, ec)) return R::fail("soundfont.invalid", "SoundFont path is not a regular file");
    auto size = fs::file_size(p, ec);
    if (ec || size < 12) return R::fail("soundfont.invalid", "SoundFont file is too small to be a RIFF sfbk file");
    if (size > maxBytes) return R::fail("soundfont.invalid", "SoundFont file exceeds the size bound");
    char head[12] = {};
    {
        std::ifstream in(p, std::ios::binary);
        if (!in.read(head, 12)) return R::fail("soundfont.invalid", "SoundFont file could not be read");
    }
    if (std::string(head, 4) != "RIFF" || std::string(head + 8, 4) != "sfbk")
        return R::fail("soundfont.invalid", "not a SoundFont 2 file (RIFF sfbk header missing)");
    auto bytes = midi::readFileBytes(path, static_cast<std::size_t>(maxBytes));
    if (!bytes) return R::fail("soundfont.invalid", "SoundFont file could not be read: " + bytes.error().message);
    return SoundFontInfo{path, static_cast<std::uint64_t>(size), sha256Hex(bytes.value())};
}

const SoundFontEntry* findApproval(const std::vector<SoundFontEntry>& m, const std::string& sha) {
    auto lower = [](std::string s) {
        std::transform(s.begin(), s.end(), s.begin(), [](unsigned char ch) { return char(std::tolower(ch)); });
        return s;
    };
    const std::string want = lower(sha);
    if (want.size() != 64) return nullptr;
    for (const auto& e : m)
        if (e.approved && lower(e.sha256) == want) return &e;
    return nullptr;
}

namespace {
// Owns a settings + synth pair and releases them in the required order (synth before settings).
struct FluidSession {
    const FluidApi& api;
    void* settings = nullptr;
    void* synth = nullptr;
    explicit FluidSession(const FluidApi& a) : api(a) {}
    ~FluidSession() {
        if (synth) api.deleteSynth(synth);
        if (settings) api.deleteSettings(settings);
    }
    FluidSession(const FluidSession&) = delete;
    FluidSession& operator=(const FluidSession&) = delete;
};

Status openSession(FluidSession& s, double sampleRate, double gain) {
    s.settings = s.api.newSettings();
    if (!s.settings) return Status::fail("fluidsynth.settings_failed", "FluidSynth settings could not be created");
    if (s.api.settingsSetnum(s.settings, "synth.sample-rate", sampleRate) != 0)
        return Status::fail("fluidsynth.settings_failed", "FluidSynth refused the sample rate");
    (void)s.api.settingsSetnum(s.settings, "synth.gain", std::clamp(gain, 0.05, 2.0));
    (void)s.api.settingsSetint(s.settings, "synth.reverb.active", 0);
    (void)s.api.settingsSetint(s.settings, "synth.chorus.active", 0);
    (void)s.api.settingsSetint(s.settings, "synth.cpu-cores", 1);
    (void)s.api.settingsSetint(s.settings, "synth.polyphony", 256);
    s.synth = s.api.newSynth(s.settings);
    if (!s.synth) return Status::fail("fluidsynth.synth_failed", "FluidSynth synthesizer could not be created");
    return okStatus();
}
}  // namespace

Status probeSoundFont(const FluidApi& api, const std::string& sf) {
    if (!api.missing().empty()) return Status::fail("fluidsynth.unavailable", "FluidSynth entry points missing");
    FluidSession s(api);
    if (auto st = openSession(s, 44100.0, 0.6); !st) return st;
    if (api.sfload(s.synth, sf.c_str(), 1) < 0) return Status::fail("soundfont.load_failed", "FluidSynth could not load the SoundFont");
    return okStatus();
}

// ---------------- backend ----------------
FluidSynthBackend::FluidSynthBackend(std::shared_ptr<const FluidApi> api, FluidSynthConfig cfg, std::string sha)
    : api_(std::move(api)), cfg_(std::move(cfg)), sha_(std::move(sha)) {}

std::string FluidSynthBackend::version() const {
    if (!api_ || !api_->versionStr) return "unknown";
    const char* v = api_->versionStr();
    return v ? std::string(v) : std::string("unknown");
}

std::string FluidSynthBackend::name() const {
    std::string file = pathToUtf8(pathFromUtf8(cfg_.soundFontPath).filename());
    return "fluidsynth-" + version() + "/" + file + "#" + sha_.substr(0, 12);
}

bool FluidSynthBackend::available(std::string* why) const {
    if (!api_) { if (why) *why = "FluidSynth library not loaded"; return false; }
    auto miss = api_->missing();
    if (!miss.empty()) {
        if (why) {
            *why = "FluidSynth entry points missing:";
            for (const auto& m : miss) *why += " " + m;
        }
        return false;
    }
    if (cfg_.soundFontPath.empty()) { if (why) *why = "no SoundFont configured"; return false; }
    return true;
}

Result<audio::Buffer> FluidSynthBackend::render(const Composition& c, const audio::RenderOptions& opt) const {
    using R = Result<audio::Buffer>;
    std::string why;
    if (!available(&why)) return R::fail("fluidsynth.unavailable", why);
    if (opt.sampleRate < 8000 || opt.sampleRate > 192000) return R::fail("audio.bad_rate", "sample rate must be 8000..192000");
    const double endSec = c.timeMap.tickToSeconds(c.endTick()) + opt.tailSeconds;
    if (endSec > opt.maxSeconds) return R::fail("audio.too_long", "render exceeds maximum duration");
    const FluidApi& api = *api_;

    FluidSession s(api);
    if (auto st = openSession(s, double(opt.sampleRate), cfg_.gain); !st) return st.error();
    if (api.sfload(s.synth, cfg_.soundFontPath.c_str(), 1) < 0)
        return R::fail("soundfont.load_failed", "FluidSynth could not load the SoundFont");

    // Active tracks: identical mute/solo rule to the oscillator (MG-097).
    const bool anySolo = std::any_of(c.tracks.begin(), c.tracks.end(), [](const Track& t) { return t.solo; });
    std::map<StableId, bool> activeNote;
    struct Ev { std::size_t sample; int kind; int a, b, ch; };  // kind: 0 control, 1 note off, 2 note on, 3 CC, 4 bend
    std::vector<Ev> evs;
    auto toSample = [&](Tick t) { return static_cast<std::size_t>(std::llround(c.timeMap.tickToSeconds(t) * opt.sampleRate)); };
    for (const auto& t : c.tracks) {
        const bool active = !(opt.respectMute && (t.muted || (anySolo && !t.solo)));
        for (const auto& n : t.notes) activeNote[n.id] = active;
        if (!active) continue;
        const int ch = std::clamp(t.channel, 0, 15);
        if (ch != 9) (void)api.bankSelect(s.synth, ch, 0);
        (void)api.programChange(s.synth, ch, std::clamp(t.program, 0, 127));
        for (const auto& ce : t.controls) {
            switch (ce.type) {
                case ControlType::ProgramChange: evs.push_back({toSample(ce.tick), 0, std::clamp(ce.a, 0, 127), 0, ch}); break;
                case ControlType::ControlChange: evs.push_back({toSample(ce.tick), 3, std::clamp(ce.a, 0, 127), std::clamp(ce.b, 0, 127), ch}); break;
                case ControlType::PitchBend: evs.push_back({toSample(ce.tick), 4, std::clamp(ce.b + 8192, 0, 16383), 0, ch}); break;
                default: break;  // pressure messages are not part of the bound table
            }
        }
    }
    for (const auto& e : schedule(c, opt.sampleRate)) {
        auto it = activeNote.find(e.note);
        if (it == activeNote.end() || !it->second) continue;
        evs.push_back({e.sample, e.noteOn ? 2 : 1, std::clamp(e.pitch, 0, 127), std::clamp(e.velocity, 1, 127), std::clamp(e.channel, 0, 15)});
    }
    // Controls before note offs before note ons at the same sample; otherwise schedule order is kept.
    std::stable_sort(evs.begin(), evs.end(), [](const Ev& x, const Ev& y) {
        if (x.sample != y.sample) return x.sample < y.sample;
        auto rank = [](int k) { return k == 1 ? 1 : (k == 2 ? 2 : 0); };
        return rank(x.kind) < rank(y.kind);
    });

    audio::Buffer b;
    b.sampleRate = opt.sampleRate;
    b.channels = 2;
    std::size_t frames = static_cast<std::size_t>(std::llround(endSec * opt.sampleRate));
    if (!evs.empty()) frames = std::max(frames, evs.back().sample);
    b.samples.assign(frames * 2, 0.0f);
    std::size_t pos = 0;
    auto renderTo = [&](std::size_t target) {
        target = std::min(target, frames);
        while (pos < target) {
            int n = static_cast<int>(std::min<std::size_t>(target - pos, 4096));
            float* base = b.samples.data() + pos * 2;
            (void)api.writeFloat(s.synth, n, base, 0, 2, base, 1, 2);
            pos += static_cast<std::size_t>(n);
        }
    };
    for (const auto& e : evs) {
        renderTo(e.sample);
        switch (e.kind) {
            case 0: (void)api.programChange(s.synth, e.ch, e.a); break;
            case 1: (void)api.noteoff(s.synth, e.ch, e.a); break;
            case 2: (void)api.noteon(s.synth, e.ch, e.a, e.b); break;
            case 3: (void)api.cc(s.synth, e.ch, e.a, e.b); break;
            case 4: (void)api.pitchBend(s.synth, e.ch, e.a); break;
            default: break;
        }
    }
    renderTo(frames);
    if (opt.limiter)
        for (auto& v : b.samples) v = static_cast<float>(0.98 * std::tanh(double(v)));
    return b;
}

// ---------------- identity and preview ----------------
std::string InstrumentIdentity::str() const {
    return instrumentSet + "|ch" + std::to_string(channel) + "|bank" + std::to_string(bank) + "|prog" + std::to_string(program);
}

InstrumentIdentity instrumentIdentity(const SynthBackend& backend, const Track& t) {
    InstrumentIdentity id;
    id.instrumentSet = backend.name();
    id.channel = std::clamp(t.channel, 0, 15);
    id.bank = id.channel == 9 ? 128 : 0;
    id.program = std::clamp(t.program, 0, 127);
    return id;
}

std::vector<ChannelConflict> channelProgramConflicts(const Composition& c) {
    std::map<int, std::vector<std::pair<StableId, int>>> byChannel;
    for (const auto& t : c.tracks) byChannel[std::clamp(t.channel, 0, 15)].push_back({t.id, t.program});
    std::vector<ChannelConflict> out;
    for (auto& [ch, list] : byChannel) {
        bool differs = std::any_of(list.begin(), list.end(), [&](const auto& p) { return p.second != list.front().second; });
        if (differs) out.push_back({ch, list});
    }
    return out;
}

namespace {
int roleCenter(TrackRole r) {
    switch (r) {
        case TrackRole::Bass: return 40;
        case TrackRole::Lead: case TrackRole::Winds: return 72;
        case TrackRole::Arpeggio: return 67;
        case TrackRole::Pad: case TrackRole::Strings: case TrackRole::Chords: case TrackRole::Brass: return 60;
        case TrackRole::Guitar: return 55;
        default: return 60;
    }
}
}  // namespace

Result<Composition> makeInstrumentPreview(const Composition& c, const PreviewRequest& r) {
    using R = Result<Composition>;
    const Track* src = nullptr;
    for (const auto& t : c.tracks)
        if (t.id == r.trackId) src = &t;
    if (!src) return R::fail("preview.no_track", "no track with that id");
    if (r.programOverride < -1 || r.programOverride > 127) return R::fail("preview.bad_program", "program must be 0..127");

    Composition p;
    p.title = "Instrument preview: " + src->name;
    Track t;
    t.id = p.allocateId();
    t.name = src->name;
    t.role = src->role;
    t.channel = src->channel;
    t.program = r.programOverride >= 0 ? r.programOverride : src->program;
    t.engine = "instrument_preview";

    if (r.mode == PreviewMode::Excerpt) {
        p.timeMap = c.timeMap;
        const Tick limit = c.timeMap.barToTick(std::max(1, r.bars));
        for (const auto& n : src->notes) {
            if (n.start >= limit) continue;
            Note m = n;
            m.id = p.allocateId();
            m.duration = std::min(n.end(), limit) - n.start;
            m.locked = false;
            if (m.duration > 0) t.notes.push_back(m);
        }
        for (const auto& ce : src->controls)
            if (ce.tick < limit && !(ce.type == ControlType::ProgramChange && r.programOverride >= 0)) t.controls.push_back(ce);
        if (!t.notes.empty()) {
            t.sortEvents();
            p.tracks.push_back(t);
            return p;
        }
        t.controls.clear();
        p.timeMap = TimeMap(c.timeMap.ppq());
    }

    p.timeMap.setTempo(0, r.tempoBpm > 0 ? r.tempoBpm : 100.0);
    const Tick q = p.timeMap.ppq();
    auto add = [&](Tick start, Tick dur, int pitch) { t.notes.push_back({p.allocateId(), start, dur, std::clamp(pitch, 0, 127), 90}); };
    if (t.channel == 9) {
        std::map<int, int> counts;
        for (const auto& n : src->notes) ++counts[n.pitch];
        std::vector<std::pair<int, int>> byUse(counts.begin(), counts.end());
        std::stable_sort(byUse.begin(), byUse.end(), [](auto& a, auto& b) { return a.second > b.second; });
        std::vector<int> keys;
        for (std::size_t i = 0; i < byUse.size() && keys.size() < 4; ++i) keys.push_back(byUse[i].first);
        if (keys.empty()) keys = {36, 38, 42};
        for (int i = 0; i < 16; ++i) add(Tick(i) * q / 2, q / 4, keys[std::size_t(i) % keys.size()]);
    } else {
        int center = roleCenter(src->role);
        if (!src->notes.empty()) {
            std::vector<int> ps;
            for (const auto& n : src->notes) ps.push_back(n.pitch);
            std::sort(ps.begin(), ps.end());
            center = ps[ps.size() / 2];
        }
        const int root = std::clamp(center, 24, 96);
        const int steps[] = {0, 4, 7, 12};
        for (int i = 0; i < 4; ++i) add(Tick(i) * q, q, root + steps[i]);
        for (int s : {0, 4, 7}) add(4 * q, 4 * q, root + s);
    }
    t.sortEvents();
    p.tracks.push_back(t);
    return p;
}

}  // namespace mg::exporter
