// MG-3545: see song_text.h. Limits, the text itself, and the finished song.
#include "midigenesis/composer/song_text.h"

#include <algorithm>
#include <ostream>

#include "midigenesis/core/preview_sound.h"
#include "midigenesis/core/text.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/theory/opened_song.h"
#include "midigenesis/theory/theory.h"
#include "song_text_parse.h"

namespace mg::songtext {

namespace {

// Bytes that are no valid text become question marks, as in most editors.
std::string cleanText(std::string_view text) {
    if (text.substr(0, 3) == "\xEF\xBB\xBF") text.remove_prefix(3);
    std::string out;
    while (!text.empty()) {
        const std::size_t bad = text::firstInvalidUtf8(text);
        out += text.substr(0, bad);
        if (bad == std::string_view::npos) break;
        out += '?';
        text.remove_prefix(bad + 1);
    }
    return out;
}

std::size_t lineEnds(std::string_view s) {
    std::size_t n = 0;
    for (std::size_t i = 0; i < s.size(); ++i)
        if (s[i] == '\n' || (s[i] == '\r' && s.substr(i + 1, 1) != "\n")) ++n;
    return n;
}

std::string lowerCase(std::string_view s) {
    std::string out(s);
    for (char& c : out)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return out;
}

// "Verse 1a" is a verse. Names that say nothing about the form are "custom".
std::string sectionType(const std::string& name) {
    static constexpr std::pair<const char*, const char*> kWords[] = {
        {"intro", "intro"}, {"outro", "outro"}, {"verse", "verse"}, {"chorus", "chorus"}, {"bridge", "bridge"},
        {"build", "build"}, {"break", "breakdown"}, {"climax", "climax"}};
    const std::string low = lowerCase(name);
    for (const auto& [word, type] : kWords)
        if (low.find(word) != std::string::npos) return type;
    return "custom";
}

void setKey(Composition& song, Sheet& sheet) {
    song.keyDeclared = false;
    if (sheet.tonic < 0) return;
    std::vector<int> above;  // the notes of the scale, counted from its first note
    for (int pc : sheet.scale) above.push_back((pc - sheet.tonic + 12) % 12);
    std::sort(above.begin(), above.end());
    for (const auto& scale : theory::builtinScales()) {
        if (scale.intervals != above) continue;
        song.key = {sheet.tonic, scale.name};
        song.keyDeclared = true;
        return;
    }
    sheet.say(sheet.keyLine, false, "this scale has no name in the app; the song has no key, the notes are not changed");
}

Track trackOf(int index, const Sheet& sheet, LaneMusic music, Composition& song) {
    const Lane& lane = lanes()[static_cast<std::size_t>(index)];
    const auto given = sheet.sounds.find(index);
    auto sound = [&](const char* key, int otherwise) {
        if (given == sheet.sounds.end() || !given->second.count(key)) return otherwise;
        return given->second.at(key);
    };
    Track t;
    t.id = song.allocateId();
    t.name = lane.name;
    t.role = lane.role;
    // The lanes after the sixth share the 15 melodic channels in turn.
    const int turn = index % 15;
    t.channel = isDrumLane(index) ? kPercussionChannel : turn < kPercussionChannel ? turn : turn + 1;
    t.program = sound("program", lane.program);
    t.engine = "import";
    t.controls = {{0, ControlType::ControlChange, 7, sound("vol", lane.volume)}, {0, ControlType::ControlChange, 10, sound("pan", lane.pan)}};
    t.controls.insert(t.controls.end(), music.controls.begin(), music.controls.end());
    std::stable_sort(t.controls.begin(), t.controls.end(), [](const ControlEvent& a, const ControlEvent& b) { return a.tick < b.tick; });
    t.notes = std::move(music.notes);
    std::stable_sort(t.notes.begin(), t.notes.end(), [](const Note& a, const Note& b) { return a.start < b.start; });  // stays low to high
    for (Note& n : t.notes) n.id = song.allocateId();
    return t;
}

Composition songOf(Sheet& sheet, Performance& played) {
    Composition song;
    song.title = sheet.title.empty() ? "Untitled" : sheet.title;
    song.seed = sheet.seed;
    for (const auto& [tick, micros] : played.tempos) song.timeMap.setTempoMicros(tick, micros);
    for (std::size_t bar = 0; bar < played.metres.size(); ++bar)
        if (bar == 0 || played.metres[bar] != played.metres[bar - 1])
            song.timeMap.setMeter(static_cast<int>(bar), played.metres[bar].first, played.metres[bar].second);
    setKey(song, sheet);
    for (const auto& part : played.sections) {
        Section s;
        s.label = part.name;
        s.type = sectionType(part.name);
        s.startBar = part.startBar;
        s.bars = part.bars;
        song.sections.push_back(std::move(s));
    }
    for (int i = 0; i < kLanes; ++i) song.tracks.push_back(trackOf(i, sheet, std::move(played.lanes[static_cast<std::size_t>(i)]), song));
    song.metadata["source"] = "song-text-import";
    for (int i = 0; i < kLanes; ++i) {  // MG-3552: the sound of a lane is for listening in the app, unless a SOUND line names its program
        const auto given = sheet.sounds.find(i);
        if (given == sheet.sounds.end() || !given->second.count("program")) markPreviewSound(song, song.tracks[static_cast<std::size_t>(i)]);
    }
    for (const std::string& remark : theory::completeOpenedSong(song, {})) sheet.say(0, false, remark);  // MG-3549: the tuning
    return song;
}

}  // namespace

std::string describe(const LineNote& n) {
    std::string out = n.line > 0 ? "line " + std::to_string(n.line) + ": " + n.what : n.what;
    if (!n.text.empty()) out += "   [" + n.text + "]";
    return out;
}

Result<SongText> read(std::string_view text, const Limits& limits) {
    using R = Result<SongText>;
    if (text.size() > limits.maxBytes) return R::fail("songtext.too_large", "the song text has more than " + std::to_string(limits.maxBytes) + " bytes");
    const std::string clean = cleanText(text);
    if (lineEnds(clean) > limits.maxLines)
        return R::fail("songtext.too_many_lines", "the song text has more than " + std::to_string(limits.maxLines) + " lines");
    try {
        Sheet sheet = parseSheet(clean, limits);
        if (sheet.statements == 0) return R::fail("songtext.not_a_song", "this text file is not a song text: no line of it could be read as one");
        Performance played = perform(sheet, limits);
        const bool silent = std::all_of(played.lanes.begin(), played.lanes.end(), [](const LaneMusic& l) { return l.notes.empty(); });
        if (silent) {
            const std::string first = sheet.notes.empty() ? std::string() : "; first remark: " + describe(sheet.notes.front());
            return R::fail("songtext.no_notes", "the song text has no notes that can be played" + first);
        }
        SongText out;
        out.song = songOf(sheet, played);
        out.notes = std::move(sheet.notes);
        return out;
    } catch (const TooMuch& t) {
        return R::fail("songtext.too_long", t.what);
    }
}

Result<SongText> readFile(const std::string& path, const Limits& limits) {
    auto bytes = midi::readFileBytes(path, limits.maxBytes);
    if (!bytes.ok() && bytes.error().code == "io.too_large")
        return Result<SongText>::fail("songtext.too_large", "the song text has more than " + std::to_string(limits.maxBytes) + " bytes");
    if (!bytes.ok()) return bytes.error();
    return read(std::string(bytes.value().begin(), bytes.value().end()), limits);
}

Result<Composition> loadScore(const std::string& path, std::ostream& report) {
    auto read = readFile(path);
    if (!read.ok()) return read.error();
    for (const LineNote& note : read.value().notes) report << (note.leftOut ? "not read: " : "remark: ") << describe(note) << "\n";
    return std::move(read).take().song;
}

bool isSongTextPath(std::string_view path) { return path.size() > 4 && lowerCase(path.substr(path.size() - 4)) == ".txt"; }

}  // namespace mg::songtext
