// MG-917..919 (Round 7 G3): the music-input commands of the experiment migration (studio family mg.studio.cli/1):
//   smf dump|diff|write   (MG-917) over midigenesis/midi/smf_doc.h, replacing scripts/experiments/smf.py, the e07 diff,
//                          the e59 writer and validity.py smf_bytes;
//   mgl ablate, plan set  (MG-918) over midigenesis/mgl/plan_rewrite.h, replacing the e02 plan ablations and e03
//                          edit_plan;
//   lab control, perturb  (MG-919) over midigenesis/generators/lab_controls.h and analysis/lab_perturb.h, replacing
//                          the E59 trivial controls, the E64 perturbations and the E02 RT-C17-1 section swap.
// Every command is songless (--input is the command's own file), reads only the files it names, writes only --out, and
// prints canonical JSON with file names and sha256 values, never absolute paths. Offline, no provider, no clock.
// Contracts: specs/917-mg-917-studio-smf-dump-and-diff/contracts/smf-cli.md,
// specs/918-mg-918-studio-mgl-ablate/contracts/plan-rewrite-cli.md,
// specs/919-mg-919-studio-lab-control-and-perturb/contracts/lab-inputs-cli.md. Qt-free.
#include <charconv>
#include <filesystem>
#include <algorithm>
#include <fstream>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "studio_core.h"

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf_doc.h"
#include "midigenesis/midi/smf_layers.h"
#include "midigenesis/midi/smf_located.h"
#include "midigenesis/mgl/plan_rewrite.h"
#include "midigenesis/generators/lab_controls.h"
#include "midigenesis/analysis/lab_perturb.h"

namespace mg::studio {

namespace {

namespace fs = std::filesystem;
namespace sd = midi::doc;
using R = Result<Json>;

std::string str(const Invocation& inv, const char* key) { return inv.params[key].isString() ? inv.params[key].asString() : std::string(); }

std::string fileName(const std::string& path) { return pathToUtf8(pathFromUtf8(path).filename()); }

// The bytes of the file named by option `opt` (the option's name in messages, its param key in `key`).
Result<std::string> readBytes(const Invocation& inv, const char* key, const char* opt) {
    const std::string path = str(inv, key);
    if (path.empty()) return Result<std::string>::fail(std::string("studio.usage.") + key, std::string("give --") + opt + " FILE");
    std::error_code ec;
    const fs::path p = pathFromUtf8(path);
    if (!fs::is_regular_file(p, ec)) return Result<std::string>::fail(std::string("studio.io.") + key, std::string("the --") + opt + " file cannot be read");
    std::ifstream f(p, std::ios::binary);
    std::stringstream ss;
    ss << f.rdbuf();
    if (!f.good() && !f.eof()) return Result<std::string>::fail(std::string("studio.io.") + key, std::string("the --") + opt + " file cannot be read");
    return ss.str();
}

Json fileRecord(const Invocation& inv, const char* key, const std::string& bytes) {
    Json j = Json::object();
    j["name"] = fileName(str(inv, key));
    j["sha256"] = sha256Hex(bytes);
    return j;
}

std::vector<std::uint8_t> asVec(const std::string& s) { return std::vector<std::uint8_t>(s.begin(), s.end()); }

Error validation(const Error& e) { return Error{"studio.validation." + e.code, e.message}; }

// An SMF file read into the smf.py event model.
Result<sd::Doc> readDoc(const Invocation& inv, const char* key, const char* opt, std::string* bytes = nullptr) {
    auto b = readBytes(inv, key, opt);
    if (!b) return b.error();
    auto d = sd::read(asVec(b.value()));
    if (!d) return validation(d.error());
    if (bytes) *bytes = b.value();
    return d.value();
}

Result<Json> readJson(const Invocation& inv, const char* key, const char* opt, std::string* bytes = nullptr) {
    auto b = readBytes(inv, key, opt);
    if (!b) return b.error();
    auto j = Json::parse(b.value());
    if (!j) return Result<Json>::fail(std::string("studio.parse.") + key, std::string("the --") + opt + " file is not valid JSON");
    if (bytes) *bytes = b.value();
    return j.value();
}

Json mapsJson(const sd::Doc& d, Json& tempo, Json& metre) {
    tempo = Json::array();
    metre = Json::array();
    for (const auto& t : sd::tempoMap(d)) {
        Json r = Json::array();
        r.push(Json(t[0]));
        r.push(Json(t[1]));
        tempo.push(std::move(r));
    }
    for (const auto& m : sd::metreMap(d)) {
        Json r = Json::array();
        for (auto v : m) r.push(Json(v));
        metre.push(std::move(r));
    }
    return Json();
}

// ---------------- MG-917: smf dump|diff|write ----------------

R cmdSmfDump(Invocation& inv) {
    std::string bytes;
    auto d = readDoc(inv, "input", "input", &bytes);
    if (!d) return d.error();
    Json j = sd::toJson(d.value());
    j["schema"] = "mg.smf.dump/1";
    j["input"] = fileRecord(inv, "input", bytes);
    if (inv.params["notes"].asBool()) j["notes"] = sd::notesJson(sd::notes(d.value()));
    if (inv.params["maps"].asBool()) {
        Json t, m;
        mapsJson(d.value(), t, m);
        j["tempo_map"] = std::move(t);
        j["metre_map"] = std::move(m);
    }
    return j;
}

R cmdSmfDiff(Invocation& inv) {
    const std::string what = inv.params["what"].isString() ? str(inv, "what") : std::string("events");
    if (what != "events" && what != "notes" && what != "maps" && what != "layers")  // MG-3335: layers
        return R::fail("studio.usage.what", "--what must be events, notes, maps or layers");
    const bool events = inv.params["events"].isBool() && inv.params["events"].asBool();  // MG-3334
    if (events && what != "notes") return R::fail("studio.usage.events", "--events applies to --what notes only");
    std::string ba, bb;
    auto a = readDoc(inv, "a", "a", &ba);
    if (!a) return a.error();
    auto b = readDoc(inv, "b", "b", &bb);
    if (!b) return b.error();
    Json items = Json::array();
    if (inv.params["drop_report"].isString()) {
        if (what != "notes") return R::fail("studio.usage.drop_report", "--drop-report applies to --what notes only");
        auto rep = readJson(inv, "drop_report", "drop-report");
        if (!rep) return rep.error();
        if (rep.value().isObject() && rep.value()["items"].isArray()) items = rep.value()["items"];
    }
    Json j = Json::object();
    j["schema"] = "mg.smf.diff/1";
    j["what"] = what;
    Json inputs = Json::object();
    inputs["a"] = fileRecord(inv, "a", ba);
    inputs["b"] = fileRecord(inv, "b", bb);
    j["inputs"] = std::move(inputs);
    bool identical = false;
    if (what == "events") {
        j["first_difference"] = sd::firstDifference(a.value(), b.value());
        identical = j["first_difference"].isNull();
    } else if (what == "layers") {  // MG-3335: seen (metadata, notation) and heard (notes, timing, programs, controllers)
        const sd::LayerReport layers = sd::layers(a.value(), b.value(), ba == bb);
        j["layers"] = sd::layersJson(layers);
        identical = layers.layerOutcome == "identical";
    } else {
        Json c = sd::compareNotes(a.value(), b.value(), &items);
        if (what == "notes") {
            identical = c["lost"].asInt() == 0 && c["added"].asInt() == 0;
            for (const auto& [k, v] : c.asObject()) j[k] = v;
            if (events) j["events"] = sd::noteEventsJson(sd::noteEvents(a.value(), b.value()));  // MG-3334
        } else {
            identical = c["tempo_identical"].asBool() && c["metre_identical"].asBool();
            j["tempo_identical"] = c["tempo_identical"];
            j["metre_identical"] = c["metre_identical"];
            Json ta, ma, tb, mb;
            mapsJson(a.value(), ta, ma);
            mapsJson(b.value(), tb, mb);
            j["tempo_map_a"] = std::move(ta);
            j["metre_map_a"] = std::move(ma);
            j["tempo_map_b"] = std::move(tb);
            j["metre_map_b"] = std::move(mb);
        }
    }
    j["identical"] = identical;
    j["outcome"] = identical ? "identical" : "different";
    if (inv.params["target"].isString()) {  // MG-3437: note changes outside and inside one track's bars (MG-3436 cell rule)
        auto scope = sd::parseBarScope(str(inv, "target"));
        if (!scope) return validation(scope.error());
        if (a.value().ppq != b.value().ppq)
            return R::fail("studio.usage.target", "--target needs two files with the same ticks per quarter note");
        auto cellA = sd::locateCell(a.value(), scope.value());
        if (!cellA) return validation(cellA.error());
        auto cellB = sd::locateCell(b.value(), scope.value());
        if (!cellB) return validation(cellB.error());
        // Each file's notes split by the cell of that file; a change is a note in one multiset and not the other.
        auto split = [](const std::vector<sd::Note>& ns, const sd::CellTicks& c, std::map<sd::Note, std::int64_t>& in,
                        std::map<sd::Note, std::int64_t>& out) {
            for (const auto& n : ns) {
                const bool inside = static_cast<std::size_t>(n[0]) == c.track && n[1] >= c.begin && n[1] < c.end;
                ++(inside ? in : out)[n];
            }
        };
        std::map<sd::Note, std::int64_t> inA, outA, inB, outB;
        split(sd::notes(a.value()), cellA.value(), inA, outA);
        split(sd::notes(b.value()), cellB.value(), inB, outB);
        auto changes = [](const std::map<sd::Note, std::int64_t>& x, const std::map<sd::Note, std::int64_t>& y) {
            std::int64_t n = 0;
            for (const auto& [k, c] : x) {
                const auto it = y.find(k);
                n += std::max<std::int64_t>(0, c - (it == y.end() ? 0 : it->second));
            }
            for (const auto& [k, c] : y) {
                const auto it = x.find(k);
                n += std::max<std::int64_t>(0, c - (it == x.end() ? 0 : it->second));
            }
            return n;
        };
        j["target"] = sd::barScopeText(scope.value());
        j["out_of_scope_changes"] = changes(outA, outB);
        j["in_scope_changes"] = changes(inA, inB);
    }
    return j;
}

R cmdSmfWrite(Invocation& inv) {
    const std::string layout = inv.params["layout"].isString() ? str(inv, "layout") : std::string("events");
    if (layout != "events" && layout != "voices" && layout != "control")
        return R::fail("studio.usage.layout", "--layout must be events, voices or control");
    const std::string out = str(inv, "out");
    if (out.empty()) return R::fail("studio.usage.out", "give --out FILE.mid");
    const bool like = inv.params["like"].isString();
    if (like && layout != "events") return R::fail("studio.usage.like", "--like applies to the events layout only");
    std::string fromBytes;
    auto from = readJson(inv, "from", "from", &fromBytes);
    if (!from) return from.error();
    Result<std::vector<std::uint8_t>> bytes = std::vector<std::uint8_t>{};
    Json likeRec;
    if (layout == "voices") {
        bytes = sd::writeVoices(from.value());
    } else if (layout == "control") {
        const Json& f = from.value();
        if (!f.isObject() || !f["tempo_usec"].isInt() || !f["metre"].isArray() || f["metre"].size() != 2 || !f["notes"].isArray())
            return R::fail("studio.validation.smf.doc.control", "the control layout needs {tempo_usec, metre: [num, den], notes: [[onset, pitch, duration, velocity]]}");
        std::vector<sd::ControlNote> ns;
        for (const auto& n : f["notes"].asArray()) {
            if (!n.isArray() || n.size() != 4) return R::fail("studio.validation.smf.doc.control", "a control note is [onset, pitch, duration, velocity]");
            for (const auto& v : n.asArray())
                if (!v.isInt()) return R::fail("studio.validation.smf.doc.control", "control note values are whole numbers");
            ns.push_back({n.asArray()[0].asInt(), n.asArray()[1].asInt(), n.asArray()[2].asInt(), n.asArray()[3].asInt()});
        }
        const Json& m = f["metre"];
        if (!m.asArray()[0].isInt() || !m.asArray()[1].isInt()) return R::fail("studio.validation.smf.doc.control", "metre is [num, den]");
        bytes = sd::writeControl(f["tempo_usec"].asInt(), static_cast<int>(m.asArray()[0].asInt()), static_cast<int>(m.asArray()[1].asInt()), ns);
    } else if (like) {
        std::string likeBytes;
        auto song = readDoc(inv, "like", "like", &likeBytes);
        if (!song) return song.error();
        likeRec = fileRecord(inv, "like", likeBytes);
        auto ns = sd::notesFromJson(from.value().isObject() ? from.value()["notes"] : from.value());
        if (!ns) return validation(ns.error());
        auto rebuilt = sd::rebuild(song.value(), ns.value());
        if (!rebuilt) return validation(rebuilt.error());
        bytes = sd::write(rebuilt.value());
    } else {
        auto d = sd::fromJson(from.value());
        if (!d) return validation(d.error());
        bytes = sd::write(d.value());
    }
    if (!bytes) return validation(bytes.error());
    auto written = inv.writeOutput(out, std::string(bytes.value().begin(), bytes.value().end()), "mid");
    if (!written) return written.error();
    auto back = sd::read(bytes.value());
    Json j = Json::object();
    j["schema"] = "mg.smf.write/1";
    j["layout"] = layout;
    j["from"] = fileRecord(inv, "from", fromBytes);
    j["like"] = likeRec;
    j["out"] = fileName(out);
    j["sha256"] = written.value()["sha256"];
    j["bytes"] = written.value()["bytes"];
    j["written"] = written.value()["written"];
    j["tracks"] = Json(static_cast<std::int64_t>(back ? back.value().tracks.size() : 0));
    j["notes"] = Json(static_cast<std::int64_t>(back ? sd::notes(back.value()).size() : 0));
    return j;
}


// ---------------- MG-918: mgl ablate, plan set ----------------

namespace rw = mgl::rewrite;

bool validUtf8(const std::string& s) {
    std::size_t i = 0;
    while (i < s.size()) {
        const auto c = static_cast<unsigned char>(s[i]);
        const int n = c < 0x80 ? 0 : (c >> 5) == 0x6 ? 1 : (c >> 4) == 0xE ? 2 : (c >> 3) == 0x1E ? 3 : -1;
        if (n < 0 || i + static_cast<std::size_t>(n) >= s.size() + (n == 0 ? 1 : 0)) return false;
        unsigned cp = n == 0 ? c : (c & (0x3Fu >> n));
        for (int k = 1; k <= n; ++k) {
            const auto d = static_cast<unsigned char>(s[i + static_cast<std::size_t>(k)]);
            if ((d & 0xC0) != 0x80) return false;
            cp = (cp << 6) | (d & 0x3Fu);
        }
        const unsigned minCp[4] = {0, 0x80, 0x800, 0x10000};
        if (cp < minCp[n] || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) return false;
        i += static_cast<std::size_t>(n) + 1;
    }
    return true;
}

// The plan text of --input (UTF-8, read as bytes; never compiled).
Result<std::string> readPlan(const Invocation& inv, std::string* bytes) {
    auto b = readBytes(inv, "input", "input");
    if (!b) return b.error();
    if (!validUtf8(b.value())) return Result<std::string>::fail("studio.parse.input", "the --input plan is not valid UTF-8 text");
    *bytes = b.value();
    return b.value();
}

// A number option given as text (Python float() of a plain decimal), within [lo, hi].
std::optional<double> numberParam(const Invocation& inv, const char* key, double lo, double hi) {
    const std::string t = str(inv, key);
    if (t.empty()) return std::nullopt;
    double v = 0.0;
    const auto [ptr, ec] = std::from_chars(t.data(), t.data() + t.size(), v);
    if (ec != std::errc() || ptr != t.data() + t.size() || !(v >= lo && v <= hi)) return std::nullopt;
    return v;
}

R cmdMglAblate(Invocation& inv) {
    const std::string kindName = str(inv, "kind");
    const auto kind = rw::ablateKindFromName(kindName);
    if (!kind) return R::fail("studio.usage.kind", "--kind must be full, flat, looped, no-theme or no-register");
    const std::string out = str(inv, "out");
    if (out.empty()) return R::fail("studio.usage.out", "give --out FILE.mgl");
    std::string bytes;
    auto text = readPlan(inv, &bytes);
    if (!text) return text.error();
    auto ab = rw::ablate(text.value(), *kind);
    if (!ab) return validation(ab.error());
    const auto& a = ab.value();
    Json j = Json::object();
    j["schema"] = "mg.mgl.ablate/1";
    j["kind"] = rw::ablateKindName(*kind);
    j["status"] = a.ablated ? "ablated" : "not_applicable";
    j["outcome"] = j["status"];
    j["input"] = fileRecord(inv, "input", bytes);
    j["sections_before"] = a.sectionsBefore;
    j["sections_after"] = a.sectionsAfter;
    if (!a.ablated) {
        j["out"] = Json();
        j["sha256"] = Json();
        j["bytes"] = 0;
        j["written"] = false;
        return j;
    }
    auto written = inv.writeOutput(out, a.text, "mgl");
    if (!written) return written.error();
    j["out"] = fileName(out);
    j["sha256"] = written.value()["sha256"];
    j["bytes"] = written.value()["bytes"];
    j["written"] = written.value()["written"];
    return j;
}

R cmdPlanSet(Invocation& inv) {
    const auto param = rw::planParamFromName(str(inv, "param"));
    if (!param) return R::fail("studio.usage.param", "--param must be density, energy, tension, velocity or swing");
    const double hi = *param == rw::PlanParam::Velocity ? 2.0 : 1.0;
    const auto value = numberParam(inv, "value", 0.0, hi);
    if (!value) return R::fail("studio.usage.value", *param == rw::PlanParam::Velocity ? "--value must be a number from 0 to 2" : "--value must be a number from 0 to 1");
    rw::PlanSetOptions o;
    o.param = *param;
    o.value = *value;
    if (inv.params["energy"].isString()) {
        const auto e = numberParam(inv, "energy", 0.0, 1.0);
        if (!e) return R::fail("studio.usage.energy", "--energy must be a number from 0 to 1");
        o.energy = *e;
    }
    if (inv.params["section"].isString()) o.section = str(inv, "section");
    o.probe = inv.params["probe"].asBool();
    const std::string out = str(inv, "out");
    if (out.empty()) return R::fail("studio.usage.out", "give --out FILE.mgl");
    std::string bytes;
    auto text = readPlan(inv, &bytes);
    if (!text) return text.error();
    const auto r = rw::planSet(text.value(), o);
    auto written = inv.writeOutput(out, r.text, "mgl");
    if (!written) return written.error();
    Json j = Json::object();
    j["schema"] = "mg.plan.set/1";
    j["param"] = rw::planParamName(o.param);
    j["value"] = o.value;
    j["energy"] = o.energy ? Json(*o.energy) : Json();
    j["section"] = o.section ? Json(*o.section) : Json();
    j["probe"] = o.probe;
    j["probe_track"] = r.probeTrack.empty() ? Json() : Json(r.probeTrack);
    Json changed = Json::array();
    for (const auto& c : r.changed) {
        Json row = Json::object();
        row["line"] = c.line;
        row["before"] = c.before;
        row["after"] = c.after;
        changed.push(std::move(row));
    }
    j["changed"] = std::move(changed);
    j["input"] = fileRecord(inv, "input", bytes);
    j["out"] = fileName(out);
    j["sha256"] = written.value()["sha256"];
    j["bytes"] = written.value()["bytes"];
    j["written"] = written.value()["written"];
    return j;
}

// ---------------- MG-919: lab control, lab perturb ----------------

Json sectionJson(const rw::PlanSection& s) {
    Json j = Json::object();
    j["name"] = s.name;
    j["type"] = s.type;
    j["bars"] = Json(static_cast<std::int64_t>(s.bars));
    j["start"] = Json(static_cast<std::int64_t>(s.start));
    return j;
}

R cmdLabControl(Invocation& inv) {
    const auto kind = gen::lab::controlKindFromName(str(inv, "kind"));
    if (!kind) return R::fail("studio.usage.kind", "--kind must be constant, arpeggio or random");
    if (!inv.seed) return R::fail("studio.usage.seed", "give --seed N (the control's seed)");
    const std::string out = str(inv, "out");
    if (out.empty()) return R::fail("studio.usage.out", "give --out FILE.mid");
    std::string likeBytes;
    auto song = readDoc(inv, "like", "like", &likeBytes);
    if (!song) return song.error();
    const auto shape = gen::lab::controlShape(song.value());
    auto notes = gen::lab::controlNotes(*kind, shape, *inv.seed);
    if (!notes) return validation(notes.error());
    auto bytes = sd::writeControl(shape.tempoUsec, shape.num, shape.den, notes.value());
    if (!bytes) return validation(bytes.error());
    auto written = inv.writeOutput(out, std::string(bytes.value().begin(), bytes.value().end()), "mid");
    if (!written) return written.error();
    Json j = Json::object();
    j["schema"] = "mg.lab.control/1";
    j["kind"] = gen::lab::controlKindName(*kind);
    j["seed"] = Json(*inv.seed);
    j["like"] = fileRecord(inv, "like", likeBytes);
    Json sh = Json::object();
    sh["tempo_usec"] = Json(shape.tempoUsec);
    sh["metre"] = Json(JsonArray{Json(shape.num), Json(shape.den)});
    sh["quarters"] = shape.quarters;
    sh["bars"] = shape.bars;
    j["shape"] = std::move(sh);
    j["notes"] = Json(static_cast<std::int64_t>(notes.value().size()));
    j["out"] = fileName(out);
    j["sha256"] = written.value()["sha256"];
    j["bytes"] = written.value()["bytes"];
    j["written"] = written.value()["written"];
    return j;
}

R cmdLabPerturb(Invocation& inv) {
    const std::string kindName = str(inv, "kind");
    const bool swap = kindName == "swap";
    const auto kind = analysis::lab::perturbKindFromName(kindName);
    if (!swap && !kind) return R::fail("studio.usage.kind", "--kind must be displace, transpose-top, jitter or swap");
    const bool hasPlan = inv.params["plan"].isString();
    if (swap && !hasPlan) return R::fail("studio.usage.plan", "--kind swap needs --plan PLAN.mgl (the sections to swap)");
    if (!swap && hasPlan) return R::fail("studio.usage.plan", "--plan applies to --kind swap only");
    int level = 0;
    if (!swap) {
        const std::string st = str(inv, "strength");
        if (st != "1" && st != "2" && st != "3") return R::fail("studio.usage.strength", "--strength must be 1, 2 or 3");
        level = st[0] - '0';
        if (!inv.seed) return R::fail("studio.usage.seed", "give --seed N (Python random.Random seed)");
    }
    const std::string out = str(inv, "out");
    if (out.empty()) return R::fail("studio.usage.out", "give --out FILE.mid");
    std::string inBytes;
    auto song = readDoc(inv, "input", "input", &inBytes);
    if (!song) return song.error();
    Json j = Json::object();
    j["schema"] = "mg.lab.perturb/1";
    j["kind"] = kindName;
    j["input"] = fileRecord(inv, "input", inBytes);
    j["plan"] = Json();
    j["pair"] = Json();
    j["level"] = Json();
    j["strength"] = Json();
    j["seed"] = Json();
    Result<sd::Doc> result = sd::Doc{};
    int moved = 0;
    bool applicable = true;
    if (swap) {
        std::string planBytes;
        auto b = readBytes(inv, "plan", "plan");
        if (!b) return b.error();
        planBytes = b.value();
        if (!validUtf8(planBytes)) return R::fail("studio.parse.plan", "the --plan file is not valid UTF-8 text");
        j["plan"] = fileRecord(inv, "plan", planBytes);
        auto secs = rw::planSections(planBytes);
        if (!secs) return validation(secs.error());
        const auto pair = analysis::lab::swapPair(secs.value());
        if (!pair) {
            applicable = false;
        } else {
            const auto bar = analysis::lab::barTicks(song.value());
            Json pj = Json::object();
            pj["a"] = sectionJson(pair->a);
            pj["b"] = sectionJson(pair->b);
            pj["bar_ticks"] = Json(bar);
            j["pair"] = std::move(pj);
            result = analysis::lab::swapNotes(song.value(), *pair, bar, &moved);
        }
    } else {
        j["level"] = level;
        j["strength"] = analysis::lab::perturbStrength(*kind, level);
        j["seed"] = Json(*inv.seed);
        const auto p = analysis::lab::perturb(song.value(), *kind, level, *inv.seed);
        applicable = p.applicable;
        moved = p.moved;
        if (applicable) result = sd::rebuild(song.value(), p.notes);
    }
    j["moved"] = moved;
    j["status"] = applicable ? "perturbed" : "not_applicable";
    j["outcome"] = j["status"];
    if (!applicable) {
        j["out"] = Json();
        j["sha256"] = Json();
        j["bytes"] = 0;
        j["written"] = false;
        return j;
    }
    if (!result) return validation(result.error());
    auto bytes = sd::write(result.value());
    if (!bytes) return validation(bytes.error());
    auto written = inv.writeOutput(out, std::string(bytes.value().begin(), bytes.value().end()), "mid");
    if (!written) return written.error();
    j["out"] = fileName(out);
    j["sha256"] = written.value()["sha256"];
    j["bytes"] = written.value()["bytes"];
    j["written"] = written.value()["written"];
    return j;
}

// ---------------- catalog ----------------

Json schemaOf(const std::string& text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

std::string file(const char* desc) { return std::string(R"({"type": "string", "minLength": 1, "maxLength": 4096, "description": ")") + desc + "\"}"; }
std::string choice(const char* values, const char* desc) {
    return std::string(R"({"type": "string", "enum": [)") + values + R"(], "description": ")" + desc + "\"}";
}
const std::string kBool = R"({"type": "boolean"})";

CatalogInfo info(const std::string& props, const char* required, const std::string& output, std::vector<std::string> outcomes,
                 std::vector<CatalogExample> examples) {
    CatalogInfo c;
    c.params = schemaOf(std::string(R"({"type": "object", "additionalProperties": false, "required": )") + required +
                        R"(, "properties": {"branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch whose head the envelope reports"}, )" +
                        props + "}}");
    c.output = schemaOf(output);
    c.outcomes = std::move(outcomes);
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = std::move(examples);
    return c;
}

void addRow(Registry& r, const char* name, const char* summary, bool writesFiles, Handler h, CatalogInfo c, std::vector<std::string> flags = {}) {
    CommandRow row{name, summary, nullptr, false,
                   writesFiles ? std::vector<int>{0, 1, 2, 3, 4, 5, 7} : std::vector<int>{0, 1, 2, 3, 4, 5}, std::move(h)};
    row.catalog = std::move(c);
    row.songOptional = true;
    row.flags = std::move(flags);
    row.inputIsFile = true;
    r.add(std::move(row));
}

const char* kFileRec = R"({"type": "object", "required": ["name", "sha256"], "properties": {"name": {"type": "string"}, "sha256": {"type": "string"}}})";

}  // namespace

void addMusicInputCommands(Registry& r) {
    const std::string rec = kFileRec;
    addRow(r, "smf dump", "the events of a Standard MIDI File as smf.py reads them (tracks, events, ppq; --notes, --maps for notes and tempo/metre maps)",
           false, cmdSmfDump,
           info("\"input\": " + file("Standard MIDI File (.mid)") + ", \"notes\": " + kBool + ", \"maps\": " + kBool, "[]",
                R"({"type": "object", "required": ["schema", "input", "format", "ppq", "tracks"], "properties": {"schema": {"type": "string", "enum": ["mg.smf.dump/1"]},
                    "input": )" + rec + R"(, "format": {"type": "integer"}, "ppq": {"type": "integer"},
                    "tracks": {"type": "array", "items": {"type": "object", "description": "events is the track's list of event lists [tick, kind, fields] in file order", "required": ["name"], "properties": {"name": {"type": "string"}}}},
                    "notes": {"type": "array", "items": {"type": "array", "items": {"type": "integer"}}},
                    "tempo_map": {"type": "array", "items": {"type": "array", "items": {"type": "integer"}}},
                    "metre_map": {"type": "array", "items": {"type": "array", "items": {"type": "integer"}}}}})",
                {},
                {{{"studio", "smf", "dump", "--json"}, 2, "--input is required"},
                 {{"studio", "smf", "dump", "--input", "{outdir}/missing.mid", "--json"}, 3, "a file that does not exist cannot be read"}}),
           {"notes", "maps"});
    addRow(r, "smf diff",
           "compare two Standard MIDI Files: the first differing event (--what events), the e07 note multiset and onset/pitch F1 (notes), the tempo and metre maps (maps), or every change by layer, seen (metadata, notation) or heard (notes, timing, programs, controllers) (layers, MG-3335)",
           false, cmdSmfDiff,
           info("\"a\": " + file("first SMF") + ", \"b\": " + file("second SMF (its ticks are scaled to the first file's ppq for notes and maps)") +
                    ", \"what\": " + choice("\"events\", \"notes\", \"maps\", \"layers\"", "what to compare (default events)") +
                    ", \"drop_report\": " + file("export drop report (JSON with items) for --what notes: which differences it covers") +
                    ", \"events\": " + R"({"type": "boolean", "description": "MG-3334: with --what notes, list every differing note as events"})"
                    ", \"target\": " + file("TRACK:N or TRACK:N-M (MG-3436 cell scope): also count the note changes outside and inside those bars of that track"),
                "[\"a\", \"b\"]",
                R"({"type": "object", "description": "first_difference (events) is an object, or null when the files are identical", "required": ["schema", "what", "inputs", "identical", "outcome"], "properties": {"schema": {"type": "string", "enum": ["mg.smf.diff/1"]},
                    "what": {"type": "string"}, "inputs": {"type": "object"}, "identical": {"type": "boolean"}, "outcome": {"type": "string", "enum": ["identical", "different"]},
                    "notes_a": {"type": "integer"}, "notes_b": {"type": "integer"}, "exact": {"type": "integer"},
                    "lost": {"type": "integer"}, "added": {"type": "integer"}, "diffs": {"type": "array", "items": {"type": "object"}}, "f1": {"type": "object"},
                    "tempo_identical": {"type": "boolean"}, "metre_identical": {"type": "boolean"}, "reported": {"type": "array", "items": {"type": "object"}}, "unreported": {"type": "array", "items": {"type": "object"}},
                    "drop_items": {"type": "integer"}, "target": {"type": "string"}, "out_of_scope_changes": {"type": "integer"}, "in_scope_changes": {"type": "integer"},
                    "layers": {"type": "object", "description": "MG-3335, --what layers: mg.smf.layers/1 with layer_outcome (identical, metadata_only, structure_only, order_unknown, sounding), bytes_identical and per layer heard, count and changes"},
                    "events": {"type": "array", "description": "MG-3334, --events: id (smf.diff.note_lost, note_added, note_length, note_velocity), track, channel, pitch, tick, bar, beat, offset, exact, a, b", "items": {"type": "object"}}}})",
                {"identical", "different"},
                {{{"studio", "smf", "diff", "--a", "{outdir}/a.mid", "--json"}, 2, "--b is required"},
                 {{"studio", "smf", "diff", "--a", "{outdir}/a.mid", "--b", "{outdir}/b.mid", "--json"}, 3, "files that do not exist cannot be read"}}),
           {"events"});
    addRow(r, "smf write",
           "write a Standard MIDI File from JSON: a dumped song (events layout), notes rebuilt into --like SONG, validity voices (voices) or an E59 control (control)",
           true, cmdSmfWrite,
           info("\"from\": " + file("JSON input of the layout") + ", \"out\": " + file("SMF output (.mid)") + ", \"overwrite\": " + kBool +
                    ", \"layout\": " + choice("\"events\", \"voices\", \"control\"", "input layout (default events)") +
                    ", \"like\": " + file("SMF whose non-note events are kept; --from is then {notes: [[track, onset, pitch, duration, velocity, channel]]}"),
                "[\"from\", \"out\"]",
                R"({"type": "object", "description": "like is {name, sha256} of --like, or null without it", "required": ["schema", "layout", "from", "out", "sha256", "bytes", "written", "tracks", "notes"], "properties": {
                    "schema": {"type": "string", "enum": ["mg.smf.write/1"]}, "layout": {"type": "string"}, "from": )" + rec + R"(,
                    "out": {"type": "string"}, "sha256": {"type": "string"}, "bytes": {"type": "integer"}, "written": {"type": "boolean"},
                    "tracks": {"type": "integer"}, "notes": {"type": "integer"}}})",
                {},
                {{{"studio", "smf", "write", "--out", "{outdir}/x.mid", "--json"}, 2, "--from is required"},
                 {{"studio", "smf", "write", "--from", "{outdir}/missing.json", "--out", "{outdir}/x.mid", "--json"}, 3, "a --from file that does not exist cannot be read"}}));
    addRow(r, "mgl ablate",
           "the E02 ablation of an MGL plan as text (full, flat, looped, no-theme, no-register; FOLLOW HARMONY kept): status ablated or not_applicable",
           true, cmdMglAblate,
           info("\"input\": " + file("MGL plan (.mgl), read as UTF-8 text and never compiled") + ", \"out\": " + file("ablated plan output (.mgl)") +
                    ", \"overwrite\": " + kBool + ", \"kind\": " + choice("\"full\", \"flat\", \"looped\", \"no-theme\", \"no-register\"", "the ablation (E02 arms full, flat, looped, theme, register)"),
                "[\"kind\", \"out\"]",
                R"({"type": "object", "description": "out and sha256 are strings, or null when not_applicable, when nothing is written", "required": ["schema", "kind", "status", "outcome", "input", "sections_before", "sections_after", "bytes", "written"], "properties": {
                    "schema": {"type": "string", "enum": ["mg.mgl.ablate/1"]}, "kind": {"type": "string"}, "status": {"type": "string", "enum": ["ablated", "not_applicable"]},
                    "outcome": {"type": "string", "enum": ["ablated", "not_applicable"]}, "input": )" + rec + R"(, "sections_before": {"type": "integer"}, "sections_after": {"type": "integer"},
                    "bytes": {"type": "integer"}, "written": {"type": "boolean"}}})",
                {"ablated", "not_applicable"},
                {{{"studio", "mgl", "ablate", "--kind", "flat", "--out", "{outdir}/x.mgl", "--json"}, 2, "--input is required"},
                 {{"studio", "mgl", "ablate", "--input", "{outdir}/missing.mgl", "--kind", "flat", "--out", "{outdir}/x.mgl", "--json"}, 3, "a plan that does not exist cannot be read"}}));
    addRow(r, "plan set",
           "set one parameter of an MGL plan as text, as E03 edit_plan does (density, energy, tension, velocity, swing; --probe adds the E03 probe track)",
           true, cmdPlanSet,
           info("\"input\": " + file("MGL plan (.mgl), read as UTF-8 text and never compiled") + ", \"out\": " + file("edited plan output (.mgl)") +
                    ", \"overwrite\": " + kBool + ", \"param\": " + choice("\"density\", \"energy\", \"tension\", \"velocity\", \"swing\"", "the parameter") +
                    ", \"value\": {\"type\": \"string\", \"minLength\": 1, \"maxLength\": 32, \"description\": \"the level: 0..1 (velocity 0..2)\"}" +
                    ", \"energy\": {\"type\": \"string\", \"minLength\": 1, \"maxLength\": 32, \"description\": \"also set ENERGY on the SECTION lines (0..1; E03 interaction arm)\"}" +
                    ", \"section\": {\"type\": \"string\", \"minLength\": 1, \"maxLength\": 256, \"description\": \"edit only SECTION lines of this name\"}" +
                    ", \"probe\": " + kBool,
                "[\"param\", \"value\", \"out\"]",
                R"({"type": "object", "description": "energy (number), section (string) and probe_track (string) are null when not given or not added", "required": ["schema", "param", "value", "probe", "changed", "input", "out", "sha256", "bytes", "written"], "properties": {
                    "schema": {"type": "string", "enum": ["mg.plan.set/1"]}, "param": {"type": "string"}, "value": {"type": "number"},
                    "probe": {"type": "boolean"}, "changed": {"type": "array", "items": {"type": "object", "required": ["line", "before", "after"], "properties": {"line": {"type": "integer"}, "before": {"type": "string"}, "after": {"type": "string"}}}},
                    "input": )" + rec + R"(, "out": {"type": "string"}, "sha256": {"type": "string"}, "bytes": {"type": "integer"}, "written": {"type": "boolean"}}})",
                {},
                {{{"studio", "plan", "set", "--param", "energy", "--value", "0.5", "--out", "{outdir}/x.mgl", "--json"}, 2, "--input is required"},
                 {{"studio", "plan", "set", "--input", "{outdir}/missing.mgl", "--param", "energy", "--value", "0.5", "--out", "{outdir}/x.mgl", "--json"}, 3, "a plan that does not exist cannot be read"}}),
           {"probe"});
    addRow(r, "lab control",
           "write an E59 trivial-generator control shaped like a realised song (constant chord, arpeggio loop or random notes; seeded, byte-identical to E59)",
           true, cmdLabControl,
           info("\"like\": " + file("realised song (.mid) whose length, first tempo and first metre the control copies") + ", \"out\": " + file("control output (.mid)") +
                    ", \"overwrite\": " + kBool + ", \"kind\": " + choice("\"constant\", \"arpeggio\", \"random\"", "the control (constant is E59's chord)"),
                "[\"like\", \"kind\", \"out\"]",
                R"({"type": "object", "required": ["schema", "kind", "seed", "like", "shape", "notes", "out", "sha256", "bytes", "written"], "properties": {
                    "schema": {"type": "string", "enum": ["mg.lab.control/1"]}, "kind": {"type": "string"}, "seed": {"type": "integer"}, "like": )" + rec + R"(,
                    "shape": {"type": "object", "required": ["tempo_usec", "metre", "quarters", "bars"], "properties": {"tempo_usec": {"type": "integer"}, "metre": {"type": "array", "items": {"type": "integer"}}, "quarters": {"type": "number"}, "bars": {"type": "number"}}}, "notes": {"type": "integer"},
                    "out": {"type": "string"}, "sha256": {"type": "string"}, "bytes": {"type": "integer"}, "written": {"type": "boolean"}}})",
                {},
                {{{"studio", "lab", "control", "--kind", "constant", "--seed", "1", "--out", "{outdir}/c.mid", "--json"}, 2, "--like is required"},
                 {{"studio", "lab", "control", "--kind", "constant", "--like", "{outdir}/missing.mid", "--seed", "1", "--out", "{outdir}/c.mid", "--json"}, 3, "a song that does not exist cannot be read"}}));
    addRow(r, "lab perturb",
           "write an E64 graded perturbation of a song (displace, transpose-top, jitter at strength 1-3 with Python random.Random(seed)) or the E02 section swap (swap --plan)",
           true, cmdLabPerturb,
           info("\"input\": " + file("song (.mid)") + ", \"out\": " + file("perturbed song output (.mid)") + ", \"overwrite\": " + kBool +
                    ", \"kind\": " + choice("\"displace\", \"transpose-top\", \"jitter\", \"swap\"", "the perturbation") +
                    ", \"strength\": " + choice("\"1\", \"2\", \"3\"", "the E64 strength level (not for swap)") +
                    ", \"plan\": " + file("MGL plan whose sections define the swap pair (swap only)"),
                "[\"kind\", \"out\"]",
                R"({"type": "object", "description": "plan ({name, sha256}) and pair (swap), level, strength and seed (graded kinds), out and sha256 (written) are null when they do not apply", "required": ["schema", "kind", "status", "outcome", "input", "moved", "bytes", "written"], "properties": {
                    "schema": {"type": "string", "enum": ["mg.lab.perturb/1"]}, "kind": {"type": "string"}, "status": {"type": "string", "enum": ["perturbed", "not_applicable"]},
                    "outcome": {"type": "string", "enum": ["perturbed", "not_applicable"]}, "input": )" + rec + R"(,
                    "moved": {"type": "integer"}, "bytes": {"type": "integer"}, "written": {"type": "boolean"}}})",
                {"perturbed", "not_applicable"},
                {{{"studio", "lab", "perturb", "--kind", "jitter", "--strength", "1", "--seed", "1", "--out", "{outdir}/p.mid", "--json"}, 2, "--input is required"},
                 {{"studio", "lab", "perturb", "--input", "{outdir}/missing.mid", "--kind", "jitter", "--strength", "1", "--seed", "1", "--out", "{outdir}/p.mid", "--json"}, 3, "a song that does not exist cannot be read"}}));
}

}  // namespace mg::studio
