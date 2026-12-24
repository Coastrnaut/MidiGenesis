// MG-294 runtime-loaded FluidSynth backend (through a function table) and instrument preview. Pure C++20.
#include "midigenesis/export/fluidsynth.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <utility>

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
        "fluid_synth_pitch_bend", "fluid_synth_write_float", "fluid_version_str", "fluid_synth_channel_pressure",
        "fluid_synth_key_pressure"};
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
    bindOne(a.channelPressure, r, "fluid_synth_channel_pressure");
    bindOne(a.keyPressure, r, "fluid_synth_key_pressure");
    bindOne(a.setChannelType, r, "fluid_synth_set_channel_type");  // optional: see FluidApi
}

std::vector<std::string> FluidApi::missing() const {
    const bool bound[] = {newSettings != nullptr, deleteSettings != nullptr, settingsSetnum != nullptr,
                          settingsSetint != nullptr, newSynth != nullptr, deleteSynth != nullptr, sfload != nullptr,
                          programChange != nullptr, bankSelect != nullptr, noteon != nullptr, noteoff != nullptr,
                          cc != nullptr, pitchBend != nullptr, writeFloat != nullptr, versionStr != nullptr,
                          channelPressure != nullptr, keyPressure != nullptr};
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

// channels: 16, or more for a song with more sounds (MG-3544).
Status openSession(FluidSession& s, double sampleRate, double gain, int channels = 16) {
    s.settings = s.api.newSettings();
    if (!s.settings) return Status::fail("fluidsynth.settings_failed", "FluidSynth settings could not be created");
    if (s.api.settingsSetnum(s.settings, "synth.sample-rate", sampleRate) != 0)
        return Status::fail("fluidsynth.settings_failed", "FluidSynth refused the sample rate");
    (void)s.api.settingsSetnum(s.settings, "synth.gain", std::clamp(gain, 0.05, 2.0));
    (void)s.api.settingsSetint(s.settings, "synth.reverb.active", 0);
    (void)s.api.settingsSetint(s.settings, "synth.chorus.active", 0);
    (void)s.api.settingsSetint(s.settings, "synth.cpu-cores", 1);
    const int groups = (channels + 15) / 16;
    (void)s.api.settingsSetint(s.settings, "synth.polyphony", 256 * groups);
    if (groups > 1 && s.api.settingsSetint(s.settings, "synth.midi-channels", 16 * groups) != 0)
        return Status::fail("fluidsynth.settings_failed", "FluidSynth refused " + std::to_string(16 * groups) + " channels");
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

// ---------------- a channel for each sound (MG-3544) ----------------
namespace {
constexpr int kDrumChannel = 9, kDrumBank = 128;
constexpr int kChannelGroup = 16;   // channels of a MIDI cable; FluidSynth adds channels in such groups
constexpr int kMostChannels = 256;  // the most that FluidSynth gives one synthesizer

bool isHeard(const Track& t, bool anySolo, bool respectMute) { return !(respectMute && (t.muted || (anySolo && !t.solo))); }

std::vector<bool> heardTracks(const Composition& c, bool respectMute) {
    const bool anySolo = std::any_of(c.tracks.begin(), c.tracks.end(), [](const Track& t) { return t.solo; });
    std::vector<bool> heard;
    for (const Track& t : c.tracks) heard.push_back(isHeard(t, anySolo, respectMute));
    return heard;
}

// What a track does to its channel: the values of its program and of each controller, with the time they are set.
constexpr int kProgramValue = 128;  // the controllers are 0 to 127
constexpr int kPressureValue = 129;  // MG-4125: channel pressure is heard on the whole channel, like a controller
struct ChannelUse {
    std::map<int, std::vector<std::pair<Tick, int>>> values;
    bool bends = false;
    Tick end = 0;  // of the last note
};

ChannelUse channelUseOf(const Track& t) {
    ChannelUse use;
    use.values[kProgramValue].push_back({0, t.program});
    for (const ControlEvent& e : t.controls) {
        if (e.type == ControlType::ProgramChange) use.values[kProgramValue].push_back({e.tick, e.a});
        if (e.type == ControlType::ControlChange) use.values[e.a].push_back({e.tick, e.b});
        if (e.type == ControlType::ChannelPressure) use.values[kPressureValue].push_back({e.tick, e.b});
        if (e.type == ControlType::PitchBend) use.bends = true;
    }
    for (auto& [what, steps] : use.values) std::stable_sort(steps.begin(), steps.end(), [](const auto& x, const auto& y) { return x.first < y.first; });
    for (const Note& n : t.notes) use.end = std::max(use.end, n.start + n.duration);
    return use;
}

// True when both have set the value and the two differ at some time before `end`.
bool differBefore(Tick end, const std::vector<std::pair<Tick, int>>& a, const std::vector<std::pair<Tick, int>>& b) {
    std::size_t i = 0, j = 0;  // how many steps of a and b are done
    while (i < a.size() || j < b.size()) {
        const Tick now = i == a.size() ? b[j].first : j == b.size() ? a[i].first : std::min(a[i].first, b[j].first);
        if (now >= end) return false;
        while (i < a.size() && a[i].first == now) ++i;
        while (j < b.size() && b[j].first == now) ++j;
        if (i > 0 && j > 0 && a[i - 1].second != b[j - 1].second) return true;
    }
    return false;
}

// Two tracks share a channel as the MIDI file says, unless one would change the sound of the other: at some time they want another
// program or another value of the same controller, or both bend. The pedal of one piano hand so still holds the other hand.
bool mayShareChannel(const ChannelUse& a, const ChannelUse& b) {
    if (a.bends && b.bends) return false;
    for (const auto& [what, steps] : a.values) {
        const auto other = b.values.find(what);
        if (other != b.values.end() && differBefore(std::min(a.end, b.end), steps, other->second)) return false;
    }
    return true;
}

// The channel each track is played on. A track keeps its own channel unless it may not share it with a track there; then it gets
// the next free one, above 15 when these are taken. Tracks without notes keep their channel: their controllers act there.
std::vector<int> playedChannels(const Composition& c, bool respectMute) {
    const std::vector<bool> heard = heardTracks(c, respectMute);
    std::vector<int> channels;
    std::map<int, std::vector<ChannelUse>> taken;  // an entry without tracks: a channel of the song itself
    for (const Track& t : c.tracks) {
        channels.push_back(std::clamp(t.channel, 0, kChannelGroup - 1));
        taken[channels.back()];
    }
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        if (c.tracks[i].notes.empty() || !heard[i]) continue;
        const ChannelUse use = channelUseOf(c.tracks[i]);
        const auto& there = taken[channels[i]];
        if (!std::all_of(there.begin(), there.end(), [&](const ChannelUse& other) { return mayShareChannel(other, use); })) {
            const bool drums = channels[i] == kDrumChannel;
            int free = 0;  // the tenth channel of each group stays for drums; drums may use any channel
            while (taken.count(free) || (!drums && free % kChannelGroup == kDrumChannel)) ++free;
            channels[i] = free;
        }
        taken[channels[i]].push_back(use);
    }
    return channels;
}

// Many sounds together can be too loud: one factor for the whole song, so that the balance of the tracks stays.
void turnDownToFit(std::vector<float>& samples) {
    constexpr float kLoudest = 0.9f;
    float peak = 0.0f;
    for (float v : samples) peak = std::max(peak, std::fabs(v));
    if (peak <= kLoudest) return;
    const float factor = kLoudest / peak;
    for (auto& v : samples) v *= factor;
}
}  // namespace

// MG-3483: RIFF "sfbk", then the LIST chunk of type INFO; its sub-chunks are walked for ifil (two little-endian 16-bit
// words, major and minor). Anything else gives "unknown".
std::string soundFontFileVersion(const std::string& path) {
    const std::string unknown = "unknown";
    std::ifstream in(pathFromUtf8(path), std::ios::binary);
    if (!in) return unknown;
    std::string h(4096, '\0');
    in.read(h.data(), static_cast<std::streamsize>(h.size()));
    h.resize(static_cast<std::size_t>(in.gcount()));
    const auto u32 = [&h](std::size_t at) {
        return std::uint32_t(std::uint8_t(h[at])) | std::uint32_t(std::uint8_t(h[at + 1])) << 8 |
               std::uint32_t(std::uint8_t(h[at + 2])) << 16 | std::uint32_t(std::uint8_t(h[at + 3])) << 24;
    };
    if (h.size() < 24 || h.compare(0, 4, "RIFF") != 0 || h.compare(8, 4, "sfbk") != 0 || h.compare(12, 4, "LIST") != 0 ||
        h.compare(20, 4, "INFO") != 0)
        return unknown;
    const std::size_t end = std::min<std::size_t>(h.size(), std::size_t(20) + u32(16));
    for (std::size_t at = 24; at + 8 <= end;) {
        const std::uint32_t size = u32(at + 4);
        if (h.compare(at, 4, "ifil") == 0) {
            if (size != 4 || at + 12 > end) return unknown;
            const unsigned major = std::uint8_t(h[at + 8]) | unsigned(std::uint8_t(h[at + 9])) << 8;
            const unsigned minor = std::uint8_t(h[at + 10]) | unsigned(std::uint8_t(h[at + 11])) << 8;
            char text[16];
            std::snprintf(text, sizeof text, "%u.%02u", major, minor);
            return text;
        }
        at += 8 + std::size_t(size) + (size & 1u);  // chunks are padded to an even size
    }
    return unknown;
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

std::optional<SoundFontUse> FluidSynthBackend::soundFont() const {
    return SoundFontUse{pathToUtf8(pathFromUtf8(cfg_.soundFontPath).filename()), sha_, cfg_.soundFontLicence,
                        soundFontFileVersion(cfg_.soundFontPath)};
}

std::string FluidSynthBackend::nameFor(const Composition& c, const audio::RenderOptions& opt) const {
    const std::vector<bool> heard = heardTracks(c, opt.respectMute);
    const std::vector<int> channels = playedChannels(c, opt.respectMute);
    std::map<int, int> programs;  // of the channels with notes
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        if (channels[i] != std::clamp(c.tracks[i].channel, 0, kChannelGroup - 1)) return name() + "+own-channels";
        if (heard[i] && !c.tracks[i].notes.empty()) programs[channels[i]] = c.tracks[i].program;
    }
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {  // a track without notes gave its program to such a channel before
        const auto program = programs.find(channels[i]);
        if (heard[i] && c.tracks[i].notes.empty() && program != programs.end() && program->second != c.tracks[i].program) return name() + "+own-channels";
    }
    return name();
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
    if (endSec > opt.maxSeconds)  // MG-1607: the value and the limit
        return R::fail("audio.too_long", "render lasts " + std::to_string(static_cast<long long>(std::ceil(endSec))) + " seconds, limit " +
                                             std::to_string(static_cast<long long>(opt.maxSeconds)) + " seconds");
    const FluidApi& api = *api_;

    // MG-3544: tracks that would disturb each other on one channel get channels of their own.
    const std::vector<int> channels = playedChannels(c, opt.respectMute);
    const std::vector<bool> heard = heardTracks(c, opt.respectMute);  // the same mute and solo rule as the oscillator (MG-097)
    int channelCount = kChannelGroup;
    bool moved = false;
    std::set<int> sounding;  // channels with notes
    for (std::size_t i = 0; i < channels.size(); ++i) {
        channelCount = std::max(channelCount, channels[i] + 1);
        moved = moved || channels[i] != std::clamp(c.tracks[i].channel, 0, kChannelGroup - 1);
        if (heard[i] && !c.tracks[i].notes.empty()) sounding.insert(channels[i]);
    }
    if (channelCount > kMostChannels)
        return R::fail("fluidsynth.too_many_sounds", "the song has too many tracks with a sound of their own: FluidSynth plays at most " +
                                                         std::to_string(kMostChannels) + " channels at once; mute some tracks");
    FluidSession s(api);
    if (auto st = openSession(s, double(opt.sampleRate), cfg_.gain, channelCount); !st) return st.error();
    if (api.sfload(s.synth, cfg_.soundFontPath.c_str(), 1) < 0)
        return R::fail("soundfont.load_failed", "FluidSynth could not load the SoundFont");

    std::map<StableId, int> channelOfNote;  // the notes of heard tracks
    // kind: 0 program, 1 note off, 2 note on, 3 CC, 4 bend, 5 channel pressure, 6 key pressure (MG-4125)
    struct Ev { std::size_t sample; int kind; int a, b, ch; };
    std::vector<Ev> evs;
    auto toSample = [&](Tick t) { return static_cast<std::size_t>(std::llround(c.timeMap.tickToSeconds(t) * opt.sampleRate)); };
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        const Track& t = c.tracks[i];
        if (!heard[i]) continue;
        const int ch = channels[i];
        for (const auto& n : t.notes) channelOfNote[n.id] = ch;
        // A track without notes does not give its program to a channel that another track plays.
        if (!t.notes.empty() || !sounding.count(ch)) {
            const bool drums = t.channel == kDrumChannel;
            if (drums && ch != kDrumChannel && api.setChannelType) (void)api.setChannelType(s.synth, ch, kFluidDrumChannelType);
            if (ch != kDrumChannel) (void)api.bankSelect(s.synth, ch, drums ? kDrumBank : 0);
            (void)api.programChange(s.synth, ch, std::clamp(t.program, 0, 127));
        }
        for (const auto& ce : t.controls) {
            switch (ce.type) {
                case ControlType::ProgramChange: evs.push_back({toSample(ce.tick), 0, std::clamp(ce.a, 0, 127), 0, ch}); break;
                case ControlType::ControlChange: evs.push_back({toSample(ce.tick), 3, std::clamp(ce.a, 0, 127), std::clamp(ce.b, 0, 127), ch}); break;
                case ControlType::PitchBend: evs.push_back({toSample(ce.tick), 4, std::clamp(ce.b + 8192, 0, 16383), 0, ch}); break;
                case ControlType::ChannelPressure: evs.push_back({toSample(ce.tick), 5, std::clamp(ce.b, 0, 127), 0, ch}); break;
                case ControlType::PolyPressure: evs.push_back({toSample(ce.tick), 6, std::clamp(ce.a, 0, 127), std::clamp(ce.b, 0, 127), ch}); break;
            }
        }
    }
    for (const auto& e : schedule(c, opt.sampleRate)) {
        const auto it = channelOfNote.find(e.note);
        if (it == channelOfNote.end()) continue;
        evs.push_back({e.sample, e.noteOn ? 2 : 1, std::clamp(e.pitch, 0, 127), std::clamp(e.velocity, 1, 127), it->second});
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
            case 5: (void)api.channelPressure(s.synth, e.ch, e.a); break;
            case 6: (void)api.keyPressure(s.synth, e.ch, e.a, e.b); break;
            default: break;
        }
    }
    renderTo(frames);
    if (moved) turnDownToFit(b.samples);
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

std::string channelConflictText(const Composition& song) {
    std::set<int> sounding;  // channels with notes; a track without notes changes the sound there too
    for (const auto& t : song.tracks)
        if (!t.notes.empty()) sounding.insert(t.channel);
    Composition heard;
    for (const auto& t : song.tracks)
        if (sounding.count(t.channel)) {
            Track part;
            part.id = t.id;
            part.name = t.name;
            part.channel = t.channel;
            part.program = t.program;
            heard.tracks.push_back(std::move(part));
        }
    const auto conflicts = channelProgramConflicts(heard);
    if (conflicts.empty()) return {};
    std::size_t count = 0;
    for (const auto& conflict : conflicts) count += conflict.tracks.size();
    const auto& first = conflicts.front();
    const auto other = std::find_if(first.tracks.begin(), first.tracks.end(), [&](const auto& t) { return t.second != first.tracks.front().second; });
    return std::to_string(count) + " tracks share a MIDI channel with a track that has another instrument, first '" + heard.findTrack(first.tracks.front().first)->name +
           "' and '" + heard.findTrack(other->first)->name + "' on channel " + std::to_string(first.channel + 1) +
           ". A single synthesizer that plays the MIDI file gives them one sound; in a DAW, give each track its own instrument.";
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
