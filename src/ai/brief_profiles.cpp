// MG-3602 (proof E): the genre profiles of the brief, as data. Each profile is one JSON document; the studio records its
// SHA-256 with every brief and request it shapes, so an archived request is replayed from its own profile text and never
// rebuilt from a later profile (steer d40c4f92a section 2). A new profile composes existing capabilities: its dialect is
// one of the MG Chart dialects, its lanes are that dialect's lanes and its kit is that dialect's drum map. Ranges are the
// playable MIDI pitches the profile assumes for its lanes; lanes without a row play 0..127.
#include "midigenesis/ai/brief.h"

#include "midigenesis/core/project.h"

namespace mg::ai::brief {

namespace {

const char* const kFunk = R"({
  "id": "funk", "version": 1, "name": "Funk", "dialect": "funk",
  "genre_words": ["funk", "funky"],
  "kit": "funk-gm@1",
  "modes": ["dorian", "minor", "mixolydian", "major"],
  "defaults": {"tempo": 104, "metre": [4, 4], "key": ["A", "dorian"], "tuning": "standard", "swing": 56,
               "feel": "sixteenth pocket",
               "sections": [["Intro", 4], ["Verse", 8], ["Chorus", 8], ["Verse", 8], ["Chorus", 8], ["Break", 4], ["Outro", 4]]},
  "lanes": [
    {"id": "KICK", "role": "drums", "band": true}, {"id": "SNARE", "role": "drums", "band": true},
    {"id": "HATS", "role": "drums", "band": true}, {"id": "CYM", "role": "drums"}, {"id": "CONGA", "role": "percussion"},
    {"id": "BASS", "role": "bass", "low": 28, "high": 67, "articulations": ["finger", "slap"], "band": true},
    {"id": "SYNB", "role": "synth bass", "low": 24, "high": 60},
    {"id": "GTR", "role": "rhythm guitar", "low": 40, "high": 84, "articulations": ["mute", "open"], "band": true},
    {"id": "GTS", "role": "lead guitar", "low": 40, "high": 88},
    {"id": "CLAV", "role": "keys", "low": 36, "high": 96, "band": true},
    {"id": "EP", "role": "keys", "low": 28, "high": 103}, {"id": "ORGAN", "role": "keys", "low": 36, "high": 96},
    {"id": "TPT", "role": "horn", "low": 54, "high": 86}, {"id": "SAX", "role": "horn", "low": 49, "high": 81},
    {"id": "BONE", "role": "horn", "low": 40, "high": 72}, {"id": "SOLO", "role": "horn", "low": 44, "high": 76},
    {"id": "STRINGS", "role": "strings", "low": 40, "high": 96}, {"id": "LEAD", "role": "lead synth", "low": 36, "high": 96},
    {"id": "VIBES", "role": "mallets", "low": 53, "high": 89}
  ],
  "lane_words": {"bass": ["BASS"], "slap": ["BASS:slap"], "guitar": ["GTR"], "clav": ["CLAV"], "clavinet": ["CLAV"],
                 "organ": ["ORGAN"], "piano": ["EP"], "horn": ["TPT", "SAX", "BONE"], "horns": ["TPT", "SAX", "BONE"],
                 "brass": ["TPT", "SAX", "BONE"], "trumpet": ["TPT"], "sax": ["SAX"], "saxophone": ["SAX"],
                 "trombone": ["BONE"], "strings": ["STRINGS"], "synth": ["LEAD"], "vibes": ["VIBES"], "congas": ["CONGA"]},
  "checks": ["chart.check"],
  "offline": {"preset": "funk", "stand_in": false}
})";

const char* const kIndustrial = R"({
  "id": "industrial_metal", "version": 1, "name": "Industrial metal", "dialect": "industrial",
  "genre_words": ["industrial", "metal"],
  "kit": "industrial-gm@1",
  "modes": ["minor", "phrygian", "dorian", "locrian"],
  "defaults": {"tempo": 140, "metre": [4, 4], "key": ["E", "phrygian"], "tuning": "standard", "swing": 50,
               "feel": "straight eighths",
               "sections": [["Intro", 4], ["Verse", 8], ["Chorus", 8], ["Verse", 8], ["Chorus", 8], ["Bridge", 8], ["Chorus", 8], ["Outro", 4]]},
  "lanes": [
    {"id": "KICK", "role": "drums", "band": true}, {"id": "SNARE", "role": "drums", "band": true},
    {"id": "HATS", "role": "drums", "band": true}, {"id": "CYM", "role": "drums", "band": true}, {"id": "TOMS", "role": "drums"},
    {"id": "MACH", "role": "machine percussion"},
    {"id": "BASS", "role": "bass", "low": 26, "high": 60, "band": true}, {"id": "SUB", "role": "sub bass", "low": 24, "high": 48},
    {"id": "SEQ", "role": "synth bass", "low": 24, "high": 60},
    {"id": "GTL", "role": "rhythm guitar", "low": 38, "high": 76, "articulations": ["mute", "open"], "band": true},
    {"id": "GTR", "role": "rhythm guitar", "low": 38, "high": 76, "articulations": ["mute", "open"], "band": true},
    {"id": "GTS", "role": "lead guitar", "low": 40, "high": 88},
    {"id": "LEAD", "role": "lead synth", "low": 48, "high": 96, "band": true}, {"id": "ARP", "role": "arpeggio", "low": 36, "high": 96},
    {"id": "PAD", "role": "pad", "low": 36, "high": 84, "band": true}, {"id": "CHOIR", "role": "choir", "low": 40, "high": 81},
    {"id": "STRINGS", "role": "strings", "low": 40, "high": 96}, {"id": "PIANO", "role": "piano", "low": 21, "high": 108},
    {"id": "DRONE", "role": "drone", "low": 24, "high": 72}
  ],
  "lane_words": {"bass": ["BASS"], "sub": ["SUB"], "guitar": ["GTL", "GTR"], "guitars": ["GTL", "GTR"], "riff": ["GTL", "GTR"],
                 "solo": ["GTS"], "synth": ["LEAD"], "arp": ["ARP"], "arpeggio": ["ARP"], "pad": ["PAD"], "choir": ["CHOIR"],
                 "strings": ["STRINGS"], "piano": ["PIANO"], "drone": ["DRONE"]},
  "checks": ["chart.check"],
  "offline": {"preset": "rock", "stand_in": true}
})";

std::vector<std::string> strings(const Json& a) {
    std::vector<std::string> out;
    if (a.isArray())
        for (const auto& x : a.asArray()) out.push_back(x.asString());
    return out;
}

Profile load(const char* text) {
    Profile p;
    p.text = text;
    p.sha256 = sha256Hex(p.text);
    const Json j = Json::parse(p.text).value();  // compiled-in data; the tests read every profile
    p.id = j["id"].asString();
    p.version = static_cast<int>(j["version"].asInt());
    p.name = j["name"].asString();
    p.dialect = j["dialect"].asString() == "funk" ? chart::Dialect::Funk : chart::Dialect::Industrial;
    p.genreWords = strings(j["genre_words"]);
    p.kit = j["kit"].asString();
    p.modes = strings(j["modes"]);
    const Json& d = j["defaults"];
    p.tempo = d["tempo"].asDouble();
    p.metreNum = static_cast<int>(d["metre"].asArray()[0].asInt());
    p.metreDen = static_cast<int>(d["metre"].asArray()[1].asInt());
    p.keyTonic = d["key"].asArray()[0].asString();
    p.keyMode = d["key"].asArray()[1].asString();
    p.tuning = d["tuning"].asString();
    p.swing = d["swing"].asDouble();
    p.feel = d["feel"].asString();
    for (const auto& s : d["sections"].asArray()) p.sections.emplace_back(s.asArray()[0].asString(), static_cast<int>(s.asArray()[1].asInt()));
    // Every lane of the dialect, in its track order; the profile's rows give role, range and articulations.
    for (const auto& info : chart::dialectInfo(p.dialect).lanes) {
        ProfileLane l;
        l.id = info.code;
        l.role = "other";
        bool band = false;
        for (const auto& row : j["lanes"].asArray()) {
            if (row["id"].asString() != info.code) continue;
            l.role = row["role"].asString();
            l.low = static_cast<int>(row["low"].asInt(0));
            l.high = static_cast<int>(row["high"].asInt(127));
            l.articulations = strings(row["articulations"]);
            band = row["band"].asBool(false);
        }
        p.lanes.push_back(l);
        if (band) p.band.push_back(l);
    }
    for (const auto& [word, codes] : j["lane_words"].asObject()) p.laneWords.emplace_back(word, strings(codes));
    p.checks = strings(j["checks"]);
    p.offlinePreset = j["offline"]["preset"].asString();
    p.offlineStandIn = j["offline"]["stand_in"].asBool(false);
    return p;
}

}  // namespace

const ProfileLane* Profile::lane(std::string_view code) const {
    for (const auto& l : lanes)
        if (l.id == code) return &l;
    return nullptr;
}

const std::vector<Profile>& profiles() {
    static const std::vector<Profile> all = {load(kFunk), load(kIndustrial)};
    return all;
}

Result<Profile> findProfile(std::string_view idAtVersion) {
    for (const auto& p : profiles())
        if (p.idAtVersion() == idAtVersion) return p;
    return Result<Profile>::fail("brief.unknown_profile", "there is no profile " + std::string(idAtVersion));
}

}  // namespace mg::ai::brief
