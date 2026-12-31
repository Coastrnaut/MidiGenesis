// See midi/song_open.h.
#include "midigenesis/midi/song_open.h"

#include <algorithm>
#include <array>
#include <filesystem>
#include <ostream>
#include <system_error>
#include <utility>

#include "midigenesis/analysis/import_estimate.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/text.h"
#include "midigenesis/midi/song_marks.h"

namespace mg::midi {

namespace {

// The middle one of the pitches in order; the lower of two middle ones. `notes` is not empty.
int middlePitch(const std::vector<Note>& notes) {
    std::array<std::size_t, 128> count{};
    for (const Note& n : notes) ++count[static_cast<std::size_t>(std::clamp(n.pitch, 0, 127))];
    std::size_t seen = 0;
    for (std::size_t p = 0; p < count.size(); ++p) {
        seen += count[p];
        if (seen * 2 >= notes.size()) return static_cast<int>(p);
    }
    return 127;
}

// One note at a time: no note starts while an earlier one has more than `overlap` left. `notes` is sorted by start.
bool oneVoice(const std::vector<Note>& notes, Tick overlap) {
    Tick end = 0;
    for (std::size_t i = 0; i < notes.size(); ++i) {
        if (i > 0 && end - notes[i].start > overlap) return false;
        end = std::max(end, notes[i].end());
    }
    return true;
}

bool couldBeBass(const Track& t) {
    constexpr int timpani = 47, firstPercussionProgram = 112;
    return !t.notes.empty() && t.role != TrackRole::Drums && t.channel != kPercussionChannel && t.program != timpani &&
           t.program < firstPercussionProgram;
}

bool fileNamesTrack(const SmfFile& file, const std::string& name) {
    for (const RawTrack& t : file.tracks)
        for (const RawEvent& e : t.events)
            if (e.isMeta() && e.metaType == 0x03 && std::string(e.data.begin(), e.data.end()) == name) return true;
    return false;
}

// MG-1532: the file says itself which part plays which role, so nothing is guessed.
bool marksRoles(const SmfFile& file) {
    for (const RawTrack& t : file.tracks)
        for (int channel = 0; channel < 16; ++channel)
            if (markedRole(t, channel)) return true;
    return false;
}

std::string titleText(const std::string& raw) {
    std::string out = text::cutBetweenLetters(text::oneLine(raw), kMaxTitleBytes);
    return text::asciiLower(out) == "untitled" ? std::string() : out;
}

}  // namespace

bool isOpenNote(const std::string& code) {
    for (const char* note : {kBassFromRegister, kSectionsEstimated, kChordsEstimated, kNotEstimated, kTracksLeftOut, kBytesLeftOut, kReleaseVelocity,
                             kDefaultsAssumed, kTrackSplitByChannel, kTempoInsideBar})
        if (code == note) return true;
    return false;
}

bool isImportLoss(const std::string& code) { return code == kTracksLeftOut || code == kBytesLeftOut || code == kReleaseVelocity; }

bool isNothingLostNote(const std::string& code) { return code == kTrackSplitByChannel || code == kTempoInsideBar; }

int importWarningCount(const ImportReport& report) {
    int n = 0;
    for (const auto& w : report.warnings) n += !isOpenNote(w.code) || isImportLoss(w.code) ? 1 : 0;
    return n;
}

std::vector<ImportWarning> importLinesForPeople(const ImportReport& report) {
    std::vector<ImportWarning> out;
    for (const auto& w : report.warnings)
        if (isImportLoss(w.code)) out.push_back(w);
    int tempos = 0;
    for (const auto& w : report.warnings) tempos += w.code == kTempoInsideBar ? 1 : 0;
    bool tempoShown = false;
    for (const auto& w : report.warnings) {
        if (isImportLoss(w.code)) continue;
        if (w.code != kTempoInsideBar || tempos == 1) {
            out.push_back(w);
            continue;
        }
        if (tempoShown) continue;
        tempoShown = true;
        ImportWarning g = w;  // the first one's place
        std::string first = w.message;
        const std::string tail = " is inside a bar; it is kept at its tick";
        if (first.size() > tail.size() && first.compare(first.size() - tail.size(), tail.size(), tail) == 0) first.resize(first.size() - tail.size());
        g.message = std::to_string(tempos) + " tempo changes are inside a bar and kept at their ticks; the first: " + first;
        out.push_back(std::move(g));
    }
    return out;
}

void writeImportLines(const ImportReport& report, std::ostream& notes, std::ostream* warnings) {
    for (const auto& w : importLinesForPeople(report)) {  // MG-2234; MG-4163: losses first, tempo notes grouped
        if (isImportLoss(w.code)) notes << "lost: " << w.message << "\n";  // a loss is never called a note
        else if (isOpenNote(w.code)) notes << "note: " << w.message << "\n";
        else if (warnings && isPlausibilityWarning(w.code)) *warnings << "warning " << describeImportWarning(w) << "\n";  // MG-2742
        else if (warnings) *warnings << "warning [" << w.code << "] " << w.message << "\n";  // MG-2742: as midigenesis validate prints it
    }
}

Result<std::vector<std::uint8_t>> readMidiFile(const std::string& path, std::size_t maxBytes) {
    auto bytes = readFileBytes(path, maxBytes);
    if (bytes || bytes.error().code != "io.too_large") return bytes;
    std::error_code ec;
    const auto size = std::filesystem::file_size(pathFromUtf8(path), ec);
    const std::string actual = ec ? "more than " + std::to_string(maxBytes) : std::to_string(size);
    return Result<std::vector<std::uint8_t>>::fail(
        "io.too_large", "file exceeds size limit: " + actual + " bytes, limit " + std::to_string(maxBytes) + " bytes");
}

std::string titleFromFile(const SmfFile& file, const std::string& path) {
    std::string title;
    if (!file.tracks.empty())
        for (const RawEvent& e : file.tracks[0].events)
            if (e.isMeta() && e.metaType == 0x03)
                if (std::string name = titleText(std::string(e.data.begin(), e.data.end())); !name.empty()) title = std::move(name);
    if (title.empty() && !path.empty()) title = titleText(pathToUtf8(pathFromUtf8(path).stem()));
    return title.empty() ? Composition().title : title;
}

bool assignBassByRegister(Composition& song, const SmfFile& file, ImportReport& report, RoleReading reading) {
    if (marksRoles(file)) return false;
    Track* lowest = nullptr;
    int lowestPitch = kBassBelowPitch;
    const Tick overlap = song.timeMap.ppq() / 8;
    for (Track& t : song.tracks) {
        if (t.role == TrackRole::Bass && !t.notes.empty()) return false;
        if (!couldBeBass(t) || !oneVoice(t.notes, overlap)) continue;
        // MG-4177: a part whose role came from its name keeps it (always empty under program_v1)
        if (std::find(report.namedRoles.begin(), report.namedRoles.end(), t.id) != report.namedRoles.end()) continue;
        // and a part named for drums that plays off channel 10 is no bass either
        if (std::find(report.drumNamesOffChannel10.begin(), report.drumNamesOffChannel10.end(), t.id) != report.drumNamesOffChannel10.end()) continue;
        const int middle = middlePitch(t.notes);
        if (middle >= lowestPitch) continue;
        lowest = &t;
        lowestPitch = middle;
    }
    if (!lowest) return false;
    if (lowest->name == roleName(lowest->role) && !fileNamesTrack(file, lowest->name)) lowest->name = roleName(TrackRole::Bass);
    lowest->role = TrackRole::Bass;
    if (reading == RoleReading::ProgramV2)  // MG-4724: the rule is named (contract text; owner wording)
        report.warnings.push_back({kBassFromRegister, "track '" + lowest->name + "' plays one low note at a time, and no track is a bass by its program under program_v2 (the program in force at each part's first note); it is imported as the bass by register",
                                   static_cast<int>(lowest - song.tracks.data()), 0, {}});
    else
        report.warnings.push_back({kBassFromRegister, "track '" + lowest->name + "' plays one low note at a time, and no track has a bass program; it is imported as the bass",
                                   static_cast<int>(lowest - song.tracks.data()), 0, {}});
    return true;
}

Result<OpenedSong> openSong(const std::vector<std::uint8_t>& bytes, const std::string& path, const OpenOptions& options) {
    OpenedSong opened;
    const auto note = [&opened](const char* code, const std::string& message) { opened.report.warnings.push_back({code, message, -1, 0, {}}); };
    ReadLimits limits;
    limits.acceptMissingEot = options.acceptMissingEot;  // MG-2742
    auto file = readSmf(bytes, limits);
    if (options.lenient) {
        auto lenient = readSmfLenient(bytes);
        if (!lenient) return lenient.error();
        opened.losses = std::move(lenient->losses);
        file = std::move(lenient->file);
    }
    if (!file) return file.error();
    opened.format = file->format;
    ImportOptions importOptions;
    importOptions.keepReleaseVelocity = options.keepReleaseVelocity;  // MG-3556
    importOptions.roleReading = options.roleReading;                  // MG-4177
    auto song = smfToComposition(file.value(), opened.report, importOptions);
    if (!song) return song.error();
    opened.song = std::move(song).take();
    if (const int open = opened.report.danglingNoteOns; options.lenient && open > 0)
        opened.losses.push_back({"midi.open_note_closed",
                                 std::to_string(open) + (open == 1 ? " note has no end; it was closed with its track" : " notes have no end; they were closed with their tracks"),
                                 -1, 0, static_cast<std::size_t>(open)});
    opened.song.title = titleFromFile(file.value(), path);
    for (Track& t : opened.song.tracks) t.name = text::readableText(t.name);
    for (Section& s : opened.song.sections) {
        s.label = text::readableText(s.label);
        s.type = text::readableText(s.type);
    }
    if (file->tracksLeftOut > 0)
        note(kTracksLeftOut, leftOutTracksText(file.value()) + "; midigenesis_ws import --lenient reads all tracks");
    if (const std::size_t n = file->bytesLeftOut; n > 0)
        note(kBytesLeftOut, std::to_string(n) + (n == 1 ? " byte" : " bytes") + " after the end mark of a track not read");
    if (const int n = opened.report.releaseVelocities; n > 0)
        note(kReleaseVelocity, "release velocity (how fast a key is let go) of " + std::to_string(n) + (n == 1 ? " note" : " notes") + " not kept");
    if (options.noteDefaults) {  // MG-2742: what the file does not set at tick 0, in a fixed order
        bool tempo = false, meter = false, key = false;
        for (const RawTrack& t : file->tracks)
            for (const RawEvent& e : t.events) {
                if (e.tick != 0) break;
                if (!e.isMeta()) continue;
                tempo = tempo || e.metaType == 0x51;
                meter = meter || e.metaType == 0x58;
                key = key || e.metaType == 0x59;
            }
        std::vector<std::pair<std::string, std::string>> absent;
        if (!tempo) absent.emplace_back("tempo", "120 qpm");
        if (!meter) absent.emplace_back("time signature", "4/4");
        if (!key) absent.emplace_back("key signature", "no key");
        if (!absent.empty()) {
            const auto join = [&absent](bool second) {
                std::string s;
                for (std::size_t i = 0; i < absent.size(); ++i) {
                    if (i > 0) s += i + 1 == absent.size() ? " and " : ", ";
                    s += second ? absent[i].second : absent[i].first;
                }
                return s;
            };
            note(kDefaultsAssumed, "the file sets no " + join(false) + " at tick 0; the import assumed " + join(true));
        }
    }
    assignBassByRegister(opened.song, file.value(), opened.report, options.roleReading);
    if (options.estimate) {
        const analysis::ImportEstimate made = analysis::estimateImportedForm(opened.song);
        if (made.sections > 0) note(kSectionsEstimated, "sections estimated from the notes: " + std::to_string(made.sections));
        else note(kNotEstimated, "no sections estimated: " + made.whyNoSections);
        if (made.chords > 0) note(kChordsEstimated, "chords estimated from the notes: " + std::to_string(made.chords));
        else note(kNotEstimated, "no chords estimated: " + made.whyNoChords);
    }
    return opened;
}

Result<OpenedSong> openSongFile(const std::string& path, const OpenOptions& options) {
    auto bytes = readMidiFile(path);
    if (!bytes) return bytes.error();
    return openSong(bytes.value(), path, options);
}

}  // namespace mg::midi
