// The place of a section, "Chorus, bar 17" (MG-3561). Links only mg_core.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/section_place.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;

namespace {
Section section(std::string label, int startBar) {
    Section s;
    s.label = std::move(label);
    s.startBar = startBar;
    s.bars = 4;
    return s;
}
bool says(const Result<std::size_t>& r, const std::string& code, const std::string& text) {
    if (!r.ok() && r.error().code == code && r.error().message.find(text) != std::string::npos) return true;
    std::fprintf(stderr, "got: %s\n", r.ok() ? "a section" : (r.error().code + " " + r.error().message).c_str());
    return false;
}
}  // namespace

MG_TEST_MAIN(section_place_check) {
    const std::vector<Section> song = {section("Intro", 0), section("Chorus", 4), section("Verse", 8), section("Chorus", 16)};
    CHECK(sectionPlace(song[3]) == "Chorus, bar 17");
    // One section has the name: the name is enough, and the place works as well.
    CHECK(findSection(song, "Verse").ok() && findSection(song, "Verse").value() == 2);
    CHECK(findSection(song, "Verse, bar 9").ok() && findSection(song, "Verse, bar 9").value() == 2);
    // Two have it: the name is refused and both are listed, a place names one.
    CHECK(says(findSection(song, "Chorus"), "section.several", "\"Chorus\" is the name of 2 sections: Chorus, bar 5; Chorus, bar 17. Name one of them"));
    CHECK(findSection(song, "Chorus, bar 5").ok() && findSection(song, "Chorus, bar 5").value() == 1);
    CHECK(findSection(song, "Chorus, bar 17").ok() && findSection(song, "Chorus, bar 17").value() == 3);
    // None at that bar: the places that exist. No such name at all: nothing to list.
    CHECK(says(findSection(song, "Chorus, bar 9"), "section.none", "sections with that name: Chorus, bar 5; Chorus, bar 17"));
    const auto none = findSection(song, "Bridge");
    CHECK(says(none, "section.none", "there is no section \"Bridge\"") && none.error().message.find("with that name") == std::string::npos);
    CHECK(says(findSection({}, "Chorus"), "section.none", "Chorus"));
    // A real name that looks like a place wins over the place.
    std::vector<Section> odd = song;
    odd.push_back(section("Chorus, bar 17", 24));
    CHECK(findSection(odd, "Chorus, bar 17").ok() && findSection(odd, "Chorus, bar 17").value() == 4);
    // Two of one name at one bar can't be told apart.
    const std::vector<Section> twins = {section("Chorus", 4), section("Chorus", 4)};
    CHECK(says(findSection(twins, "Chorus, bar 5"), "section.several", "2 sections named \"Chorus\" begin at bar 5; rename one of them first"));
    // A long list is cut.
    std::vector<Section> many;
    for (int i = 0; i < 11; ++i) many.push_back(section("Part", i * 4));
    const auto cut = findSection(many, "Part");
    CHECK(says(cut, "section.several", "Part, bar 29 and 3 more") && cut.error().message.find("Part, bar 33") == std::string::npos);
    std::printf("section_place_check: OK\n");
    return 0;
}
