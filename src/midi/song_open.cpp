// See midi/song_open.h.
#include "midigenesis/midi/song_open.h"

#include <algorithm>
#include <array>
#include <filesystem>
#include <map>
#include <ostream>
#include <set>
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

std::string_view textOf(const RawEvent& e) { return {reinterpret_cast<const char*>(e.data.data()), e.data.size()}; }
bool isNamingText(const RawEvent& e) { return e.isMeta() && (e.metaType == 0x02 || e.metaType == 0x03 || e.metaType == 0x06); }

// MG-4869: the names, markers and copyright lines of the file as valid UTF-8. Returns how many seem to be Shift JIS.
int decodeTexts(SmfFile& file) {
    int unreadable = 0;
    for (RawTrack& t : file.tracks)
        for (RawEvent& e : t.events) {
            if (!isNamingText(e) || e.data.empty()) continue;
            const std::string raw(textOf(e));
            if (!text::utf16Text(raw) && text::looksShiftJis(raw)) ++unreadable;
            const std::string s = text::fileText(raw);
            e.data.assign(s.begin(), s.end());
        }
    return unreadable;
}

// MG-4869: how often a pedal goes down at the tick at which a note of its channel ended before it. A file is written with the pedal
// first, so there it holds the note.
int pedalsAtNoteEnds(const SmfFile& file) {
    int places = 0;
    for (const RawTrack& t : file.tracks) {
        struct Channel {
            std::map<int, int> open;  // pitch -> notes that sound
            Tick lastEnd = -1;
            bool down = false;
        };
        std::map<int, Channel> channels;
        for (const RawEvent& e : t.events) {
            if (e.isMeta() || e.isSysEx() || e.data.size() < 2) continue;
            Channel& c = channels[e.channel()];
            if (e.kind() == 0x90 && e.data[1] > 0) {
                ++c.open[e.data[0]];
            } else if (e.kind() == 0x80 || e.kind() == 0x90) {
                int& sounding = c.open[e.data[0]];
                if (sounding > 0) --sounding, c.lastEnd = e.tick;
            } else if (e.kind() == 0xB0 && e.data[0] == 64) {
                const bool down = e.data[1] >= 64;
                if (down && !c.down && c.lastEnd == e.tick) ++places;
                c.down = down;
            }
        }
    }
    return places;
}

// MG-4869: the whole bars after the last event that the song keeps; 0 for a song without notes.
int silentBarsAtEnd(const Composition& song, const SmfFile& file) {
    if (std::all_of(song.tracks.begin(), song.tracks.end(), [](const Track& t) { return t.notes.empty(); })) return 0;
    // Ruling 614 (MG-4869 "the bar in which its last kept event lies"): the file's kept events decide, not the song's end, since a
    // section read from a marker may reach the file's end and would cover the silence after the last note.
    Tick kept = 0, end = 0;
    for (const RawTrack& t : file.tracks)
        for (const RawEvent& e : t.events) {
            end = std::max(end, e.tick);
            const bool keptMeta = e.isMeta() && (e.metaType == 0x06 || e.metaType == 0x51 || e.metaType == 0x58 || e.metaType == 0x59);
            if (keptMeta || (!e.isMeta() && !e.isSysEx())) kept = std::max(kept, e.tick);
        }
    if (end <= kept) return 0;
    const BarPosition last = song.timeMap.tickToBar(kept);
    return std::max(0, song.timeMap.tickToBar(end).bar - last.bar - (last.tickInBar > 0 ? 1 : 0));
}

std::string signsText(int sf) {
    const int n = sf < 0 ? -sf : sf;
    return std::to_string(n) + (sf < 0 ? " flat" : " sharp") + (n == 1 ? "" : "s");
}

}  // namespace

bool isOpenNote(const std::string& code) {
    for (const char* note : {kBassFromRegister, kSectionsEstimated, kChordsEstimated, kNotEstimated, kTracksLeftOut, kBytesLeftOut, kReleaseVelocity,
                             kDefaultsAssumed, kTrackSplitByChannel, kTempoInsideBar, kProgramUnused,
                             kPedalAtNoteEnd, kSilenceAtEnd, kTextUnreadable, kCopyrightKeptHere, kKeyRespelled})
        if (code == note) return true;
    return false;
}

bool isImportLoss(const std::string& code) {
    return code == kTracksLeftOut || code == kBytesLeftOut || code == kReleaseVelocity || code == kPedalAtNoteEnd || code == kSilenceAtEnd ||
           code == kTextUnreadable;
}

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
    const int unreadable = options.keepFileSounds ? decodeTexts(file.value()) : 0;  // MG-4869
    ImportOptions importOptions;
    importOptions.keepReleaseVelocity = options.keepReleaseVelocity;  // MG-3556
    importOptions.roleReading = options.roleReading;                  // MG-4177
    importOptions.keepFileSounds = options.keepFileSounds;            // MG-4868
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
    if (options.keepFileSounds) {  // MG-4869
        if (const int n = pedalsAtNoteEnds(file.value()); n > 0)
            note(kPedalAtNoteEnd, "at " + std::to_string(n) + (n == 1 ? " place" : " places") +
                                      " the pedal goes down just as a note ends; an exported file has the pedal first, so " +
                                      (n == 1 ? "this note sounds on" : "these notes sound on"));
        if (const int n = silentBarsAtEnd(opened.song, file.value()); n > 0)
            note(kSilenceAtEnd, std::to_string(n) + (n == 1 ? " bar" : " bars") + " of silence at the end of the file " + (n == 1 ? "is" : "are") + " not kept");
        if (unreadable > 0)
            note(kTextUnreadable, std::to_string(unreadable) + (unreadable == 1 ? " text" : " texts") + " (names, markers or the copyright line) " +
                                      (unreadable == 1 ? "seems" : "seem") + " to be in the Japanese encoding Shift JIS, which is not read; " +
                                      (unreadable == 1 ? "its" : "their") + " letters are wrong");
        bool copyright = false;
        std::set<std::pair<Tick, int>> keys;
        for (const RawTrack& t : file->tracks)
            for (const RawEvent& e : t.events) {
                if (!e.isMeta()) continue;
                if (e.metaType == 0x02 && !copyright) {
                    const std::string line = text::cutBetweenLetters(text::oneLine(textOf(e)), 100);
                    copyright = !line.empty();
                    if (copyright) note(kCopyrightKeptHere, "the copyright line \"" + line + "\" is not written into an exported MIDI file");
                } else if (e.metaType == 0x59 && e.data.size() == 2 && e.data[1] <= 1) {
                    // the writer knows one signature for each root: up to 5 flats and up to 6 sharps
                    const int sf = static_cast<std::int8_t>(e.data[0]);
                    const int written = sf < -5 ? sf + 12 : sf > 6 ? sf - 12 : sf;
                    if (written == sf || sf < -7 || sf > 7 || !keys.insert({e.tick, sf}).second) continue;
                    opened.report.warnings.push_back({kKeyRespelled, "the key signature with " + signsText(sf) + " is written with " + signsText(written) +
                                                                         " in an exported file; it sounds the same", -1, e.tick, {}});
                }
            }
    }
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
