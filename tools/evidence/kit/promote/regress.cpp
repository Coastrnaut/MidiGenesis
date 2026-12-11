// MG-1046 `kit regress --base-run DIR --candidate-run DIR --out FILE` (mg.kit.regress/1).
//
// Two kit run folders (MG-1043 `kit run`, each with plan.json, attempts.jsonl and artifacts/) of the same corpus id and
// version and the same seeds are compared with two event diagnostics computed from the artifacts' note tuples and the
// brief's section plan, never from the candidate's code (spec Clarifications):
//   boundary_crossing    a note on the melody-role track (track name "melody") whose onset lies in section k and whose
//                        end is after section k's end
//   offgrid_at_boundary  a drum-role onset (track name "drums") in the first bar of a section whose tick is not a
//                        multiple of PPQ/4 (a sixteenth, 120 at 480 PPQ)
// plus the MG-1045 check that needs no lock set:
//   import_failed        an ok attempt's artifact that the product SMF reader refuses (or that is missing)
// For each diagnostic and each run, per arm (arms are never pooled; research rulings 2026-12-10 section 21, a5 item
// 6b): the raw event count in the diagnostic's named unit (note, onset, artifact), the attempts scanned, the attempts
// with at least one finding and the briefs with their counts. Counts are detectors, not rates; a rate may only use
// attempts_affected over planned attempts. The report carries no quality, score or preference field. Runs of different corpus versions or seeds are refused (exit 7 evidence.kit.not_comparable);
// the output is written first, then exit 5 evidence.kit.regress when the candidate has findings.
#include "promote.h"

#include "canonjson.h"
#include "midigenesis/midi/smf.h"

#include <deque>
#include <map>

namespace mgevidence::kit::prom {

namespace {

struct Note {
    std::int64_t onset = 0, end = 0;
};

// note spans per named track at 480 PPQ (first-in first-out per channel and key; velocity-0 on is an off)
std::map<std::string, std::vector<Note>> spans(const std::string& bytes, std::string& error) {
    std::map<std::string, std::vector<Note>> out;
    auto r = mg::midi::readSmf(std::vector<std::uint8_t>(bytes.begin(), bytes.end()));
    if (!r.ok()) {
        error = r.error().code;
        return out;
    }
    const auto& f = r.value();
    for (const auto& t : f.tracks) {
        std::string name;
        for (const auto& e : t.events)
            if (e.isMeta() && e.metaType == 0x03) {
                name.assign(e.data.begin(), e.data.end());
                break;
            }
        std::map<std::pair<int, int>, std::deque<std::int64_t>> open;
        for (const auto& e : t.events) {
            const int k = e.kind();
            if (e.isMeta() || e.isSysEx() || (k != 0x90 && k != 0x80) || e.data.size() < 2) continue;
            auto& q = open[{e.channel(), e.data[0]}];
            const std::int64_t tick = e.tick * 480 / f.division;
            if (k == 0x90 && e.data[1] > 0) q.push_back(tick);
            else if (!q.empty()) {
                out[name].push_back(Note{q.front(), tick});
                q.pop_front();
            }
        }
    }
    return out;
}

struct Run {
    fs::path dir;
    mg::Json plan;
    std::string corpusKey, seeds;
    std::map<std::string, mg::Json> briefs;  // id -> brief
};

Run readRun(const fs::path& dir, const std::string& what) {
    Run r;
    r.dir = dir;
    r.plan = loadJson(dir / "plan.json", what + " plan");
    const mg::Json& c = r.plan["corpus"];
    if (!c.isObject()) refuse7("not_comparable", "the " + what + " run was not planned on a corpus (no plan.corpus)");
    r.corpusKey = c["id"].asString() + " version " + std::to_string(c["version"].asInt()) + " split " + c["split"].asString();
    r.seeds = dumps(r.plan["definition"]["seeds"], Form::Compact);
    for (const auto& b : r.plan["briefs"].asArray()) r.briefs[b["id"].asString()] = b;
    return r;
}

struct ArmCounts {
    std::int64_t count = 0, attempts = 0, affected = 0;
    std::map<std::string, std::int64_t> byBrief;
};

struct Counts {
    std::string unit;                         // note | onset | artifact
    std::map<std::string, ArmCounts> arms;    // by arm id, never pooled
    std::vector<std::string> unreadable;
    std::int64_t total() const {
        std::int64_t t = 0;
        for (const auto& [arm, c] : arms) t += c.count;
        return t;
    }
};

void diagnose(const Run& run, Counts& crossing, Counts& offgrid, Counts& imported, std::int64_t& artifacts) {
    const rec::Ledger L = rec::readLedger(run.dir);
    for (const auto& at : run.plan["attempts"].asArray()) {
        const std::string id = at["attempt_id"].asString();
        const rec::Attempt* a = L.find(id);
        if (!a || a->status != "ok") continue;
        const mg::Json& art = a->merged["artifact"];
        if (!art.isObject()) continue;
        const auto bytes = readBytes(run.dir / "artifacts" / pathFromUtf8(art["name"].asString()));
        const auto bi = static_cast<std::size_t>(at["brief_index"].asInt());
        const mg::Json& brief = run.plan["briefs"].asArray().at(bi);
        const std::string bid = brief["id"].asString();
        const std::string arm = at["arm"].asString();
        ++imported.arms[arm].attempts;
        std::string err;
        std::map<std::string, std::vector<Note>> tracks;
        if (bytes) tracks = spans(*bytes, err);
        if (!bytes || !err.empty()) {
            crossing.unreadable.push_back(id);
            ArmCounts& ic = imported.arms[arm];
            ++ic.count;
            ++ic.affected;
            ++ic.byBrief[bid];
            continue;
        }
        ++artifacts;
        std::int64_t bar = 0;
        const auto sections = sectionBounds(brief["params"], bar);
        std::int64_t before[2] = {crossing.arms[arm].count, offgrid.arms[arm].count};
        ++crossing.arms[arm].attempts;
        ++offgrid.arms[arm].attempts;
        auto inc = [&](Counts& c) {
            ++c.arms[arm].count;
            ++c.arms[arm].byBrief[bid];
        };
        if (const auto m = tracks.find("melody"); m != tracks.end())
            for (const auto& n : m->second)
                for (const auto& [s, e] : sections)
                    if (n.onset >= s && n.onset < e && n.end > e) inc(crossing);
        if (const auto d = tracks.find("drums"); d != tracks.end())
            for (const auto& n : d->second)
                for (const auto& [s, e] : sections)
                    if (n.onset >= s && n.onset < s + bar && n.onset % 120 != 0) inc(offgrid);
        if (crossing.arms[arm].count > before[0]) ++crossing.arms[arm].affected;
        if (offgrid.arms[arm].count > before[1]) ++offgrid.arms[arm].affected;
    }
}

mg::Json side(const Counts& c, std::int64_t artifacts) {
    mg::Json j = mg::Json::object();
    mg::Json arms = mg::Json::array();
    for (const auto& [arm, a] : c.arms) {
        mg::Json e = mg::Json::object();
        e["arm"] = arm;
        e["count"] = a.count;
        e["attempts"] = a.attempts;
        e["attempts_affected"] = a.affected;
        mg::Json b = mg::Json::array();
        for (const auto& [id, n] : a.byBrief) {
            mg::Json x = mg::Json::object();
            x["brief_id"] = id;
            x["count"] = n;
            b.push(x);
        }
        e["briefs"] = b;
        arms.push(e);
    }
    j["arms"] = arms;
    j["artifacts_read"] = artifacts;
    return j;
}

}  // namespace

Command regressCommand() {
    Command c;
    c.name = "kit regress";
    c.summary = "MG-1046: compare a candidate run with a base run of the same corpus and seeds by independent event diagnostics";
    c.schema = "mg.kit.regress/1";
    c.usage = "--base-run DIR --candidate-run DIR --out FILE";
    c.valueOptions = {"base-run", "candidate-run", "out"};
    c.run = [](const Args& a) {
        const Run base = readRun(pathFromUtf8(need(a, "base-run")), "base");
        const Run cand = readRun(pathFromUtf8(need(a, "candidate-run")), "candidate");
        const std::string out = need(a, "out");
        if (base.corpusKey != cand.corpusKey)
            refuse7("not_comparable", "the runs used different corpora (" + base.corpusKey + " and " + cand.corpusKey + ")");
        if (base.seeds != cand.seeds) refuse7("not_comparable", "the runs used different seeds (" + base.seeds + " and " + cand.seeds + ")");
        Counts bc, bo, bi, cc, co, ci;
        bc.unit = cc.unit = "note";
        bo.unit = co.unit = "onset";
        bi.unit = ci.unit = "artifact";
        std::int64_t ba = 0, ca = 0;
        diagnose(base, bc, bo, bi, ba);
        diagnose(cand, cc, co, ci, ca);
        mg::Json diags = mg::Json::array();
        for (const auto& [name, b, k] : {std::tuple<std::string, Counts*, Counts*>{"boundary_crossing", &bc, &cc},
                                         std::tuple<std::string, Counts*, Counts*>{"offgrid_at_boundary", &bo, &co},
                                         std::tuple<std::string, Counts*, Counts*>{"import_failed", &bi, &ci}}) {
            mg::Json d = mg::Json::object();
            d["name"] = name;
            d["unit"] = b->unit;
            d["base"] = side(*b, ba);
            d["candidate"] = side(*k, ca);
            diags.push(d);
        }
        mg::Json corpus = mg::Json::object();
        corpus["id"] = base.plan["corpus"]["id"];
        corpus["version"] = base.plan["corpus"]["version"];
        corpus["sha256"] = base.plan["corpus"]["sha256"];
        corpus["split"] = base.plan["corpus"]["split"];
        mg::Json r = mg::Json::object();
        r["schema"] = "mg.kit.regress/1";
        r["corpus"] = corpus;
        r["seeds"] = base.plan["definition"]["seeds"];
        r["base_plan_sha256"] = base.plan["plan_sha256"];
        r["candidate_plan_sha256"] = cand.plan["plan_sha256"];
        r["diagnostics"] = diags;
        mg::Json un = mg::Json::array();
        for (const auto& id : bc.unreadable) un.push(id);
        for (const auto& id : cc.unreadable) un.push(id);
        r["unreadable_artifacts"] = un;
        writeNew(out, dumps(r, Form::PrettyUnicode) + "\n");
        if (cc.total() + co.total() + ci.total() > 0)
            fail5("regress", "the candidate has " + std::to_string(cc.total()) + " boundary_crossing notes, " + std::to_string(co.total()) +
                                 " offgrid_at_boundary onsets and " + std::to_string(ci.total()) + " import_failed artifacts over all arms (detectors, not rates; base " +
                                 std::to_string(bc.total()) + " and " + std::to_string(bo.total()) + ")");
        return Outcome::ok(r);
    };
    return c;
}

}  // namespace mgevidence::kit::prom
