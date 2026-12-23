// MG-524 export assistant (see include/midigenesis/export/export_assistant.h). Qt-free; no network.
#include "midigenesis/export/export_assistant.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <map>
#include <set>

#include "midigenesis/core/fs.h"
#include "midigenesis/export/audio.h"
#include "midigenesis/export/fluidsynth.h"
#include "midigenesis/export/package.h"
#include "midigenesis/export/production_midi.h"
#include "midigenesis/export/soundfont_record.h"
#include "midigenesis/midi/smf.h"

namespace mg::exporter {

namespace fs = std::filesystem;

std::vector<std::string> AssistantPlan::existing() const {
    std::vector<std::string> out;
    for (const auto& f : files)
        if (f.exists) out.push_back(f.relative);
    return out;
}

bool AssistantPlan::sameTarget(const AssistantPlan& other) const {
    return directory == other.directory && std::equal(files.begin(), files.end(), other.files.begin(), other.files.end(), [](const AssistantFile& a, const AssistantFile& b) {
               return a.relative == b.relative && a.exists == b.exists && a.state == b.state;
           });
}

namespace {
// The size and the time of the last change of an existing file.
std::string fileState(const fs::path& p) {
    std::error_code ec;
    const auto size = fs::file_size(p, ec);
    const std::string bytes = ec ? "?" : std::to_string(size);
    const auto time = fs::last_write_time(p, ec);
    // libc++ keeps file_clock ticks in __int128, which has no std::to_string; MSVC and libstdc++ use 64 bits, where
    // the cast changes nothing.
    return bytes + "/" + (ec ? "?" : std::to_string(static_cast<long long>(time.time_since_epoch().count())));
}
ProductionOptions productionOptions(const Composition& c, const AssistantChoice& choice, const std::string& name) {
    ProductionOptions opt;
    opt.name = name;
    // MG-1517: the same "none" map as `midi-export` without --articulations, so stems.json records the same settings.
    if (auto none = builtinArticulationMap("none", c.timeMap.ppq())) opt.articulation = none.value();
    opt.programChanges = choice.programChanges;
    opt.excludeMuted = choice.excludeMuted;
    if (choice.sectionClips) opt.clips = sectionClips(c);
    opt.failAfterFile = choice.failAfterFile;
    return opt;
}
std::string assistantName(const Composition& c, const AssistantChoice& choice) {
    const std::string raw = !choice.name.empty() ? choice.name : (!c.title.empty() ? c.title : std::string("Untitled"));
    return safeFileName(raw);
}
std::string displayName(const Track& t) { return t.name.empty() ? roleName(t.role) : t.name; }
// The stem stem name (without extension) of track `ti`, exactly as the MG-295 export names it.
std::string stemBase(const Composition& c, std::size_t ti) {
    char idx[16];
    std::snprintf(idx, sizeof idx, "%02zu", ti + 1);
    return std::string(idx) + "-" + safeFileName(displayName(c.tracks[ti]));
}
}  // namespace

Result<AssistantPlan> planAssistantExport(const Composition& c, const std::string& parentDir, const AssistantChoice& choice,
                                          const SynthBackend* backend) {
    using R = Result<AssistantPlan>;
    if (!choice.songMidi && !choice.trackMidi && !choice.stemMetadata && !choice.audioPreviews && !choice.sectionClips)
        return R::fail("export.nothing", "nothing is selected to export");
    std::error_code ec;
    const fs::path parent = pathFromUtf8(parentDir);
    if (!fs::is_directory(parent, ec)) return R::fail("production.no_parent", "destination directory does not exist: " + parentDir);
    bool anyEvents = false;
    for (const auto& t : c.tracks) anyEvents = anyEvents || !t.notes.empty() || !t.controls.empty();
    if (!anyEvents) return R::fail("production.empty", "the composition has no notes or controller events");
    AssistantPlan plan;
    plan.name = assistantName(c, choice);
    const ProductionOptions opt = productionOptions(c, choice, plan.name);
    if (choice.sectionClips && opt.clips.empty()) return R::fail("production.clip_range", "the song has no sections");
    auto built = buildProductionSmf(c, opt);  // the options of the run decide which stems exist
    if (!built) return built.error();
    if (choice.excludeMuted)
        if (auto rest = withoutMutedTracks(c); !rest) return rest.error();
    const fs::path dir = parent / pathFromUtf8(plan.name);
    plan.directory = pathToUtf8(dir);
    auto add = [&](const std::string& rel, AssistantKind kind) {
        AssistantFile f;
        f.relative = rel;
        f.kind = kind;
        f.exists = fs::exists(dir / pathFromUtf8(rel), ec);
        if (f.exists) f.state = fileState(dir / pathFromUtf8(rel));
        plan.files.push_back(f);
    };
    std::vector<std::size_t> stems;
    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti)
        if (built.value().stems[ti].excluded.empty()) stems.push_back(ti);
    if (choice.songMidi) add(plan.name + ".mid", AssistantKind::SongMidi);
    if (choice.trackMidi)
        for (auto ti : stems) add("stems/" + stemBase(c, ti) + ".mid", AssistantKind::TrackMidi);
    if (choice.sectionClips) {
        const auto clips = productionClips(c, built.value(), opt);
        if (!clips) return clips.error();
        for (const auto& clip : clips.value())
            for (const auto& [track, rel] : clip.files) add(rel, AssistantKind::SectionClip);
    }
    if (choice.stemMetadata) {
        add("stems.json", AssistantKind::StemMetadata);
        add("daw_import_checklist.md", AssistantKind::StemMetadata);
    }
    if (choice.audioPreviews) {
        // MG-3701: with a SoundFont source each preview is followed by its MG-3522 record.
        const bool records = backend && backend->soundFont().has_value();
        auto preview = [&](const std::string& rel) {
            add(rel, AssistantKind::AudioPreview);
            if (records) add(rel + kSoundFontRecordSuffix, AssistantKind::SoundFontRecord);
        };
        preview("audio/" + plan.name + ".wav");
        for (auto ti : stems) preview("audio/" + stemBase(c, ti) + ".wav");
    }
    return plan;
}

Result<AssistantResult> runAssistantExport(const Composition& c, const std::string& parentDir, const AssistantChoice& choice,
                                           const ConfirmReplace& confirm, const SynthBackend* backend, const AssistantPlan* shown) {
    using R = Result<AssistantResult>;
    auto planned = planAssistantExport(c, parentDir, choice, backend);
    if (!planned) return planned.error();
    AssistantResult res;
    res.plan = std::move(planned).take();
    const auto changed = [] { return R::fail("export.target_changed", "the files in the destination folder changed after they were listed; nothing was written"); };
    if (shown && !shown->sameTarget(res.plan)) return changed();
    const auto existing = res.plan.existing();
    // Explicit overwrite: nothing is written (not even staging) before the person agrees to replace named files.
    if (!existing.empty() && !(confirm && confirm(existing))) {
        res.cancelled = true;
        return res;
    }
    if (shown) {  // the question may have been open for a while
        auto now = planAssistantExport(c, parentDir, choice, backend);
        if (!now) return now.error();
        if (!now.value().sameTarget(res.plan)) return changed();
    }
    std::error_code ec;
    const fs::path parent = pathFromUtf8(parentDir);
    const fs::path dest = pathFromUtf8(res.plan.directory);
    char token[32];
    std::snprintf(token, sizeof token, "%llx", static_cast<unsigned long long>(std::chrono::steady_clock::now().time_since_epoch().count()));
    const fs::path staging = parent / pathFromUtf8("." + res.plan.name + ".assistant-" + token);
    struct Cleanup {
        fs::path p;
        ~Cleanup() { std::error_code e; fs::remove_all(p, e); }
    } cleanup{staging};
    if (!fs::create_directories(staging, ec) || ec) return R::fail("export.io", "cannot create the staging folder: " + ec.message());

    // MIDI and metadata: the MG-295 production export, unchanged, into the staging parent.
    const auto audioPart = [](const AssistantFile& f) { return f.kind == AssistantKind::AudioPreview || f.kind == AssistantKind::SoundFontRecord; };
    const bool needProduction = std::any_of(res.plan.files.begin(), res.plan.files.end(), [&](const AssistantFile& f) { return !audioPart(f); });
    std::set<std::string> produced;
    if (needProduction) {
        auto prod = exportProductionMidi(c, pathToUtf8(staging), productionOptions(c, choice, res.plan.name));
        if (!prod) return prod.error();
        produced.insert(prod.value().files.begin(), prod.value().files.end());
        if (!prod.value().files.empty()) res.songFile = prod.value().files.front();  // MG-1517: as midi-export reports it
        res.midiReport = prod.value().midiReport;
        for (const auto& f : res.plan.files)
            if (!audioPart(f) && !produced.count(f.relative))
                return R::fail("export.plan_mismatch", "the production export did not produce the planned file " + f.relative);
    }
    auto place = [&](const AssistantFile& f, const std::vector<std::uint8_t>& bytes) -> Status {
        const fs::path target = dest / pathFromUtf8(f.relative);
        std::error_code e;
        fs::create_directories(target.parent_path(), e);
        if (e) return Status::fail("export.io", "cannot create " + pathToUtf8(target.parent_path()) + ": " + e.message());
        const bool existed = fs::exists(target, e);
        auto st = midi::writeFileAtomic(pathToUtf8(target), bytes);
        if (!st) return st;
        res.written.push_back(f.relative);
        if (existed) res.replaced.push_back(f.relative);
        return okStatus();
    };
    const fs::path stagedSong = staging / pathFromUtf8(res.plan.name);
    for (const auto& f : res.plan.files) {
        if (audioPart(f)) continue;
        auto bytes = midi::readFileBytes(pathToUtf8(stagedSong / pathFromUtf8(f.relative)));
        if (!bytes) return bytes.error();
        if (auto st = place(f, bytes.value()); !st) return st.error();
    }

    if (needProduction) res.sharedChannels = channelConflictText(c);  // MG-3546 amendment 001

    // Audio previews: the whole song, then each track soloed, with the selected instrument source.
    for (std::size_t fi = 0; fi < res.plan.files.size(); ++fi) {
        const AssistantFile& f = res.plan.files[fi];
        if (f.kind != AssistantKind::AudioPreview) continue;
        Composition part = c;
        if (choice.excludeMuted)
            for (auto& t : part.tracks)
                if (t.muted) t.notes.clear();
        if (f.relative != "audio/" + res.plan.name + ".wav") {
            for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
                const bool mine = f.relative == "audio/" + stemBase(c, ti) + ".wav";
                part.tracks[ti].solo = mine;
                if (mine) part.tracks[ti].muted = false;
            }
        }
        audio::RenderOptions ro;
        auto buf = backend ? backend->render(part, ro) : audio::render(part, ro);
        if (!buf) {
            res.audioError = f.relative + ": " + buf.error().message;
            break;
        }
        const auto wav = audio::encodeWav16(buf.value());
        if (auto st = place(f, wav); !st) return st.error();
        // MG-3701: the planned record right after its preview (planned only when the backend plays a SoundFont).
        if (fi + 1 < res.plan.files.size() && res.plan.files[fi + 1].kind == AssistantKind::SoundFontRecord) {
            const auto use = backend ? backend->soundFont() : std::nullopt;
            if (!use) return R::fail("export.plan_mismatch", "the planned SoundFont record has no SoundFont source: " + res.plan.files[fi + 1].relative);
            const std::string text = soundFontRecordText(*use, backend->nameFor(part, ro), pathToUtf8(pathFromUtf8(f.relative).filename()), wav);
            const AssistantFile& recordFile = res.plan.files[fi + 1];
            if (auto st = place(recordFile, std::vector<std::uint8_t>(text.begin(), text.end())); !st) {
                // No preview without its record: a preview this run created is taken away again (a replaced one cannot
                // be restored and stays).
                std::string note;
                const bool created = std::find(res.replaced.begin(), res.replaced.end(), f.relative) == res.replaced.end();
                std::error_code e;
                if (created && fs::remove(dest / pathFromUtf8(f.relative), e)) note = "; the new preview " + f.relative + " was removed";
                return R::fail("export.io", "cannot write the SoundFont record " + recordFile.relative + " (" + st.error().code + ": " +
                                                 st.error().message + ")" + note);
            }
        }
    }
    return res;
}

// ---------------- MG-1530 track loss preview ----------------
std::vector<TrackLossPreview> trackLossPreview(const Composition& c, const LossPreviewOptions& options) {
    std::vector<TrackLossPreview> out;
    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
        const Track& t = c.tracks[ti];
        TrackLossPreview p;
        p.track = static_cast<int>(ti);
        p.trackName = t.name.empty() ? roleName(t.role) : t.name;
        if (t.name.empty()) p.defaults.push_back("track name written as \"" + roleName(t.role) + "\"");
        int low = 0, high = 0, bends = 0;
        for (const auto& n : t.notes) {
            if (n.velocity < 1) ++low;
            if (n.velocity > 127) ++high;
        }
        for (const auto& e : t.controls)
            if (e.type == ControlType::PitchBend && (e.b < -8192 || e.b > 8191)) ++bends;
        if (low) p.defaults.push_back(std::to_string(low) + " note velocities written as 1");
        if (high) p.defaults.push_back(std::to_string(high) + " note velocities written as 127");
        if (bends) p.defaults.push_back(std::to_string(bends) + " pitch bend values written at the nearest end of -8192..8191");
        // Counts per kind, in a fixed order: CC by number, then program change, pitch bend, channel pressure, poly pressure.
        std::map<int, int> cc;
        int programs = 0, bendEvents = 0, channelPressure = 0, polyPressure = 0;
        for (const auto& e : t.controls) {
            switch (e.type) {
                case ControlType::ControlChange: ++cc[e.a]; break;
                case ControlType::ProgramChange: ++programs; break;
                case ControlType::PitchBend: ++bendEvents; break;
                case ControlType::ChannelPressure: ++channelPressure; break;
                case ControlType::PolyPressure: ++polyPressure; break;
            }
        }
        const bool leftOut = options.excludeMuted && t.muted && !t.notes.empty();
        const std::string midi = leftOut ? "the MIDI files (muted track left out)" : "the MIDI files";
        auto list = [&p](const std::string& what, int n, const std::string& where) {
            if (n > 0) p.missingControllers.push_back(what + ": " + std::to_string(n) + (n == 1 ? " event" : " events") + " not in " + where);
        };
        for (const auto& [num, n] : cc) {
            std::vector<std::string> where;
            if (leftOut || (!options.programChanges && (num == 0 || num == 32))) where.push_back(midi);
            if (options.score) where.push_back("score.musicxml");
            if (!where.empty()) list("CC " + std::to_string(num), n, where.size() == 2 ? where[0] + " and " + where[1] : where[0]);
        }
        const auto both = [&](bool inMidi) {
            std::vector<std::string> where;
            if (inMidi) where.push_back(midi);
            if (options.score) where.push_back("score.musicxml");
            return where.empty() ? std::string() : where.size() == 2 ? where[0] + " and " + where[1] : where[0];
        };
        if (const auto w = both(leftOut || !options.programChanges); !w.empty()) {
            list("program change", programs, w);
            if (!leftOut && !options.programChanges) p.missingControllers.push_back("track program " + std::to_string(t.program) + " not in " + midi);
        }
        if (const auto w = both(leftOut); !w.empty()) {
            list("pitch bend", bendEvents, w);
            list("channel pressure", channelPressure, w);
            list("poly pressure", polyPressure, w);
        }
        out.push_back(std::move(p));
    }
    return out;
}

std::vector<std::string> trackLossPreviewLines(const std::vector<TrackLossPreview>& preview) {
    auto join = [](const std::vector<std::string>& v) {
        if (v.empty()) return std::string("none");
        std::string s;
        for (const auto& x : v) s += (s.empty() ? "" : "; ") + x;
        return s;
    };
    std::vector<std::string> out;
    for (const auto& p : preview) {
        out.push_back(p.trackName + ": filled with defaults: " + join(p.defaults));
        out.push_back(p.trackName + ": controllers missing: " + join(p.missingControllers));
    }
    return out;
}

// MG-1528: the texts equal the dialog's labels (src/gui/export_assistant_dialog.cpp) without the '&' mnemonic.
const std::vector<AssistantQuestion>& assistantQuestions() {
    static const std::vector<AssistantQuestion> q{
        {"songMidi", "Full song MIDI", true},
        {"trackMidi", "One MIDI file per track", true},
        {"stemMetadata", "Stem metadata and DAW import checklist", true},
        {"audioPreviews", "Audio previews (song and each track, WAV)", false},
        {"noProgramChanges", "No program changes (the sounds are chosen in the DAW)", false},
        {"excludeMuted", "Leave out muted tracks", false},
        {"sectionClips", "One folder of clips per section", false},
    };
    return q;
}

bool setAssistantAnswer(AssistantChoice& c, std::string_view key, bool yes) {
    if (key == "songMidi") c.songMidi = yes;
    else if (key == "trackMidi") c.trackMidi = yes;
    else if (key == "stemMetadata") c.stemMetadata = yes;
    else if (key == "audioPreviews") c.audioPreviews = yes;
    else if (key == "noProgramChanges") c.programChanges = !yes;
    else if (key == "excludeMuted") c.excludeMuted = yes;
    else if (key == "sectionClips") c.sectionClips = yes;
    else return false;
    return true;
}

}  // namespace mg::exporter
