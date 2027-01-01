// MG-1452: see reimport_candidate.h.
#include "midigenesis/orchestration/reimport_candidate.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
#include <tuple>
#include <utility>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/midi/song_open.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/midi_reimport.h"

namespace mg::orch {

std::string freeDraftBranchName(const std::vector<ws::BranchRecord>& branches, const std::string& base) {
    auto lower = [](std::string s) {
        for (char& c : s)
            if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
        return s;
    };
    auto taken = [&](const std::string& name) {
        return std::any_of(branches.begin(), branches.end(), [&](const ws::BranchRecord& b) { return lower(b.name) == lower(name); });
    };
    if (!taken(base)) return base;
    for (std::size_t n = 2;; ++n)
        if (const std::string name = base + "-" + std::to_string(n); !taken(name)) return name;
}

namespace {
using R = Result<ReimportCandidate>;

bool hasLock(const LockSummary& l) {
    return !l.tracks.empty() || !l.notes.empty() || !l.chords.empty() || !l.sections.empty() || !l.regions.empty();
}

// The version's own MIDI export read back by the same reader as the file, so only what a MIDI file holds is compared.
std::optional<Composition> exportedAndRead(const Composition& score, const std::string& path, const midi::OpenOptions& open) {
    auto own = ws::readLegacyMidiBytes(midi::writeSmf(midi::compositionToSmf(score)), path, open);
    if (!own.ok()) return std::nullopt;
    return std::move(own->envelope.score);
}

void countNotes(const Track* a, const Track* b, ReimportCounts& out) {
    using Key = std::pair<Tick, int>;
    std::map<Key, std::multiset<std::pair<Tick, int>>> before, after;
    if (a)
        for (const Note& n : a->notes) before[{n.start, n.pitch}].insert({n.duration, n.velocity});
    if (b)
        for (const Note& n : b->notes) after[{n.start, n.pitch}].insert({n.duration, n.velocity});
    std::set<Key> keys;
    for (const auto& [k, v] : before) keys.insert(k);
    for (const auto& [k, v] : after) keys.insert(k);
    for (const Key& k : keys) {
        auto x = before[k];
        auto y = after[k];
        // Exact twins first; the rest pair up as changed notes; leftovers are added or removed.
        for (auto it = x.begin(); it != x.end();) {
            if (auto hit = y.find(*it); hit != y.end()) {
                y.erase(hit);
                it = x.erase(it);
            } else {
                ++it;
            }
        }
        const std::size_t paired = std::min(x.size(), y.size());
        out.notesChanged += paired;
        out.notesRemoved += x.size() - paired;
        out.notesAdded += y.size() - paired;
    }
}

void countControls(const Track* a, const Track* b, ReimportCounts& out) {
    using Key = std::tuple<Tick, int, int, int>;
    std::multiset<Key> x, y;
    if (a)
        for (const ControlEvent& e : a->controls) x.insert({e.tick, static_cast<int>(e.type), e.a, e.b});
    if (b)
        for (const ControlEvent& e : b->controls) y.insert({e.tick, static_cast<int>(e.type), e.a, e.b});
    for (const Key& k : x) {
        if (auto hit = y.find(k); hit != y.end()) y.erase(hit);
        else ++out.controlsRemoved;
    }
    out.controlsAdded += y.size();
}

Result<ws::Snapshot> resolveOrigin(ws::WorkspaceService& song, const std::string& origin) {
    if (auto byId = song.snapshotAt(origin); byId.ok()) return byId;
    if (auto byName = song.snapshotNamed(origin); byName.ok()) return byName;
    if (auto byBranch = song.snapshot(origin); byBranch.ok()) return byBranch;
    return Result<ws::Snapshot>::fail("cand.reimport.origin", "'" + origin + "' is not a version, named version or branch of this song; nothing was stored");
}

std::string freeBranchName(const std::vector<ws::BranchRecord>& branches, const std::string& stem) {
    return freeDraftBranchName(branches, std::string(kReimportBranchStem) + stem);
}
}  // namespace

std::string ReimportCounts::text() const {
    return "notes +" + std::to_string(notesAdded) + " -" + std::to_string(notesRemoved) + " ~" + std::to_string(notesChanged) +
           ", controller events +" + std::to_string(controlsAdded) + " -" + std::to_string(controlsRemoved) + ", tempo changes " +
           std::to_string(tempoChanges);
}

ReimportCounts countReimportDiff(const Composition& origin, const Composition& file) {
    ReimportCounts out;
    const std::size_t tracks = std::max(origin.tracks.size(), file.tracks.size());
    for (std::size_t i = 0; i < tracks; ++i) {
        const Track* a = i < origin.tracks.size() ? &origin.tracks[i] : nullptr;
        const Track* b = i < file.tracks.size() ? &file.tracks[i] : nullptr;
        countNotes(a, b, out);
        countControls(a, b, out);
    }
    std::map<Tick, std::uint32_t> x, y;
    for (const TempoChange& t : origin.timeMap.tempos()) x[t.tick] = t.microsPerQuarter;
    for (const TempoChange& t : file.timeMap.tempos()) y[t.tick] = t.microsPerQuarter;
    std::set<Tick> ticks;
    for (const auto& [t, v] : x) ticks.insert(t);
    for (const auto& [t, v] : y) ticks.insert(t);
    for (Tick t : ticks) {
        const auto i = x.find(t);
        const auto j = y.find(t);
        if (i == x.end() || j == y.end() || i->second != j->second) ++out.tempoChanges;
    }
    return out;
}

std::optional<std::string> originFromManifest(const std::string& midiPath, const std::string& workspace) {
    namespace fs = std::filesystem;
    const fs::path p = pathFromUtf8(midiPath);
    const fs::path manifest = p.parent_path() / pathFromUtf8(pathToUtf8(p.stem()) + ".manifest.json");
    std::error_code ec;
    if (!fs::is_regular_file(manifest, ec) || fs::file_size(manifest, ec) > 1024 * 1024) return std::nullopt;
    std::ifstream in(manifest, std::ios::binary);
    const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    auto j = Json::parse(text);
    if (!j.ok() || !j->isObject()) return std::nullopt;
    const Json& w = j.value()["workspace"];
    const Json& r = j.value()["revision"];
    if (!w.isString() || !r.isString() || w.asString() != workspace || r.asString().empty()) return std::nullopt;
    return r.asString();
}

Result<ReimportCandidate> reimportAsCandidate(ws::WorkspaceService& song, const std::string& path, std::optional<std::string> origin,
                                              const ws::Actor& person) {
    bool fromManifest = false;
    if (!origin) {
        origin = originFromManifest(path, song.info().id.str());
        fromManifest = origin.has_value();
    }
    if (!origin)
        return R::fail("cand.reimport.origin", "no version was named and no export manifest of this song lies beside the file; nothing was stored. "
                                               "Name the version the file was exported from");
    auto at = resolveOrigin(song, *origin);
    if (!at.ok()) return at.error();
    midi::OpenOptions open;
    open.keepFileSounds = true;  // MG-4868
    auto read = ws::readLegacy(path, ws::LegacyFormat::Midi, 1, gen::EngineMode::Default, gen::EngineFamily::Declared, open);
    if (!read.ok()) return read.error();
    const ws::RevisionEnvelope& base = at->envelope;
    if (hasLock(base.locks))
        return R::fail("cand.reimport.locked", "version #" + std::to_string(at->revision.sequence) +
                                                   " has locked material, and a MIDI file holds no locks; nothing was stored");
    const auto own = exportedAndRead(base.score, path, open);
    if (own && ws::sameMidiMusic(*own, read->envelope.score))
        return R::fail("cand.reimport.unchanged", "'" + read->fileName + "' holds the same music as version #" +
                                                      std::to_string(at->revision.sequence) + "; nothing was stored");

    Composition edited = read->envelope.score;
    edited.title = base.score.title;
    const std::string reason = "reimport midi " + read->fileName + " against #" + std::to_string(at->revision.sequence);
    auto next = ws::applyManualEdit(base, std::move(edited), reason);
    if (!next.ok()) return next.error();

    auto branches = song.branches();
    if (!branches.ok()) return branches.error();
    const std::string stem = pathToUtf8(pathFromUtf8(read->fileName).stem());
    auto branch = song.createBranch(freeBranchName(branches.value(), stem), ws::BranchKind::Draft, at->revision.id.str(), person);
    if (!branch.ok()) return branch.error();
    auto start = song.snapshot(branch->id.str());  // the origin, or a version of its own that adds private marks (MG-4303)
    if (!start.ok()) return start.error();
    ws::ChangeRequest request;
    request.branch = branch->id.str();
    request.baseToken = start->token.str();
    request.proposed = std::move(next).take();
    request.kind = ws::ChangeKind::ManualEdit;
    request.reason = reason;
    request.scope = ws::importScope(read.value());
    ws::Actor importer = person;
    importer.fileImport = true;
    auto done = song.commit(request, importer);
    if (!done.ok()) return done.error();

    ReimportCandidate out;
    out.origin = at->revision.id;
    out.originSequence = at->revision.sequence;
    out.originFromManifest = fromManifest;
    out.branch = branch.value();
    out.branch.head = done->revision;
    out.commit = done.value();
    out.counts = countReimportDiff(own ? *own : base.score, read->envelope.score);
    out.source = std::move(read).take();
    return out;
}

}  // namespace mg::orch
