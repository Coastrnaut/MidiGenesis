// Song import through MGL (MG-1600): the JSON note list reader and the builder that turns a note table into an MGL plan.
// The builder only writes a plan; loading, checking and compiling it are the normal MGL steps.
#include "midigenesis/mgl/note_import.h"

#include <algorithm>
#include <cstdlib>
#include <iterator>
#include <limits>

#include "midigenesis/core/json.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/timeline.h"
#include "midigenesis/theory/theory.h"
#include "note_table.h"
#include "plan_values.h"

namespace mg::mgl {
namespace {

// Any number as a note name; numbers outside MIDI give a name the plan loader or compiler refuses.
std::string noteName(std::int64_t pitch) {
    std::int64_t pitchClass = pitch % 12;
    if (pitchClass < 0) pitchClass += 12;
    std::string name = pitchName(static_cast<int>(pitchClass));
    name.resize(name.size() - 2);  // drop the octave "-1"
    return name + std::to_string((pitch - pitchClass) / 12 - 1);
}

// Any length as a plan length; a length without an exact note value is written as it is and refused by the plan loader.
std::string lengthText(std::int64_t ticks, int ppq) {
    if (auto d = encodeDuration(ticks, ppq)) return d->toString();
    return std::to_string(ticks) + "/" + std::to_string(4LL * ppq);
}

Json positionOf(const BeatPosition& p) {
    Json j = Json::object();
    j["bar"] = Json(p.bar);
    if (!(p.beat == Rational(1))) j["beat"] = Json(beatToString(p.beat));
    return j;
}

// The plan without notes: title, time and key. Its timeline places the notes.
Json planHead(const NoteTable& t) {
    Json plan = Json::object();
    plan["mgl_version"] = Json(kMglVersion);
    if (!t.title.empty()) plan["title"] = Json(t.title);
    if (t.ppq != kDefaultPpq) plan["ppq"] = Json(t.ppq);
    Json meter = Json::object();
    meter["numerator"] = Json(t.meterNumerator);
    meter["denominator"] = Json(t.meterDenominator);
    plan["meters"] = Json::array();
    plan["meters"].push(meter);
    if (t.quartersPerMinute) {
        Json tempo = Json::object();
        tempo["bpm"] = Json(*t.quartersPerMinute);
        plan["tempos"] = Json::array();
        plan["tempos"].push(tempo);
    }
    if (t.key) {
        Json key = Json::object();
        key["tonic"] = Json(t.key->first);
        key["mode"] = Json(t.key->second);
        plan["key"] = key;
    }
    if (t.pickup > 0) plan["pickup"] = Json(lengthText(t.pickup, static_cast<int>(t.ppq)));
    return plan;
}

struct PlacedVoice {
    const TableVoice* voice = nullptr;
    std::vector<const TableNote*> notes;  // in plan order
};

// "/patches/2/ops/7/pitch" -> voice 2, note 7; "/tracks/2/role" -> voice 2. Null when the path names neither.
const SourcePlace* placeOf(const std::vector<PlacedVoice>& voices, const std::string& path) {
    auto number = [&](const std::string& prefix, std::size_t from) -> std::optional<std::pair<std::size_t, std::size_t>> {
        if (path.compare(from, prefix.size(), prefix) != 0) return std::nullopt;
        std::size_t i = from + prefix.size(), value = 0;
        const std::size_t first = i;
        while (i < path.size() && path[i] >= '0' && path[i] <= '9') value = value * 10 + static_cast<std::size_t>(path[i++] - '0');
        if (i == first) return std::nullopt;
        return std::make_pair(value, i);
    };
    if (auto track = number("/tracks/", 0)) return track->first < voices.size() ? &voices[track->first].voice->place : nullptr;
    auto patch = number("/patches/", 0);
    if (!patch || patch->first >= voices.size()) return nullptr;
    const PlacedVoice& v = voices[patch->first];
    auto op = number("/ops/", patch->second);
    if (!op || op->first >= v.notes.size()) return &v.voice->place;
    return &v.notes[op->first]->place;
}

void addPlace(Diagnostic& d, const SourcePlace& place) {
    if (!place.label.empty()) d.message = place.label + ": " + d.message;
    if (place.at.known()) d.location = place.at;
}

Diagnostic placedError(const Error& e, const SourcePlace& place) {
    Diagnostic d;
    d.code = e.code;
    d.message = e.message;
    addPlace(d, place);
    return d;
}

// MG-4064: a refusal of the plan's header checks ("/meters/0/denominator", "/tempos/0/bpm", "/key/...", "/ppq") gets the
// place of the input field it comes from. Diagnostics of other paths are left as they are.
void placeHeader(const NoteTable& table, std::vector<Diagnostic>& ds) {
    for (Diagnostic& d : ds) {
        auto under = [&](const std::string& prefix) { return d.path == prefix || d.path.rfind(prefix + "/", 0) == 0; };
        const SourcePlace* place = under("/meters") ? &table.meterPlace : under("/tempos") ? &table.tempoPlace
                                 : under("/key")    ? &table.keyPlace   : under("/ppq")    ? &table.ppqPlace : nullptr;
        if (place && !place->label.empty()) addPlace(d, *place);
    }
}

ImportResult buildSong(const NoteTable& table, std::vector<Diagnostic> diagnostics) {
    ImportResult out;
    out.diagnostics = std::move(diagnostics);
    auto add = [&](std::vector<Diagnostic> ds) {
        out.diagnostics.insert(out.diagnostics.end(), std::make_move_iterator(ds.begin()), std::make_move_iterator(ds.end()));
    };
    Json plan = planHead(table);
    LoadResult head = fromJson(plan);
    if (!head.ok()) {
        placeHeader(table, head.diagnostics);
        add(std::move(head.diagnostics));
        return out;
    }
    TimelineResult time = buildTimeline(*head.document);
    if (!time.ok()) {
        placeHeader(table, time.diagnostics);
        add(std::move(time.diagnostics));
        return out;
    }
    const MusicalTimeline& timeline = *time.timeline;
    const int ppq = timeline.ppq();

    std::vector<PlacedVoice> voices;
    for (const TableVoice& v : table.voices) {
        if (v.notes.empty()) continue;
        PlacedVoice p{&v, {}};
        for (const TableNote& n : v.notes) p.notes.push_back(&n);
        std::stable_sort(p.notes.begin(), p.notes.end(), [](const TableNote* a, const TableNote* b) {
            return a->start != b->start ? a->start < b->start : a->pitch < b->pitch;
        });
        voices.push_back(std::move(p));
    }

    Json tracks = Json::array(), patches = Json::array();
    Names names;
    int lastBar = 1;
    bool placed = true;
    for (std::size_t i = 0; i < voices.size(); ++i) {
        const TableVoice& v = *voices[i].voice;
        Json track = Json::object();
        bool renamed = false;
        const std::string name = names.make(v.name, "V_", i, renamed);
        track["name"] = Json(name);
        if (v.role) track["role"] = Json(*v.role);
        if (v.program) track["program"] = Json(*v.program);
        if (v.channel) track["channel"] = Json(*v.channel);
        tracks.push(track);
        Json ops = Json::array();
        for (const TableNote* n : voices[i].notes) {
            auto start = timeline.tickToPosition(n->start);
            if (!start.ok()) {
                if (out.diagnostics.size() < 100) out.diagnostics.push_back(placedError(start.error(), n->place));
                placed = false;
                continue;
            }
            Json op = Json::object();
            op["op"] = Json("note");
            op["pitch"] = Json(noteName(n->pitch));
            op["at"] = positionOf(start.value());
            op["length"] = Json(lengthText(n->length, ppq));
            if (n->velocity) op["velocity"] = Json(*n->velocity);
            ops.push(op);
            if (encodeDuration(n->length, ppq))
                if (auto last = timeline.tickToPosition(n->start + n->length - 1); last.ok()) lastBar = std::max(lastBar, last.value().bar);
        }
        Json patch = Json::object();
        patch["track"] = Json(name);
        patch["from"] = Json(timeline.firstBar());
        patch["to"] = Json(0);  // set below
        patch["ops"] = ops;
        patches.push(patch);
    }
    if (!placed) return out;
    for (Json& patch : patches.mutArray()) patch["to"] = Json(lastBar);
    Json section = Json::object();
    section["name"] = Json("ALL");
    section["bars"] = Json(lastBar);
    plan["sections"] = Json::array();
    plan["sections"].push(section);
    plan["tracks"] = tracks;
    plan["patches"] = patches;

    auto addPlaced = [&](std::vector<Diagnostic> ds) {
        for (Diagnostic& d : ds)
            if (const SourcePlace* place = placeOf(voices, d.path)) addPlace(d, *place);
        add(std::move(ds));
    };
    LoadResult loaded = loadJson(plan.dump());  // the loader a person's plan goes through, with its limits
    addPlaced(std::move(loaded.diagnostics));
    if (!loaded.document) return out;
    CompileResult compiled = compile(*loaded.document);
    addPlaced(std::move(compiled.diagnostics));
    if (!compiled.ok()) return out;
    out.plan = std::move(loaded.document);
    out.song = std::move(compiled.composition);
    return out;
}

// One JSON field of the note list with its type checked; reports mgl.import.notes with the JSON path.
class ListReader {
public:
    explicit ListReader(DiagnosticSink& sink) : sink_(sink) {}

    bool fail(const std::string& path, const std::string& what) {
        sink_.error("mgl.import.notes", path + ": " + what, {}, {}, "the input is a mg.theory.notes/1 note list");
        return false;
    }
    bool integer(const Json& object, const char* field, const std::string& path, std::int64_t& value) {
        if (!object[field].isInt()) return fail(path + "/" + field, "needs a whole number");
        value = object[field].asInt();
        using Limits = std::numeric_limits<std::int32_t>;  // keeps every later sum of two numbers exact
        if (value < Limits::min() || value > Limits::max())
            return fail(path + "/" + field, "needs a whole number from " + std::to_string(Limits::min()) + " to " + std::to_string(Limits::max()));
        return true;
    }
    bool optionalInteger(const Json& object, const char* field, const std::string& path, std::optional<std::int64_t>& value) {
        if (!object.contains(field)) return true;
        std::int64_t v = 0;
        if (!integer(object, field, path, v)) return false;
        value = v;
        return true;
    }

private:
    DiagnosticSink& sink_;
};

void leftOut(DiagnosticSink& sink, const std::string& what) {
    Diagnostic d;
    d.severity = Severity::Note;
    d.code = "mgl.import.left_out";
    d.message = what;
    sink.report(std::move(d));
}

}  // namespace

bool readNoteList(std::string_view text, NoteTable& table, DiagnosticSink& sink) {
    ListReader in(sink);
    auto parsed = Json::parse(text);
    if (!parsed.ok()) return in.fail("/", parsed.error().message);
    const Json& list = parsed.value();
    if (!list.isObject() || list["schema"].asString() != "mg.theory.notes/1") return in.fail("/schema", "needs the text mg.theory.notes/1");
    if (list["title"].isString()) table.title = list["title"].asString();
    else if (list["passage_id"].isString()) table.title = list["passage_id"].asString();
    if (!in.integer(list, "ppq", "", table.ppq)) return false;
    table.ppqPlace.label = "/ppq";  // MG-4064: the places of the header values
    table.meterPlace.label = "/meter";
    if (list.contains("tempo")) table.tempoPlace.label = "/tempo";
    if (!list["key"].isNull()) table.keyPlace.label = "/key";
    const Json& meter = list["meter"];
    if (!meter.isArray() || meter.size() != 2 || !meter.asArray()[0].isInt() || !meter.asArray()[1].isInt())
        return in.fail("/meter", "needs two whole numbers");
    table.meterNumerator = meter.asArray()[0].asInt();
    table.meterDenominator = meter.asArray()[1].asInt();
    if (list.contains("tempo")) {
        if (!list["tempo"].isNumber()) return in.fail("/tempo", "needs a number");
        table.quartersPerMinute = list["tempo"].asDouble();
    }
    if (const Json& key = list["key"]; !key.isNull()) {
        std::int64_t tonic = 0;
        if (!key.isObject() || !key["mode"].isString()) return in.fail("/key", "needs tonic_pc and mode");
        if (!in.integer(key, "tonic_pc", "/key", tonic)) return false;
        if (tonic < 0 || tonic > 11) return in.fail("/key/tonic_pc", "needs 0..11");
        const int pc = static_cast<int>(tonic);
        const std::string mode = key["mode"].asString();
        table.key = std::make_pair(theory::spellPitchClass(pc, theory::keyPrefersFlats(pc, mode)), mode);
    }
    if (!list["voices"].isArray()) return in.fail("/voices", "needs a list of voices");
    if (list["voices"].size() > kMaxImportVoices)
        return in.fail("/voices", std::to_string(list["voices"].size()) + " voices; an import reads at most " + std::to_string(kMaxImportVoices));
    std::size_t notes = 0;
    for (std::size_t i = 0; i < list["voices"].size(); ++i) {
        const Json& v = list["voices"].asArray()[i];
        const std::string path = "/voices/" + std::to_string(i);
        if (!v.isObject() || !v["name"].isString()) return in.fail(path + "/name", "needs a text");
        if (!v["notes"].isArray()) return in.fail(path + "/notes", "needs a list of notes");
        TableVoice voice;
        voice.name = v["name"].asString();
        voice.place.label = path;
        if (v["role"].isString()) voice.role = v["role"].asString();
        if (!in.optionalInteger(v, "program", path, voice.program) || !in.optionalInteger(v, "channel", path, voice.channel)) return false;
        for (std::size_t k = 0; k < v["notes"].size(); ++k) {
            const Json& n = v["notes"].asArray()[k];
            TableNote note;
            note.place.label = path + "/notes/" + std::to_string(k);
            if (!n.isObject()) return in.fail(note.place.label, "needs tick, dur and pitch");
            if (!in.integer(n, "tick", note.place.label, note.start) || !in.integer(n, "dur", note.place.label, note.length) ||
                !in.integer(n, "pitch", note.place.label, note.pitch) || !in.optionalInteger(n, "velocity", note.place.label, note.velocity))
                return false;
            voice.notes.push_back(std::move(note));
        }
        notes += voice.notes.size();
        table.voices.push_back(std::move(voice));
    }
    if (notes == 0) return in.fail("/voices", "has no notes");
    if (list["chords"].size() > 0) leftOut(sink, std::to_string(list["chords"].size()) + " chord label(s) were left out; the notes are complete");
    if (list["phrase_ends"].size() > 0) leftOut(sink, std::to_string(list["phrase_ends"].size()) + " phrase end(s) were left out");
    return true;
}

ImportResult importSong(std::string_view text, ImportFormat format) {
    DiagnosticSink sink;
    ImportResult out;
    const LoadLimits limits;
    if (text.size() > limits.maxBytes) {
        sink.error("mgl.schema.too_large", "the input is " + std::to_string(text.size()) + " bytes; limit is " + std::to_string(limits.maxBytes));
        out.diagnostics = sink.take();
        return out;
    }
    NoteTable table;
    const bool read = format == ImportFormat::Abc ? readAbc(text, table, sink) : readNoteList(text, table, sink);
    if (read) out = buildSong(table, sink.take());
    else out.diagnostics = sink.take();
    boundDiagnostics(out.diagnostics);
    return out;
}

}  // namespace mg::mgl
