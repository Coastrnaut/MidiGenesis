// MG-2134: planted songs for Q1-Q8. Each case changes the good song in one way; its verdicts were worked out by hand
// from frozen-rules.md and research's ruling on it (PROTOCOL.md), and both implementations must give them.
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <functional>

#include "../fileformat/sha256.h"
#include "score.h"

namespace fs = std::filesystem;

namespace q18 {

namespace {

constexpr int kPpq = 96;                                 // unless a case says otherwise
constexpr int kEnd = 32 * 4 * kPpq;                      // 12288: end of bar 32
constexpr int bar(int n) { return (n - 1) * 4 * kPpq; }  // first tick of bar n

struct Ev { int tick; std::string bytes; };
std::string raw(std::initializer_list<int> bytes) {
    std::string s;
    for (const int b : bytes) s += static_cast<char>(b);
    return s;
}
std::string meta(int type, const std::string& data) { return raw({0xFF, type, static_cast<int>(data.size())}) + data; }
std::string tempo(int us) { return meta(0x51, raw({us >> 16, us >> 8 & 255, us & 255})); }
std::string meter(int upper, int lowerPower) { return meta(0x58, raw({upper, lowerPower, 24, 8})); }
std::string on(int channel, int pitch, int velocity = 90) { return raw({0x90 + channel - 1, pitch, velocity}); }
std::string off(int channel, int pitch) { return raw({0x80 + channel - 1, pitch, 0}); }

struct Song {
    int format = 1, division = kPpq;
    std::vector<std::vector<Ev>> tracks = std::vector<std::vector<Ev>>(5);  // 0 conductor, 1 lead, 2 bass, 3 chords, 4 drums
    std::string lastTrackEnd;                                               // bytes in place of the last track's end event
    std::string log = "1\tstart\n2\tsent\tr1\n3\tanswered\tr1\n4\tend\n", table;
    std::string receiptLog, receiptExport;  // empty: the true hash
    bool withExport = true, withLog = true, withReceipt = true, emptyExport = false, secondExport = false;

    void add(int track, int tick, const std::string& bytes) { tracks[static_cast<std::size_t>(track)].push_back({tick, bytes}); }
    void note(int track, int channel, int pitch, int from, int to, int velocity = 90) {
        add(track, from, on(channel, pitch, velocity));
        add(track, to, off(channel, pitch));
    }
    void drop(int track, int from, int to) {  // removes the events of a track in [from, to)
        std::erase_if(tracks[static_cast<std::size_t>(track)], [&](const Ev& e) { return e.tick >= from && e.tick < to; });
    }
    void dropAll(int from, int to) { for (int t = 1; t <= 4; ++t) drop(t, from, to); }
    void beats(int track, int channel, int pitch) {  // one beat at bars 1, 9, 17 and 25, in place of the track's events
        tracks[static_cast<std::size_t>(track)].clear();
        for (const int b : {1, 9, 17, 25}) note(track, channel, pitch, bar(b), bar(b) + 96);
    }
    void changeTable(const std::string& a, const std::string& b) { table.replace(table.find(a), a.size(), b); }

    std::string midi() const {
        const auto u32 = [](std::size_t n) {
            return raw({static_cast<int>(n >> 24 & 255), static_cast<int>(n >> 16 & 255), static_cast<int>(n >> 8 & 255), static_cast<int>(n & 255)});
        };
        std::string out = "MThd" + u32(6) + raw({0, format, 0, static_cast<int>(tracks.size()), division >> 8 & 255, division & 255});
        for (std::size_t t = 0; t < tracks.size(); ++t) {
            auto events = tracks[t];
            std::stable_sort(events.begin(), events.end(), [](const Ev& a, const Ev& b) { return a.tick < b.tick; });
            std::string body;
            int now = 0;
            for (const Ev& e : events) {
                const int d = e.tick - now;
                for (int shift = 21; shift > 0; shift -= 7)
                    if (d >> shift) body += static_cast<char>((d >> shift & 127) | 128);
                body += static_cast<char>(d & 127);
                body += e.bytes;
                now = e.tick;
            }
            body += t + 1 == tracks.size() && !lastTrackEnd.empty() ? lastTrackEnd : raw({0, 0xFF, 0x2F, 0});
            out += "MTrk" + u32(body.size()) + body;
        }
        return out;
    }
};

const std::string kTable =
    "bpm\t120\nconductor\t0\nexpected_meta\t33\n"
    "role\tlead\t1\t1\t60\t84\nrole\tbass\t2\t2\t36\t55\nrole\tchords\t3\t3\t48\t72\ndrums\tdrums\t4\t10\n"
    "drum_note\t36\ndrum_note\t38\nsection\tA\t1\t16\nsection\tB\t17\t32\n"
    "required\tA\tlead\nrequired\tB\tlead\nrequired\tA\tbass\nrequired\tB\tbass\nrequired\tB\tchords\nrequired\tA\tdrums\nrequired\tB\tdrums\n";

// Tempo 120, 4/4. Lead 72, bass 40 and drum 36 for one beat at bars 1, 9, 17 and 25; chords 60 at bars 17 and 25.
Song good() {
    Song s;
    s.table = kTable;
    s.add(0, 0, tempo(500000));
    s.add(0, 0, meter(4, 2));
    s.beats(1, 1, 72);
    s.beats(2, 2, 40);
    s.beats(3, 3, 60);
    s.drop(3, bar(1), bar(17));
    s.beats(4, 10, 36);
    return s;
}

struct Case {
    const char* name;
    int row;                          // the row it tests; 0: the rule for missing files
    const char* want;                 // Q1..Q8
    std::function<void(Song&)> edit;  // the change to the good song
};

const std::vector<Case>& cases() {
    static const std::vector<Case> all{
        {"good", 0, "11111111", [](Song&) {}},
        {"no_export", 0, "00000000", [](Song& s) { s.withExport = false; }},
        {"no_log", 0, "00000000", [](Song& s) { s.withLog = false; }},
        {"no_receipt", 0, "00000000", [](Song& s) { s.withReceipt = false; }},
        // Q1 run integrity
        {"uncertain_resolved", 1, "11111111", [](Song& s) { s.log = "1\tstart\n2\tsent\tr1\n3\tuncertain\tr1\n4\tresolved\tr1\n5\tend\n"; }},
        {"uncertain_unresolved", 1, "01111111", [](Song& s) { s.log = "1\tstart\n2\tsent\tr1\n3\tuncertain\tr1\n4\tend\n"; }},
        {"ceiling_stop", 1, "01111111", [](Song& s) { s.log = "1\tstart\n2\tceiling_stop\n3\tend\n"; }},
        {"halt", 1, "01111111", [](Song& s) { s.log = "1\tstart\n2\thalt\n3\tend\n"; }},
        {"no_end_record", 1, "01111111", [](Song& s) { s.log = "1\tstart\n2\tsent\tr1\n3\tanswered\tr1\n"; }},
        {"truncated_log", 1, "01111111", [](Song& s) { s.receiptLog = s.log; s.log = "1\tstart\n2\tsent\tr1\n3\tans"; }},
        {"duplicate_line", 1, "01111111", [](Song& s) { s.log = "1\tstart\n2\tsent\tr1\n2\tsent\tr1\n3\tanswered\tr1\n4\tend\n"; }},
        // Q2 export identity
        {"one_export_right_hash", 2, "11111111", [](Song&) {}},
        {"wrong_hash", 2, "10111111", [](Song& s) { s.receiptExport = std::string(64, '0'); }},
        {"second_export", 2, "10111111", [](Song& s) { s.secondExport = true; }},
        {"zero_bytes", 2, "10000000", [](Song& s) { s.emptyExport = true; }},
        // An unreadable file: Q1 and Q2 are judged on their own
        {"unreadable_and_halted", 1, "01000000", [](Song& s) { s.division = 0xE728; s.log = "1\tstart\n2\thalt\n3\tend\n"; }},
        {"unreadable_and_wrong_hash", 2, "10000000", [](Song& s) { s.division = 0xE728; s.receiptExport = std::string(64, '0'); }},
        // Q3 parse
        {"format_0", 3, "11011111", [](Song& s) { s.format = 0; }},
        {"ppq_not_by_4", 3, "11111111", [](Song& s) { s.division = 97; for (auto& t : s.tracks) for (auto& e : t) e.tick = e.tick / 96 * 97; }},
        {"smpte", 3, "11000000", [](Song& s) { s.division = 0xE728; }},
        {"truncated_event", 3, "11000000", [](Song& s) { s.lastTrackEnd = raw({0, 0x99, 36}); }},
        {"velocity_0_ends", 3, "11111111", [](Song& s) { s.drop(1, 96, 97); s.add(1, 96, on(1, 72, 0)); }},
        {"note_never_ends", 3, "11011111", [](Song& s) { s.drop(1, bar(25) + 96, bar(25) + 97); }},
        {"ends_on_other_channel", 3, "11011111", [](Song& s) { s.drop(1, bar(25) + 96, bar(25) + 97); s.add(1, bar(25) + 96, off(5, 72)); }},
        {"ends_on_other_pitch", 3, "11011111", [](Song& s) { s.drop(1, bar(25) + 96, bar(25) + 97); s.add(1, bar(25) + 96, off(1, 71)); }},
        {"orphan_end", 3, "11111111", [](Song& s) { s.add(1, bar(3), off(1, 72)); }},
        {"no_track_end", 3, "11000000", [](Song& s) { s.lastTrackEnd = raw({0, 0xB9, 7, 100}); }},
        {"music_after_track_end", 3, "11000000", [](Song& s) { s.lastTrackEnd = raw({0, 0xFF, 0x2F, 0, 0, 0x99, 36, 90, 96, 0x89, 36, 0, 0, 0xFF, 0x2F, 0}); }},
        {"two_track_ends", 3, "11000000", [](Song& s) { s.lastTrackEnd = raw({0, 0xFF, 0x2F, 0, 0, 0xFF, 0x2F, 0}); }},
        {"end_then_start", 3, "11111111", [](Song& s) { s.note(1, 1, 72, 96, 192); }},
        {"start_then_end", 3, "11111111", [](Song& s) { s.drop(1, 96, 97); s.add(1, 96, on(1, 72)); s.add(1, 96, off(1, 72)); s.add(1, 192, off(1, 72)); }},
        {"sysex", 3, "11011111", [](Song& s) { s.add(1, 0, raw({0xF0, 2, 0x7D, 0xF7})); }},
        {"unexpected_meta", 3, "11011111", [](Song& s) { s.add(1, 0, meta(0x7F, "run me")); }},
        {"unlisted_instrument_name", 3, "11011111", [](Song& s) { s.add(1, 0, meta(0x04, "Piano")); }},
        {"meta_listed_in_table", 3, "11111111", [](Song& s) { s.add(1, 0, meta(0x21, raw({0}))); }},
        {"text_copyright_name", 3, "11111111", [](Song& s) { for (const int type : {1, 2, 3}) s.add(1, 0, meta(type, "words")); }},
        {"controllers", 3, "11111111", [](Song& s) { s.add(1, 0, raw({0xB0, 7, 100})); s.add(1, 0, raw({0xC0, 5})); s.add(1, 0, raw({0xE0, 0, 64})); }},
        // Q4 tempo and meter: 60000000 / 120 = 500000
        {"tempo_plus_1", 4, "11111111", [](Song& s) { s.tracks[0][0].bytes = tempo(500001); }},
        {"tempo_plus_2", 4, "11101111", [](Song& s) { s.tracks[0][0].bytes = tempo(500002); }},
        {"tempo_minus_1", 4, "11111111", [](Song& s) { s.tracks[0][0].bytes = tempo(499999); }},
        {"tempo_minus_2", 4, "11101111", [](Song& s) { s.tracks[0][0].bytes = tempo(499998); }},
        // 60000000 / 97 = 618556.70, rounded 618557
        {"tempo_of_97_plus_1", 4, "11111111", [](Song& s) { s.changeTable("bpm\t120", "bpm\t97"); s.tracks[0][0].bytes = tempo(618558); }},
        {"tempo_of_97_minus_2", 4, "11101111", [](Song& s) { s.changeTable("bpm\t120", "bpm\t97"); s.tracks[0][0].bytes = tempo(618555); }},
        {"tempo_repeated", 4, "11111111", [](Song& s) { s.add(1, 0, tempo(500000)); }},
        {"tempo_conflict", 4, "11101111", [](Song& s) { s.add(1, 0, tempo(500001)); }},
        {"tempo_later", 4, "11101111", [](Song& s) { s.add(0, bar(5), tempo(500000)); }},
        {"no_tempo", 4, "11101111", [](Song& s) { s.tracks[0].erase(s.tracks[0].begin()); }},
        {"meter_3_4", 4, "11101111", [](Song& s) { s.tracks[0][1].bytes = meter(3, 2); }},
        {"meter_4_8", 4, "11101111", [](Song& s) { s.tracks[0][1].bytes = meter(4, 3); }},
        {"meter_later", 4, "11101111", [](Song& s) { s.add(0, bar(5), meter(4, 2)); }},
        {"no_meter", 4, "11101111", [](Song& s) { s.tracks[0].pop_back(); }},
        {"key_and_marker_ignored", 4, "11111111", [](Song& s) { s.add(3, 0, meta(0x59, raw({0, 1}))); s.add(3, 0, meta(0x06, "Verse")); }},
        // Q5 span: E = 32 x 4 x 96 = 12288, one span of 8 bars = 3072
        {"start_at_end", 5, "11110111", [](Song& s) { s.note(1, 1, 74, kEnd, kEnd + 96); }},
        {"starts_before_end_stops_at_end", 5, "11111111", [](Song& s) { s.note(1, 1, 74, kEnd - 1, kEnd); }},
        {"stops_after_end", 5, "11110111", [](Song& s) { s.note(1, 1, 74, kEnd - 1, kEnd + 1); }},
        {"empty_span", 5, "11110111", [](Song& s) { s.dropAll(bar(25), kEnd); }},
        {"held_note_does_not_count", 5, "11110111", [](Song& s) { s.dropAll(bar(25), kEnd); s.note(1, 1, 74, bar(24), bar(26)); }},
        {"last_tick_of_its_span", 5, "11111111", [](Song& s) { s.dropAll(bar(9), bar(17)); s.note(1, 1, 74, 6143, 6240); }},
        {"last_tick_of_the_span_before", 5, "11110111", [](Song& s) { s.dropAll(bar(9), bar(17)); s.note(1, 1, 74, 3071, 3168); }},
        {"velocity_1_fills_a_span", 5, "11111111", [](Song& s) { s.dropAll(bar(9), bar(17)); s.note(1, 1, 74, bar(12), bar(12) + 96, 1); }},
        // Q6 roles and tracks
        {"drums_on_channel_9", 6, "11111001", [](Song& s) { s.beats(4, 9, 36); }},
        {"table_puts_drums_on_9", 6, "11111011", [](Song& s) { s.changeTable("drums\t4\t10", "drums\t4\t9"); s.beats(4, 9, 36); }},
        {"two_roles_one_channel", 6, "11111011", [](Song& s) { s.changeTable("bass\t2\t2", "bass\t2\t1"); s.beats(2, 1, 40); }},
        {"role_on_two_channels", 6, "11111011", [](Song& s) { s.note(1, 5, 74, bar(3), bar(3) + 96); }},
        {"role_on_two_tracks", 6, "11111011", [](Song& s) { s.tracks.emplace_back(); s.note(5, 1, 74, bar(3), bar(3) + 96); }},
        {"extra_track_with_notes", 6, "11111011", [](Song& s) { s.tracks.emplace_back(); s.note(5, 7, 74, bar(3), bar(3) + 96); }},
        {"extra_empty_track", 6, "11111111", [](Song& s) { s.tracks.emplace_back(); }},
        {"names_do_not_matter", 6, "11111111", [](Song& s) { s.add(1, 0, meta(0x03, "drums")); s.add(4, 0, meta(0x03, "lead")); }},
        {"name_does_not_find_a_role", 6, "11111001", [](Song& s) { s.tracks[1].clear(); s.add(3, 0, meta(0x03, "lead")); }},
        {"conductor_with_track_name", 6, "11111111", [](Song& s) { s.add(0, 0, meta(0x03, "Title")); }},
        {"conductor_with_marker", 6, "11111111", [](Song& s) { s.add(0, bar(17), meta(0x06, "Verse")); }},
        {"conductor_with_text_and_key", 6, "11111111", [](Song& s) { s.add(0, 0, meta(0x01, "D dorian")); s.add(0, 0, meta(0x02, "2026")); s.add(0, 0, meta(0x59, raw({0, 1}))); }},
        {"conductor_with_listed_meta", 6, "11111111", [](Song& s) { s.add(0, 0, meta(0x21, raw({0}))); }},
        {"conductor_with_unlisted_meta", 6, "11011011", [](Song& s) { s.add(0, 0, meta(0x04, "Piano")); }},
        {"conductor_with_sysex", 6, "11011011", [](Song& s) { s.add(0, 0, raw({0xF0, 2, 0x7D, 0xF7})); }},
        {"conductor_with_note", 6, "11111011", [](Song& s) { s.note(0, 7, 74, bar(3), bar(3) + 96); }},
        {"conductor_with_controller", 6, "11111011", [](Song& s) { s.add(0, 0, raw({0xB0, 7, 100})); }},
        {"required_role_empty", 6, "11111001", [](Song& s) { s.tracks[3].clear(); }},
        {"free_role_empty", 6, "11111111", [](Song& s) { s.changeTable("required\tB\tchords\n", ""); s.tracks[3].clear(); }},
        // Q7 section coverage: section B starts at bar 17, tick 6144
        {"silent_in_section", 7, "11111101", [](Song& s) { s.drop(1, bar(1), bar(17)); }},
        {"one_onset_is_enough", 7, "11111111", [](Song& s) { s.drop(3, bar(17), bar(25)); }},
        {"first_tick_of_section", 7, "11111111", [](Song& s) { s.drop(1, bar(17), kEnd); s.note(1, 1, 74, 6144, 6240); }},
        {"tick_before_section", 7, "11111101", [](Song& s) { s.drop(1, bar(17), kEnd); s.note(1, 1, 74, 6143, 6240); }},
        {"marker_only_reported", 7, "11111111", [](Song& s) { s.add(3, bar(5), meta(0x06, "Section B")); }},
        // Q8 note validity
        {"overlap", 8, "11111110", [](Song& s) { s.note(1, 1, 72, 48, 144); }},
        {"drum_overlap", 8, "11111111", [](Song& s) { s.note(4, 10, 36, 48, 144); }},
        {"other_pitch_overlaps", 8, "11111111", [](Song& s) { s.note(1, 1, 76, 48, 144); }},
        {"same_onset", 8, "11111110", [](Song& s) { s.note(1, 1, 72, 0, 96); }},
        {"same_onset_drums", 8, "11111110", [](Song& s) { s.note(4, 10, 36, 0, 96); }},
        {"zero_length", 8, "11111110", [](Song& s) { s.note(1, 1, 74, bar(3), bar(3)); }},
        {"zero_length_drums", 8, "11111110", [](Song& s) { s.note(4, 10, 38, bar(3), bar(3)); }},
        {"zero_length_then_orphan", 8, "11111110", [](Song& s) { s.note(1, 1, 74, bar(3), bar(3)); s.add(1, bar(3) + 96, off(1, 74)); }},
        // Drum notes from 0 and 48 are open when a third starts at 96: the end at 96 is the first one's, so none has length 0.
        {"end_belongs_to_the_earliest", 8, "11111111", [](Song& s) {
             s.drop(4, 96, 97);
             for (const int tick : {48, 96}) s.add(4, tick, on(10, 36));
             for (const int tick : {96, 144, 192}) s.add(4, tick, off(10, 36));
         }},
        {"range_edges", 8, "11111111", [](Song& s) { s.note(1, 1, 60, bar(3), bar(3) + 96); s.note(1, 1, 84, bar(4), bar(4) + 96); }},
        {"below_range", 8, "11111110", [](Song& s) { s.note(1, 1, 59, bar(3), bar(3) + 96); }},
        {"above_range", 8, "11111110", [](Song& s) { s.note(1, 1, 85, bar(3), bar(3) + 96); }},
        {"drum_not_in_table", 8, "11111110", [](Song& s) { s.note(4, 10, 37, bar(3), bar(3) + 96); }},
        {"velocity_edges", 8, "11111111", [](Song& s) { s.note(1, 1, 74, bar(3), bar(3) + 96, 1); s.note(1, 1, 74, bar(4), bar(4) + 96, 127); }},
    };
    return all;
}

void write(const fs::path& p, const std::string& text) { std::ofstream(p, std::ios::binary) << text; }

void plant(const Song& s, const fs::path& folder) {
    fs::remove_all(folder);
    fs::create_directories(folder / "export");
    const std::string midi = s.emptyExport ? "" : s.midi();
    const std::string& log = s.receiptLog.empty() ? s.log : s.receiptLog;
    if (s.withExport) write(folder / "export" / "song.mid", midi);
    if (s.secondExport) write(folder / "export" / "copy.mid", "MThd");
    if (s.withLog) write(folder / "log.tsv", s.log);
    if (s.withReceipt)
        write(folder / "receipt.tsv", "log_sha256\t" + oracle::sha256Hex(log) + "\nlog_lines\t" + std::to_string(std::count(log.begin(), log.end(), '\n')) +
                                          "\nexport_sha256\t" + (s.receiptExport.empty() ? oracle::sha256Hex(midi) : s.receiptExport) + "\n");
    write(folder / "table.tsv", s.table);
}

}  // namespace

int plantedMode(const fs::path& work) {
    int failures = 0;
    std::map<int, std::set<bool>> verdicts;  // row -> verdicts that its own planted songs have
    for (const Case& c : cases()) {
        Song song = good();
        c.edit(song);
        plant(song, work / c.name);
        const Scored s = score(work / c.name);
        if (s.first.bits() != c.want || s.second.bits() != c.want) {
            ++failures;
            std::printf("FAIL %s: wanted %s, first %s, second %s\n", c.name, c.want, s.first.bits().c_str(), s.second.bits().c_str());
            for (const Answer* a : {&s.first, &s.second})
                for (const auto& row : a->faults)
                    for (const auto& why : row) std::printf("     %s\n", why.c_str());
        }
        if (std::string(c.want).ends_with("000000") && song.withExport && song.withLog && song.withReceipt)
            for (const Answer* a : {&s.first, &s.second})
                if (std::none_of(a->reports.begin(), a->reports.end(), [](const std::string& r) { return r.find("unreadable") != std::string::npos; })) {
                    ++failures;
                    std::printf("FAIL %s: the report does not say unreadable\n", c.name);
                }
        if (c.row > 0) verdicts[c.row].insert(c.want[c.row - 1] == '1');
        if (s.first.reports.empty() || s.first.reports.front().find("independence limited") == std::string::npos) {
            ++failures;
            std::printf("FAIL %s: the answer does not state the limit of Q1\n", c.name);
        }
    }
    for (int row = 1; row <= 8; ++row)
        if (verdicts[row].size() != 2) {
            ++failures;
            std::printf("FAIL Q%d lacks a passing or a failing planted song\n", row);
        }
    // Two answers that differ in one row give no score.
    Scored differing;
    if (verdict(differing) != "Q1-Q8 11111111") {
        ++failures;
        std::printf("FAIL two equal answers get no score\n");
    }
    differing.second.fail(7, "planted difference");
    if (verdict(differing) != "NO SCORE: the implementations differ: 11111111 and 11111101") {
        ++failures;
        std::printf("FAIL differing answers get a score: %s\n", verdict(differing).c_str());
    }
    // A table that leaves something out is refused, never filled with a default.
    for (const char* key : {"bpm", "conductor", "expected_meta", "role", "drums", "drum_note", "section", "required"}) {
        std::string less;
        for (const auto& r : rowsOf(kTable)) {
            if (r[0] == key) continue;
            for (std::size_t i = 0; i < r.size(); ++i) less += (i ? "\t" : "") + r[i];
            less += "\n";
        }
        bool refused = false;
        try { readTable(less); } catch (const TableError&) { refused = true; }
        if (!refused) {
            ++failures;
            std::printf("FAIL a table without %s is accepted\n", key);
        }
    }
    if (failures) return 1;
    std::printf("q1q8 planted: OK, %d songs, both implementations as worked out by hand\n", static_cast<int>(cases().size()));
    return 0;
}

}  // namespace q18
