// MG-3552 and MG-3549: see include/midigenesis/theory/opened_song.h.
#include "midigenesis/theory/opened_song.h"

#include <algorithm>

#include "midigenesis/core/preview_sound.h"
#include "midigenesis/theory/low_tuning.h"

namespace mg::theory {

namespace {

struct SoundRow {
    std::vector<std::string> words;  // all of them must be in the name
    NamedSound sound;
};

// The first row that fits counts, so the more exact rows come first. The sounds are those of the owner's preview tool for the
// 26 lanes of an album (lanes.py), which the song text reader uses too.
const std::vector<SoundRow>& melodicRows() {
    using R = TrackRole;
    static const std::vector<SoundRow> rows = {
        {{"metal", "hit"}, {113, R::Other}},
        {{"impact"}, {116, R::Other}},
        {{"riser"}, {119, R::Other}},
        {{"sub"}, {39, R::Bass}},
        {{"synth", "bass"}, {38, R::Bass}},
        {{"acid"}, {38, R::Bass}},
        {{"bass"}, {34, R::Bass}},
        {{"clean", "guitar"}, {27, R::Guitar}},
        {{"acoustic", "guitar"}, {25, R::Guitar}},
        {{"right", "guitar"}, {29, R::Guitar}},
        {{"guitar"}, {30, R::Guitar}},
        {{"choir"}, {52, R::Pad}},
        {{"string"}, {48, R::Strings}},
        {{"piano"}, {0, R::Piano}},
        {{"bell"}, {14, R::Other}},
        {{"organ"}, {16, R::Chords}},
        {{"brass"}, {61, R::Brass}},
        {{"drone"}, {94, R::Pad}},
        {{"pad"}, {95, R::Pad}},
        {{"stab"}, {62, R::Chords}},
        {{"arpeggio"}, {90, R::Arpeggio}},
        {{"arp"}, {90, R::Arpeggio}},
        {{"lead", "double"}, {63, R::Other}},
        {{"lead", "harmony"}, {63, R::Other}},
        {{"lead"}, {81, R::Lead}},
    };
    return rows;
}

const std::vector<SoundRow>& drumRows() {
    constexpr int kPowerKit = 16, kElectronicKit = 24;
    static const std::vector<SoundRow> rows = {
        {{"kick"}, {kPowerKit, TrackRole::Drums}},   {{"snare"}, {kPowerKit, TrackRole::Drums}},
        {{"hat"}, {kPowerKit, TrackRole::Drums}},    {{"cymbal"}, {kPowerKit, TrackRole::Drums}},
        {{"tom"}, {kPowerKit, TrackRole::Drums}},    {{"machine"}, {kElectronicKit, TrackRole::Percussion}},
    };
    return rows;
}

// The words of a name in small letters; digits and signs part them.
std::vector<std::string> wordsOf(std::string_view name) {
    std::vector<std::string> words(1);
    for (char c : name) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
        const bool letter = (c >= 'a' && c <= 'z') || static_cast<unsigned char>(c) >= 128;
        if (letter) words.back() += c;
        else if (!words.back().empty()) words.emplace_back();
    }
    return words;
}

}  // namespace

std::optional<NamedSound> soundOfName(std::string_view name, bool drums) {
    const std::vector<std::string> words = wordsOf(name);
    const auto inName = [&words](const std::string& word) {
        return std::any_of(words.begin(), words.end(), [&word](const std::string& w) { return w == word || w == word + "s"; });
    };
    for (const SoundRow& row : drums ? drumRows() : melodicRows())
        if (std::all_of(row.words.begin(), row.words.end(), inName)) return row.sound;
    return std::nullopt;
}

std::vector<std::string> completeOpenedSong(Composition& song, const std::vector<StableId>& withoutProgram, const FileSounds* file) {
    std::vector<std::string> remarks;
    const auto namesNone = [&](const Track& t) { return std::find(withoutProgram.begin(), withoutProgram.end(), t.id) != withoutProgram.end(); };
    // The standard drum kit needs no program, so a drum track without one says nothing as long as another track names one.
    const bool nothingNamed = std::all_of(song.tracks.begin(), song.tracks.end(), namesNone);
    const auto inFile = [&](const Track& t) -> const FileSound* {
        if (!file) return nullptr;
        const auto it = std::find_if(file->parts.begin(), file->parts.end(), [&](const FileSound& s) { return s.track == t.id; });
        return it == file->parts.end() ? nullptr : &*it;
    };
    const bool named = file && file->named;
    int chosen = 0, unknown = 0;
    for (Track& t : song.tracks) {
        const bool drums = t.channel == kPercussionChannel;
        const FileSound* given = inFile(t);
        if (given && given->program >= 0) t.program = given->program;
        else if (given) markPreviewSound(song, t);  // MG-4868: played as piano until its first program, and not written
        if (!namesNone(t) || (drums && !nothingNamed)) continue;
        if (given || (drums && named)) {  // the file gives the sound (drums: the standard kit); the role still comes from the name
            if (const auto sound = soundOfName(t.name, drums)) t.role = sound->role;
            continue;
        }
        if (named && t.notes.empty()) {  // a set-up track that has only controllers is no part without a sound
            markPreviewSound(song, t);
            continue;
        }
        if (const auto sound = soundOfName(t.name, drums)) {
            t.program = sound->program;
            t.role = sound->role;
            ++chosen;
        } else if (!drums) {
            ++unknown;  // plays as piano, as before
        }
        markPreviewSound(song, t);
    }
    const auto parts = [](int n) { return std::to_string(n) + (n == 1 ? " part" : " parts"); };
    std::string remark;
    if (named && chosen + unknown > 0) {
        remark = "the file names no sound for " + parts(chosen + unknown) + ": ";
        if (chosen > 0) remark += std::to_string(chosen) + " got a sound from the track name";
        if (unknown > 0) remark += (chosen > 0 ? ", " : "") + std::to_string(unknown) + (unknown == 1 ? " plays as piano" : " play as piano");
        chosen = unknown = 0;
    }
    if (chosen > 0) remark = "the file names no sounds: sounds chosen from the track names for " + std::to_string(chosen) + " tracks";
    if (unknown > 0) remark += (chosen > 0 ? ", " : "the file names no sounds: ") + std::to_string(unknown) + " with other names play as piano";
    const auto left = std::count_if(song.tracks.begin(), song.tracks.end(), [&](const Track& t) {
        const FileSound* given = inFile(t);  // MG-4868: a part whose first program comes later has a sound in the file
        return !t.notes.empty() && hasOnlyPreviewSound(song, t) && !(given && given->program < 0);
    });
    if (left > 0)
        remark += (remark.empty() ? "" : "; ") + std::string("MIDI files of this song name no sound for ") + std::to_string(left) +
                  " tracks, so a MIDI player uses the piano for them and the standard kit for drums; to put a sound into the files, set the instrument of its track";
    if (!remark.empty()) remarks.push_back(std::move(remark));
    if (std::string tuned = setTuningFromNotes(song); !tuned.empty()) remarks.push_back(std::move(tuned));
    return remarks;
}

}  // namespace mg::theory
