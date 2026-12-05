// MG-725 (R6-176) core.r6_theory_fixtures_load: the committed development split of the constructed theory fixtures
// (tests/r6/theory/fixtures/dev/, contract docs/lab/engineering/rounds/round6/contracts/theory-fixtures.md) reads the
// same through the three core readers. Written before the fixtures existed. For every passage <id>.label.json:
//  - <id>.notes.json parses (mg::Json) and holds voices in role order with sorted, non-overlapping notes;
//  - <id>.mid (readSmf + smfToComposition) has one track per voice, named after it, with the same notes
//    (onset, duration, pitch);
//  - <id>.mgl, when the label names one, parses and compiles; its tracks hold the same notes and its chord map has the
//    note list's chords (tick, duration, root, pitch classes);
//  - every expected finding of the label names voices that exist and sound at its tick, and its tick follows
//    tick = (bar - 1) * 1920 + (beat - 1) * 480.
// Fails when no passage is found. Qt-free, offline; runs in every preset including the core-only one.
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/midi/smf.h"

namespace {
namespace fs = std::filesystem;
using namespace mg;

int failures = 0;
void fail(const std::string& id, const std::string& what) {
    if (failures < 40) std::printf("FAIL %s: %s\n", id.c_str(), what.c_str());
    ++failures;
}

using NoteKey = std::tuple<Tick, Tick, int>;  // onset, duration, pitch
using Voices = std::map<std::string, std::vector<NoteKey>>;

std::string readText(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

Voices fromTracks(const Composition& c) {
    Voices v;
    for (const auto& t : c.tracks) {
        if (t.notes.empty()) continue;
        auto& list = v[t.name];
        for (const auto& n : t.notes) list.emplace_back(n.start, n.duration, n.pitch);
        std::sort(list.begin(), list.end());
    }
    return v;
}

void checkPassage(const fs::path& dir, const std::string& id) {
    auto label = Json::parse(readText(dir / (id + ".label.json")));
    if (!label.ok()) return fail(id, "label does not parse");
    const Json& lab = label.value();
    const Json& files = lab["files"];
    auto notesDoc = Json::parse(readText(dir / files["notes"].asString()));
    if (!notesDoc.ok()) return fail(id, "note list does not parse");
    const Json& nl = notesDoc.value();
    if (nl["ppq"].asInt() != 480) fail(id, "ppq is not 480");

    // Note list voices.
    Voices expected;
    std::vector<std::string> order;
    for (const auto& voice : nl["voices"].asArray()) {
        const std::string name = voice["name"].asString();
        order.push_back(name);
        auto& list = expected[name];
        Tick lastEnd = 0;
        for (const auto& n : voice["notes"].asArray()) {
            const Tick on = n["tick"].asInt(), dur = n["dur"].asInt();
            if (on < lastEnd || dur <= 0) fail(id, "voice " + name + " notes overlap or have no duration");
            lastEnd = on + dur;
            list.emplace_back(on, dur, static_cast<int>(n["pitch"].asInt()));
        }
    }
    if (order.empty()) return fail(id, "note list has no voice");

    // SMF.
    auto bytes = midi::readFileBytes((dir / files["smf"].asString()).string());
    if (!bytes.ok()) return fail(id, "SMF unreadable");
    auto smf = midi::readSmf(bytes.value());
    if (!smf.ok()) return fail(id, "SMF does not parse");
    midi::ImportReport rep;
    auto comp = midi::smfToComposition(smf.value(), rep);
    if (!comp.ok()) return fail(id, "SMF import failed");
    if (fromTracks(comp.value()) != expected) fail(id, "SMF notes differ from the note list");

    // MGL.
    if (files["mgl"].isString()) {
        const std::string text = readText(dir / files["mgl"].asString());
        auto parsed = mgl::parseText(text);
        if (!parsed.ok()) {
            std::string codes;
            for (const auto& d : parsed.diagnostics) codes += " " + d.code;
            return fail(id, "MGL does not parse:" + codes);
        }
        auto compiled = mgl::compile(*parsed.document);
        if (!compiled.ok()) {
            std::string codes;
            for (const auto& d : compiled.diagnostics) codes += " " + d.code;
            return fail(id, "MGL does not compile:" + codes);
        }
        if (fromTracks(*compiled.composition) != expected) fail(id, "MGL notes differ from the note list");
        std::vector<std::tuple<Tick, Tick, int, std::set<int>>> want, got;
        for (const auto& ch : nl["chords"].asArray()) {
            std::set<int> pcs;
            for (const auto& pc : ch["pcs"].asArray()) pcs.insert(static_cast<int>(pc.asInt()));
            want.emplace_back(ch["tick"].asInt(), ch["dur"].asInt(), static_cast<int>(ch["root_pc"].asInt()), pcs);
        }
        for (const auto& ch : compiled.composition->chords) {
            std::set<int> pcs(ch.pitchClasses.begin(), ch.pitchClasses.end());
            got.emplace_back(ch.start, ch.duration, ch.root, pcs);
        }
        if (want != got) fail(id, "MGL chord map differs from the note list (" + std::to_string(got.size()) + " vs " +
                                      std::to_string(want.size()) + " chords)");
    } else if (!lab["mgl_reason"].isString()) {
        fail(id, "no MGL file and no mgl_reason");
    }

    // Expected findings refer to sounding voices at a consistent location.
    for (const auto& f : lab["expected"].asArray()) {
        if (f["rule_id"].asString() == "key.estimate") continue;
        const Tick tick = f["tick"].asInt();
        const double beat = f["beat"].asDouble();
        const Tick fromBarBeat = (f["bar"].asInt() - 1) * 1920 + static_cast<Tick>(std::lround((beat - 1.0) * 480.0));
        if (fromBarBeat != tick) fail(id, "expected finding tick does not match its bar and beat");
        for (const auto& v : f["voices"].asArray()) {
            auto it = expected.find(v.asString());
            if (it == expected.end()) {
                fail(id, "expected finding names unknown voice " + v.asString());
                continue;
            }
            bool sounding = false;
            for (const auto& [on, dur, pitch] : it->second) sounding |= on <= tick && tick < on + dur;
            if (!sounding) fail(id, "voice " + v.asString() + " does not sound at the expected tick");
        }
    }
}
}  // namespace

MG_TEST_MAIN_ARGS(r6_theory_fixtures_load_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("usage: r6_theory_fixtures_load_check <fixtures/dev directory>\n");
        return 2;
    }
    const fs::path dir = argv[1];
    std::vector<std::string> ids;
    std::error_code ec;
    for (const auto& e : fs::directory_iterator(dir, ec)) {
        const std::string name = e.path().filename().string();
        const std::string suffix = ".label.json";
        if (name.size() > suffix.size() && name.compare(name.size() - suffix.size(), suffix.size(), suffix) == 0)
            ids.push_back(name.substr(0, name.size() - suffix.size()));
    }
    std::sort(ids.begin(), ids.end());
    if (ids.empty()) {
        std::printf("FAIL no passage under %s\n", dir.string().c_str());
        return 1;
    }
    for (const auto& id : ids) checkPassage(dir, id);
    if (failures) {
        std::printf("r6_theory_fixtures_load_check: %d failure(s) in %zu passages\n", failures, ids.size());
        return 1;
    }
    std::printf("r6_theory_fixtures_load_check: OK (%zu passages)\n", ids.size());
    return 0;
}
