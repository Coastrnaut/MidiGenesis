// MG-1234 album links on planted albums: a tune hidden in an inner voice of three otherwise unrelated songs gives a link
// rate above chance; the top line alone does not find it (planted failure). Without the tune the rate lies within
// chance, and an album without declared motifs is measured all the same (planted failure: a rate read from the bible
// only). Also: declared motifs are held out, the figures are those of the public fingerprint, and albums that cannot be
// measured give no number. Qt-free (mg_core only), offline. Prints "album_links_check: OK".
#include "mg_test_main.h"

#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/analysis/album_links.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;

namespace {

constexpr Tick Q = 480;

// Three lines from the same six intervals in different orders: no two of them share four intervals in a row, so the
// songs share their step vocabulary but no figure.
const std::vector<std::vector<int>> kOwnSteps = {{1, 2, 3, -1, -2, -3}, {1, -1, 2, -2, 3, -3}, {1, -2, 3, -1, 2, -3}};
const std::vector<int> kTuneSteps = {5, -3, 4, -1, 2, -5, 7, -2, -4, 3, 1, -6, 5};  // fourteen notes, nine figures

std::vector<int> line(int start, const std::vector<int>& steps, std::size_t notes) {
    std::vector<int> out = {start};
    while (out.size() < notes) out.push_back(out.back() + steps[(out.size() - 1) % steps.size()]);
    return out;
}
void addNote(Composition& c, Track& t, Tick start, Tick duration, int pitch) {
    Note n;
    n.id = c.allocateId();
    n.start = start;
    n.duration = duration;
    n.pitch = pitch;
    n.velocity = 80;
    t.notes.push_back(n);
}
// One pad track; every voice plays one note per onset.
Composition pad(const std::vector<std::vector<int>>& voices, Tick step) {
    Composition c;
    Track t;
    t.id = c.allocateId();
    t.name = "Pad";
    t.role = TrackRole::Pad;
    for (std::size_t i = 0; i < voices.front().size(); ++i)
        for (const auto& v : voices) addNote(c, t, static_cast<Tick>(i) * step, step, v[i]);
    c.tracks.push_back(t);
    return c;
}
// The tune in the middle voice, at another pitch in each song and at half speed in the last.
std::vector<Composition> plantedSongs() {
    std::vector<Composition> songs;
    const int up[] = {0, 2, 5};
    for (std::size_t s = 0; s < 3; ++s)
        songs.push_back(pad({line(84, kOwnSteps[s], 14), line(60 + up[s], kTuneSteps, 14), line(40, kOwnSteps[s], 14)}, s == 2 ? 2 * Q : Q));
    return songs;
}
std::vector<Composition> unrelatedSongs() {
    std::vector<Composition> songs;
    for (const auto& steps : kOwnSteps) songs.push_back(pad({line(72, steps, 16)}, Q));
    return songs;
}
std::vector<AlbumSongInput> inputs(const std::vector<Composition>& songs) {
    const char* names[] = {"one", "two", "three"};
    std::vector<AlbumSongInput> in;
    for (std::size_t s = 0; s < songs.size(); ++s) in.push_back({names[s], &songs[s]});
    return in;
}
AlbumMotifInput motif(const std::string& name, std::size_t notes) {
    AlbumMotifInput m;
    m.name = name;
    const auto pitches = line(50, kTuneSteps, notes);
    for (std::size_t i = 0; i < notes; ++i) {
        Note n;
        n.start = static_cast<Tick>(i) * Q;
        n.duration = Q;
        n.pitch = pitches[i];
        m.notes.push_back(n);
    }
    return m;
}

int plantedTune() {
    const auto songs = plantedSongs();
    const auto in = inputs(songs);
    const auto r = albumLinks(in, {});
    CHECK(r.measured && r.verdict == "above_chance" && r.rate > r.chanceHigh && r.rate > r.chanceMean);
    CHECK(r.linkCount == 9 && r.links.size() == 9 && r.linked == 27 && r.figures == 45);
    for (const auto& link : r.links) {
        CHECK(link.steps.size() == 4 && link.places.size() == 3);
        for (std::size_t s = 0; s < 3; ++s) {
            CHECK(link.places[s].song == in[s].id && link.places[s].track == 0 && link.places[s].trackName == "Pad");
            CHECK(link.places[s].voice == "top2");
        }
        CHECK(link.places[2].start == 2 * link.places[0].start && link.places[0].bar == static_cast<int>(link.places[0].start / (4 * Q)));
    }
    std::printf("planted album: rate %.4f, chance %.4f (%.4f..%.4f)\n", r.rate, r.chanceMean, r.chanceLow, r.chanceHigh);
    // Planted failure: reading the top line only misses the tune.
    AlbumLinkOptions top;
    top.topLineOnly = true;
    const auto t = albumLinks(in, {}, top);
    CHECK(t.measured && t.rate < r.rate && t.linkCount == 0 && t.verdict != "above_chance");
    // Repeatable; another seed is named in the report.
    CHECK(albumLinksJson(r).dump() == albumLinksJson(albumLinks(in, {})).dump());
    AlbumLinkOptions seed;
    seed.seed = 7;
    CHECK(albumLinksJson(albumLinks(in, {}, seed))["seed"].asInt() == 7);
    return 0;
}

int unrelated() {
    const auto songs = unrelatedSongs();
    const auto r = albumLinks(inputs(songs), {});  // no bible: measured all the same
    CHECK(r.measured && r.figures == 18 && r.linked == 0 && r.links.empty());
    CHECK(r.verdict == "within_chance" && r.chanceLow <= r.rate && r.rate <= r.chanceHigh);
    CHECK(r.chanceHigh > 0.0 && r.chanceMean > 0.0);  // the songs could share figures by chance: the interval is no empty point
    std::printf("unrelated album: rate %.4f, chance %.4f (%.4f..%.4f)\n", r.rate, r.chanceMean, r.chanceLow, r.chanceHigh);
    return 0;
}

int heldOut() {
    const auto songs = plantedSongs();
    const auto in = inputs(songs);
    // The declared tune no longer counts as a link.
    const auto whole = albumLinks(in, {motif("TUNE", 14)});
    CHECK(whole.motifs.size() == 1 && whole.motifs[0].heldOut);
    CHECK(whole.measured && whole.linked == 0 && whole.figures == 18);
    for (const auto& s : whole.songs) CHECK(s.heldOut == 9 && s.figures == 6);
    // Four notes hold out the one figure that contains them; three notes are too short.
    const auto four = albumLinks(in, {motif("FOUR", 4)});
    CHECK(four.motifs[0].heldOut && four.songs[0].heldOut == 1 && four.linkCount == 8);
    const auto three = albumLinks(in, {motif("THREE", 3)});
    CHECK(!three.motifs[0].heldOut && three.linkCount == 9);
    CHECK(albumLinksJson(three)["motifs"].asArray()[0]["reason"].isString());
    return 0;
}

// The figures are those of the public all-voice fingerprint.
int sameAsFingerprint() {
    auto songs = plantedSongs();
    // Percussion is not read, even when all songs share it.
    for (auto& c : songs) {
        Track drums;
        drums.id = c.allocateId();
        drums.role = TrackRole::Drums;
        drums.channel = 9;
        for (int i = 0; i < 16; ++i) addNote(c, drums, i * Q, Q / 2, i % 2 ? 38 : 36);
        c.tracks.push_back(drums);
    }
    const auto r = albumLinks(inputs(songs), {});
    std::map<FingerprintUnit, int> songsOfUnit;
    for (std::size_t s = 0; s < songs.size(); ++s) {
        const auto f = invariantFingerprint(songs[s], 4, FingerprintVoices::All);
        CHECK(f.units.size() == r.songs[s].figures);
        for (const auto& u : f.units) ++songsOfUnit[u.first];
    }
    std::set<FingerprintUnit> shared, listed;
    for (const auto& u : songsOfUnit)
        if (u.second >= 2) shared.insert(u.first);
    for (const auto& l : r.links) listed.insert(l.steps);
    CHECK(!shared.empty() && shared == listed);
    return 0;
}

int notMeasured() {
    const auto songs = plantedSongs();
    auto refused = [](const AlbumLinkReport& r) {
        const Json j = albumLinksJson(r);
        return !r.measured && !r.reason.empty() && r.verdict.empty() && j["figures"].isNull() && j["chance_low"].isNull() && r.links.empty();
    };
    CHECK(refused(albumLinks({}, {})));
    CHECK(refused(albumLinks({{"one", &songs[0]}}, {})));
    const auto planned = albumLinks({{"one", &songs[0]}, {"two", nullptr}}, {});
    CHECK(refused(planned) && planned.songs.size() == 2 && !planned.songs[1].measured && !planned.songs[1].reason.empty());
    const Composition five = pad({line(60, kTuneSteps, 5)}, Q);  // five notes: no figure
    CHECK(refused(albumLinks({{"one", &songs[0]}, {"two", &five}}, {})));
    // A third, unusable song does not stop the measurement of the other two.
    const auto mixed = albumLinks({{"one", &songs[0]}, {"five", &five}, {"three", &songs[2]}}, {});
    CHECK(mixed.measured && !mixed.songs[1].measured && mixed.linkCount == 9 && mixed.links[0].places.size() == 2);
    CHECK(mixed.links[0].places[1].song == "three" && mixed.songs[2].linked == 9);
    return 0;
}

}  // namespace

MG_TEST_MAIN(album_links_check) {
    if (plantedTune() || unrelated() || heldOut() || sameAsFingerprint() || notMeasured()) return 1;
    std::printf("album_links_check: OK\n");
    return 0;
}
