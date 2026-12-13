// MG-524 export assistant (see include/midigenesis/export/export_assistant.h). Qt-free; no network.
#include "midigenesis/export/export_assistant.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <set>

#include "midigenesis/core/fs.h"
#include "midigenesis/export/audio.h"
#include "midigenesis/export/fluidsynth.h"
#include "midigenesis/export/package.h"
#include "midigenesis/export/production_midi.h"
#include "midigenesis/midi/smf.h"

namespace mg::exporter {

namespace fs = std::filesystem;

std::vector<std::string> AssistantPlan::existing() const {
    std::vector<std::string> out;
    for (const auto& f : files)
        if (f.exists) out.push_back(f.relative);
    return out;
}

namespace {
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

Result<AssistantPlan> planAssistantExport(const Composition& c, const std::string& parentDir, const AssistantChoice& choice) {
    using R = Result<AssistantPlan>;
    if (!choice.songMidi && !choice.trackMidi && !choice.stemMetadata && !choice.audioPreviews)
        return R::fail("export.nothing", "nothing is selected to export");
    std::error_code ec;
    const fs::path parent = pathFromUtf8(parentDir);
    if (!fs::is_directory(parent, ec)) return R::fail("production.no_parent", "destination directory does not exist: " + parentDir);
    bool anyEvents = false;
    for (const auto& t : c.tracks) anyEvents = anyEvents || !t.notes.empty() || !t.controls.empty();
    if (!anyEvents) return R::fail("production.empty", "the composition has no notes or controller events");
    auto built = buildProductionSmf(c, ProductionOptions{});  // the production defaults decide which stems exist
    if (!built) return built.error();
    AssistantPlan plan;
    plan.name = assistantName(c, choice);
    const fs::path dir = parent / pathFromUtf8(plan.name);
    plan.directory = pathToUtf8(dir);
    auto add = [&](const std::string& rel, AssistantKind kind) {
        AssistantFile f;
        f.relative = rel;
        f.kind = kind;
        f.exists = fs::exists(dir / pathFromUtf8(rel), ec);
        plan.files.push_back(f);
    };
    std::vector<std::size_t> stems;
    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti)
        if (built.value().stems[ti].excluded.empty()) stems.push_back(ti);
    if (choice.songMidi) add(plan.name + ".mid", AssistantKind::SongMidi);
    if (choice.trackMidi)
        for (auto ti : stems) add("stems/" + stemBase(c, ti) + ".mid", AssistantKind::TrackMidi);
    if (choice.stemMetadata) {
        add("stems.json", AssistantKind::StemMetadata);
        add("daw_import_checklist.md", AssistantKind::StemMetadata);
    }
    if (choice.audioPreviews) {
        add("audio/" + plan.name + ".wav", AssistantKind::AudioPreview);
        for (auto ti : stems) add("audio/" + stemBase(c, ti) + ".wav", AssistantKind::AudioPreview);
    }
    return plan;
}

Result<AssistantResult> runAssistantExport(const Composition& c, const std::string& parentDir, const AssistantChoice& choice,
                                           const ConfirmReplace& confirm, const SynthBackend* backend) {
    using R = Result<AssistantResult>;
    auto planned = planAssistantExport(c, parentDir, choice);
    if (!planned) return planned.error();
    AssistantResult res;
    res.plan = std::move(planned).take();
    const auto existing = res.plan.existing();
    // Explicit overwrite: nothing is written (not even staging) before the person agrees to replace named files.
    if (!existing.empty() && !(confirm && confirm(existing))) {
        res.cancelled = true;
        return res;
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
    const bool needProduction = std::any_of(res.plan.files.begin(), res.plan.files.end(), [](const AssistantFile& f) { return f.kind != AssistantKind::AudioPreview; });
    std::set<std::string> produced;
    if (needProduction) {
        ProductionOptions opt;
        opt.name = res.plan.name;
        opt.programChanges = choice.programChanges;
        opt.failAfterFile = choice.failAfterFile;
        auto prod = exportProductionMidi(c, pathToUtf8(staging), opt);
        if (!prod) return prod.error();
        produced.insert(prod.value().files.begin(), prod.value().files.end());
        for (const auto& f : res.plan.files)
            if (f.kind != AssistantKind::AudioPreview && !produced.count(f.relative))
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
        if (f.kind == AssistantKind::AudioPreview) continue;
        auto bytes = midi::readFileBytes(pathToUtf8(stagedSong / pathFromUtf8(f.relative)));
        if (!bytes) return bytes.error();
        if (auto st = place(f, bytes.value()); !st) return st.error();
    }

    if (needProduction) res.sharedChannels = channelConflictText(c);  // MG-3546 amendment 001

    // Audio previews: the whole song, then each track soloed, with the selected instrument source.
    for (const auto& f : res.plan.files) {
        if (f.kind != AssistantKind::AudioPreview) continue;
        Composition part = c;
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
        if (auto st = place(f, audio::encodeWav16(buf.value())); !st) return st.error();
    }
    return res;
}

}  // namespace mg::exporter
