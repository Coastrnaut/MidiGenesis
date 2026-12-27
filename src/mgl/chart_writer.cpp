// Resolve existing-event edits against immutable chart text, then validate the replacement TAKE.
#include "midigenesis/generators/catalog_metadata.h"
#include "midigenesis/generators/inplace_repitch.h"
#include "midigenesis/generators/performance_edit.h"
#include "../generators/performance_curves.h"
#include "midigenesis/mgl/chart_writer.h"
#include "midigenesis/mgl/edit_trace.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <iterator>
#include <limits>
#include <map>
#include <optional>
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

// MG-3683 amendment 001: the opt-in legacy reader (legacy_reader: true). It reads a chart as chart analyze does (the
// builder's reading and expansion, refusing only a fatal reading or a missing END OF SONG) instead of requiring a chart
// the checker accepts, so the archived industrial charts of the 400 can be extracted, written and replaced. A write may
// add no checker error the base did not already have. Every result names the mode. Without the field nothing changes.
Status legacyField(const Json& request, const char* code) {
    if (request.contains("legacy_reader") && (!request["legacy_reader"].isBool() || !request["legacy_reader"].asBool()))
        return Status::fail(code, "legacy_reader must be true; leave it out for the strict reader");
    return okStatus();
}
std::multiset<std::pair<std::string, std::string>> checkerErrors(std::string_view text, Dialect dialect) {
    std::multiset<std::pair<std::string, std::string>> out;
    for (const auto& d : checkChart(text, dialect).findings)
        if (d.severity == Severity::Error) out.emplace(d.code, d.excerpt);
    return out;
}
Json legacyRecord(std::size_t tolerated) {
    return JsonObject{{"mode", "legacy"}, {"amendment", "MG-3683/001"}, {"tolerated_errors", static_cast<std::int64_t>(tolerated)}};
}
// MG-4253: drum rows filled with rests are named in the result, as `warnings`; a chart without such a row gives the result
// it always gave.
void nameFilledRows(Json& result, const ChartDocument& doc) {
    const auto rows = filledRowWarnings(doc);
    if (rows.empty()) return;
    Json list = Json::array();
    for (const auto& row : rows) list.push(Json(row));
    result["warnings"] = std::move(list);
}
// The candidate's checker errors (code and line text) must all be errors of the base: the legacy reader tolerates the
// archive's own errors, never a new one.
Status noNewErrors(std::string_view base, std::string_view candidate, Dialect dialect, const char* code) {
    auto had = checkerErrors(base, dialect);
    for (const auto& e : checkerErrors(candidate, dialect)) {
        const auto it = had.find(e);
        if (it == had.end()) return Status::fail(code, "the edit adds a checker error (" + e.first + ": " + e.second + ")");
        had.erase(it);
    }
    return okStatus();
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

// MG-3692: a `generated` declaration of chart-write or chart-replace: which catalogue strategy produced which of the
// request's notes (1-based positions). Checked against the built-in catalogue, never regenerated.
struct Declared {
    std::string strategy;
    int version = 1;
    std::vector<int> notes;  // 1-based positions, in the order given
};

const std::string& catalogueDigest() {
    static const std::string digest = gen::catalogueSha256(gen::GeneratorRegistry::builtin());
    return digest;
}

Result<std::vector<Declared>> readGenerated(const Json& list, std::size_t count, const std::string& code) {
    using RD = Result<std::vector<Declared>>;
    static const std::set<std::string> reserved{"write", "replace", "changes", "policy", "input_policy"};
    if (!list.isArray() || list.size() == 0 || list.size() > 64)
        return RD::fail(code, "generated is a list of 1 to 64 {strategy, notes} entries");
    const auto& reg = gen::GeneratorRegistry::builtin();
    std::vector<Declared> out;
    std::set<int> used;
    for (const auto& e : list.asArray()) {
        if (!e.isObject() || e.size() != 2 || !e["strategy"].isString() || !e["notes"].isArray())
            return RD::fail(code, "each generated entry is {strategy, notes}");
        const std::string id = e["strategy"].asString();
        if (reserved.count(id) || !reg.contains(id))
            return RD::fail(code, id + " is not a catalogue strategy");
        if (!reg.enabled(id)) return RD::fail(code, id + " is disabled in this build");
        if (e["notes"].size() == 0) return RD::fail(code, id + ": notes lists one or more note positions");
        Declared d;
        d.strategy = id;
        d.version = reg.info(id).value().version;
        for (const auto& n : e["notes"].asArray()) {
            if (!n.isInt() || n.asInt() < 1 || n.asInt() > static_cast<std::int64_t>(count))
                return RD::fail(code, id + ": note position " + n.dump() + " is outside 1.." + std::to_string(count));
            if (!used.insert(static_cast<int>(n.asInt())).second)
                return RD::fail(code, "note position " + n.dump() + " is declared twice");
            d.notes.push_back(static_cast<int>(n.asInt()));
        }
        out.push_back(std::move(d));
    }
    return out;
}

Json generatorObject(const Declared& d) {
    return JsonObject{{"strategy", d.strategy}, {"strategy_version", d.version}, {"catalogue_sha256", catalogueDigest()},
                      {"basis", "declared"}, {"declared_notes", static_cast<std::int64_t>(d.notes.size())}, {"traced_notes", 0}};
}

using gen::PolicyResult;
using gen::applyPolicy;
using gen::policyEditors;
}  // namespace

Result<int> resolveSection(const std::vector<std::string>& names, std::string_view selector) {
    const auto lower = [](std::string_view t) {
        std::string out(t);
        for (auto& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return out;
    };
    const auto kindOf = [&](const std::string& name) {
        std::string k;
        for (char c : name) {
            if (c == ' ' || std::isdigit(static_cast<unsigned char>(c))) break;
            k += c;
        }
        return lower(k);
    };
    std::string list;
    for (std::size_t i = 0; i < names.size(); ++i) list += (i ? ", " : "") + std::to_string(i + 1) + " " + names[i];
    const auto refuse = [&](const std::string& why) {
        return Result<int>::fail("chart.extract.section", "section selector " + std::string(selector) + ": " + why +
                                                              "; the chart's sections: " + list);
    };
    std::string text = lower(selector);
    std::string kind = text, index;
    if (const auto open = text.find('['); open != std::string::npos) {
        if (text.back() != ']' || open == 0 || open + 2 > text.size() - 1)
            return refuse("use NAME, KIND[N] or KIND[last]");
        kind = text.substr(0, open);
        index = text.substr(open + 1, text.size() - open - 2);
    }
    if (index.empty()) {
        std::vector<int> exact, kinds;
        for (std::size_t i = 0; i < names.size(); ++i) {
            if (lower(names[i]) == text) exact.push_back(static_cast<int>(i + 1));
            if (kindOf(names[i]) == text) kinds.push_back(static_cast<int>(i + 1));
        }
        if (exact.size() == 1) return exact.front();
        if (kinds.size() == 1) return kinds.front();
        if (kinds.size() > 1)
            return refuse(std::to_string(kinds.size()) + " sections are of this kind; use " + kind + "[last] or " + kind +
                          "[N] with N from 1 to " + std::to_string(kinds.size()));
        return refuse("no section has this name or kind");
    }
    std::vector<int> matches;
    for (std::size_t i = 0; i < names.size(); ++i)
        if (kindOf(names[i]) == kind) matches.push_back(static_cast<int>(i + 1));
    if (index == "last") {
        if (matches.empty()) return refuse("no section is of kind " + kind);
        return matches.back();
    }
    if (index.size() > 6 || !std::all_of(index.begin(), index.end(), [](char c) { return std::isdigit(static_cast<unsigned char>(c)); }))
        return refuse("the index must be a whole number from 1 or last");
    const int n = std::stoi(index);
    if (n < 1) return refuse("the index counts from 1");
    if (matches.empty()) return refuse("no section is of kind " + kind);
    if (n > static_cast<int>(matches.size()))
        return refuse("the chart has " + std::to_string(matches.size()) + " sections of kind " + kind);
    return matches[static_cast<std::size_t>(n - 1)];
}

Result<Json> extractChart(const Json& input) {
    const auto dialect = dialectFromName(input["dialect"].asString());
    const auto source = input["source"].asString();
    // MG-3765: section_selector (NAME, KIND[N], KIND[last]) instead of the number; exactly one of the two.
    const bool bySelector = input.contains("section_selector");
    if (bySelector && (input.contains("section") || !input["section_selector"].isString() ||
                       input["section_selector"].asString().empty() || input["section_selector"].asString().size() > 64))
        return R::fail("chart.extract.request", "Supply either section (a 1-based number) or section_selector (NAME, KIND[N] or KIND[last])");
    if (!dialect || source.empty() || source.size() > 262144 || (!bySelector && !bounded(input["section"], 1, 262144)))
        return R::fail("chart.extract.request", "Supply source, dialect and a 1-based section");
    const auto digest = sha256Hex(source);
    if (input.contains("source_sha256") && input["source_sha256"].asString() != digest)
        return R::fail("chart.extract.stale", "The source digest differs");
    const auto& info = dialectInfo(*dialect);
    if (input.contains("lane") == input.contains("track"))
        return R::fail("chart.extract.lane", "Choose one lane code or one exact track name");
    if (auto st = legacyField(input, "chart.extract.legacy_reader"); !st) return st.error();
    const bool legacy = input.contains("legacy_reader");
    const auto built = compileChart(source, *dialect);
    if (!built) return built.error();
    const auto& doc = built->doc;
    Json number = input["section"];
    if (bySelector) {
        std::vector<std::string> names;
        for (const auto& sec : doc.sections) names.push_back(sec.name);
        const auto resolved = resolveSection(names, input["section_selector"].asString());
        if (!resolved) return resolved.error();
        number = Json(static_cast<std::int64_t>(resolved.value()));
    }
    const auto si = static_cast<std::size_t>(number.asInt() - 1);
    if (si >= doc.sections.size() || !doc.finished ||
        (legacy ? !doc.fatal.empty() : !checkChart(source, *dialect).accepted))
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
    Json req = JsonObject{{"source_sha256",digest},{"section",number},{"dialect",input["dialect"]},
                          {"lane",lane.code},{"notes",std::move(notes)}};
    if (preserve) {
        req["boundary_policy"] = "preserve";
        req["locked_notes"] = std::move(locked);
    }
    req["scope_sha256"] = scopeHash(req);
    Json extracted = JsonObject{{"request",std::move(req)},{"context",std::move(context)},{"section_name",sec.name},{"track",lane.trackName},
                           {"track_id",static_cast<std::int64_t>(score.tracks[target].id)},
                           {"ppq",480},{"begin_tick",begin},{"end_tick",end},{"has_take",sec.takes.count(lane.code) != 0}};
    if (legacy) extracted["reader"] = legacyRecord(checkerErrors(source, *dialect).size());
    nameFilledRows(extracted, doc);
    return extracted;
}

// The lane's complete wire order for one retry (MG-3620 / F13), and the 0-based section whose TAKE carries the lane's
// order clause when it is another section's line (npos: this section's line).
struct OrderRetry {
    std::vector<int> order;
    std::size_t section = std::string::npos;
    bool keepParent = false;  // MG-4141: an edit that changes no note returns the parent's text (writeChartEdit)
};
static Result<Json> writeChartImpl(const Json& request,const OrderRetry& retry);
static Result<Json> morphChartImpl(const Json& request, bool keepParent) {
    if (request.contains("catalog")) {
        if (!request["catalog"].asBool() || request.size() != 1)
            return R::fail("chart.morph.catalog", "Use catalog=true alone");
        const auto& registry = gen::GeneratorRegistry::builtin();
        JsonArray rows;
        for (const auto& s : registry.list(true)) {
            JsonArray roles;
            for (const auto role : s.roles) roles.emplace_back(roleName(role));
            const auto* editor = gen::editorFor(s.id);
            JsonArray params;  // MG-3645: the contract morph.params is checked against
            for (const auto& p : s.params)
                params.emplace_back(JsonObject{{"name",p.name},{"min",p.min},{"max",p.max},{"default",p.def},{"integer",p.integer}});
            rows.emplace_back(JsonObject{{"id",s.id},{"params",std::move(params)},{"name",s.name},{"description",s.description},
                                         {"category",s.category},{"roles",std::move(roles)},
                                         {"enabled",registry.enabled(s.id)},{"accepts_shape_notes",editor != nullptr},
                                         {"edit_fields",editor ? editor->fields : ""},{"edit_effect",editor ? editor->effect : ""},
                                         {"edit_constraint",editor ? editor->constraint : ""}});
        }
        return Json(JsonObject{{"catalog",std::move(rows)},{"policy_editors",policyEditors()}});
    }
    const auto& morph = request["morph"];
    if (morph.isObject() && morph["policy"].contains("join_touching") &&
        (morph.contains("strategy") || morph.contains("changes")))
        return R::fail("chart.morph.policy","Use join_touching as a standalone policy");
    const bool native = morph.isObject() && morph.contains("input_policy");
    // MG-3645: input_policy alone (no strategy, or strength 0) is the policy-only mode.
    if (native && (morph.contains("changes") || morph.contains("policy")))
        return R::fail("chart.morph.input_policy",
                       "--input-policy (input_policy) takes a strategy or nothing (policy only), without manual changes or an "
                       "output policy. Use --policy (policy) for standalone rules or manual changes.");
    // Music P7: params name a strategy's parameters, so params without a strategy have their own refusal.
    if (morph.isObject() && morph.contains("params") && !morph.contains("strategy"))
        return R::fail("chart.morph.params_strategy", "params require a strategy");
    if (!morph.isObject() || (!morph.contains("strategy") && !morph.contains("changes") && !morph.contains("policy") && !native))
        return R::fail("chart.morph.request", "Specify an existing-part strategy or explicit note changes");
    for (const auto& entry : morph.asObject())
        if (entry.first != "strategy" && entry.first != "seed" && entry.first != "indices" && entry.first != "changes" &&
            entry.first != "input_policy" && entry.first != "strength" && entry.first != "policy" && entry.first != "grid_tolerance_ticks" &&
            entry.first != "params")
            return R::fail("chart.morph.request", "Unknown morph field");
    Json query = JsonObject{{"source",request["source"]},{"dialect",request["dialect"]},{"lane",request["lane"]},
                            {"section",request["section"]},{"source_sha256",request["source_sha256"]}};
    if (request.contains("boundary_policy")) query["boundary_policy"] = request["boundary_policy"];
    auto extracted = extractChart(query);
    if (!extracted) return extracted.error();
    double strength=1.0;
    if (morph.contains("strength")) {
        strength=morph["strength"].asDouble();
        if (!native || !morph["strength"].isNumber() || !(strength>=0 && strength<=1))
            return R::fail("chart.morph.strength","Strength in [0,1] requires an input policy (0 = policy only)");
    }
    const bool policyOnly = native && (!morph.contains("strategy") || strength == 0);
    gen::InputEdits prepared;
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
    Json repitchTrims = Json::array();  // MG-3645
    Json repitchReverted = Json::array();  // MG-3645: re-pitches undone because they would overlap a locked note
    // MG-3645: why a morph left the part unchanged (reported as no_op instead of silently returning the parent).
    std::string noopCode = "op_output_equals_input", noopDetail;
    const bool repitch = morph.contains("strategy") && gen::repitchEditor(morph["strategy"].asString());
    JsonArray strategyAdded;      // MG-3644: generator output notes without a source identity
    std::set<int> strategyRemoved;  // MG-3644: source notes the generator did not return
    if (morph.contains("strategy") && !policyOnly) {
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
        // MG-3645 (Codex R7-13): op parameters, validated against the catalogue contract (name, range, integer).
        if (morph.contains("params")) {
            if (!morph["params"].isObject())
                return R::fail("chart.morph.params", "Use an object of op parameter names and numbers");
            const auto info = gen::GeneratorRegistry::builtin().info(id);
            if (!info) return info.error();
            // The shared validator (params.unknown, params.number, params.range, params.integer), as catalog --control.
            for (const auto& [name, value] : morph["params"].asObject()) {
                const double v = value.isNumber() ? value.asDouble() : std::numeric_limits<double>::quiet_NaN();
                if (auto st = gen::checkStrategyParam(info.value(), name, v); !st) return st.error();
                input.params[name] = v;
            }
        }
        input.ctx.timeMap = score.timeMap;
        input.ctx.key = score.key;
        if (repitch) input.ctx.chords = score.chords;  // MG-3645: the op's guide follows the chart's harmony
        input.startBar = score.timeMap.tickToBar(begin).bar;
        input.bars = built->doc.sections.at(static_cast<std::size_t>(request["section"].asInt() - 1)).bars;
        std::vector<Note> given;
        for (const auto& n : notes)
            given.push_back({static_cast<StableId>(given.size() + 1), begin + n["start"].asInt(), n["duration"].asInt(),
                             static_cast<int>(n["pitch"].asInt()), static_cast<int>(n["velocity"].asInt())});
        // MG-3645: unselected notes stay fixed, so the re-pitch resolves overlaps around them.
        if (repitch && !selected.empty())
            for (auto& n : given) n.locked = !selected.contains(static_cast<int>(n.id));
        RandomStream rng(static_cast<std::uint64_t>(morph["seed"].asInt()));
        const bool percussion = gen::percussionEditor(id);
        if (percussion && extracted.value()["context"]["channel"].asInt() != 9)
            return R::fail("chart.morph.role","This editor requires an existing percussion lane");
        if ((id.starts_with("arp_") || id.starts_with("bass_") || id.starts_with("comp_")) && extracted.value()["context"]["channel"].asInt() == 9)
            return R::fail("chart.morph.role","This articulation requires a pitched lane");
        // A figure uses only the requested events. Other controls need lane context.
        const bool subset = !selected.empty() && !repitch && (gen::curveEditor(id) || id.starts_with("motif_") || id == "ax_rhythmic_mask");
        std::vector<Note> figure;
        if (subset)
            for (int index : selected) figure.push_back(given.at(static_cast<std::size_t>(index - 1)));
        if (native) {
            prepared.rules=morph["input_policy"];
            prepared.selection=selected;
            prepared.declaredKey=score.keyDeclared;
            prepared.percussion=extracted.value()["context"]["channel"].asInt()==9;
        }
        auto shaped=gen::editPerformance(gen::GeneratorRegistry::builtin(),id,subset ? figure : given,input,rng,
                                                                native ? &prepared : nullptr);
        if (!shaped) return shaped.error();
        {
            bool edited = shaped.value().size() != (subset ? figure.size() : given.size());
            for (const auto& n : shaped.value()) {
                if (n.id < 1 || n.id > given.size()) { edited = true; continue; }  // MG-3644: an added note
                const auto& o = given.at(static_cast<std::size_t>(n.id - 1));
                edited = edited || n.start != o.start || n.duration != o.duration || n.pitch != o.pitch || n.velocity != o.velocity;
            }
            if (given.empty()) {
                noopCode = "no_matching_notes";
                noopDetail = "the lane has no notes in this section";
            } else if (!edited) {
                noopCode = repitch ? "already_at_target" : "no_matching_notes_or_already_at_target";
                noopDetail = repitch ? "the op's guide pitches equal the current pitches"
                                     : "the op matched no note it edits (pattern positions, pitch bands, gates) or every value is already at its target";
            } else {
                noopCode = "parameter_at_identity";
                noopDetail = "the op's edits round to no change at this strength";
            }
        }
        if (repitch) {
            // A re-pitched note that would overlap a locked note outside the section on its pitch keeps its original
            // pitch and duration; every remaining duration change is a reported overlap trim.
            auto& out = shaped.value();
            for (auto& n : out) {
                if (n.id < 1 || n.id > given.size()) continue;  // MG-3644: an added note has no source
                const auto& before = given.at(static_cast<std::size_t>(n.id - 1));
                if (request["locked_notes"].isArray())
                for (const auto& l : request["locked_notes"].asArray())
                    if (n.pitch != before.pitch && l["pitch"].asInt() == n.pitch && l["start"].asInt() < n.end() &&
                        n.start < l["start"].asInt() + l["duration"].asInt()) {
                        repitchReverted.push(JsonObject{{"index", static_cast<std::int64_t>(n.id)}, {"from", before.pitch},
                                                        {"to", n.pitch}, {"reason", "locked_overlap"}});
                        n.pitch = before.pitch;
                        n.duration = before.duration;
                    }
                if (n.duration != before.duration)
                    repitchTrims.push(JsonObject{{"index", static_cast<std::int64_t>(n.id)}, {"duration_before", before.duration},
                                                 {"duration_after", n.duration}});
            }
        }
        // A deleted attack must not cause later notes to inherit its index. MG-3644 (owner decision 171): a generator
        // may add and remove notes. An output note without a free source identity is an added note; an input note the
        // strategy did not return is an omission with reason "strategy". Both are reported, never refused.
        std::set<int> accounted;
        for (const auto& item:prepared.omissions) accounted.insert(static_cast<int>(item["index"].asInt()));
        for (const auto& n:shaped.value()) {
            if (n.id<1 || n.id>notes.size() || !accounted.insert(static_cast<int>(n.id)).second) {
                strategyAdded.push_back(JsonObject{{"start",n.start-begin},{"duration",n.duration},{"pitch",n.pitch},{"velocity",n.velocity}});
                continue;
            }
            if (!selected.empty() && !selected.contains(static_cast<int>(n.id))) continue;
            auto& note=notes.at(static_cast<std::size_t>(n.id-1));
            note["pitch"]=n.pitch;
            // Scale performance changes only. A requested shift or removal is indivisible.
            const auto blend=[&](const char* field,Tick target)->Tick {
                const auto v=note[field].asInt();
                return static_cast<Tick>(std::nearbyint(v+(target-v)*strength));
            };
            note["start"]=blend("start",n.start-begin);
            note["duration"]=repitch ? n.duration : blend("duration",n.duration);  // MG-3645: trims are exact
            note["velocity"]=blend("velocity",n.velocity);
        }
        if (subset)
            for (int index : selected) {
                if (!accounted.contains(index)) strategyRemoved.insert(index);
            }
        else
            for (int index = 1; index <= size; ++index)
                if (!accounted.contains(index)) strategyRemoved.insert(index);
    } else if (!policyOnly && (morph.contains("seed") || (morph.contains("indices") && !morph.contains("policy")) || morph.contains("grid_tolerance_ticks") || morph.contains("params"))) {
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
    for (const auto& item:prepared.omissions) {
        const int index=static_cast<int>(item["index"].asInt());
        policy.removed.emplace(index,item["reason"].asString());
        notes.at(index-1)=item["matched"];
    }
    if (policyOnly) {
        // MG-3645 policy-only mode: the input policy on the selected notes (all when no indices), nothing else.
        std::set<int> chosen = selected;
        if (chosen.empty())
            for (int i = 1; i <= size; ++i) chosen.insert(i);
        const int length=static_cast<int>(extracted.value()["end_tick"].asInt()-extracted.value()["begin_tick"].asInt());
        auto applied=applyPolicy(morph["input_policy"],extracted.value()["context"],length,chosen,notes);
        if (!applied) return applied.error();
        policy=std::move(applied).take();
        prepared.rules=morph["input_policy"];
        prepared.targetCount=policy.targetCount;
        noopCode="no_matching_notes";
        noopDetail="the input policy matched no note";
    }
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
    for (int index : strategyRemoved) policy.removed.emplace(index, "strategy");  // MG-3644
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
    // MG-3649: what each input note became (by input index), before the removals are erased.
    std::vector<std::optional<std::array<int, 4>>> afterOf(notes.size());
    for (std::size_t i = 0; i < notes.size(); ++i)
        if (!policy.removed.contains(static_cast<int>(i + 1)))
            afterOf[i] = std::array<int, 4>{static_cast<int>(notes[i]["start"].asInt()), static_cast<int>(notes[i]["duration"].asInt()),
                                            static_cast<int>(notes[i]["pitch"].asInt()), static_cast<int>(notes[i]["velocity"].asInt())};
    for (auto it=policy.removed.rbegin();it!=policy.removed.rend();++it)
        notes.erase(notes.begin()+(it->first-1));
    for (auto& added : strategyAdded) notes.push_back(std::move(added));
    auto result=writeChartImpl(proposal, OrderRetry{{}, std::string::npos, keepParent});  // MG-4141: the edit path keeps the parent on a no-op
    if (!result) return result.error();
    if (!strategyRemoved.empty() || !strategyAdded.empty()) {
        result.value()["omissions"]=omissions;
        result.value()["strategy_added"]=static_cast<std::int64_t>(strategyAdded.size());
    }
    if (morph.contains("policy")) {
        result.value()["omissions"]=omissions;
        result.value()["policy"]=morph["policy"];
        result.value()["policy_target_count"]=policy.targetCount;
    }
    if (native) {
        result.value()["input_policy"]=prepared.rules;
        result.value()["policy_target_count"]=prepared.targetCount;
        result.value()["omissions"]=omissions;
    }
    if (changed.empty() && omissions.size() == 0 && strategyAdded.empty()) {
        std::string op = policyOnly ? "input_policy" : morph.contains("strategy") ? morph["strategy"].asString() : morph.contains("policy") ? "policy" : "changes";
        if (!morph.contains("strategy") && !policyOnly) {
            noopCode = morph.contains("changes") ? "already_at_target" : "no_matching_notes";
            noopDetail = morph.contains("changes") ? "every explicit change equals the current value" : "the policy matched no note";
        }
        result.value()["no_op"] = JsonObject{{"op", op}, {"code", noopCode}, {"reason", noopDetail},
                                             {"message", "no_op: " + op + " " + noopCode}};
    }
    {  // MG-3649: the directive-to-occurrence trace of this morph
        TraceRequest t;
        t.dialect = *dialectFromName(request["dialect"].asString());
        t.lane = request["lane"].asString();
        t.section = static_cast<int>(request["section"].asInt());
        t.before = request["source"].asString();
        t.after = result.value()["source"].asString();
        t.scopeSha256 = request["scope_sha256"].asString();
        t.indexed = true;
        t.afterOf = afterOf;
        Json dirs = Json::array();
        auto dir = [&](const std::string& op, int requestIndex) {
            dirs.push(JsonObject{{"op", op}, {"request_index", requestIndex}});
            return static_cast<int>(dirs.size() - 1);
        };
        if (morph.contains("strategy")) {
            const std::string id = morph["strategy"].asString();
            const int d = dir(id, 0);
            // MG-3692: the catalogue strategy this morph ran, with its version and the catalogue digest.
            if (auto info = gen::GeneratorRegistry::builtin().info(id))
                dirs.mutArray()[static_cast<std::size_t>(d)]["generator"] =
                    JsonObject{{"strategy", id}, {"strategy_version", info.value().version}, {"catalogue_sha256", catalogueDigest()},
                               {"basis", "ran"}};
        }
        if (policyOnly) dir("input_policy", 0);
        if (morph.contains("changes")) {
            int k = 0;
            for (const auto& change : morph["changes"].asArray()) t.directiveOf[static_cast<int>(change["index"].asInt())] = dir("changes", k++);
        }
        if (morph.contains("policy")) {
            const int d = dir("policy", 0);
            if (dirs.size() == 1)
                for (int i = 1; i <= size; ++i) t.directiveOf[i] = d;
        }
        if (dirs.size() == 0) dir("changes", 0);
        t.directives = dirs;
        for (const auto& [idx, reason] : policy.removed) t.removedReason[idx] = reason;
        if (repitch) {
            for (const auto& r : repitchReverted.asArray()) t.reverted[static_cast<int>(r["index"].asInt())] = r;
            for (const auto& r : repitchTrims.asArray()) t.trimmed[static_cast<int>(r["index"].asInt())] = r;
        }
        auto trace = editTrace(t);
        if (!trace) return trace.error();
        result.value()["edit_trace"] = std::move(trace).take();
    }
    result.value()["event_changes"] = std::move(changed);
    if (repitch) {
        result.value()["repitch_trims"] = std::move(repitchTrims);
        result.value()["repitch_reverted"] = std::move(repitchReverted);
    }
    return result;
}

// MG-3619 (F12): a protection record binds a write to its parent, section, lane, spans, original notes and protected
// events. Parsed and checked before any output; the post-build checks run on the removed and added lists.
struct Protection {
    std::string parent, lane, branch, sha;
    int section = 0;
    std::vector<std::pair<int, int>> spans;
    std::vector<std::pair<int, Row>> indices;
    std::vector<std::pair<std::string, Row>> held;
};
bool rowOf(const Json& n, Row& out) {
    if (!n.isObject() || !n["start"].isInt() || !n["duration"].isInt() || !n["pitch"].isInt() || !n["velocity"].isInt()) return false;
    for (const auto& [k, v] : n.asObject()) {
        (void)v;
        if (k != "start" && k != "duration" && k != "pitch" && k != "velocity" && k != "end") return false;
    }
    out = {static_cast<int>(n["start"].asInt()), static_cast<int>(n["duration"].asInt()), static_cast<int>(n["pitch"].asInt()),
           static_cast<int>(n["velocity"].asInt())};
    return true;
}
std::string rowText(const std::string& lane, const Row& r) {
    return lane + " note " + std::to_string(r[2]) + " at section tick " + std::to_string(r[0]) + " (duration " + std::to_string(r[1]) +
           ", velocity " + std::to_string(r[3]) + ")";
}
Result<Protection> parseProtection(const Json& j) {
    using P = Result<Protection>;
    auto bad = [](const std::string& m) { return P::fail("chart.write.protection", m); };
    if (!j.isObject()) return bad("protection must be an object");
    static const std::set<std::string> keys{"parent_sha256", "section", "lane", "spans", "indices", "protected", "branch", "sha256"};
    for (const auto& [k, v] : j.asObject()) {
        (void)v;
        if (!keys.count(k)) return bad("Unexpected protection field: " + k);
    }
    Protection p;
    if (!j["parent_sha256"].isString() || !j["lane"].isString() || !j["section"].isInt() || !j["sha256"].isString() || !j["spans"].isArray() ||
        j["spans"].size() == 0)
        return bad("protection needs parent_sha256, section, lane, spans (at least one) and sha256");
    p.parent = j["parent_sha256"].asString();
    p.lane = j["lane"].asString();
    p.section = static_cast<int>(j["section"].asInt());
    p.sha = j["sha256"].asString();
    if (j.contains("branch")) {
        if (!j["branch"].isString()) return bad("branch must be text");
        p.branch = j["branch"].asString();
    }
    for (const auto& s : j["spans"].asArray()) {
        if (!s.isObject() || !s["start"].isInt() || !s["end"].isInt() || s.size() != 2 || s["end"].asInt() <= s["start"].asInt() ||
            s["start"].asInt() < 0)
            return bad("each span is {start, end} with 0 <= start < end");
        p.spans.push_back({static_cast<int>(s["start"].asInt()), static_cast<int>(s["end"].asInt())});
    }
    if (j.contains("indices")) {
        if (!j["indices"].isArray()) return bad("indices must be a list");
        for (const auto& x : j["indices"].asArray()) {
            Row r{};
            if (!x.isObject() || !x["index"].isInt() || x["index"].asInt() < 1 || !rowOf(x["note"], r) || x.size() != 2)
                return bad("each index is {index (from 1), note}");
            p.indices.push_back({static_cast<int>(x["index"].asInt()), r});
        }
    }
    if (j.contains("protected")) {
        if (!j["protected"].isArray()) return bad("protected must be a list");
        for (const auto& x : j["protected"].asArray()) {
            Row r{};
            if (!x.isObject() || !x["lane"].isString() || !rowOf(x["note"], r) || x.size() != 2)
                return bad("each protected event is {lane, note}");
            p.held.push_back({x["lane"].asString(), r});
        }
    }
    return p;
}
std::string protectionHash(const Json& j) {
    Json body = j;
    body.mutObject().erase("sha256");
    return sha256Hex(body.dump());
}

// Rewrite the order clause on one TAKE line (1-based line number) of a chart text; the rest of the line, its comment
// and its line ending stay. std::nullopt when the line is not an ordered TAKE.
static std::optional<std::string> withOrderClause(const std::string& text, int lineNo, const std::vector<int>& order) {
    std::size_t pos = 0;
    for (int i = 1; i < lineNo; ++i) {
        const auto next = text.find('\n', pos);
        if (next == std::string::npos) return std::nullopt;
        pos = next + 1;
    }
    const auto next = text.find('\n', pos);
    if (next == std::string::npos) return std::nullopt;
    const bool crlf = next > pos && text[next - 1] == '\r';
    const auto raw = text.substr(pos, next - pos - (crlf ? 1u : 0u));
    const auto body = py::cutComment(raw);
    const auto indent = body.find_first_not_of(" \t");
    if (indent == std::string::npos) return std::nullopt;
    auto w = py::split(body.substr(indent));
    if (w.size() < 5 || w[0] != "TAKE" || w[2] != "preserve" || w[3] != "order") return std::nullopt;
    const auto count = static_cast<std::size_t>(py::toInt(w[4]));
    if (w.size() < 5 + count) return std::nullopt;
    std::string line = "TAKE " + w[1] + " preserve order " + std::to_string(order.size());
    for (int key : order) line += " " + std::to_string(key);
    for (std::size_t i = 5 + count; i < w.size(); ++i) line += " " + w[i];
    std::string out = text;
    out.replace(pos + indent, body.size() - indent, line);
    return out;
}

static Result<Json> writeChartImpl(const Json& request,const OrderRetry& retry) {
    const auto& retryOrder = retry.order;
    const auto dialect = dialectFromName(request["dialect"].asString());
    if (!dialect) return R::fail("chart.write.dialect", "Specify funk or industrial");
    const auto lane = request["lane"].asString();
    const int index = dialectInfo(*dialect).laneIndex(lane);
    if (index < 0) return R::fail("chart.write.lane", "Unknown lane in this dialect");
    const auto target = static_cast<std::size_t>(index);
    const bool revision = request.contains("source");
    const auto& notes = request["notes"];
    // MG-3673: an explicit empty take needs empty:true; an empty or missing list alone is still refused.
    const bool emptyTake = request.contains("empty");
    if (emptyTake) {
        if (!request["empty"].isBool() || !request["empty"].asBool())
            return R::fail("chart.write.empty", "empty must be true; leave it out for an ordinary write");
        if (request.contains("notes") && (!notes.isArray() || notes.size() != 0))
            return R::fail("chart.write.empty", "An empty take carries no notes");
        if (!revision || !request.contains("boundary_policy"))
            return R::fail("chart.write.empty", "An empty take needs an intact preserve extraction of a source");
        for (const auto* key : {"transpose","transpose_degrees","pitch_range","note_indices"})
            if (request.contains(key)) return R::fail("chart.write.empty", std::string("An empty take takes no ") + key);
    } else if (!notes.isArray() || notes.size() == 0 || notes.size() > 4096)
        return R::fail("chart.write.notes", "Supply 1 to 4096 note records");
    static const std::set<std::string> fields{"empty","dialect","lane","notes","source","source_sha256","scope_sha256","section","bars","tempo",
                                               "boundary_policy","locked_notes","transpose","transpose_degrees","pitch_range","note_indices",
                                               "protection","generated","legacy_reader"};
    if (auto st = legacyField(request, "chart.write.legacy_reader"); !st) return st.error();
    const bool legacy = request.contains("legacy_reader");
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
    std::vector<Declared> declared;  // MG-3692
    if (request.contains("generated")) {
        auto d = readGenerated(request["generated"], emptyTake ? 0 : notes.size(), "chart.write.generator");
        if (!d) return d.error();
        declared = std::move(d).take();
    }

    std::optional<Protection> guard;
    if (request.contains("protection")) {
        auto parsed = parseProtection(request["protection"]);
        if (!parsed) return parsed.error();
        guard = std::move(parsed).take();
        if (!revision) return R::fail("chart.write.protection", "A protection record needs a parent source");
        if (protectionHash(request["protection"]) != guard->sha)
            return R::fail("chart.write.protection_changed", "The protection record changed after it was hashed");
        if (guard->parent != request["source_sha256"].asString() || sha256Hex(request["source"].asString()) != guard->parent)
            return R::fail("chart.write.stale", "The parent bytes differ from the protected parent digest");
        if (guard->lane != request["lane"].asString() || !request["section"].isInt() || guard->section != request["section"].asInt())
            return R::fail("chart.write.scope", "The protection record names another section or lane");
        auto spans = guard->spans;
        std::sort(spans.begin(), spans.end());
        for (std::size_t i = 1; i < spans.size(); ++i)
            if (spans[i].first < spans[i - 1].second)
                return R::fail("chart.write.ambiguous", "Authorised spans [" + std::to_string(spans[i - 1].first) + ", " +
                                                            std::to_string(spans[i - 1].second) + ") and [" + std::to_string(spans[i].first) +
                                                            ", " + std::to_string(spans[i].second) + ") overlap");
        for (const auto& [l, r] : guard->held)
            if (l == guard->lane)
                for (const auto& [a, b] : guard->spans)
                    if (r[0] < b && r[0] + r[1] > a)
                        return R::fail("chart.write.ambiguous", "Protected " + rowText(l, r) + " lies inside an authorised span");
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
        (legacy ? !doc.fatal.empty()
                : std::any_of(doc.problems.begin(), doc.problems.end(), [](const auto& d) { return d.severity == Severity::Error; })))
        return R::fail("chart.write.base", "Check the source, section number and END OF SONG first");
    if (emptyTake && doc.version < 3)
        return R::fail("chart.write.version", "An empty take needs a CHART 3 (or later) source");
    const auto& sec = doc.sections[section];
    int begin = 0;
    for (std::size_t i = 0; i < section; ++i) begin += span(doc.sections[i]);
    const int length = span(sec);
    Rows wanted;
    static const std::set<std::string> noteFields{"start","duration","pitch","velocity","end","bar","tick_in_bar"};
    for (const auto& n : emptyTake ? JsonArray{} : notes.asArray()) {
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
    Rows priorRows;  // the target lane's original notes of this section, section-relative, in start order
    for (auto row : events(before.tracks.at(target)))
        if (row[0] >= begin && row[0] + row[1] <= finish) {
            row[0] -= begin;
            priorRows.push_back(row);
        }
    auto sectionRows = [&](const Composition& c, std::size_t lane) {
        Rows rows;
        for (auto row : events(c.tracks.at(lane)))
            if (row[0] >= begin && row[0] < finish) {
                row[0] -= begin;
                rows.push_back(row);
            }
        return rows;
    };
    std::vector<std::pair<std::size_t, Row>> heldRows;
    if (guard) {
        for (const auto& [k, r] : guard->indices)
            if (k > static_cast<int>(priorRows.size()) || priorRows[static_cast<std::size_t>(k - 1)] != r)
                return R::fail("chart.write.stale_index", "Original index " + std::to_string(k) + " no longer holds " + rowText(lane, r));
        for (const auto& [l, r] : guard->held) {
            const int li = dialectInfo(*dialect).laneIndex(l);
            const auto rows = li < 0 ? Rows{} : sectionRows(before, static_cast<std::size_t>(li));
            if (std::find(rows.begin(), rows.end(), r) == rows.end())
                return R::fail("chart.write.stale_protected", "Protected " + rowText(l, r) + " is not in the parent");
            heldRows.push_back({static_cast<std::size_t>(li), r});
        }
    }
    JsonArray locked;
    for (const auto& row : events(before.tracks.at(target))) {
        if (!crosses(row, begin, finish)) continue;
        if (!preserve)
            return R::fail("chart.write.straddle", crossingMessage(original->song.lanes[target].info, row, section, doc.sections.size(), begin, finish));
        locked.push_back(noteJson(row, 0));
    }
    if (preserve && Json(locked).dump() != request["locked_notes"].dump())
        return R::fail("chart.write.locked", "Locked events differ from the source");
    // MG-4141: an edit whose final notes equal the parent's (empty added and removed) writes the parent's text, so the
    // checks below, the receipt and the trace all see the bytes that are written; the TAKE line is not built.
    const bool unchanged = retry.keepParent && revision && [&] {
        auto parentRows = priorRows;
        std::stable_sort(parentRows.begin(), parentRows.end());
        return parentRows == wanted;
    }();
    auto old = sec.takes.find(lane);
    const int anchor = old == sec.takes.end() ? sec.line : old->second.line;
    std::string text = base;
    if (!unchanged) {
        std::string line = "TAKE " + lane + (preserve ? " preserve" : "");
        static const std::vector<int> noOrder;
        const auto priorTake=sec.takes.find(lane);
        // A retry's complete order goes on this line unless the lane's order clause sits on another section's TAKE.
        const bool retryHere = !retryOrder.empty() && (retry.section == std::string::npos || retry.section == section);
        const auto& order = retryHere ? retryOrder
            : priorTake != sec.takes.end() && !priorTake->second.wireOrder.empty() ? priorTake->second.wireOrder : noOrder;
        if (!order.empty()) {
            if (!preserve) return R::fail("chart.write.order","Keep preserve mode on an ordered TAKE");
            line+=" order "+std::to_string(order.size());
            for (int key:order) line+=" "+std::to_string(key);
        }
        if (emptyTake) line += " empty";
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
        std::size_t pos = 0;
        for (int i = 1; i < anchor; ++i) {
            const auto next = base.find('\n', pos);
            if (next == std::string::npos) return R::fail("chart.write.lines", "Use LF or CRLF line endings");
            pos = next + 1;
        }
        const auto next = base.find('\n', pos);
        if (next == std::string::npos) return R::fail("chart.write.lines", "Cannot locate a complete section line");
        const bool crlf = next > pos && base[next - 1] == '\r';
        if (old == sec.takes.end()) text.insert(next + 1, line + (crlf ? "\r\n" : "\n"));
        else {
            const auto raw = base.substr(pos, next - pos - (crlf ? 1u : 0u));
            const auto indent = raw.find_first_not_of(" \t");
            if (indent == std::string::npos || !raw.substr(indent).starts_with("TAKE "))
                return R::fail("chart.write.lines", "Cannot identify the original TAKE");
            text.replace(pos + indent, py::cutComment(raw).size() - indent, line);
        }
        if (!retryOrder.empty() && !retryHere) {  // complete the lane's order clause on its own section's TAKE line
            int clauseLine = doc.sections.at(retry.section).takes.at(lane).line;
            if (old == sec.takes.end() && clauseLine > anchor) ++clauseLine;  // a TAKE line was inserted above it
            auto completed = withOrderClause(text, clauseLine, retryOrder);
            if (!completed) return R::fail("chart.write.order", "Cannot locate the lane's TAKE order clause");
            text = std::move(*completed);
        }
    }
    if (text.size() > 262144) return R::fail("chart.write.size", "Candidate exceeds the chart reader limit");
    const auto built = compileChart(text, *dialect);
    if (!built) return built.error();
    if (legacy) {
        if (!built->doc.fatal.empty()) return R::fail("chart.write.check", "the candidate cannot be read");
        if (auto st = noNewErrors(base, text, *dialect, "chart.write.check"); !st) return st.error();
    } else {
        const auto check = checkChart(text, *dialect);
        if (!check.accepted) return R::fail("chart.write.check", firstErrorText(check));
    }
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
    if (guard) {
        for (const auto& [li, r] : heldRows) {
            const auto rows = sectionRows(after, li);
            if (std::find(rows.begin(), rows.end(), r) == rows.end())
                return R::fail("chart.write.protected", "Protected " + rowText(before.tracks.at(li).name, r) + " changed or is missing");
        }
        auto inside = [&](const Json& n) {
            const int s0 = static_cast<int>(n["start"].asInt()), e0 = s0 + static_cast<int>(n["duration"].asInt());
            return std::any_of(guard->spans.begin(), guard->spans.end(), [&](const auto& sp) { return s0 >= sp.first && e0 <= sp.second; });
        };
        for (const auto* list : {&removed, &added})
            for (const auto& n : *list) {
                Row r{};
                rowOf(n, r);
                if (!inside(n))
                    return R::fail("chart.write.unauthorised", "Edit outside the authorised spans: " + rowText(lane, r) +
                                                                   (list == &removed ? " removed" : " added"));
            }
        if (priorRows.size() == wanted.size()) {
            std::map<std::pair<int, int>, int> slots;
            for (const auto& r : priorRows) ++slots[{r[0], r[1]}];
            for (const auto& r : wanted) --slots[{r[0], r[1]}];
            const auto gained = std::find_if(slots.begin(), slots.end(), [&](const auto& kv) {
                return kv.second < 0 && std::any_of(priorRows.begin(), priorRows.end(), [&](const Row& p) { return p[0] == kv.first.first && p[1] == kv.first.second; });
            });
            const auto lost = std::find_if(slots.begin(), slots.end(), [](const auto& kv) { return kv.second > 0; });
            if (gained != slots.end() && lost != slots.end())
                return R::fail("chart.write.substitution", lane + ": the attack at section tick " + std::to_string(lost->first.first) +
                                                               " is removed and the one at " + std::to_string(gained->first.first) +
                                                               " duplicated (8C)");
        }
    }
    const auto rendered = midi::readSmf(built->smf);
    if (!rendered || rendered->tracks.size() != b.lanes.size() + 1 || rendered->division != 480)
        return R::fail("chart.write.midi", "MIDI readback lost the conductor or a lane");
    // The single order retry (MG-3620 / F13) for a proven same-tick permutation, in preserve mode only. A lane with no
    // order clause gets one on this line. A lane whose clause is incomplete (R8 chart-write item 5: witness charts list
    // only some keys) has its clause completed with the prior wire order, wherever the clause sits, only when the
    // completed clause alone leaves the parent's MIDI byte-identical; the result reports it as order_completed.
    auto completeOrder = [&]() -> std::optional<Result<Json>> {
        if (!preserve || !retryOrder.empty()) return std::nullopt;
        const auto& had = a.lanes[target].wireOrder;
        const auto priorOrder = wirePitchOrder(a.lanes[target]);
        if (priorOrder.empty() || priorOrder == had) return std::nullopt;
        if (had.empty()) {
            auto checked = writeChartImpl(request, OrderRetry{priorOrder, std::string::npos, retry.keepParent});
            return checked ? std::optional<Result<Json>>(std::move(checked)) : std::nullopt;
        }
        std::size_t clause = std::string::npos;
        for (std::size_t k = 0; k < doc.sections.size(); ++k) {
            const auto t = doc.sections[k].takes.find(lane);
            if (t != doc.sections[k].takes.end() && !t->second.wireOrder.empty()) clause = k;
        }
        if (clause == std::string::npos) return std::nullopt;
        const auto proof = withOrderClause(base, doc.sections[clause].takes.at(lane).line, priorOrder);
        if (!proof) return std::nullopt;
        const auto same = compileChart(*proof, *dialect);
        if (!same || same->smf != original->smf) return std::nullopt;   // completing must change no MIDI byte
        auto checked = writeChartImpl(request, OrderRetry{priorOrder, clause, retry.keepParent});
        if (!checked) return std::nullopt;
        auto out = std::move(checked).take();
        JsonArray addedKeys;
        for (int key : priorOrder)
            if (std::find(had.begin(), had.end(), key) == had.end()) addedKeys.push_back(key);
        out["order_completed"] = JsonObject{{"section", static_cast<int>(clause + 1)}, {"lane", lane},
                                            {"added_keys", std::move(addedKeys)}};
        return Result<Json>(std::move(out));
    };
    if (revision && !original->smf.empty()) {
        if (preserve && removed.empty() && added.empty() && original->smf != built->smf) {
            // MG-3620 (F13): an unchanged write that only permutes same-tick notes (111 EP section 1) gets the same
            // single retry with the original lane's wire order; the retry must still reproduce identical MIDI.
            if (auto checked = completeOrder()) return std::move(*checked);
            return R::fail("chart.write.identity", "Unchanged notes must reproduce identical MIDI");
        }
        const auto prior = midi::readSmf(original->smf);
        if (!prior) return R::fail("chart.write.midi", "Cannot read original MIDI");
        const auto mismatch = routingMismatch(prior.value(), rendered.value(), a, target, begin, begin + length);
        if (!mismatch.empty()) {
            // Retry once only for a proven permutation. Reparse and compare
            // against the original bytes again, including protected channels.
            if (mismatch.ends_with("(same-tick event order changed)"))
                if (auto checked = completeOrder()) return std::move(*checked);
            return R::fail("chart.write.midi",mismatch);
        }
    }
    Json out = Json(JsonObject{{"source",text},{"source_sha256",sha256Hex(text)},{"base_sha256",revision ? sha256Hex(base) : ""},
                           {"removed",std::move(removed)},{"added",std::move(added)},
                           {"track",b.lanes[target].info.trackName},{"midi_tracks",static_cast<int>(rendered->tracks.size())},
                           {"lane",lane},{"section",static_cast<int>(section + 1)},{"begin_tick",begin},{"end_tick",begin+length},
                           {"replaced",static_cast<int>(replaced)},{"note_count",static_cast<int>(wanted.size())},
                           {"line",anchor + (old == sec.takes.end() ? 1 : 0)}});
    if (unchanged) out["unchanged"] = true;  // MG-4141
    if (legacy) out["reader"] = legacyRecord(checkerErrors(base, *dialect).size());
    nameFilledRows(out, built->doc);
    {  // MG-3649: the write's trace (one `write` directive; notes paired by the events pairing)
        TraceRequest t;
        t.dialect = *dialect;
        t.lane = lane;
        t.section = static_cast<int>(section + 1);
        t.before = revision ? base : std::string();
        t.after = text;
        t.scopeSha256 = request["scope_sha256"].asString();
        t.directives = Json::parse(R"([{"op":"write","request_index":0}])").value();
        if (!declared.empty()) {  // MG-3692: one directive per declared span; no `write` directive when all are declared
            std::size_t covered = 0;
            for (const auto& d : declared) covered += d.notes.size();
            const bool all = covered == notes.size();
            Json dirs = all ? Json::array() : t.directives;
            for (std::size_t k = 0; k < declared.size(); ++k) {
                const int dir = static_cast<int>(dirs.size());
                dirs.push(JsonObject{{"op", declared[k].strategy}, {"request_index", static_cast<std::int64_t>(k)},
                                     {"generator", generatorObject(declared[k])}});
                for (int position : declared[k].notes) {
                    const auto& n = notes.asArray()[static_cast<std::size_t>(position - 1)];
                    t.afterDirective.push_back({std::array<int, 4>{static_cast<int>(n["start"].asInt()), static_cast<int>(n["duration"].asInt()),
                                                                   static_cast<int>(n["pitch"].asInt()), static_cast<int>(n["velocity"].asInt())},
                                                dir});
                }
            }
            t.directives = std::move(dirs);
        }
        auto trace = editTrace(t);
        if (!trace) return trace.error();
        out["edit_trace"] = std::move(trace).take();
    }
    if (guard)  // MG-3619: an exact source receipt per write; comment-only parents keep distinct receipts
        out["receipt"] = JsonObject{{"parent_sha256", guard->parent}, {"source_sha256", sha256Hex(text)}, {"midi_sha256", sha256Hex(built->smf)},
                                    {"protection_sha256", guard->sha}, {"section", guard->section}, {"lane", guard->lane},
                                    {"branch", guard->branch}};
    if (emptyTake) {  // MG-3673: every removed note, with its 1-based index in the extraction
        JsonArray emptied;
        for (std::size_t i = 0; i < priorRows.size(); ++i) {
            Json e = noteJson(priorRows[i], 0);
            e["index"] = static_cast<int>(i + 1);
            emptied.push_back(std::move(e));
        }
        out["emptied"] = std::move(emptied);
    }
    return out;
}
Result<Json> writeChart(const Json& request) {
    return writeChartImpl(request,OrderRetry{});
}
Result<Json> morphChart(const Json& request) {
    return morphChartImpl(request, false);
}

// MG-3752: the bars (1-based, by note onset) where an edit makes LANE's pitch range share a pitch with another pitched
// lane's range in the same bar, and the parent did not. One entry per other lane: {lane, with, bars}. MG-4141: moved here
// from the command line so MCP chart.write and chart.morph return it too.
Json registerOverlaps(const std::string& before, const std::string& after, const std::string& dialectName, const std::string& lane) {
    JsonArray found;
    const auto dialect = dialectFromName(dialectName);
    if (!dialect) return Json(std::move(found));
    using Ranges = std::map<std::string, std::map<int, std::pair<int, int>>>;  // lane -> bar -> [low, high]
    const auto ranges = [&](const std::string& text) -> std::optional<Ranges> {
        auto built = compileChart(text, *dialect);
        if (!built) return std::nullopt;
        const auto& song = built.value().song;
        std::vector<std::pair<int, int>> metres{{0, song.ppq * 4}};  // (tick, bar length) from the metre events
        for (const auto& m : song.meta)
            if (m.kind == 0x58 && m.data.size() >= 2)
                metres.emplace_back(m.tick, song.ppq * 4 * m.data[0] / (1 << m.data[1]));
        std::stable_sort(metres.begin(), metres.end(), [](const auto& x, const auto& y) { return x.first < y.first; });
        const auto barOf = [&](int tick) {
            int bar = 1, at = 0;
            for (std::size_t i = 0; i < metres.size(); ++i) {
                const int length = std::max(1, metres[i].second);
                const int end = i + 1 < metres.size() ? metres[i + 1].first : std::numeric_limits<int>::max();
                if (tick < end) return bar + (tick - at) / length;
                bar += (end - at + length - 1) / length;
                at = end;
            }
            return bar;
        };
        Ranges out;
        for (const auto& l : song.lanes) {
            if (l.info.channel == 9) continue;  // drum lanes are never compared
            auto& bars = out[l.info.code];
            for (const auto& n : l.notes) {
                auto [it, fresh] = bars.try_emplace(barOf(n.start), n.pitch, n.pitch);
                if (!fresh) it->second = {std::min(it->second.first, n.pitch), std::max(it->second.second, n.pitch)};
            }
        }
        return out;
    };
    const auto old = ranges(before);
    const auto now = ranges(after);
    if (!old || !now || !now->contains(lane)) return Json(std::move(found));
    const auto shares = [](const Ranges& r, const std::string& x, const std::string& y, int bar) {
        const auto a = r.find(x), b = r.find(y);
        if (a == r.end() || b == r.end()) return false;
        const auto p = a->second.find(bar), q = b->second.find(bar);
        return p != a->second.end() && q != b->second.end() && p->second.first <= q->second.second && q->second.first <= p->second.second;
    };
    for (const auto& [other, bars] : *now) {
        if (other == lane) continue;
        JsonArray list;
        for (const auto& [bar, range] : now->at(lane))
            if (shares(*now, lane, other, bar) && !shares(*old, lane, other, bar)) list.push_back(bar);
        if (!list.empty()) found.push_back(JsonObject{{"lane", lane}, {"with", other}, {"bars", std::move(list)}});
    }
    return Json(std::move(found));
}

// MG-4141: the edit entry points of chart-write, chart-morph and MCP chart.write and chart.morph. An edit that adds and
// removes no note returns the parent's text with unchanged: true; any other edit of a parent gets register_overlaps
// when it makes the lane share a register with another pitched lane where the parent did not (MG-3752).
static Result<Json> withOverlaps(const Json& request, Result<Json> result) {
    if (!result) return result;
    const Json& seen = result.value();
    if ((seen["unchanged"].isBool() && seen["unchanged"].asBool()) || !request.contains("source") || !request["source"].isString() ||
        !seen["source"].isString() || request.contains("catalog"))
        return result;
    auto overlaps = registerOverlaps(request["source"].asString(), seen["source"].asString(), request["dialect"].asString(),
                                     seen["lane"].asString());
    if (!overlaps.asArray().empty()) result.value()["register_overlaps"] = std::move(overlaps);
    return result;
}
Result<Json> writeChartEdit(const Json& request) {
    return withOverlaps(request, writeChartImpl(request, OrderRetry{{}, std::string::npos, true}));
}
Result<Json> morphChartEdit(const Json& request) {
    return withOverlaps(request, morphChartImpl(request, true));
}

// MG-3644 (owner decisions 171-175): replace the full notes of whole lanes, or of single sections, in one operation.
// Every changed section is written through writeChart as a preserved TAKE on an in-memory text, so each existing
// write check still runs; before any write, one check runs on the final notes of every touched lane. The caller gets
// either the complete result or an error, never a partial chart.
Result<Json> replaceChart(const Json& request) {
    static const std::set<std::string> fields{"schema", "dialect", "source", "source_sha256", "lanes", "scopes", "legacy_reader"};
    if (!request.isObject() || request["schema"].asString() != "mg.chart.replace/1")
        return R::fail("chart.replace.request", "Expected schema mg.chart.replace/1");
    for (const auto& [name, value] : request.asObject()) {
        (void)value;
        if (!fields.count(name))  // MG-3751: name the allowed fields
            return R::fail("chart.replace.request", name + ": unexpected field (allowed: schema, dialect, source_sha256, lanes or scopes, legacy_reader)");
    }
    const auto dialect = dialectFromName(request["dialect"].asString());
    if (!dialect) return R::fail("chart.replace.request", "Specify funk or industrial");
    const auto base = request["source"].asString();
    if (base.empty() || base.size() > 262144) return R::fail("chart.replace.request", "Supply the parent chart (at most 256 KiB)");
    if (!request.contains("source_sha256"))  // MG-3751: say missing, and what to put there
        return R::fail("chart.replace.stale", "source_sha256: missing; set it to the SHA-256 of the parent chart: " + sha256Hex(base));
    if (sha256Hex(base) != request["source_sha256"].asString())
        return R::fail("chart.replace.stale", "source_sha256: the parent bytes (" + sha256Hex(base) + ") differ from source_sha256 (" +
                                                  request["source_sha256"].asString() + ")");
    const auto& lanesIn = request["lanes"];
    const auto& scopesIn = request["scopes"];
    if ((!request.contains("lanes") && !request.contains("scopes")) ||
        (request.contains("lanes") && (!lanesIn.isArray() || lanesIn.size() == 0)) ||
        (request.contains("scopes") && (!scopesIn.isArray() || scopesIn.size() == 0)))
        return R::fail("chart.replace.request", "Supply a non-empty lanes or scopes list");
    if (request.contains("lanes") && lanesIn.size() > 16) return R::fail("chart.replace.request", "At most 16 lanes");
    const auto original = compileChart(base, *dialect);
    if (!original) return original.error();
    const auto& doc = original.value().doc;
    if (auto st = legacyField(request, "chart.replace.legacy_reader"); !st) return st.error();
    const bool legacy = request.contains("legacy_reader");
    if (!doc.finished || (legacy ? !doc.fatal.empty()
                                 : std::any_of(doc.problems.begin(), doc.problems.end(), [](const auto& d) { return d.severity == Severity::Error; })))
        return R::fail("chart.replace.base", "Check the parent chart and END OF SONG first");
    const auto& info = dialectInfo(*dialect);
    const auto before = toComposition(original->song, doc);
    std::vector<int> bounds{0};  // section i spans [bounds[i], bounds[i+1])
    for (const auto& s : doc.sections) bounds.push_back(bounds.back() + span(s));
    const int songEnd = bounds.back();
    const std::size_t sectionCount = doc.sections.size();
    auto sectionOf = [&](int tick) {
        return static_cast<std::size_t>(std::upper_bound(bounds.begin(), bounds.end(), tick) - bounds.begin()) - 1;
    };
    auto rowText = [](const std::string& lane, const Row& r) {
        return lane + " pitch " + std::to_string(r[2]) + " at absolute ticks [" + std::to_string(r[0]) + ", " +
               std::to_string(r[0] + r[1]) + ") velocity " + std::to_string(r[3]);
    };
    // MG-3751: refusals start with the request position (`lanes[I].notes[J]`, 0-based) so the caller can find the note.
    auto noteText = [](const Row& r, int offset) {
        return "{\"start\":" + std::to_string(r[0] - offset) + ",\"duration\":" + std::to_string(r[1]) + ",\"pitch\":" +
               std::to_string(r[2]) + ",\"velocity\":" + std::to_string(r[3]) + "}";
    };
    auto notePos = [](const std::string& where, const Json& list, int offset, const Row& r) {
        if (list.isArray())
            for (std::size_t j = 0; j < list.size(); ++j) {
                const auto& n = list.asArray()[j];
                if (n["start"].asInt() + offset == r[0] && n["duration"].asInt() == r[1] && n["pitch"].asInt() == r[2] &&
                    n["velocity"].asInt() == r[3])
                    return where + "[" + std::to_string(j) + "]";
            }
        return where;
    };
    auto readRows = [&](const Json& list, const std::string& where, const std::string& lane, int offset, int lo, int hi,
                        Rows& out) -> Status {
        if (!list.isArray() || list.size() == 0) return Status::fail("chart.replace.note", where + ": " + lane + ": supply one or more notes");
        for (std::size_t j = 0; j < list.size(); ++j) {
            const auto& n = list.asArray()[j];
            const auto at = where + "[" + std::to_string(j) + "]: ";
            if (!n.isObject() || n.size() != 4 || !bounded(n["start"], 0, hi) || !bounded(n["duration"], 1, hi) ||
                !bounded(n["pitch"], 0, 127) || !bounded(n["velocity"], 1, 127))
                return Status::fail("chart.replace.note", at + lane + ": each note is {start, duration, pitch, velocity} with integer fields");
            Row r{static_cast<int>(n["start"].asInt()) + offset, static_cast<int>(n["duration"].asInt()),
                  static_cast<int>(n["pitch"].asInt()), static_cast<int>(n["velocity"].asInt())};
            if (r[0] < lo || r[0] >= hi || r[0] + r[1] > songEnd)
                return Status::fail("chart.replace.note", at + rowText(lane, r) + " lies outside its range");
            out.push_back(r);
        }
        std::stable_sort(out.begin(), out.end());
        return okStatus();
    };
    // wanted[lane][section] = final editable rows (absolute); only sections named here are written.
    std::map<std::size_t, std::map<std::size_t, Rows>> wanted;
    std::set<std::string> named;
    // MG-3692: declared generator notes per lane: absolute row, strategy and the declaration's index in its entry.
    struct DeclaredRow {
        Row row;
        std::string strategy;
        std::int64_t index = 0;
    };
    std::map<std::size_t, std::vector<DeclaredRow>> declaredRows;
    auto readDeclared = [&](const Json& entry, std::size_t li, int offset) -> Status {
        if (!entry.contains("generated")) return okStatus();
        auto d = readGenerated(entry["generated"], entry["notes"].isArray() ? entry["notes"].size() : 0, "chart.replace.generator");
        if (!d) return d.error();
        for (std::size_t k = 0; k < d.value().size(); ++k)
            for (int pos : d.value()[k].notes) {
                const auto& n = entry["notes"].asArray()[static_cast<std::size_t>(pos - 1)];
                declaredRows[li].push_back({Row{static_cast<int>(n["start"].asInt()) + offset, static_cast<int>(n["duration"].asInt()),
                                                static_cast<int>(n["pitch"].asInt()), static_cast<int>(n["velocity"].asInt())},
                                            d.value()[k].strategy, static_cast<std::int64_t>(k)});
            }
        return okStatus();
    };
    // MG-4142: the shape of one lanes or scopes entry, checked before its lane code is looked up, so a missing or extra
    // field is named as such (exit 5) and only a well-formed entry with an unknown code is an unknown lane (exit 2).
    // Order: not an object, a stray field, a missing field (lane, section, notes), a lane that is not a string.
    auto entryShape = [](const Json& entry, const std::string& where, bool scope) -> Status {
        const std::string kind = scope ? "scopes" : "lanes";
        const std::string holds = scope ? "lane, section, notes and generated" : "lane, notes and generated";
        if (!entry.isObject())
            return Status::fail("chart.replace.field", where + ": each " + kind + " entry is an object {lane, " +
                                                           (scope ? "section, " : "") + "notes[, generated]}");
        for (const auto& [name, value] : entry.asObject()) {
            (void)value;
            if (name == "lane" || name == "notes" || name == "generated" || (scope && name == "section")) continue;
            if (name == "section")
                return Status::fail("chart.replace.field", where + ".section: a lanes entry replaces the whole lane and has no "
                                                                   "section; put a section entry in scopes");
            return Status::fail("chart.replace.field", where + "." + name + ": unexpected field (a " + kind + " entry holds " + holds + ")");
        }
        for (const std::string name : {"lane", "section", "notes"}) {
            if (!scope && name == "section") continue;
            if (!entry.contains(name))
                return Status::fail("chart.replace.field", where + ": the field " + name + " is missing (a " + kind +
                                                               " entry holds " + holds + ")");
        }
        if (!entry["lane"].isString()) return Status::fail("chart.replace.field", where + ".lane: a lane code string");
        return okStatus();
    };
    if (request.contains("lanes")) {
        for (std::size_t ei = 0; ei < lanesIn.size(); ++ei) {
            const auto& entry = lanesIn.asArray()[ei];
            const auto where = "lanes[" + std::to_string(ei) + "]";
            if (auto st = entryShape(entry, where, false); !st) return st.error();
            const auto code = entry["lane"].asString();
            const int li = info.laneIndex(code);
            if (li < 0) return R::fail("chart.replace.lane", where + ": Unknown lane: " + code);
            if (!named.insert(code).second) return R::fail("chart.replace.request", where + ": Lane listed twice: " + code);
            Rows rows;
            if (auto st = readRows(entry["notes"], where + ".notes", code, 0, 0, songEnd, rows); !st) return st.error();
            if (auto st = readDeclared(entry, static_cast<std::size_t>(li), 0); !st) return st.error();
            const auto parentRows = events(before.tracks.at(static_cast<std::size_t>(li)));
            std::map<Row, int> crossing;  // the parent's notes that cross a section boundary are kept as they are
            for (const auto& r : parentRows)
                if (sectionOf(r[0]) != sectionOf(r[0] + r[1] - 1)) ++crossing[r];
            auto& lane = wanted[static_cast<std::size_t>(li)];
            for (std::size_t s = 0; s < sectionCount; ++s) lane[s];
            for (const auto& r : rows) {
                if (sectionOf(r[0]) == sectionOf(r[0] + r[1] - 1)) {
                    lane[sectionOf(r[0])].push_back(r);
                    continue;
                }
                auto it = crossing.find(r);
                if (it == crossing.end() || it->second == 0) {
                    std::string open;  // MG-3751: the parent's crossing notes not yet matched, to copy back unchanged
                    int listed = 0;
                    for (const auto& [c, left] : crossing)
                        if (left > 0 && listed++ < 4) open += (open.empty() ? "" : ", ") + noteText(c, 0);
                    return R::fail("chart.replace.crossing",
                                   notePos(where + ".notes", entry["notes"], 0, r) + ": " + rowText(code, r) +
                                       " crosses a section boundary and is not a crossing note of the parent; a note that crosses a "
                                       "section boundary must be one of the parent's crossing notes, sent unchanged (start, duration, "
                                       "pitch, velocity)" + (open.empty() ? std::string() : "; the parent's unmatched crossing notes: " + open));
                }
                --it->second;
            }
            for (const auto& [r, left] : crossing)
                if (left > 0)
                    return R::fail("chart.replace.crossing", where + ".notes: The parent's crossing note " + rowText(code, r) +
                                                                 " is missing; send it unchanged: " + noteText(r, 0));
        }
    }
    if (request.contains("scopes")) {
        std::set<std::pair<std::string, std::int64_t>> seen;
        for (std::size_t ei = 0; ei < scopesIn.size(); ++ei) {
            const auto& entry = scopesIn.asArray()[ei];
            const auto where = "scopes[" + std::to_string(ei) + "]";
            if (auto st = entryShape(entry, where, true); !st) return st.error();
            const auto code = entry["lane"].asString();
            const int li = info.laneIndex(code);
            if (li < 0) return R::fail("chart.replace.lane", where + ": Unknown lane: " + code);
            if (named.count(code)) return R::fail("chart.replace.request", "Lane " + code + " is in both lanes and scopes");
            if (!bounded(entry["section"], 1, static_cast<int>(sectionCount)))
                return R::fail("chart.replace.request", code + ": section out of range");
            if (!seen.insert({code, entry["section"].asInt()}).second)
                return R::fail("chart.replace.request", code + ": section listed twice");
            const auto s = static_cast<std::size_t>(entry["section"].asInt() - 1);
            Rows rows;
            if (auto st = readRows(entry["notes"], where + ".notes", code, bounds[s], bounds[s], bounds[s + 1], rows); !st) return st.error();
            if (auto st = readDeclared(entry, static_cast<std::size_t>(li), bounds[s]); !st) return st.error();
            for (const auto& r : rows)
                if (r[0] + r[1] > bounds[s + 1])
                    return R::fail("chart.replace.crossing", notePos(where + ".notes", entry["notes"], bounds[s], r) + ": " +
                                                                 rowText(code, r) + " exceeds its section (scopes notes end by the section end)");
            wanted[static_cast<std::size_t>(li)][s] = std::move(rows);
        }
    }
    // Final state, before any write: a same-pitch note may not start before an earlier one is released, where at least
    // one of the two is new (overlaps the parent already had are its own, and the writer reports them as before).
    for (auto& [li, sections] : wanted) {
        const auto& code = info.lanes[li].code;
        const auto parentRows = events(before.tracks.at(li));
        std::map<Row, int> kept;
        for (const auto& r : parentRows) ++kept[r];
        Rows lastState;
        for (const auto& r : parentRows) {
            const auto s = sectionOf(r[0]);
            const bool inside = s == sectionOf(r[0] + r[1] - 1);
            if (!(inside && sections.count(s))) lastState.push_back(r);
        }
        for (const auto& [s, rows] : sections) {
            (void)s;
            lastState.insert(lastState.end(), rows.begin(), rows.end());
        }
        std::stable_sort(lastState.begin(), lastState.end());
        std::map<Row, int> used;
        std::vector<bool> fresh;  // a row is new when it occurs more often than in the parent
        for (const auto& r : lastState) fresh.push_back(++used[r] > kept[r]);
        std::map<int, std::size_t> sounding;  // per pitch: index of the note that releases last so far
        for (std::size_t i = 0; i < lastState.size(); ++i) {
            const auto& r = lastState[i];
            auto it = sounding.find(r[2]);
            if (it != sounding.end()) {
                const auto& prev = lastState[it->second];
                if (r[0] < prev[0] + prev[1] && (fresh[i] || fresh[it->second]))
                    return R::fail("chart.replace.overlap", code + " pitch " + std::to_string(r[2]) + ": the note at absolute tick " +
                                                                std::to_string(r[0]) + " starts before the note at " + std::to_string(prev[0]) +
                                                                " is released at " + std::to_string(prev[0] + prev[1]));
                if (r[0] + r[1] >= prev[0] + prev[1]) it->second = i;
            } else {
                sounding[r[2]] = i;
            }
        }
        for (const auto& [s, rows] : sections)
            if (rows.empty()) {
                const bool had = std::any_of(parentRows.begin(), parentRows.end(), [&](const Row& r) {
                    return sectionOf(r[0]) == s && sectionOf(r[0] + r[1] - 1) == s;
                });
                if (had) return R::fail("chart.replace.empty", code + " section " + std::to_string(s + 1) + " would hold no notes");
            }
    }
    // Write each changed section through the existing writer, in lane then section order.
    std::string text = base;
    JsonArray written;
    int midiTracks = 0;
    for (const auto& [li, sections] : wanted) {
        const auto& code = info.lanes[li].code;
        const auto parentRows = events(before.tracks.at(li));
        for (const auto& [s, rows] : sections) {
            const int begin = bounds[s], finish = bounds[s + 1];
            Rows prior;
            JsonArray locked;
            for (const auto& r : parentRows) {
                if (crosses(r, begin, finish)) locked.push_back(noteJson(r, 0));
                else if (r[0] >= begin && r[0] + r[1] <= finish) prior.push_back(r);
            }
            if (prior == rows) continue;  // unchanged: the parent's text stays as it is
            if (rows.empty()) continue;   // nothing to write and nothing there (checked above)
            Json req = JsonObject{{"dialect", request["dialect"]}, {"lane", code}, {"section", static_cast<std::int64_t>(s + 1)},
                                  {"source", text}, {"source_sha256", sha256Hex(text)}, {"boundary_policy", "preserve"},
                                  {"locked_notes", std::move(locked)}};
            req["scope_sha256"] = scopeHash(req);
            if (legacy) req["legacy_reader"] = true;
            JsonArray notes;
            for (const auto& r : rows) notes.push_back(noteJson(r, begin));
            req["notes"] = std::move(notes);
            // MG-3692: the declared notes of this section, as positions of the section write's notes, grouped by
            // declaration (in entry order); `entryIndex` maps each group back to its index in the entry.
            std::vector<std::int64_t> entryIndex;
            if (auto dr = declaredRows.find(li); dr != declaredRows.end()) {
                std::vector<bool> taken(dr->second.size(), false);
                std::map<std::int64_t, Json> groups;  // entry declaration index -> positions
                std::map<std::int64_t, std::string> strategyOf;
                for (std::size_t p = 0; p < rows.size(); ++p)
                    for (std::size_t k = 0; k < dr->second.size(); ++k) {
                        if (taken[k] || dr->second[k].row != rows[p]) continue;
                        taken[k] = true;
                        const auto idx = dr->second[k].index;
                        if (!groups.count(idx)) groups[idx] = Json::array();
                        groups[idx].push(static_cast<std::int64_t>(p + 1));
                        strategyOf[idx] = dr->second[k].strategy;
                        break;
                    }
                JsonArray generated;
                for (auto& [idx, positions] : groups) {
                    generated.push_back(JsonObject{{"strategy", strategyOf[idx]}, {"notes", std::move(positions)}});
                    entryIndex.push_back(idx);
                }
                if (!generated.empty()) req["generated"] = std::move(generated);
            }
            auto out = writeChart(req);
            if (!out) return Error{out.error().code, code + " section " + std::to_string(s + 1) + ": " + out.error().message};
            text = out.value()["source"].asString();
            midiTracks = static_cast<int>(out.value()["midi_tracks"].asInt());
            // MG-3649: the scope's trace, its directive the replace entry that asked for this lane.
            Json trace = out.value()["edit_trace"];
            int asked = 0;
            const Json& entries = request["lanes"].isArray() ? request["lanes"] : request["scopes"];
            if (entries.isArray())
                for (std::size_t k = 0; k < entries.asArray().size(); ++k) {
                    const auto& e = entries.asArray()[k];
                    if (e["lane"].asString() == code && (!e.contains("section") || e["section"].asInt() == static_cast<std::int64_t>(s + 1))) {
                        asked = static_cast<int>(k);
                        break;
                    }
                }
            // The write's own directive is the replace entry; generator directives keep their op (MG-3692) and name
            // their declaration's index in the entry.
            JsonArray dirs;
            for (const auto& d : trace["directives"].asArray()) {
                Json x = d;
                if (x["op"].asString() == "write") {
                    x["op"] = "replace";
                    x["request_index"] = asked;
                } else if (x.contains("generator")) {
                    x["request_index"] = entryIndex.at(static_cast<std::size_t>(x["request_index"].asInt()));
                }
                dirs.push_back(std::move(x));
            }
            trace["directives"] = Json(std::move(dirs));
            written.push_back(JsonObject{{"lane", code}, {"section", static_cast<std::int64_t>(s + 1)},
                                         {"track", out.value()["track"]}, {"begin_tick", begin}, {"end_tick", finish},
                                         {"added", out.value()["added"]}, {"removed", out.value()["removed"]},
                                         {"note_count", out.value()["note_count"]}, {"edit_trace", std::move(trace)}});
        }
    }
    if (written.empty()) {
        const auto rendered = midi::readSmf(original->smf);
        midiTracks = rendered ? static_cast<int>(rendered->tracks.size()) : 0;
    }
    Json replaced = JsonObject{{"schema", "mg.chart.replace.result/1"}, {"source", text}, {"source_sha256", sha256Hex(text)},
                           {"base_sha256", sha256Hex(base)}, {"midi_tracks", midiTracks}, {"scopes", std::move(written)}};
    if (legacy) replaced["reader"] = legacyRecord(checkerErrors(base, *dialect).size());
    nameFilledRows(replaced, readChart(text, *dialect));
    return replaced;
}
}  // namespace mg::chart
