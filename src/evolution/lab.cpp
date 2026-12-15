// MG-095 algorithm discovery lab.
#include "midigenesis/evolution/lab.h"

#include <algorithm>
#include <chrono>
#include <cmath>

namespace mg::lab {

std::string stageName(Stage s) {
    switch (s) {
        case Stage::Proposed: return "proposed";
        case Stage::Implemented: return "implemented";
        case Stage::Tested: return "tested";
        case Stage::Auditioned: return "auditioned";
        case Stage::Revised: return "revised";
        case Stage::Reviewed: return "reviewed";
        default: return "promoted";
    }
}

Record* DiscoveryLab::find(const std::string& id) {
    auto it = records_.find(id);
    return it == records_.end() ? nullptr : &it->second;
}

Result<Record> DiscoveryLab::record(const std::string& id) const {
    auto it = records_.find(id);
    if (it == records_.end()) return Result<Record>::fail("lab.unknown", "unknown lab entry");
    return it->second;
}

Status DiscoveryLab::propose(const std::string& id, const std::string& description, const std::string& provenance) {
    if (id.empty() || description.empty() || provenance.empty()) return Status::fail("lab.bad_proposal", "id, description and provenance are required");
    if (records_.count(id)) return Status::fail("lab.duplicate", "proposal already exists");
    if (gen::GeneratorRegistry::builtin().contains(id)) return Status::fail("lab.duplicate", "id already used by the builtin catalog");
    Record r;
    r.id = id; r.description = description; r.provenance = provenance;
    r.history.push_back("proposed");
    records_[id] = r;
    return okStatus();
}

Status DiscoveryLab::implement(const std::string& id, gen::StrategyInfo info, gen::StrategyFn fn) {
    Record* r = find(id);
    if (!r) return Status::fail("lab.unknown", "propose before implementing");
    if (r->stage != Stage::Proposed) return Status::fail("lab.stage", "already implemented; use revise");
    if (info.id != id) return Status::fail("lab.bad_info", "strategy id must match the proposal id");
    if (!fn) return Status::fail("lab.bad_fn", "no implementation");
    info.provenance = info.provenance.empty() ? r->provenance : info.provenance;
    infos_[id] = info;
    fns_[id] = std::move(fn);
    r->stage = Stage::Implemented;
    r->history.push_back("implemented (compiled C++ strategy)");
    return okStatus();
}

namespace {
Result<std::vector<Note>> runOnce(const gen::StrategyInfo& info, const gen::StrategyFn& fn, const gen::StrategyInput& in, const RandomStream& seed, bool byId) {
    gen::GeneratorRegistry reg;
    auto st = reg.add(info, fn);
    if (!st) return st.error();
    return reg.run(info.id, in, seed, byId);
}
}  // namespace

Result<ValidationReport> DiscoveryLab::test(const std::string& id) {
    Record* r = find(id);
    if (!r) return Result<ValidationReport>::fail("lab.unknown", "unknown lab entry");
    if (!fns_.count(id)) return Result<ValidationReport>::fail("lab.stage", "implement before testing");
    const auto& info = infos_.at(id);
    const auto& fn = fns_.at(id);
    ValidationReport v;
    auto in = gen::catalogFixtureInput(info);
    auto a = runOnce(info, fn, in, RandomStream(gen::kCatalogFixtureSeed), true);
    auto b = runOnce(info, fn, in, RandomStream(gen::kCatalogFixtureSeed), true);
    if (!a) v.failures.push_back("run failed: " + a.error().message);
    else {
        if (a.value().empty()) v.failures.push_back("no notes produced");
        if (!b || b.value() != a.value()) v.failures.push_back("non-deterministic output");
        for (const auto& n : a.value()) if (in.role != TrackRole::Drums && (n.pitch < in.low || n.pitch > in.high)) { v.failures.push_back("pitch outside register"); break; }
        v.fingerprint = gen::catalogFingerprint(a.value());
    }
    for (const auto& p : info.params)
        for (double val : {p.min, p.max}) {
            auto in2 = in; in2.params[p.name] = val;
            if (!runOnce(info, fn, in2, RandomStream(1), true)) v.failures.push_back("parameter " + p.name + " bound fails");
        }
    // alias check against the builtin catalog on shared streams
    const auto& builtin = gen::GeneratorRegistry::builtin();
    for (std::uint64_t seed : {std::uint64_t(1), std::uint64_t(99)}) {
        auto mine = runOnce(info, fn, in, RandomStream(seed), false);
        if (!mine) continue;
        std::string fp = gen::catalogFingerprint(mine.value());
        for (const auto& s : builtin.list(true)) {
            auto bin = gen::catalogFixtureInput(s);
            if (bin.role != in.role || bin.low != in.low || bin.high != in.high) continue;
            auto other = builtin.run(s.id, bin, RandomStream(seed), false);
            if (other && gen::catalogFingerprint(other.value()) == fp) { v.failures.push_back("alias of builtin strategy '" + s.id + "'"); break; }
        }
    }
    v.passed = v.failures.empty();
    r->validation = v;
    r->history.push_back(std::string("tested at revision ") + std::to_string(r->revision) + (v.passed ? ": pass" : ": fail"));
    if (v.passed) { r->testedAtRevision = true; r->stage = Stage::Tested; }
    return v;
}

Result<AuditionReport> DiscoveryLab::audition(const std::string& id, int candidates, double budgetSeconds) {
    Record* r = find(id);
    if (!r) return Result<AuditionReport>::fail("lab.unknown", "unknown lab entry");
    if (!r->testedAtRevision) return Result<AuditionReport>::fail("lab.stage", "test the current revision before auditioning");
    const auto& info = infos_.at(id);
    const auto& fn = fns_.at(id);
    auto in = gen::catalogFixtureInput(info);
    AuditionReport rep;
    auto t0 = std::chrono::steady_clock::now();
    double notes = 0, align = 0, motif = 0;
    int motifN = 0;
    for (int i = 0; i < candidates; ++i) {
        if (std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() > budgetSeconds) { rep.withinBudget = false; break; }
        auto out = runOnce(info, fn, in, RandomStream(static_cast<std::uint64_t>(i) + 1), true);
        if (!out) continue;
        Composition c;
        c.key = in.ctx.key;
        c.timeMap = in.ctx.timeMap;
        c.chords = in.ctx.chords;
        c.sections = {{"audition", "verse", in.startBar, in.bars, 0.5, 0.5, false}};
        Track t; t.id = c.allocateId(); t.role = in.role; t.notes = out.value();
        for (auto& n : t.notes) n.id = c.allocateId();
        c.tracks.push_back(t);
        auto m = analysis::computeMetrics(c);
        notes += double(out.value().size());
        if (auto a = analysis::findMetric(m, "harmony.scale_alignment"); a && !a->unknown) align += a->value;
        if (auto mm = analysis::findMetric(m, "melody.motif_recurrence"); mm && !mm->unknown) { motif += mm->value; ++motifN; }
        ++rep.candidates;
    }
    rep.seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    if (rep.candidates) { rep.meanNotes = notes / rep.candidates; rep.meanScaleAlignment = align / rep.candidates; }
    if (motifN) rep.meanMotifRecurrence = motif / motifN;
    r->audition = rep;
    r->auditionedAtRevision = rep.candidates == candidates;
    if (r->auditionedAtRevision) r->stage = Stage::Auditioned;
    r->history.push_back("auditioned " + std::to_string(rep.candidates) + " candidates in " + std::to_string(rep.seconds).substr(0, 5) + " s");
    return rep;
}

Status DiscoveryLab::revise(const std::string& id, const std::string& note, gen::StrategyFn newFn) {
    Record* r = find(id);
    if (!r || !fns_.count(id)) return Status::fail("lab.stage", "nothing to revise");
    if (!newFn) return Status::fail("lab.bad_fn", "no implementation");
    fns_[id] = std::move(newFn);
    ++r->revision;
    r->testedAtRevision = r->auditionedAtRevision = false;
    r->approved = false;
    r->stage = Stage::Revised;
    r->history.push_back("revised (" + note + ")");
    return okStatus();
}

Status DiscoveryLab::review(const std::string& id, const std::string& reviewer, bool approved, const std::string& notes) {
    Record* r = find(id);
    if (!r) return Status::fail("lab.unknown", "unknown lab entry");
    if (!r->testedAtRevision || !r->auditionedAtRevision) return Status::fail("lab.stage", "current revision must be tested and auditioned before review");
    if (reviewer.empty()) return Status::fail("lab.reviewer", "a named human reviewer is required");
    r->reviewer = reviewer;
    r->approved = approved;
    r->stage = Stage::Reviewed;
    r->history.push_back(std::string("reviewed by ") + reviewer + (approved ? ": approved" : ": rejected") + (notes.empty() ? "" : " (" + notes + ")"));
    return okStatus();
}

Result<Json> DiscoveryLab::promote(const std::string& id) {
    Record* r = find(id);
    if (!r) return Result<Json>::fail("lab.unknown", "unknown lab entry");
    if (r->stage != Stage::Reviewed || !r->approved) return Result<Json>::fail("lab.not_approved", "promotion requires an approving review of the current revision");
    const auto& info = infos_.at(id);
    Json j = Json::object();
    j["schema"] = "midigenesis.lab-promotion";
    j["id"] = id;
    j["name"] = info.name;
    j["category"] = info.category;
    j["provenance"] = r->provenance;
    j["revision"] = r->revision;
    j["reviewer"] = r->reviewer;
    j["validationFingerprint"] = r->validation.fingerprint;
    Json a = Json::object();
    a["candidates"] = r->audition.candidates;
    a["meanNotes"] = r->audition.meanNotes;
    a["meanScaleAlignment"] = r->audition.meanScaleAlignment;
    a["meanMotifRecurrence"] = r->audition.meanMotifRecurrence;
    j["audition"] = a;
    j["requiresManualSourceChange"] = true;
    j["instructions"] = "Add the strategy to src/generators/catalog.cpp in a reviewed commit, regenerate tests/catalog/fixtures.json and tests/resources/generated/reference/catalog/strategies.md with `catalog_tool fixtures <repo root>`, and run test_catalog.";
    r->stage = Stage::Promoted;
    r->history.push_back("promoted (manifest emitted; builtin catalog unchanged)");
    return j;
}

gen::StrategyInfo goldenAngleInfo() {
    return {"golden_angle_melody", "Golden-angle melody", 1, "math", {TrackRole::Lead},
            "Scale degrees from the fractional parts of i*phi (golden-angle stepping) with a Fibonacci-word long/short rhythm.",
            "Golden ratio / Weyl equidistribution; original implementation (lab example)", {{"spread", 4, 10, 8, "number of degrees spanned", true}}};
}

gen::StrategyFn goldenAngleFn() {
    return [](const gen::StrategyInput& in, RandomStream& rng) -> Result<std::vector<Note>> {
        const double phi = 1.6180339887498949;
        int spread = static_cast<int>(in.param("spread"));
        auto word = gen::seq::fibonacciWord(256);
        int mid = (in.low + in.high) / 2;
        int tonic = mid - theory::pc(mid - in.ctx.key.tonic);
        auto scale = in.ctx.scale();
        double offset = rng.uniform();
        std::vector<Note> out;
        Tick t = in.ctx.barTick(in.startBar), end = in.ctx.barTick(in.startBar + in.bars), beat = in.ctx.beatTicks(in.startBar);
        for (std::size_t i = 0; t < end; ++i) {
            double frac = std::fmod(offset + double(i) * phi, 1.0);
            int degree = static_cast<int>(frac * spread) - spread / 2;
            Tick d = word[i % word.size()] == 0 ? beat / 2 : beat;
            out.push_back({0, t, std::min(d, end - t), theory::degreeToPitch(degree, tonic, scale), 75 + (word[i % word.size()] ? 15 : 0)});
            t += d;
        }
        return out;
    };
}

}  // namespace mg::lab
