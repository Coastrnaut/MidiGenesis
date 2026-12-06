#pragma once
// MG-753 (R6-217) shared test support for the three cadence tests. Written from the MG-725 `mg.theory.notes/1` format
// and the fixture label files only (rule B5: no reference implementation file is read).
//  - loadPassage: notes.json -> Composition (one track per voice in role order, track name = voice name, chord map
//    from `chords`, key from `key`, PPQ 480 4/4) plus its phrase_ends and declared voice order, and the paired
//    label.json;
//  - cadencePassages: the 31 dev cadence passages (cd.*, hn.cadence_*, we-11a..g);
//  - loadSongs: the 24 R6-004 songs (tests/fixtures/r6/main/songs/*.mgl, compiled with seed 20261203);
//  - matching keys of the frozen §15 rule plus iac_reason and none_reason (shared exact-multiset scoring rule of
//    MG-728 contracts/reference-cli.md).
#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/theory/checkers_harmony.h"

namespace mg::cadtest {

namespace fs = std::filesystem;

inline constexpr std::uint64_t kCompileSeed = 20261203;

inline std::string readText(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

inline std::optional<Json> readJson(const fs::path& p) {
    auto j = Json::parse(readText(p));
    if (!j.ok()) return std::nullopt;
    return j.value();
}

struct NoteIn {
    Tick tick = 0, dur = 0;
    int pitch = 60;
};

struct VoiceIn {
    std::string name;
    std::vector<NoteIn> notes;
};

struct ChordIn {
    Tick tick = 0, dur = 0;
    std::string roman;
    int root = 0;
    std::vector<int> pcs;
};

// Builds a composition in the fixture conventions: track k = voice k (role order), channels avoid 9.
inline Composition buildComposition(const std::vector<VoiceIn>& voices, const std::vector<ChordIn>& chords, int tonic,
                                    bool minor) {
    Composition c;
    c.timeMap = TimeMap(480);
    c.key = KeySignature{tonic, minor ? "minor" : "major"};
    c.keyDeclared = true;
    for (std::size_t i = 0; i < voices.size(); ++i) {
        Track t;
        t.id = c.allocateId();
        t.name = voices[i].name;
        t.channel = static_cast<int>(i < 9 ? i : i + 1);
        for (const auto& n : voices[i].notes) {
            Note x;
            x.id = c.allocateId();
            x.start = n.tick;
            x.duration = n.dur;
            x.pitch = n.pitch;
            x.velocity = 80;
            t.notes.push_back(x);
        }
        c.tracks.push_back(std::move(t));
    }
    for (const auto& ch : chords) {
        ChordEvent e;
        e.start = ch.tick;
        e.duration = ch.dur;
        e.roman = ch.roman;
        e.symbol = ch.roman;
        e.root = ch.root;
        e.pitchClasses = ch.pcs;
        c.chords.push_back(std::move(e));
    }
    return c;
}

inline std::vector<std::size_t> declaredOrder(const Composition& c) {
    std::vector<std::size_t> v;
    for (std::size_t i = 0; i < c.tracks.size(); ++i) v.push_back(i);
    return v;
}

struct Passage {
    std::string id;
    std::string texture;  // chorale | pop | worked_example
    Composition comp;
    std::vector<Tick> phraseEnds;
    std::vector<std::size_t> voiceOrder;
    KeySignature constructionKey;
    Json label;
    theory::CadenceOptions options() const {
        theory::CadenceOptions o;
        o.phraseEnds = phraseEnds;
        o.voiceOrder = voiceOrder;
        return o;
    }
};

inline std::optional<Passage> loadPassage(const fs::path& notesPath, std::string& err) {
    auto nj = readJson(notesPath);
    if (!nj || (*nj)["schema"].asString() != "mg.theory.notes/1") {
        err = notesPath.filename().string() + ": not an mg.theory.notes/1 file";
        return std::nullopt;
    }
    const Json& n = *nj;
    if (n["ppq"].asInt() != 480) {
        err = notesPath.filename().string() + ": ppq is not 480";
        return std::nullopt;
    }
    std::vector<VoiceIn> voices;
    std::vector<std::pair<std::int64_t, VoiceIn>> ranked;
    for (const auto& v : n["voices"].asArray()) {
        VoiceIn vi;
        vi.name = v["name"].asString();
        for (const auto& x : v["notes"].asArray())
            vi.notes.push_back({x["tick"].asInt(), x["dur"].asInt(), static_cast<int>(x["pitch"].asInt())});
        ranked.emplace_back(v["rank"].asInt(), std::move(vi));
    }
    std::stable_sort(ranked.begin(), ranked.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    for (auto& r : ranked) voices.push_back(std::move(r.second));
    std::vector<ChordIn> chords;
    for (const auto& ch : n["chords"].asArray()) {
        ChordIn ci{ch["tick"].asInt(), ch["dur"].asInt(), ch["roman"].asString(), static_cast<int>(ch["root_pc"].asInt()), {}};
        for (const auto& p : ch["pcs"].asArray()) ci.pcs.push_back(static_cast<int>(p.asInt()));
        chords.push_back(std::move(ci));
    }
    const int tonic = static_cast<int>(n["key"]["tonic_pc"].asInt());
    const bool minor = n["key"]["mode"].asString() == "minor";
    Passage p;
    p.id = n["passage_id"].asString();
    p.comp = buildComposition(voices, chords, tonic, minor);
    p.comp.title = p.id;
    for (const auto& t : n["phrase_ends"].asArray()) p.phraseEnds.push_back(t.asInt());
    p.voiceOrder = declaredOrder(p.comp);
    p.constructionKey = KeySignature{tonic, minor ? "minor" : "major"};
    std::string ln = notesPath.filename().string();
    ln = ln.substr(0, ln.size() - std::string(".notes.json").size()) + ".label.json";
    auto lj = readJson(notesPath.parent_path() / ln);
    if (!lj) {
        err = ln + ": missing or not JSON";
        return std::nullopt;
    }
    p.label = *lj;
    p.texture = p.label["kind"].asString() == "worked_example" ? "worked_example" : p.label["texture"].asString();
    return p;
}

inline bool isCadencePassage(const std::string& file) {
    auto starts = [&](const char* s) { return file.rfind(s, 0) == 0; };
    const std::string suf = ".notes.json";
    if (file.size() <= suf.size() || file.compare(file.size() - suf.size(), suf.size(), suf) != 0) return false;
    return starts("cd.") || starts("hn.cadence_") || starts("we-11");
}

// The 31 dev cadence passages, sorted by file name. `errors` gets one line per problem (count included).
inline std::vector<Passage> cadencePassages(const fs::path& dev, std::vector<std::string>& errors) {
    std::vector<fs::path> files;
    if (fs::is_directory(dev))
        for (const auto& e : fs::directory_iterator(dev))
            if (isCadencePassage(e.path().filename().string())) files.push_back(e.path());
    std::sort(files.begin(), files.end());
    std::vector<Passage> out;
    for (const auto& f : files) {
        std::string err;
        if (auto p = loadPassage(f, err)) out.push_back(std::move(*p));
        else errors.push_back(err);
    }
    if (out.size() != 31) errors.push_back("expected 31 dev cadence passages, found " + std::to_string(out.size()));
    return out;
}

struct Song {
    std::string name;
    Composition comp;
};

inline std::vector<Song> loadSongs(const fs::path& dir, std::vector<std::string>& errors) {
    std::vector<fs::path> files;
    if (fs::is_directory(dir))
        for (const auto& e : fs::directory_iterator(dir))
            if (e.path().extension() == ".mgl") files.push_back(e.path());
    std::sort(files.begin(), files.end());
    std::vector<Song> out;
    for (const auto& f : files) {
        auto parsed = mgl::parseAny(readText(f));
        if (!parsed.ok()) {
            errors.push_back(f.filename().string() + ": does not parse");
            continue;
        }
        mgl::CompileOptions o;
        o.seed = kCompileSeed;
        auto compiled = mgl::compile(*parsed.document, o);
        if (!compiled.ok()) {
            errors.push_back(f.filename().string() + ": does not compile");
            continue;
        }
        out.push_back({f.stem().string(), *compiled.composition});
    }
    if (out.size() != 24) errors.push_back("expected 24 R6-004 songs, found " + std::to_string(out.size()));
    return out;
}

// Matching key of one cad.type finding (frozen §15 plus iac_reason and none_reason).
inline std::string matchKey(const Json& f) {
    std::string k = f["rule_id"].asString() + "|" + f["subtype"].asString() + "|";
    for (const auto& v : f["voices"].asArray()) k += v.asString() + ",";
    k += "|" + std::to_string(f["tick"].asInt()) + "|";
    for (const auto& r : f["evidence"]["iac_reason"].asArray()) k += r.asString() + ",";
    k += "|" + (f["evidence"]["none_reason"].isNull() ? std::string("null") : f["evidence"]["none_reason"].asString());
    return k;
}

inline std::vector<std::string> expectedCadenceKeys(const Json& label) {
    std::vector<std::string> v;
    for (const auto& e : label["expected"].asArray())
        if (e["rule_id"].asString() == "cad.type") v.push_back(matchKey(e));
    std::sort(v.begin(), v.end());
    return v;
}

inline std::vector<std::string> reportKeys(const theory::CadenceModeReport& r) {
    std::vector<std::string> v;
    for (const auto& f : r.findings) v.push_back(matchKey(theory::findingToJson(f)));
    std::sort(v.begin(), v.end());
    return v;
}

inline std::string joinKeys(const std::vector<std::string>& v) {
    std::string s = "[";
    for (const auto& x : v) s += x + "; ";
    return s + "]";
}

inline bool hasNa(const theory::CadenceModeReport& r, std::optional<Tick> tick, const std::string& reason,
                  const std::string& detail = "*") {
    for (const auto& n : r.notApplicable)
        if (n.tick == tick && n.reason == reason && (detail == "*" || n.detail == detail)) return true;
    return false;
}

inline std::string keyName(const KeySignature& k) { return std::to_string(k.tonic) + " " + k.scale; }

// Notes and chords of an inline JSON passage (tests/r6/theory/cadence/*.json): {key {tonic_pc, mode}, voices [{name,
// notes [[tick, dur, pitch], ...]}], chords [[tick, dur, roman, root, [pcs]], ...], phrase_ends [..], sections
// [[startBar, bars], ...]}.
inline Composition compositionFromInline(const Json& j) {
    std::vector<VoiceIn> voices;
    for (const auto& v : j["voices"].asArray()) {
        VoiceIn vi;
        vi.name = v["name"].asString();
        for (const auto& x : v["notes"].asArray()) {
            const auto& a = x.asArray();
            vi.notes.push_back({a[0].asInt(), a[1].asInt(), static_cast<int>(a[2].asInt())});
        }
        voices.push_back(std::move(vi));
    }
    std::vector<ChordIn> chords;
    for (const auto& ch : j["chords"].asArray()) {
        const auto& a = ch.asArray();
        ChordIn ci{a[0].asInt(), a[1].asInt(), a[2].asString(), static_cast<int>(a[3].asInt()), {}};
        for (const auto& p : a[4].asArray()) ci.pcs.push_back(static_cast<int>(p.asInt()));
        chords.push_back(std::move(ci));
    }
    Composition c = buildComposition(voices, chords, static_cast<int>(j["key"]["tonic_pc"].asInt()),
                                     j["key"]["mode"].asString() == "minor");
    for (const auto& s : j["sections"].asArray()) {
        Section sec;
        sec.startBar = static_cast<int>(s.asArray()[0].asInt());
        sec.bars = static_cast<int>(s.asArray()[1].asInt());
        sec.label = "s" + std::to_string(c.sections.size());
        c.sections.push_back(sec);
    }
    return c;
}

}  // namespace mg::cadtest
