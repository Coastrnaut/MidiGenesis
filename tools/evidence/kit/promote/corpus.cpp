// MG-1046 the kit dev corpus (mg.kit.corpus/1), `kit corpus check|diff` and the baseline operation section_sketch/1.
//
// Corpus: {schema, id, version >= 1, purpose "dev", briefs [{id, text, params {key, mode, metre, tempo, sections
// [{name, bars}], roles[], mood}}], splits {dev[], withheld[]}, sha256}. The sha256 is over the compact canonical JSON
// (sorted keys, no white space) without the sha256 field (research R2). A changed corpus is a new version; loading an
// edited file under its old version fails the hash. The exclusion list (mg.kit.corpus_exclusions/1 {names[]}) is data:
// each name is matched case-insensitively as a whole word in the brief's text and mood.
//
//   kit corpus check --corpus FILE [--exclusions FILE]      ok with id, version, sha256, split sizes
//   kit corpus diff --old FILE --new FILE --out FILE        mg.kit.corpus_change/1 (added, removed, edited by id)
//
// section_sketch/1 (route none): a deterministic two-track sketch of a brief: "melody" (channel 1) one scale note per
// beat or two, every note inside its bar; "drums" (channel 10) one hit per beat on the beat. Seeded by the attempt's
// definition seed and brief seed (SplitMix64, mg.kit.order/1's mixer). It exists so the dev corpus has a native
// baseline whose section structure the regress diagnostics can read.
#include "promote.h"

#include "../run/run.h"
#include "canonjson.h"
#include "midigenesis/midi/smf.h"

#include <algorithm>
#include <cctype>
#include <regex>
#include <set>

namespace mgevidence::kit::prom {

std::string corpusSha256(const mg::Json& doc) {
    mg::Json copy = mg::Json::object();
    for (const auto& [k, v] : doc.asObject())
        if (k != "sha256") copy[k] = v;
    return sha256(dumps(copy, Form::Compact));
}

std::string briefSha256(const mg::Json& brief) { return sha256(dumps(brief, Form::Compact)); }

namespace {

std::string lowerOf(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

bool wholeWord(const std::string& text, const std::string& name) {
    const std::string t = lowerOf(text), n = lowerOf(name);
    if (n.empty()) return false;
    for (std::size_t at = t.find(n); at != std::string::npos; at = t.find(n, at + 1)) {
        const bool left = at == 0 || !std::isalnum(static_cast<unsigned char>(t[at - 1]));
        const std::size_t e = at + n.size();
        const bool right = e >= t.size() || !std::isalnum(static_cast<unsigned char>(t[e]));
        if (left && right) return true;
    }
    return false;
}

}  // namespace

Corpus loadCorpus(const fs::path& file, const std::optional<fs::path>& exclusions) {
    Corpus c;
    c.doc = loadJson(file, "corpus");
    const mg::Json& d = c.doc;
    const std::string f = pathToUtf8(file);
    if (!d.isObject() || d["schema"].asString() != kCorpusSchema) refuse7("corpus_schema", f + " is not " + std::string(kCorpusSchema));
    if (!d["id"].isString() || d["id"].asString().empty() || !d["version"].isInt() || d["version"].asInt() < 1)
        refuse7("corpus_schema", f + ": a corpus has an id and an integer version >= 1");
    c.id = d["id"].asString();
    c.version = d["version"].asInt();
    c.sha256 = corpusSha256(d);
    if (d["sha256"].asString() != c.sha256)
        refuse7("corpus_hash", f + ": corpus " + c.id + " version " + std::to_string(c.version) + " records sha256 " + d["sha256"].asString() +
                                   " but its content hashes to " + c.sha256 + " (a changed corpus is a new version)");
    if (!d["briefs"].isArray() || d["briefs"].size() == 0 || d["briefs"].size() > kMaxCorpusBriefs)
        refuse7("corpus_size", f + ": a corpus holds 1-500 briefs (" + std::to_string(d["briefs"].isArray() ? d["briefs"].size() : 0) + " given)");
    std::set<std::string> ids;
    for (const auto& b : d["briefs"].asArray()) {
        const std::string id = b["id"].asString();
        if (id.empty()) refuse7("corpus_schema", f + ": every brief has an id");
        if (!ids.insert(id).second) refuse7("corpus_dup_id", f + ": brief id " + id + " appears twice");
        c.briefs.push_back(b);
    }
    for (const char* s : {"dev", "withheld"}) {
        for (const auto& v : d["splits"][s].asArray()) {
            const std::string id = v.asString();
            if (!ids.count(id)) refuse7("corpus_split", f + ": split " + s + " names unknown brief " + id);
            if (!c.splitOf.emplace(id, s).second) refuse7("corpus_split", f + ": brief " + id + " is in two splits");
        }
    }
    for (const auto& id : ids)
        if (!c.splitOf.count(id)) refuse7("corpus_split", f + ": brief " + id + " is in no split");
    if (exclusions) {
        const mg::Json ex = loadJson(*exclusions, "exclusion list");
        if (ex["schema"].asString() != "mg.kit.corpus_exclusions/1" || !ex["names"].isArray())
            refuse7("corpus_schema", pathToUtf8(*exclusions) + " is not mg.kit.corpus_exclusions/1");
        for (const auto& b : c.briefs)
            for (const auto& n : ex["names"].asArray())
                for (const std::string& text : {b["text"].asString(), b["params"]["mood"].asString()})
                    if (wholeWord(text, n.asString()))
                        refuse7("corpus_excluded", f + ": brief " + b["id"].asString() + " names the excluded '" + n.asString() + "'");
    }
    return c;
}

std::vector<mg::Json> splitBriefs(const Corpus& c, const std::string& split) {
    std::vector<mg::Json> out;
    for (const auto& b : c.briefs)
        if (c.splitOf.at(b["id"].asString()) == split) out.push_back(b);
    return out;
}

std::vector<std::pair<std::int64_t, std::int64_t>> sectionBounds(const mg::Json& params, std::int64_t& barTicks) {
    static const std::regex metre("^([1-9][0-9]?)/(2|4|8|16)$");
    std::smatch m;
    const std::string ms = params["metre"].asString();
    if (!std::regex_match(ms, m, metre)) fail5("brief_params", "metre '" + ms + "' is not N/D (D 2, 4, 8 or 16)");
    const std::int64_t num = std::stoll(m[1].str()), den = std::stoll(m[2].str());
    barTicks = 480 * 4 * num / den;
    std::vector<std::pair<std::int64_t, std::int64_t>> out;
    std::int64_t at = 0;
    if (!params["sections"].isArray() || params["sections"].size() == 0) fail5("brief_params", "a brief has a section plan");
    for (const auto& s : params["sections"].asArray()) {
        if (!s["bars"].isInt() || s["bars"].asInt() < 1 || s["bars"].asInt() > 64) fail5("brief_params", "a section has 1-64 bars");
        out.emplace_back(at, at + s["bars"].asInt() * barTicks);
        at += s["bars"].asInt() * barTicks;
    }
    return out;
}

Sketch sectionSketch(const OpContext& ctx) {
    static const std::map<std::string, int> tonic = {{"C", 0},  {"C#", 1}, {"Db", 1},  {"D", 2},  {"D#", 3}, {"Eb", 3}, {"E", 4},
                                                     {"F", 5},  {"F#", 6}, {"Gb", 6},  {"G", 7},  {"G#", 8}, {"Ab", 8}, {"A", 9},
                                                     {"A#", 10}, {"Bb", 10}, {"B", 11}};
    static const int major[7] = {0, 2, 4, 5, 7, 9, 11}, minor[7] = {0, 2, 3, 5, 7, 8, 10};
    const mg::Json& p = ctx.brief["params"];
    Sketch s;
    s.sections = sectionBounds(p, s.barTicks);
    const std::string ms = p["metre"].asString();
    s.num = std::stoi(ms.substr(0, ms.find('/')));
    s.den = std::stoi(ms.substr(ms.find('/') + 1));
    if (!p["tempo"].isInt() || p["tempo"].asInt() < 30 || p["tempo"].asInt() > 300) fail5("brief_params", "tempo is 30-300 bpm");
    s.bpm = static_cast<int>(p["tempo"].asInt());
    const auto t = tonic.find(p["key"].asString());
    if (t == tonic.end()) fail5("brief_params", "key '" + p["key"].asString() + "' is not a pitch name");
    const std::string mode = p["mode"].asString();
    if (mode != "major" && mode != "minor") fail5("brief_params", "mode is major or minor");
    const int* scale = mode == "major" ? major : minor;
    const int root = 60 + (t->second > 6 ? t->second - 12 : t->second);
    std::uint64_t bs = 0;
    for (char ch : ctx.briefSeed)
        if (std::isdigit(static_cast<unsigned char>(ch))) bs = bs * 10 + static_cast<std::uint64_t>(ch - '0');
    OrderGen g(ctx.seed ^ bs, 0);
    const std::int64_t beat = 480 * 4 / s.den;
    for (const auto& [start, end] : s.sections)
        for (std::int64_t bar = start; bar < end; bar += s.barTicks)
            for (int b = 0; b < s.num;) {
                const std::uint64_t r = g.next();
                const int span = (b + 1 < s.num && (r >> 8) % 4 == 0) ? 2 : 1;  // sometimes a two-beat note, never past the bar
                SketchNote n;
                n.track = "melody";
                n.channel = 0;
                n.key = root + scale[r % 7] + ((r >> 16) % 5 == 0 ? 12 : 0);
                n.start = bar + b * beat;
                n.duration = span * beat;
                n.velocity = 70 + static_cast<int>((r >> 24) % 20);
                s.notes.push_back(n);
                b += span;
            }
    for (const auto& [start, end] : s.sections)
        for (std::int64_t bar = start; bar < end; bar += s.barTicks)
            for (int b = 0; b < s.num; ++b) {
                SketchNote n;
                n.track = "drums";
                n.channel = 9;
                n.key = b == 0 ? 36 : 42;
                n.start = bar + b * beat;
                n.duration = 60;
                n.velocity = b == 0 ? 100 : 80;
                s.notes.push_back(n);
            }
    return s;
}

std::string sketchSmf(const Sketch& s) {
    using mg::midi::RawEvent;
    mg::midi::SmfFile f;
    f.format = 1;
    f.division = 480;
    auto meta = [](std::int64_t tick, std::uint8_t type, std::vector<std::uint8_t> data) {
        RawEvent e;
        e.tick = tick;
        e.status = 0xFF;
        e.metaType = type;
        e.data = std::move(data);
        return e;
    };
    auto text = [](const std::string& t) { return std::vector<std::uint8_t>(t.begin(), t.end()); };
    const std::uint32_t us = static_cast<std::uint32_t>(60000000 / s.bpm);
    int denPow = 0;
    while ((1 << denPow) < s.den) ++denPow;
    mg::midi::RawTrack conductor;
    conductor.events.push_back(meta(0, 0x03, text("conductor")));
    conductor.events.push_back(meta(0, 0x51, {static_cast<std::uint8_t>(us >> 16), static_cast<std::uint8_t>(us >> 8), static_cast<std::uint8_t>(us)}));
    conductor.events.push_back(meta(0, 0x58, {static_cast<std::uint8_t>(s.num), static_cast<std::uint8_t>(denPow), 24, 8}));
    f.tracks.push_back(conductor);
    for (const std::string name : {"melody", "drums"}) {
        mg::midi::RawTrack t;
        t.events.push_back(meta(0, 0x03, text(name)));
        const int ch = name == "melody" ? 0 : 9;
        RawEvent pc;
        pc.tick = 0;
        pc.status = static_cast<std::uint8_t>(0xC0 | ch);
        pc.data = {0};
        t.events.push_back(pc);
        for (const auto& n : s.notes) {
            if (n.track != name) continue;
            RawEvent on, off;
            on.tick = n.start;
            on.status = static_cast<std::uint8_t>(0x90 | n.channel);
            on.data = {static_cast<std::uint8_t>(n.key), static_cast<std::uint8_t>(n.velocity)};
            off.tick = n.start + n.duration;
            off.status = static_cast<std::uint8_t>(0x80 | n.channel);
            off.data = {static_cast<std::uint8_t>(n.key), 64};
            t.events.push_back(on);
            t.events.push_back(off);
        }
        f.tracks.push_back(t);
    }
    const auto bytes = mg::midi::writeSmf(f);
    return std::string(bytes.begin(), bytes.end());
}

OpOutcome opSectionSketch(const OpContext& ctx) {
    OpOutcome o;
    try {
        o.artifact = sketchSmf(sectionSketch(ctx));
    } catch (const EvidenceError& e) {
        o.status = "failed";
        o.code = e.code;
        o.message = e.what();
        return o;
    }
    o.artifactName = "song.mid";
    return o;
}

namespace {

Command corpusCommand() {
    Command c;
    c.name = "kit corpus";
    c.summary = "MG-1046: check a kit corpus (hash, size, ids, splits, exclusions) or write the change record of two versions";
    c.schema = "mg.kit.corpus_change/1";
    c.usage = "check --corpus FILE [--exclusions FILE] | diff --old FILE --new FILE --out FILE";
    c.valueOptions = {"corpus", "exclusions", "old", "new", "out"};
    c.minPositional = 1;
    c.maxPositional = 1;
    c.run = [](const Args& a) {
        const std::string verb = a.positional.at(0);
        std::optional<fs::path> ex;
        if (const auto e = a.value("exclusions")) ex = pathFromUtf8(*e);
        if (verb == "check") {
            const Corpus k = loadCorpus(pathFromUtf8(need(a, "corpus")), ex);
            mg::Json r = mg::Json::object();
            r["schema"] = kCorpusSchema;
            r["id"] = k.id;
            r["version"] = k.version;
            r["sha256"] = k.sha256;
            r["briefs"] = static_cast<std::int64_t>(k.briefs.size());
            r["dev"] = static_cast<std::int64_t>(splitBriefs(k, "dev").size());
            r["withheld"] = static_cast<std::int64_t>(splitBriefs(k, "withheld").size());
            r["exclusions_checked"] = ex.has_value();
            return Outcome::ok(r);
        }
        if (verb != "diff") throw EvidenceError(kExitUsage, "evidence.usage.argument", "kit corpus check | diff");
        const Corpus o = loadCorpus(pathFromUtf8(need(a, "old")), ex), n = loadCorpus(pathFromUtf8(need(a, "new")), ex);
        const std::string out = need(a, "out");
        if (o.id != n.id) refuse7("corpus_other_id", "the two files are corpora " + o.id + " and " + n.id);
        if (o.version == n.version) refuse7("corpus_same_version", "both files are " + o.id + " version " + std::to_string(o.version));
        std::map<std::string, std::string> oh, nh;
        for (const auto& b : o.briefs) oh[b["id"].asString()] = briefSha256(b);
        for (const auto& b : n.briefs) nh[b["id"].asString()] = briefSha256(b);
        mg::Json added = mg::Json::array(), removed = mg::Json::array(), edited = mg::Json::array();
        for (const auto& [id, h] : nh) {
            const auto it = oh.find(id);
            if (it == oh.end()) {
                mg::Json e = mg::Json::object();
                e["id"] = id;
                e["sha256"] = h;
                added.push(e);
            } else if (it->second != h) {
                mg::Json e = mg::Json::object();
                e["id"] = id;
                e["old_sha256"] = it->second;
                e["new_sha256"] = h;
                edited.push(e);
            }
        }
        for (const auto& [id, h] : oh)
            if (!nh.count(id)) {
                mg::Json e = mg::Json::object();
                e["id"] = id;
                e["sha256"] = h;
                removed.push(e);
            }
        mg::Json r = mg::Json::object();
        r["schema"] = "mg.kit.corpus_change/1";
        r["id"] = o.id;
        r["old_version"] = o.version;
        r["old_sha256"] = o.sha256;
        r["new_version"] = n.version;
        r["new_sha256"] = n.sha256;
        r["added"] = added;
        r["removed"] = removed;
        r["edited"] = edited;
        writeNew(out, dumps(r, Form::PrettyUnicode) + "\n");
        return Outcome::ok(r);
    };
    return c;
}

}  // namespace

Command regressCommand();
Command promoteCommand();
Command reportCommand();

std::vector<Command> promoteCommands() { return {corpusCommand(), regressCommand(), promoteCommand(), reportCommand()}; }

}  // namespace mgevidence::kit::prom
