// Resolve existing-event edits against immutable chart text, then validate the replacement TAKE.
#include "midigenesis/generators/performance_edit.h"
#include "../generators/performance_curves.h"
#include "midigenesis/mgl/chart_writer.h"

#include <algorithm>
#include <array>
#include <iterator>
#include <map>
#include <set>
#include "midigenesis/generators/pipeline.h"
#include "midigenesis/generators/expression_generation.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/lanes.h"
#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/mgl/chart_text.h"
#include "midigenesis/midi/smf.h"

namespace mg::chart {
namespace {
using Row = std::array<int, 4>;
using Rows = std::vector<Row>;
using R = Result<Json>;

bool bounded(const Json& n, int lo, int hi) {
    return n.isInt() && n.asInt() >= lo && n.asInt() <= hi;
}

Rows events(const Track& t) {
    Rows rows;
    for (const auto& n : t.notes)
        rows.push_back({static_cast<int>(n.start), static_cast<int>(n.duration), n.pitch, n.velocity});
    std::stable_sort(rows.begin(), rows.end());
    return rows;
}

int span(const Section& s) {
    int ticks = 0;
    for (const auto& m : s.metres) ticks += m.num * 1920 / m.den;
    return ticks;
}

constexpr bool crosses(const Row& r, int begin, int end) {
    const auto finish = static_cast<Tick>(r[0]) + r[1];
    return r[0] < end && finish > begin && (r[0] < begin || finish > end);
}
static_assert(crosses({9, 2}, 10, 20) && crosses({19, 2}, 10, 20) && crosses({9, 12}, 10, 20));
static_assert(!crosses({9, 1}, 10, 20) && !crosses({10, 10}, 10, 20) && !crosses({20, 1}, 10, 20));

std::string crossingMessage(const LaneInfo& lane, const Row& row, std::size_t section, std::size_t count, int begin, int end) {
    const auto finish = static_cast<Tick>(row[0]) + row[1];
    std::string msg = lane.code + " (" + lane.trackName + "), section " + std::to_string(section + 1) +
                      ": note " + std::to_string(row[2]) + " at absolute ticks [" + std::to_string(row[0]) + ", " +
                      std::to_string(finish) + ") crosses";
    if (row[0] < begin) {
        msg += " start " + std::to_string(begin);
        if (section) msg += " (review preceding section " + std::to_string(section) + ")";
    }
    if (finish > end) {
        if (row[0] < begin) msg += " and";
        msg += " end " + std::to_string(end);
        if (section + 1 < count) msg += " (review following section " + std::to_string(section + 2) + ")";
    }
    return msg + ". A single-section take would split a sounding note. No change made.";
}

// Only move pitches of existing, explicitly scoped events. Never pass a whole project to the pipeline.
Result<Rows> pitchEdit(const Json& request, const Composition& score, std::size_t target,
                       int begin, int finish, const Rows& rows) {
    using Output = Result<Rows>;
    const int count = static_cast<int>(request.contains("transpose")) + static_cast<int>(request.contains("transpose_degrees")) +
                      static_cast<int>(request.contains("pitch_range"));
    if (count != 1 || !request.contains("scope_sha256") || score.tracks[target].channel == 9)
        return Output::fail("chart.write.pitch", "Choose one pitch operation on an extracted pitched lane");
    Rows original;
    for (auto r : events(score.tracks[target])) {
        if (r[0] < begin || r[0] + r[1] > finish) continue;
        r[0] -= begin;
        original.push_back(r);
    }
    if (rows != original) return Output::fail("chart.write.pitch_base", "Use the original extracted notes in order");
    gen::PipelineTransform op;
    if (request.contains("transpose")) {
        if (!bounded(request["transpose"], -48, 48)) return Output::fail("chart.write.pitch", "Expected -48..48 semitones");
        op.name = "transpose";
        op.args["semitones"] = static_cast<double>(request["transpose"].asInt());
    } else if (request.contains("transpose_degrees")) {
        if (!score.keyDeclared || !bounded(request["transpose_degrees"], -21, 21))
            return Output::fail("chart.write.pitch", "Scale shifts require a declared key and -21..21 steps");
        op.name = "transpose_degrees";
        op.args["steps"] = static_cast<double>(request["transpose_degrees"].asInt());
    } else {
        const auto& range = request["pitch_range"];
        if (!range.isArray() || range.size() != 2 || !bounded(range.asArray()[0], 0, 127) ||
            !bounded(range.asArray()[1], 0, 127) || range.asArray()[1].asInt() - range.asArray()[0].asInt() < 11)
            return Output::fail("chart.write.pitch", "Pitch range needs at least twelve consecutive MIDI pitches");
        op.name = "clamp_range";
        op.args["low"] = static_cast<double>(range.asArray()[0].asInt());
        op.args["high"] = static_cast<double>(range.asArray()[1].asInt());
    }
    std::set<std::size_t> selection;
    if (request.contains("note_indices")) {
        const auto& indices = request["note_indices"];
        if (!indices.isArray() || !indices.size() || indices.size() > rows.size())
            return Output::fail("chart.write.selection", "Select one or more editable notes");
        for (const auto& idx : indices.asArray())
            if (!bounded(idx, 1, static_cast<int>(rows.size())) ||
                !selection.insert(static_cast<std::size_t>(idx.asInt() - 1)).second)
                return Output::fail("chart.write.selection", "Use unique 1-based editable note indices");
    }
    Rows result;
    std::vector<Note> selected;
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const auto& r = rows[i];
        if (!selection.empty() && !selection.count(i)) result.push_back(r);
        else selected.push_back({0, begin + r[0], r[1], r[2], r[3]});
    }
    gen::Context ctx;
    ctx.timeMap = score.timeMap;
    ctx.key = score.key;
    RandomStream rng(0);
    const int first = ctx.timeMap.tickToBar(begin).bar;
    auto moved = gen::applyPipelineTransform(selected, gen::LayerType::Pitched, op, ctx, first,
                                             ctx.timeMap.tickToBar(finish - 1).bar - first + 1, rng);
    if (!moved) return moved.error();
    if (moved->size() != selected.size()) return Output::fail("chart.write.count", "Pitch edit changed note count");
    for (const auto& n : moved.value())
        result.push_back({static_cast<int>(n.start) - begin, static_cast<int>(n.duration), n.pitch, n.velocity});
    return result;
}

std::string scopeHash(const Json& r) {
    return sha256Hex(r["source_sha256"].asString() + ":" + r["dialect"].asString() + ":" +
                     r["lane"].asString() + ":" + r["section"].dump() +
                     (r.contains("boundary_policy") ? ":preserve:" + r["locked_notes"].dump() : ""));
}

Json noteJson(const Row& row, int begin) {
    return JsonObject{{"start",row[0]-begin},{"duration",row[1]},{"pitch",row[2]},{"velocity",row[3]}};
}

Json contextOf(const Composition& score, const Section& sec, std::size_t target, int begin, int end,
               const JsonArray& notes) {
    JsonArray metres, tempos, rests, controls;
    int tick = 0;
    for (const auto& m : sec.metres) {
        metres.emplace_back(JsonObject{{"start",tick},{"numerator",m.num},{"denominator",m.den}});
        tick += m.num * 1920 / m.den;
    }
    tempos.emplace_back(JsonObject{{"tick",0},{"micros_per_quarter",static_cast<int>(score.timeMap.microsAt(begin))}});
    for (const auto& t : score.timeMap.tempos())
        if (t.tick > begin && t.tick < end)
            tempos.emplace_back(JsonObject{{"tick",t.tick-begin},{"micros_per_quarter",static_cast<int>(t.microsPerQuarter)}});
    int cursor = 0;
    for (const auto& n : notes) {
        const auto start = static_cast<int>(n["start"].asInt());
        if (start > cursor) rests.emplace_back(JsonObject{{"start",cursor},{"duration",start-cursor}});
        cursor = std::max(cursor, start + static_cast<int>(n["duration"].asInt()));
    }
    if (cursor < end-begin) rests.emplace_back(JsonObject{{"start",cursor},{"duration",end-begin-cursor}});
    // Include the entering state and any reset exactly on the far boundary for review only.
    std::map<int, int> entering;
    for (const auto& c : score.tracks[target].controls) {
        if (c.tick > end) continue;
        const int number = c.type == ControlType::PitchBend ? -1 : c.a;
        if (c.tick < begin) entering[number] = c.b;
        else controls.emplace_back(JsonObject{{"tick",c.tick-begin},{"controller",number},{"value",c.b}});
    }
    JsonArray initial;
    for (const auto& [cc, value] : entering) initial.emplace_back(JsonObject{{"controller",cc},{"value",value}});
    Json context = JsonObject{{"channel",score.tracks[target].channel},{"metres",std::move(metres)},{"tempos",std::move(tempos)},
                              {"rests",std::move(rests)},{"entering_controls",std::move(initial)},{"controls",std::move(controls)},
                              {"key_declared",score.keyDeclared}};
    if (score.keyDeclared) {
        context["tonic_pc"] = score.key.tonic;
        context["scale"] = score.key.scale;
    }
    return context;
}

std::string describeEvent(const midi::RawEvent& e) {
    std::string text = "tick " + std::to_string(e.tick);
    if (e.isMeta()) return text + " meta " + std::to_string(e.metaType);
    if (e.isSysEx()) return text + " SysEx";
    text += " channel " + std::to_string(e.channel() + 1);
    if (e.kind() == 0x90 && e.data.size() == 2 && e.data[1]) text += " note-on";
    else if (e.kind() == 0x80 || e.kind() == 0x90) text += " note-off";
    else if (e.kind() == 0xB0) text += " CC";
    else if (e.kind() == 0xE0) text += " pitch-bend";
    else text += " status " + std::to_string(e.status);
    for (const auto byte : e.data) text += " " + std::to_string(byte);
    return text;
}

// Compare everything except note messages belonging to the selected take. A release at
// the end belongs to this section, while an attack there belongs to the next one.
std::string routingMismatch(const midi::SmfFile& a, const midi::SmfFile& b, const BuiltSong& song,
                            std::size_t lane, int begin, int end) {
    if (a.format != b.format || a.division != b.division || a.tracks.size() != b.tracks.size()) return "MIDI format, division or track count changed";
    for (std::size_t i = 0; i < a.tracks.size(); ++i) {
        const auto scoped = [&](const midi::RawEvent& e) {
            if (i != lane + 1 || (e.kind() != 0x90 && e.kind() != 0x80) || e.data.size() != 2) return false;
            if (e.kind() == 0x90 && e.data[1]) return e.tick >= begin && e.tick < end;
            return e.tick > begin && e.tick <= end;
        };
        const auto& x = a.tracks[i].events;
        const auto& y = b.tracks[i].events;
        std::size_t p = 0, q = 0;
        for (;;) {
            while (p < x.size() && scoped(x[p])) ++p;
            while (q < y.size() && scoped(y[q])) ++q;
            if (p == x.size() && q == y.size()) break;
            if (p < x.size() && q < y.size() && x[p].tick == y[q].tick && x[p].status == y[q].status &&
                x[p].metaType == y[q].metaType && x[p].data == y[q].data) {
                ++p;
                ++q;
                continue;
            }
            const std::string name = i == 0 ? "conductor" : song.lanes.at(i - 1).info.code;
            bool reordered = false;
            if (p < x.size() && q < y.size() && x[p].tick == y[q].tick) {
                // Diagnostics only. Even an order-only difference remains a refusal.
                const auto tick = x[p].tick;
                const auto atTick = [tick](const auto& event) { return event.tick == tick; };
                const auto xi = x.begin() + static_cast<std::ptrdiff_t>(p);
                const auto yi = y.begin() + static_cast<std::ptrdiff_t>(q);
                const auto xe = std::find_if_not(xi, x.end(), atTick);
                const auto ye = std::find_if_not(yi, y.end(), atTick);
                if (xe - xi <= 256 && ye - yi <= 256)
                    reordered = std::is_permutation(xi, xe, yi, ye, [](const auto& l, const auto& r) {
                        return l.status == r.status && l.metaType == r.metaType && l.data == r.data;
                    });
            }
            return "Protected MIDI mismatch on " + name + " (track " + std::to_string(i) + ", conductor 0), before: " +
                   (p == x.size() ? "end" : describeEvent(x[p])) + ", after: " +
                   (q == y.size() ? "end" : describeEvent(y[q])) +
                   (reordered ? " (same-tick event order changed)" : "");
        }
    }
    return {};
}

// Explicit section edits. The policy never creates an attack. Keep indices in
// extraction order even if the pipeline sorts simultaneous notes by pitch.
struct PolicyResult {
    std::map<int,std::string> removed;
};

Json policyEditors() {
    return JsonObject{
        {"transpose","semitones -48..48"}, {"transpose_degrees","diatonic steps -21..21, declared key"},
        {"invert","MIDI axis"}, {"clamp_range","[low,high], at least 12 keys"},
        {"map_keys","[[old key,new key], ...], simultaneous replacement"},
        {"raise_below","raise one octave below this MIDI key"},
        {"lower_above","lower one octave above this MIDI key"},
        {"deduplicate","true, exact matches only"}, {"keep_range","inclusive [low,high]"},
        {"min_duration","minimum ticks"}, {"max_duration","maximum ticks"},
        {"min_velocity","minimum attack velocity"}, {"max_velocity","maximum attack velocity"},
        {"silence","[[start,end], ...], local ticks, contained notes only"},
        {"drop_keys","array of MIDI keys"}};
}

Result<PolicyResult> applyPolicy(const Json& policy, const Json& context, int length,
                                 const std::set<int>& selected, JsonArray& notes) {
    using ResultType = Result<PolicyResult>;
    auto invalid=[](const std::string& why) {return ResultType::fail("chart.morph.policy",why);};
    const auto known=policyEditors();
    if (!policy.isObject() || policy.size()==0) return invalid("Choose one or more named editors");
    for (const auto& [key,value]:policy.asObject())
        if (key!="scope" && !known.contains(key)) return invalid("Unknown editor: "+key);
    if (policy.contains("scope") && (policy.size()==1 ||
        (policy["scope"].asString()!="changed" && policy["scope"].asString()!="selection")))
        return invalid("Use scope selection or changed with at least one rule");
    const auto pair=[](const Json& a,int hi) {
        return a.isArray() && a.size()==2 && bounded(a.asArray()[0],0,hi) && bounded(a.asArray()[1],0,hi);
    };
    for (auto key:{"clamp_range","keep_range"}) if (policy.contains(key)) {
        const auto& a=policy[key];
        if (!pair(a,127) || a.asArray()[1].asInt()-a.asArray()[0].asInt() <
            (std::string(key)=="clamp_range" ? 11 : 0)) return invalid("Invalid "+std::string(key));
    }
    for (auto key:{"min_duration","max_duration","min_velocity","max_velocity"})
        if (policy.contains(key) && !bounded(policy[key],1,std::string(key).ends_with("velocity")?127:length))
            return invalid("Invalid "+std::string(key));
    const auto lo=policy["min_velocity"].asInt(1), hi=policy["max_velocity"].asInt(127);
    const auto shortest=policy["min_duration"].asInt(1), longest=policy["max_duration"].asInt(length);
    if (lo>hi || shortest>longest) return invalid("Reversed limits");
    for (auto key:{"map_keys","drop_keys","silence"}) if (policy.contains(key) &&
        (!policy[key].isArray() || !policy[key].size() || policy[key].size()>128))
        return invalid("Expected 1..128 entries in "+std::string(key));
    std::map<int,int> mapping;
    for (const auto& p:policy["map_keys"].asArray()) {
        if (!pair(p,127) || !mapping.emplace(static_cast<int>(p.asArray()[0].asInt()),
                                             static_cast<int>(p.asArray()[1].asInt())).second)
            return invalid("Use one destination per supplied MIDI key");
    }
    std::set<int> drop;
    for (const auto& key:policy["drop_keys"].asArray())
        if (!bounded(key,0,127) || !drop.insert(static_cast<int>(key.asInt())).second)
            return invalid("Expected distinct MIDI keys");
    for (const auto& w:policy["silence"].asArray())
        if (!pair(w,length) || w.asArray()[0].asInt()>=w.asArray()[1].asInt())
            return invalid("Expected nonempty local tick windows");
    if (policy.contains("deduplicate") && !policy["deduplicate"].asBool()) return invalid("Use deduplicate=true");
    std::string mode;
    for (auto key:{"transpose","transpose_degrees","invert","clamp_range","map_keys","raise_below","lower_above"}) {
        if (!policy.contains(key)) continue;
        if (!mode.empty()) return invalid("Use one pitch editor per proposal");
        mode=key;
    }
    if (!mode.empty() && context["channel"].asInt()==9) return invalid("Keep drum pitches fixed");
    gen::Context ctx;
    gen::PipelineTransform op;
    op.name=mode;
    if (mode=="transpose") {
        if (!bounded(policy[mode],-48,48)) return invalid("Use -48..48 semitones");
        op.args["semitones"]=policy[mode].asDouble();
    } else if (mode=="transpose_degrees") {
        if (!context["key_declared"].asBool() || !bounded(policy[mode],-21,21))
            return invalid("Scale steps require a declared key and -21..21 steps");
        ctx.key.tonic=static_cast<int>(context["tonic_pc"].asInt());
        ctx.key.scale=context["scale"].asString();
        op.args["steps"]=policy[mode].asDouble();
    } else if (mode=="clamp_range") {
        op.args["low"]=policy[mode].asArray()[0].asDouble();
        op.args["high"]=policy[mode].asArray()[1].asDouble();
    } else if (mode=="invert" || mode=="raise_below" || mode=="lower_above") {
        if (!bounded(policy[mode],0,127)) return invalid("Use a MIDI key in 0..127");
        if (mode=="invert") op.args["axis"]=policy[mode].asDouble();
    }
    PolicyResult result;
    RandomStream rng(0);
    std::set<Row> seen;
    const auto included=[&](int i){return selected.contains(i);};
    const auto row=[](const Json& n)->Row {
        return {static_cast<int>(n["start"].asInt()),static_cast<int>(n["duration"].asInt()),
                static_cast<int>(n["pitch"].asInt()),static_cast<int>(n["velocity"].asInt())};
    };
    // Prefer an untouched event over an editable duplicate.
    for (int i=1;i<=static_cast<int>(notes.size());++i)
        if (!included(i)) seen.insert(row(notes[i-1]));
    for (int i=1;i<=static_cast<int>(notes.size());++i) {
        if (!included(i)) continue;
        auto& n=notes[i-1];
        if (!bounded(n["start"],0,length-1) || !bounded(n["duration"],1,length) ||
            n["start"].asInt()+n["duration"].asInt()>length || !bounded(n["pitch"],0,127) ||
            !bounded(n["velocity"],1,127)) return invalid("Invalid event before policy");
        const auto [start,duration,key,velocity]=row(n);
        if (!mode.empty() && !mapping.contains(key)) {
            int pitch=key;
            if (mode=="raise_below" || mode=="lower_above") {
                if (mode=="raise_below" && key<policy[mode].asInt()) pitch+=12;
                if (mode=="lower_above" && key>policy[mode].asInt()) pitch-=12;
            } else if (mode!="map_keys") {
                const auto moved=gen::applyPipelineTransform({Note{0,0,1,key,velocity}},gen::LayerType::Pitched,op,ctx,0,1,rng);
                if (!moved) return moved.error();
                if (moved->size()!=1) return invalid("Unexpected pitch mapping");
                pitch=moved->front().pitch;
            }
            if (pitch<0 || pitch>127) return invalid("Register shift outside MIDI range");
            mapping.emplace(key,pitch);
        }
        const int pitch=mode.empty()?key:mapping.at(key);
        n["pitch"]=pitch;
        std::string reason;
        if (duration<shortest) reason="min_duration";
        else if (duration>longest) reason="max_duration";
        else if (velocity<lo) reason="min_velocity";
        else if (velocity>hi) reason="max_velocity";
        else if (drop.contains(pitch)) reason="drop_keys";
        else if (policy.contains("keep_range") && (pitch<policy["keep_range"].asArray()[0].asInt() ||
                 pitch>policy["keep_range"].asArray()[1].asInt())) reason="keep_range";
        for (const auto& w:policy["silence"].asArray())
            if (start>=w.asArray()[0].asInt() && start+duration<=w.asArray()[1].asInt()) reason="silence";
        if (reason.empty() && policy.contains("deduplicate") && !seen.insert(row(n)).second) reason="deduplicate";
        if (!reason.empty()) result.removed.emplace(i,reason);
    }
    if (result.removed.size()==notes.size()) return invalid("Keep at least one editable event in the section");
    return result;
}
}  // namespace

Result<Json> extractChart(const Json& input) {
    const auto dialect = dialectFromName(input["dialect"].asString());
    const auto source = input["source"].asString();
    if (!dialect || source.empty() || source.size() > 262144 || !bounded(input["section"], 1, 262144))
        return R::fail("chart.extract.request", "Supply source, dialect and a 1-based section");
    const auto digest = sha256Hex(source);
    if (input.contains("source_sha256") && input["source_sha256"].asString() != digest)
        return R::fail("chart.extract.stale", "The source digest differs");
    const auto& info = dialectInfo(*dialect);
    if (input.contains("lane") == input.contains("track"))
        return R::fail("chart.extract.lane", "Choose one lane code or one exact track name");
    const auto built = compileChart(source, *dialect);
    if (!built) return built.error();
    const auto& doc = built->doc;
    const auto si = static_cast<std::size_t>(input["section"].asInt() - 1);
    if (si >= doc.sections.size() || !doc.finished || !checkChart(source, *dialect).accepted)
        return R::fail("chart.extract.base", "Check the section, source dialect and END OF SONG");
    const auto score = toComposition(built->song, doc);
    std::size_t target = 0;
    if (input.contains("track")) {
        const auto resolved = findLane(score, input["track"].asString());
        if (!resolved) return resolved.error();
        target = resolved.value();
    } else {
        const int index = info.laneIndex(input["lane"].asString());
        if (index < 0) return R::fail("chart.extract.lane", "No such lane in the dialect");
        target = static_cast<std::size_t>(index);
    }
    const auto& sec = doc.sections[si];
    int begin = 0;
    for (std::size_t i = 0; i < si; ++i) begin += span(doc.sections[i]);
    const int end = begin + span(sec);
    const bool preserve = input.contains("boundary_policy");
    if (preserve && input["boundary_policy"].asString() != "preserve")
        return R::fail("chart.extract.policy", "Omit boundary_policy or use preserve");
    JsonArray notes, sounding, locked;
    for (const auto& row : events(score.tracks.at(target))) {
        if (crosses(row, begin, end)) {
            if (!preserve)
                return R::fail("chart.extract.straddle", crossingMessage(info.lanes[target], row, si, doc.sections.size(), begin, end));
            locked.push_back(noteJson(row, 0)); // absolute ticks, including the part outside this section
            sounding.push_back(noteJson(row, begin));
        } else if (row[0] >= begin && row[0] < end) {
            notes.push_back(noteJson(row, begin));
            sounding.push_back(notes.back());
        }
    }
    if (locked.size() > 4096) return R::fail("chart.extract.limit", "Too many locked events");
    if (notes.empty() || notes.size() > 4096) return R::fail("chart.extract.notes", "Expected 1 to 4096 section notes");
    const auto& lane = info.lanes[target];
    auto context = contextOf(score, sec, target, begin, end, sounding);
    Json req = JsonObject{{"source_sha256",digest},{"section",input["section"]},{"dialect",input["dialect"]},
                          {"lane",lane.code},{"notes",std::move(notes)}};
    if (preserve) {
        req["boundary_policy"] = "preserve";
        req["locked_notes"] = std::move(locked);
    }
    req["scope_sha256"] = scopeHash(req);
    return Json(JsonObject{{"request",std::move(req)},{"context",std::move(context)},{"section_name",sec.name},{"track",lane.trackName},
                           {"track_id",static_cast<std::int64_t>(score.tracks[target].id)},
                           {"ppq",480},{"begin_tick",begin},{"end_tick",end},{"has_take",sec.takes.count(lane.code) != 0}});
}

Result<Json> morphChart(const Json& request) {
    if (request.contains("catalog")) {
        if (!request["catalog"].asBool() || request.size() != 1)
            return R::fail("chart.morph.catalog", "Use catalog=true alone");
        const auto& registry = gen::GeneratorRegistry::builtin();
        JsonArray rows;
        for (const auto& s : registry.list(true)) {
            JsonArray roles;
            for (const auto role : s.roles) roles.emplace_back(roleName(role));
            const auto* editor = gen::editorFor(s.id);
            rows.emplace_back(JsonObject{{"id",s.id},{"name",s.name},{"description",s.description},
                                         {"category",s.category},{"roles",std::move(roles)},
                                         {"enabled",registry.enabled(s.id)},{"accepts_shape_notes",editor != nullptr},
                                         {"edit_fields",editor ? editor->fields : ""},{"edit_effect",editor ? editor->effect : ""},
                                         {"edit_constraint",editor ? editor->constraint : ""}});
        }
        return Json(JsonObject{{"catalog",std::move(rows)},{"policy_editors",policyEditors()}});
    }
    const auto& morph = request["morph"];
    if (!morph.isObject() || (!morph.contains("strategy") && !morph.contains("changes") && !morph.contains("policy")))
        return R::fail("chart.morph.request", "Specify an existing-part strategy or explicit note changes");
    for (const auto& entry : morph.asObject())
        if (entry.first != "strategy" && entry.first != "seed" && entry.first != "indices" && entry.first != "changes" &&
            entry.first != "policy" && entry.first != "grid_tolerance_ticks")
            return R::fail("chart.morph.request", "Unknown morph field");
    Json query = JsonObject{{"source",request["source"]},{"dialect",request["dialect"]},{"lane",request["lane"]},
                            {"section",request["section"]},{"source_sha256",request["source_sha256"]}};
    if (request.contains("boundary_policy")) query["boundary_policy"] = request["boundary_policy"];
    auto extracted = extractChart(query);
    if (!extracted) return extracted.error();
    auto proposal = request;
    proposal.mutObject().erase("source");
    proposal.mutObject().erase("morph");
    if (proposal.dump() != extracted.value()["request"].dump())
        return R::fail("chart.morph.base", "Use an intact extraction including both hashes and any locked notes");
    proposal["source"] = request["source"];
    auto& notes = proposal["notes"].mutArray();
    const int size = static_cast<int>(notes.size());
    std::set<int> selected;
    if (morph.contains("indices")) {
        if (!morph["indices"].isArray() || !morph["indices"].size())
            return R::fail("chart.morph.indices", "Expected one or more note positions");
        for (const auto& i : morph["indices"].asArray())
            if (!bounded(i, 1, size) || !selected.insert(static_cast<int>(i.asInt())).second)
                return R::fail("chart.morph.indices", "Use unique 1-based editable note positions");
    }
    if (morph.contains("strategy")) {
        const auto id = morph["strategy"].asString();
        if (!gen::performanceEditor(id) || !gen::GeneratorRegistry::builtin().enabled(id) ||
            !bounded(morph["seed"], 0, 2147483647))
            return R::fail("chart.morph.strategy", "Use an enabled existing-part performance strategy and a nonnegative seed");
        const auto built = compileChart(request["source"].asString(), *dialectFromName(request["dialect"].asString()));
        if (!built) return built.error();
        const auto score = toComposition(built->song, built->doc);
        const auto begin = extracted.value()["begin_tick"].asInt();
        gen::StrategyInput input;
        if (morph.contains("grid_tolerance_ticks")) {
            if (!bounded(morph["grid_tolerance_ticks"], 0, 30))
                return R::fail("chart.morph.tolerance","Use 0..30 whole ticks");
            input.params["grid_tolerance_ticks"] = morph["grid_tolerance_ticks"].asDouble();
        }
        input.ctx.timeMap = score.timeMap;
        input.ctx.key = score.key;
        input.startBar = score.timeMap.tickToBar(begin).bar;
        input.bars = built->doc.sections.at(static_cast<std::size_t>(request["section"].asInt() - 1)).bars;
        std::vector<Note> given;
        for (const auto& n : notes)
            given.push_back({static_cast<StableId>(given.size() + 1), begin + n["start"].asInt(), n["duration"].asInt(),
                             static_cast<int>(n["pitch"].asInt()), static_cast<int>(n["velocity"].asInt())});
        RandomStream rng(static_cast<std::uint64_t>(morph["seed"].asInt()));
        const bool percussion = id.starts_with("drums_") || id.starts_with("pc_") || id == "tr_drum_fill";
        if (percussion && extracted.value()["context"]["channel"].asInt() != 9)
            return R::fail("chart.morph.role","This editor requires an existing percussion lane");
        if ((id.starts_with("arp_") || id.starts_with("bass_") || id.starts_with("comp_")) && extracted.value()["context"]["channel"].asInt() == 9)
            return R::fail("chart.morph.role","This articulation requires a pitched lane");
        // A figure uses only the requested events. Other controls need lane context.
        const bool subset = !selected.empty() && (gen::curveEditor(id) || id.starts_with("motif_") || id == "ax_rhythmic_mask");
        std::vector<Note> figure;
        if (subset)
            for (int index : selected) figure.push_back(given.at(static_cast<std::size_t>(index - 1)));
        auto shaped = gen::GeneratorRegistry::builtin().edit(id, subset ? figure : given, input, rng);
        if (!shaped) return shaped.error();
        if (subset) {
            std::size_t j = 0;
            for (int index : selected) given.at(static_cast<std::size_t>(index - 1)) = shaped->at(j++);
        }
        const auto& result = subset ? given : shaped.value();
        if (result.size() != notes.size()) return R::fail("chart.morph.count", "Strategy changed attack count");
        for (std::size_t i = 0; i < notes.size(); ++i) {
            if (!selected.empty() && !selected.count(static_cast<int>(i + 1))) continue;
            const auto& n = result.at(i);
            if (n.pitch != notes[i]["pitch"].asInt()) return R::fail("chart.morph.pitch", "Expression changed pitch");
            notes[i]["start"] = n.start - begin;
            notes[i]["duration"] = n.duration;
            notes[i]["velocity"] = n.velocity;
        }
    } else if (morph.contains("seed") || (morph.contains("indices") && !morph.contains("policy")) || morph.contains("grid_tolerance_ticks")) {
        return R::fail("chart.morph.strategy", "Seed and indices require a strategy");
    }
    if (morph.contains("changes")) {
        const auto& changes = morph["changes"];
        if (!changes.isArray() || !changes.size() || changes.size() > notes.size())
            return R::fail("chart.morph.changes", "Expected one or more explicit edits");
        std::set<int> seen;
        for (const auto& change : changes.asArray()) {
            if (!change.isObject() || change.size() < 2 || !bounded(change["index"], 1, size) ||
                !seen.insert(static_cast<int>(change["index"].asInt())).second)
                return R::fail("chart.morph.change", "Use one change per 1-based note index");
            if (morph.contains("policy") && !selected.empty() && !selected.contains(static_cast<int>(change["index"].asInt())))
                return R::fail("chart.morph.selection","Override outside policy selection");
            auto& n = notes.at(static_cast<std::size_t>(change["index"].asInt() - 1));
            for (const auto& [name, value] : change.asObject()) {
                if (name == "index") continue;
                if (!n.contains(name) || !value.isInt() ||
                    (name == "pitch" && extracted.value()["context"]["channel"].asInt() == 9))
                    return R::fail("chart.morph.field", "Use integer note fields only and keep drum pitches fixed");
                n[name] = value;
            }
        }
    }
    PolicyResult policy;
    std::set<int> targets;
    if (morph.contains("policy")) {
        const bool changedOnly=morph["policy"]["scope"].asString(morph.contains("strategy") ? "changed" : "selection")=="changed";
        if (changedOnly && !morph.contains("strategy") && !morph.contains("changes"))
            return R::fail("chart.morph.scope","Changed scope needs an editor or changes");
        for (int i=1;i<=size;++i) {
            if (!selected.empty() && !selected.contains(i)) continue;
            if (!changedOnly || request["notes"].asArray().at(i-1).dump()!=notes[i-1].dump()) targets.insert(i);
        }
        const int length=static_cast<int>(extracted.value()["end_tick"].asInt()-extracted.value()["begin_tick"].asInt());
        auto applied=applyPolicy(morph["policy"],extracted.value()["context"],length,targets,notes);
        if (!applied) return applied.error();
        policy=std::move(applied).take();
    }
    // Keep the input index even if a changed attack sorts ahead of its neighbours.
    JsonArray changed;
    const auto& prior = request["notes"].asArray();
    for (std::size_t i = 0; i < notes.size(); ++i) {
        if (policy.removed.contains(static_cast<int>(i+1)) || prior[i].dump() == notes[i].dump()) continue;
        Json row = notes[i];
        row["index"] = static_cast<int>(i + 1);
        changed.push_back(std::move(row));
    }
    Json omissions=Json::array();
    for (const auto& [idx,reason]:policy.removed)
        omissions.push(JsonObject{{"index",idx},{"reason",reason},{"before",prior.at(idx-1)},{"matched",notes.at(idx-1)}});
    for (auto it=policy.removed.rbegin();it!=policy.removed.rend();++it)
        notes.erase(notes.begin()+(it->first-1));
    auto result=writeChart(proposal);
    if (!result) return result.error();
    if (morph.contains("policy")) {
        result.value()["omissions"]=omissions;
        result.value()["policy"]=morph["policy"];
        result.value()["policy_target_count"]=static_cast<int>(targets.size());
    }
    result.value()["event_changes"] = std::move(changed);
    return result;
}

Result<Json> writeChart(const Json& request) {
    const auto dialect = dialectFromName(request["dialect"].asString());
    if (!dialect) return R::fail("chart.write.dialect", "Specify funk or industrial");
    const auto lane = request["lane"].asString();
    const int index = dialectInfo(*dialect).laneIndex(lane);
    if (index < 0) return R::fail("chart.write.lane", "Unknown lane in this dialect");
    const auto target = static_cast<std::size_t>(index);
    const bool revision = request.contains("source");
    const auto& notes = request["notes"];
    if (!notes.isArray() || notes.size() == 0 || notes.size() > 4096)
        return R::fail("chart.write.notes", "Supply 1 to 4096 note records");
    static const std::set<std::string> fields{"dialect","lane","notes","source","source_sha256","scope_sha256","section","bars","tempo",
                                               "boundary_policy","locked_notes","transpose","transpose_degrees","pitch_range","note_indices"};
    const bool preserve = request.contains("boundary_policy");
    if (preserve != request.contains("locked_notes") ||
        (preserve && (!revision || request["boundary_policy"].asString() != "preserve" ||
                      !request["locked_notes"].isArray() || !request.contains("scope_sha256"))))
        return R::fail("chart.write.policy", "Use an intact preserve extraction with locked_notes and scope_sha256");
    if (request.contains("scope_sha256") && (!revision || request["scope_sha256"].asString() != scopeHash(request)))
        return R::fail("chart.write.scope", "Extract the requested source, dialect, section and lane again");
    for (const auto& [name, value] : request.asObject()) {
        (void)value;
        if (!fields.count(name)) return R::fail("chart.write.request", "Unexpected input field: " + name);
    }

    std::string base;
    std::size_t section = 0;
    if (revision) {
        base = request["source"].asString();
        if (base.empty() || base.size() > 262144 || sha256Hex(base) != request["source_sha256"].asString())
            return R::fail("chart.write.stale", "Supply the original bytes and their SHA-256");
        if (!bounded(request["section"], 1, 262144) || request.contains("bars") || request.contains("tempo"))
            return R::fail("chart.write.scope", "Specify one 1-based section. Its length and tempo are fixed");
        section = static_cast<std::size_t>(request["section"].asInt() - 1);
    } else {
        if (request.contains("section") || request.contains("source_sha256") || !bounded(request["bars"], 1, 200) ||
            (request.contains("tempo") && !bounded(request["tempo"], 20, 400)))
            return R::fail("chart.write.scope", "New charts need bars (1..200) and optional integer tempo (20..400)");
        base = "CHART 2\nTEMPO " + std::to_string(request["tempo"].asInt(120)) +
               "\nSECTION \"Main\" bars=" + std::to_string(request["bars"].asInt()) + "\nEND OF SONG\n";
    }
    const auto original = compileChart(base, *dialect);
    if (!original) return original.error();
    const auto& doc = original.value().doc;
    if (!doc.finished || section >= doc.sections.size() ||
        std::any_of(doc.problems.begin(), doc.problems.end(), [](const auto& d) { return d.severity == Severity::Error; }))
        return R::fail("chart.write.base", "Check the source, section number and END OF SONG first");
    const auto& sec = doc.sections[section];
    int begin = 0;
    for (std::size_t i = 0; i < section; ++i) begin += span(doc.sections[i]);
    const int length = span(sec);
    Rows wanted;
    static const std::set<std::string> noteFields{"start","duration","pitch","velocity","end","bar","tick_in_bar"};
    for (const auto& n : notes.asArray()) {
        if (!n.isObject() || !bounded(n["start"], 0, length - 1) || !bounded(n["duration"], 1, length) ||
            !bounded(n["pitch"], 0, 127) || !bounded(n["velocity"], 1, 127))
            return R::fail("chart.write.note", "Expected integer section-relative start, duration, pitch and velocity");
        for (const auto& field : n.asObject())
            if (!noteFields.count(field.first)) return R::fail("chart.write.note", "Unsupported note field: " + field.first);
        const auto end = n["start"].asInt() + n["duration"].asInt();
        if (end > length || (n.contains("end") && (!n["end"].isInt() || n["end"].asInt() != end)))
            return R::fail("chart.write.end", "A note exceeds the section or has an inconsistent end");
        wanted.push_back({static_cast<int>(n["start"].asInt()), static_cast<int>(n["duration"].asInt()),
                          static_cast<int>(n["pitch"].asInt()), static_cast<int>(n["velocity"].asInt())});
    }
    const int finish = begin + length;
    const auto before = toComposition(original->song, doc);
    if (request.contains("transpose") || request.contains("transpose_degrees") ||
        request.contains("pitch_range") || request.contains("note_indices")) {
        auto moved = pitchEdit(request, before, target, begin, finish, wanted);
        if (!moved) return moved.error();
        wanted = std::move(moved).take();
    }
    std::stable_sort(wanted.begin(), wanted.end());
    JsonArray locked;
    for (const auto& row : events(before.tracks.at(target))) {
        if (!crosses(row, begin, finish)) continue;
        if (!preserve)
            return R::fail("chart.write.straddle", crossingMessage(original->song.lanes[target].info, row, section, doc.sections.size(), begin, finish));
        locked.push_back(noteJson(row, 0));
    }
    if (preserve && Json(locked).dump() != request["locked_notes"].dump())
        return R::fail("chart.write.locked", "Locked events differ from the source");
    std::string line = "TAKE " + lane + (preserve ? " preserve" : "");
    std::array<int, 128> release{};
    for (const auto& row : wanted) {
        auto& previous = release.at(static_cast<std::size_t>(row[2]));
        if (row[0] < previous)
            return R::fail("chart.write.overlap", lane + " pitch " + std::to_string(row[2]) +
                           " at absolute tick " + std::to_string(begin + row[0]) +
                           " precedes its previous release at " + std::to_string(begin + previous) +
                           " by " + std::to_string(previous - row[0]) + " ticks");
        previous = row[0] + row[1];
        for (int v : row) line += " " + std::to_string(v);
    }

    // Edit only one line, retaining the actual line endings and comments elsewhere.
    auto old = sec.takes.find(lane);
    const int anchor = old == sec.takes.end() ? sec.line : old->second.line;
    std::size_t pos = 0;
    for (int i = 1; i < anchor; ++i) {
        const auto next = base.find('\n', pos);
        if (next == std::string::npos) return R::fail("chart.write.lines", "Use LF or CRLF line endings");
        pos = next + 1;
    }
    const auto next = base.find('\n', pos);
    if (next == std::string::npos) return R::fail("chart.write.lines", "Cannot locate a complete section line");
    const bool crlf = next > pos && base[next - 1] == '\r';
    std::string text = base;
    if (old == sec.takes.end()) text.insert(next + 1, line + (crlf ? "\r\n" : "\n"));
    else {
        const auto raw = base.substr(pos, next - pos - (crlf ? 1u : 0u));
        const auto indent = raw.find_first_not_of(" \t");
        if (indent == std::string::npos || !raw.substr(indent).starts_with("TAKE "))
            return R::fail("chart.write.lines", "Cannot identify the original TAKE");
        text.replace(pos + indent, py::cutComment(raw).size() - indent, line);
    }
    if (text.size() > 262144) return R::fail("chart.write.size", "Candidate exceeds the chart reader limit");
    const auto built = compileChart(text, *dialect);
    if (!built) return built.error();
    const auto check = checkChart(text, *dialect);
    if (!check.accepted) return R::fail("chart.write.check", firstErrorText(check));
    const auto& a = original.value().song;
    const auto& b = built.value().song;
    const auto after = toComposition(b, built.value().doc);
    if (before.tracks.size() != after.tracks.size() || target >= after.tracks.size() || a.now != b.now)
        return R::fail("chart.write.layout", "Timeline or lane count changed");
    std::size_t replaced = 0;
    JsonArray removed, added;
    for (std::size_t i = 0; i < before.tracks.size(); ++i) {
        if (before.tracks[i].name != after.tracks[i].name || a.lanes[i].events != b.lanes[i].events)
            return R::fail("chart.write.routing", "Lane names or controls changed");
        auto expected = events(before.tracks[i]);
        if (i == target) {
            const auto editable = [&](const Row& r) { return r[0] >= begin && r[0] + r[1] <= finish; };
            Rows prior;
            for (auto row : expected) {
                if (!editable(row)) continue;
                row[0] -= begin;
                prior.push_back(row);
            }
            const auto difference = [](const Rows& left, const Rows& right, JsonArray& result) {
                Rows delta;
                std::set_difference(left.begin(), left.end(), right.begin(), right.end(), std::back_inserter(delta));
                for (const auto& row : delta) result.push_back(noteJson(row, 0));
            };
            difference(prior, wanted, removed);
            difference(wanted, prior, added);
            replaced = std::erase_if(expected, editable);
            for (auto row : wanted) {
                row[0] += begin;
                expected.push_back(row);
            }
            std::stable_sort(expected.begin(), expected.end());
        }
        if (expected != events(after.tracks[i]))
            return R::fail("chart.write.readback", "Expansion changed supplied events or affected another section");
    }
    const auto rendered = midi::readSmf(built->smf);
    if (!rendered || rendered->tracks.size() != b.lanes.size() + 1 || rendered->division != 480)
        return R::fail("chart.write.midi", "MIDI readback lost the conductor or a lane");
    if (revision && !original->smf.empty()) {
        if (preserve && removed.empty() && added.empty() && original->smf != built->smf)
            return R::fail("chart.write.identity", "Unchanged notes must reproduce identical MIDI");
        const auto prior = midi::readSmf(original->smf);
        if (!prior) return R::fail("chart.write.midi", "Cannot read original MIDI");
        const auto mismatch = routingMismatch(prior.value(), rendered.value(), a, target, begin, begin + length);
        if (!mismatch.empty()) return R::fail("chart.write.midi", mismatch);
    }
    return Json(JsonObject{{"source",text},{"source_sha256",sha256Hex(text)},{"base_sha256",revision ? sha256Hex(base) : ""},
                           {"removed",std::move(removed)},{"added",std::move(added)},
                           {"track",b.lanes[target].info.trackName},{"midi_tracks",static_cast<int>(rendered->tracks.size())},
                           {"lane",lane},{"section",static_cast<int>(section + 1)},{"begin_tick",begin},{"end_tick",begin+length},
                           {"replaced",static_cast<int>(replaced)},{"note_count",static_cast<int>(wanted.size())},
                           {"line",anchor + (old == sec.takes.end() ? 1 : 0)}});
}
}  // namespace mg::chart
