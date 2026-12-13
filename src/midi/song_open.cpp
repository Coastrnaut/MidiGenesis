// See midi/song_open.h.
#include "midigenesis/midi/song_open.h"

#include <algorithm>
#include <array>
#include <utility>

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

}  // namespace

bool assignBassByRegister(Composition& song, const SmfFile& file, ImportReport& report) {
    Track* lowest = nullptr;
    int lowestPitch = kBassBelowPitch;
    const Tick overlap = song.timeMap.ppq() / 8;
    for (Track& t : song.tracks) {
        if (t.role == TrackRole::Bass && !t.notes.empty()) return false;
        if (!couldBeBass(t) || !oneVoice(t.notes, overlap)) continue;
        const int middle = middlePitch(t.notes);
        if (middle >= lowestPitch) continue;
        lowest = &t;
        lowestPitch = middle;
    }
    if (!lowest) return false;
    if (lowest->name == roleName(lowest->role) && !fileNamesTrack(file, lowest->name)) lowest->name = roleName(TrackRole::Bass);
    lowest->role = TrackRole::Bass;
    report.warnings.push_back({kBassFromRegister, "track '" + lowest->name + "' plays one low note at a time, and no track has a bass program; it is imported as the bass",
                               static_cast<int>(lowest - song.tracks.data()), 0, {}});
    return true;
}

Result<OpenedSong> openSong(const std::vector<std::uint8_t>& bytes) {
    auto file = readSmf(bytes);
    if (!file) return file.error();
    OpenedSong opened;
    opened.format = file->format;
    auto song = smfToComposition(file.value(), opened.report);
    if (!song) return song.error();
    opened.song = std::move(song).take();
    assignBassByRegister(opened.song, file.value(), opened.report);
    return opened;
}

Result<OpenedSong> openSongFile(const std::string& path) {
    auto bytes = readFileBytes(path);
    if (!bytes) return bytes.error();
    return openSong(bytes.value());
}

}  // namespace mg::midi
