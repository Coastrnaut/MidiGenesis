// MG-1476: set a stress-marked lyric onto an existing melody (gen::setLyricOnMelody). On the planted 4/4 melody the
// setter puts at least 80% of the stressed syllables on strong beats where the one-syllable-per-note mapping does not;
// the melody is never changed. Offline, Qt-free.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/generators/lyric_prosody.h"

using namespace mg;

#define LS_CHECK(x) do { if (!(x)) { std::printf("lyric_setting_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

Note note(Tick start, Tick duration, int pitch) {
    Note n;
    n.start = start;
    n.duration = duration;
    n.pitch = pitch;
    return n;
}

std::string key(const std::vector<Note>& ns) {
    std::string k;
    for (const auto& n : ns) k += std::to_string(n.start) + ":" + std::to_string(n.duration) + ":" + std::to_string(n.pitch) + ";";
    return k;
}

bool groupsCover(const gen::LyricSetting& s) {
    std::size_t next = 0;
    for (const auto& g : s.groups) {
        if (g.firstOnset != next || g.noteCount < 1 || g.startTick != s.onsets[g.firstOnset]) return false;
        next += g.noteCount;
    }
    return s.groups.empty() || next == s.onsets.size();
}

}  // namespace

MG_TEST_MAIN(lyric_setting_check) {
    const TimeMap tm(480);  // 4/4: strong eighths at ticks 0 and 960 of each bar
    // Bar 1: eight eighths; bar 2: four quarters (two of them with a doubled lower note).
    std::vector<Note> melody;
    for (int i = 0; i < 8; ++i) melody.push_back(note(i * 240, 240, 64 + i % 3));
    for (int i = 0; i < 4; ++i) melody.push_back(note(1920 + i * 480, 480, 67 - i));
    melody.push_back(note(1920, 480, 55));
    melody.push_back(note(2880, 480, 52));
    melody.push_back(note(3000, 0, 70));  // zero length: ignored
    const std::string before = key(melody);

    auto lyric = gen::parseLyric("'twin-kle 'lit-tle / 'star a-'bove");
    LS_CHECK(lyric.ok());
    auto r = gen::setLyricOnMelody(lyric.value(), tm, melody);
    LS_CHECK(r.ok());
    const gen::LyricSetting& s = r.value();
    LS_CHECK(s.onsets.size() == 12);
    LS_CHECK(s.set == 7 && s.leftOut == 0 && s.stressMarks);
    LS_CHECK(s.stressed == 4);
    LS_CHECK(s.share && *s.share >= 0.8);  // SC-001
    LS_CHECK(s.stressedOnStrong == 4);
    LS_CHECK(groupsCover(s));
    const std::vector<std::size_t> want = {0, 1, 4, 5, 8, 9, 10};  // earliest starts among the best groupings
    LS_CHECK(s.groups.size() == want.size());
    for (std::size_t i = 0; i < want.size(); ++i) LS_CHECK(s.groups[i].firstOnset == want[i]);
    LS_CHECK(s.groups.back().noteCount == 2);  // the melisma falls at the end
    LS_CHECK(s.groups[4].text == "star" && s.groups[4].line == 1 && s.groups[4].stressed);
    LS_CHECK(key(melody) == before);  // SC-002: the melody is read only

    // The one-syllable-per-note mapping (fail case): stressed syllables 0, 2, 4, 6 on onsets 0, 480, 960, 1440.
    {
        std::size_t stressed = 0, onStrong = 0, i = 0;
        for (const auto& line : lyric.value().lines)
            for (const auto& sy : line.syllables) {
                const Tick t = s.onsets[i++];
                if (!sy.stressed) continue;
                ++stressed;
                onStrong += (t % 1920 == 0 || t % 1920 == 960) ? 1 : 0;
            }
        LS_CHECK(stressed == 4 && static_cast<double>(onStrong) / static_cast<double>(stressed) < 0.8);
    }

    // Deterministic.
    auto again = gen::setLyricOnMelody(lyric.value(), tm, melody);
    LS_CHECK(again.ok() && again.value().groups.size() == s.groups.size());
    for (std::size_t i = 0; i < s.groups.size(); ++i) LS_CHECK(again.value().groups[i].firstOnset == s.groups[i].firstOnset);

    // Over-long lyric: one onset each, the rest left out (SC-003).
    {
        auto many = gen::parseLyric("a b c d e f g h i j k l m n o");
        LS_CHECK(many.ok());
        auto o = gen::setLyricOnMelody(many.value(), tm, melody);
        LS_CHECK(o.ok() && o.value().set == 12 && o.value().leftOut == 3 && groupsCover(o.value()));
        for (const auto& g : o.value().groups) LS_CHECK(g.noteCount == 1);
        LS_CHECK(!o.value().share && !o.value().stressMarks && o.value().stressed == 0);
    }
    // Empty melody: nothing set.
    {
        auto o = gen::setLyricOnMelody(lyric.value(), tm, {});
        LS_CHECK(o.ok() && o.value().set == 0 && o.value().leftOut == 7 && o.value().groups.empty());
    }
    // An onset off the eighth grid is not strong.
    {
        auto two = gen::parseLyric("la 'la");
        LS_CHECK(two.ok());
        const std::vector<Note> m = {note(1, 100, 60), note(500, 100, 62), note(960, 100, 64)};
        auto o = gen::setLyricOnMelody(two.value(), tm, m);
        LS_CHECK(o.ok() && o.value().groups.size() == 2 && o.value().groups[1].firstOnset == 2 && o.value().stressedOnStrong == 1);
        auto one = gen::parseLyric("'la");
        LS_CHECK(one.ok());
        auto p = gen::setLyricOnMelody(one.value(), tm, {note(1, 100, 60)});
        LS_CHECK(p.ok() && p.value().stressedOnStrong == 0 && p.value().share && *p.value().share == 0.0);
    }
    // More than 4,096 onsets is refused.
    {
        std::vector<Note> big;
        for (int i = 0; i < 4097; ++i) big.push_back(note(i * 10, 10, 60));
        auto o = gen::setLyricOnMelody(lyric.value(), tm, big);
        LS_CHECK(!o.ok() && o.error().code == "composer.brief.lyrics");
    }
    std::printf("lyric_setting_check: OK\n");
    return 0;
}
