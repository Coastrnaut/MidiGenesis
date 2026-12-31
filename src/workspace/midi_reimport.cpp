// MG-1392: see midi_reimport.h.
#include "midigenesis/workspace/private_present.h"
#include "midigenesis/workspace/midi_reimport.h"

#include <algorithm>
#include <tuple>
#include <utility>

#include "midigenesis/export/musicxml_import.h"
#include "midigenesis/export/package.h"
#include "midigenesis/midi/song_open.h"

namespace mg::ws {

namespace {
// The song without what two files of the same music may write differently.
Composition comparable(Composition c) {
    c.title.clear();
    c.nextId = 1;
    for (auto& t : c.tracks) {
        t.id = 0;
        for (auto& n : t.notes) n.id = 0;
        std::sort(t.notes.begin(), t.notes.end(), [](const Note& x, const Note& y) {
            return std::tie(x.start, x.pitch, x.duration, x.velocity) < std::tie(y.start, y.pitch, y.duration, y.velocity);
        });
        std::sort(t.controls.begin(), t.controls.end(), [](const ControlEvent& x, const ControlEvent& y) {
            return std::tie(x.tick, x.type, x.a, x.b) < std::tie(y.tick, y.type, y.a, y.b);
        });
    }
    return c;
}

bool hasLock(const orch::LockSummary& l) {
    return !l.tracks.empty() || !l.notes.empty() || !l.chords.empty() || !l.sections.empty() || !l.regions.empty();
}

// Tracks with music in `before` whose name no track of `after` has, when `after` has fewer tracks (a track that was only
// renamed is no missing track). A file made with --exclude-muted is the usual case.
std::vector<std::string> leftOut(const Composition& before, const Composition& after) {
    std::vector<std::string> names;
    for (const Track& t : before.tracks)
        if (!t.notes.empty() || !t.controls.empty()) names.push_back(t.name.empty() ? roleName(t.role) : t.name);
    if (names.size() <= after.tracks.size()) return {};
    for (const Track& t : after.tracks)
        if (const auto it = std::find(names.begin(), names.end(), t.name); it != names.end()) names.erase(it);
    return names;
}

// The version's own MIDI export, read back by the same reader as the imported file (MG-4868: with its sounds and tuning).
Result<Composition> exportedAndRead(const Composition& score, const std::string& path, const midi::OpenOptions& open) {
    auto own = readLegacyMidiBytes(midi::writeSmf(midi::compositionToSmf(score)), path, open);
    if (!own.ok()) return own.error();
    return std::move(own->envelope.score);
}

// MG-2319: the version's own score, read back by the same reader as the imported score.
Result<Composition> scoredAndRead(const Composition& score) {
    auto xml = exporter::toMusicXml(score);
    if (!xml.ok()) return xml.error();
    auto back = exporter::readMusicXml(xml->xml);
    if (!back.ok()) return back.error();
    return std::move(back->song);
}
}  // namespace

bool sameMidiMusic(const Composition& a, const Composition& b) {
    return toJson(comparable(a)).dump() == toJson(comparable(b)).dump();
}

Result<MidiReimport> reimportMidi(WorkspaceService& svc, const std::string& path, std::string_view branch, const Actor& person, bool markPrivate) {
    using R = Result<MidiReimport>;
    const bool score = exporter::isScorePath(path);  // MG-2319
    midi::OpenOptions open;
    open.keepFileSounds = true;  // MG-4868
    auto read = readLegacy(path, score ? LegacyFormat::MusicXml : LegacyFormat::Midi, 1, gen::EngineMode::Default, gen::EngineFamily::Declared, open);
    if (!read.ok()) return read.error();
    auto head = svc.snapshot(branch);
    if (!head.ok()) return head.error();
    const RevisionEnvelope& current = head->envelope;
    if (hasLock(current.locks))
        return R::fail("ws.reimport.locked", "the song has locked material, and a MIDI file or score holds no locks; nothing was stored. Unlock it, "
                                             "or import the file into a new song and merge the parts you want");
    const auto unchanged = [&] {
        return R::fail("ws.reimport.unchanged", "'" + read->fileName + "' holds the same music as version #" +
                                                    std::to_string(head->revision.sequence) + "; nothing was stored");
    };
    // The file read again is the version itself (a score that came from another program is written differently by our own
    // export, so the comparison below misses it).
    if (sameMidiMusic(current.score, read->envelope.score)) return unchanged();
    // A version that cannot be exported and read again has nothing to compare with; the import then goes on.
    if (auto own = score ? scoredAndRead(current.score) : exportedAndRead(current.score, path, open); own.ok() && sameMidiMusic(own.value(), read->envelope.score))
        return unchanged();

    Composition edited = read->envelope.score;
    edited.title = current.score.title;
    if (svc.presentPrivateMarks().marks.any()) {  // MG-4340
        if (!markPrivate)
            return R::fail("private.import", "this song has private parts, and '" + read->fileName + "' can't say which notes they are; nothing was stored. "
                                             "Import it as private as a whole (--mark-private), or into a new song");
        markWholeSongPrivate(edited);
    }
    const std::string kind = score ? "musicxml" : "midi";
    const std::string reason = "import " + kind + " " + read->fileName;
    auto next = applyManualEdit(current, std::move(edited), reason);
    if (!next.ok()) return next.error();
    ChangeRequest request;
    request.branch = head->branch.id.str();
    request.baseToken = head->token.str();
    request.proposed = std::move(next).take();
    request.kind = ChangeKind::ManualEdit;
    request.reason = reason;
    request.scope = importScope(read.value());
    Actor importer = person;
    importer.fileImport = true;
    auto done = svc.commit(request, importer);
    if (!done.ok() && done.error().code == "ws.service.noop") return unchanged();
    if (!done.ok()) return done.error();
    MidiReimport out;
    out.commit = done.value();
    out.previous = head->revision.id;
    out.previousSequence = head->revision.sequence;
    out.branch = head->branch;
    out.leftOutTracks = leftOut(current.score, read->envelope.score);
    out.kind = kind;
    out.source = std::move(read).take();
    return out;
}

}  // namespace mg::ws
