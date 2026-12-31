// Percussion specialist role (MG-209). See include/midigenesis/orchestration/percussion_specialist.h.
// GM percussion channel and key range follow the GM1 assignments already used by the project; register entry S086
// records that the official percussion table was not verified, and no such verification is claimed here. Grid timing
// follows the onset-grid view of rhythm (Toussaint, S021); microtiming tolerance is motivated by groove research
// (Witek et al., S020) without perceptual claims. The limb model (two hands, two feet; kick and pedal hi-hat are feet)
// is an original rule of thumb. Genre drum strategies come from the project's own genre profile catalog (MG-250); no
// recording, named pattern or artist style is used.
#include "midigenesis/orchestration/percussion_specialist.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>

#include "midigenesis/core/owned_bars.h"
#include "midigenesis/generators/genre_profiles.h"
#include "midigenesis/generators/math.h"
#include "specialist_util.h"

namespace mg::orch {

namespace {

double round4(double x) { return std::round(x * 10000.0) / 10000.0; }

std::string fmt2(double x) {
    std::string s = std::to_string(std::round(x * 100.0) / 100.0);
    return s.substr(0, s.find('.') + 3);
}

bool isDrumTrack(const Track& t) { return t.role == TrackRole::Drums || t.role == TrackRole::Percussion || t.channel == kPercussionChannel; }
bool isFoot(int key) { return key == 35 || key == 36 || key == 44; }
bool isTom(int key) { return key == 41 || key == 43 || key == 45 || key == 47 || key == 48 || key == 50; }

std::string keyList(const std::vector<int>& keys) {
    std::string s;
    for (int k : keys) s += (s.empty() ? "" : ", ") + std::to_string(k);
    return s;
}

// Playability findings for the hits of `t` in [r0, r1) (MG-5404: an early first hit counts in the bar it opens).
std::vector<PercFinding> playability(const Composition& c, const Track& t, Tick r0, Tick r1) {
    std::vector<PercFinding> out;
    auto add = [&](std::string code, Tick tick, std::vector<int> keys, std::string text) {
        PercFinding f;
        f.code = std::move(code);
        f.bar = detail::barOf(c, tick);
        f.track = t.name;
        f.keys = std::move(keys);
        f.tick = tick;
        const Section* s = detail::sectionAtBar(c, f.bar - 1);
        f.explanation = "Bar " + std::to_string(f.bar) + (s ? " (" + s->label + ")" : "") + ", " + t.name + ": " + text;
        out.push_back(std::move(f));
    };
    const OwnedBars range = ownedBars(c, r0, r1);
    std::vector<const Note*> hits;
    for (const auto& n : t.notes)
        if (range.contains(n)) hits.push_back(&n);
    if (hits.empty()) return out;
    if (t.channel != kPercussionChannel)
        add("perc.channel", hits.front()->start, {},
            "the track plays on MIDI channel " + std::to_string(t.channel + 1) + "; General MIDI percussion sounds only on channel 10.");
    const int ppq = c.timeMap.ppq();
    const Tick s16 = std::max(1, ppq / 4), s3 = std::max(1, ppq / 6), tol = ppq / 24;
    std::map<Tick, std::vector<int>> at;
    for (const Note* n : hits) {
        if (!isGmPercussionKey(n->pitch))
            add("perc.unmapped_key", n->start, {n->pitch}, "key " + std::to_string(n->pitch) + " is outside the General MIDI percussion keys 35..81.");
        const Tick in = c.timeMap.tickToBar(n->start).tickInBar;
        const Tick off = std::min({in % s16, s16 - in % s16, in % s3, s3 - in % s3});
        if (off > tol)
            add("perc.timing", n->start, {n->pitch},
                "key " + std::to_string(n->pitch) + " at tick " + std::to_string(n->start) + " is " + std::to_string(off) +
                    " ticks from the sixteenth and sixteenth-triplet grids (tolerance " + std::to_string(tol) + ").");
        at[n->start].push_back(n->pitch);
    }
    for (auto& [tick, keys] : at) {
        std::sort(keys.begin(), keys.end());
        std::vector<int> dups;
        for (std::size_t i = 1; i < keys.size(); ++i)
            if (keys[i] == keys[i - 1] && (dups.empty() || dups.back() != keys[i])) dups.push_back(keys[i]);
        if (!dups.empty()) add("perc.duplicate", tick, dups, "key " + keyList(dups) + " is struck twice at the same instant.");
        std::vector<int> u = keys;
        u.erase(std::unique(u.begin(), u.end()), u.end());
        std::vector<int> hands, feet;
        for (int k : u) (isFoot(k) ? feet : hands).push_back(k);
        if (hands.size() > 2)
            add("perc.limbs", tick, hands, std::to_string(hands.size()) + " hand-played instruments (" + keyList(hands) + ") at one instant; a player has two hands.");
        if (feet.size() > 2) add("perc.limbs", tick, feet, std::to_string(feet.size()) + " foot-played instruments (" + keyList(feet) + ") at one instant.");
        const bool closed = std::binary_search(u.begin(), u.end(), 42) || std::binary_search(u.begin(), u.end(), 44);
        if (closed && std::binary_search(u.begin(), u.end(), 46))
            add("perc.hihat", tick, {42, 46}, "a closed or pedal hi-hat and an open hi-hat sound together; one hi-hat cannot be open and closed at once.");
    }
    return out;
}

int hitsInBar(const Composition& c, const Track& t, int bar0, bool* tom = nullptr) {
    const Tick a = c.timeMap.barToTick(bar0), b = c.timeMap.barToTick(bar0 + 1);
    int n = 0;
    for (const auto& x : t.notes)
        if (x.start >= a && x.start < b) {
            ++n;
            if (tom && isTom(x.pitch)) *tom = true;
        }
    return n;
}

// Fill in the last bar of section `s` (spec Clarifications).
bool sectionFill(const Composition& c, const Track& t, const Section& s) {
    if (s.bars < 1) return false;
    bool tom = false;
    const int last = hitsInBar(c, t, s.startBar + s.bars - 1, &tom);
    if (tom) return true;
    if (s.bars < 2 || last == 0) return false;
    double others = 0;
    for (int b = s.startBar; b < s.startBar + s.bars - 1; ++b) others += hitsInBar(c, t, b);
    others /= (s.bars - 1);
    return others > 0 && last >= kFillFactor * others;
}

PercError bad(std::string code, std::string message) { return PercError{std::move(code), std::move(message)}; }

}  // namespace

bool isGmPercussionKey(int key) { return key >= 35 && key <= 81; }

PercReview analysePercussion(const Snapshot& snapshot, const PercOptions& options, const RoleContext& ctx) {
    PercReview rv;
    rv.provenance.role = kPercussionSpecialistRole;
    rv.fillIntentsMarked = options.markFillIntents;  // MG-2373: also on the no-drums refusal (empty fill_intents)
    const Composition& c = snapshot.project.score;
    std::vector<const Track*> drums;
    for (const auto& t : c.tracks)
        if (isDrumTrack(t) && (options.track.empty() || t.name == options.track)) drums.push_back(&t);
    if (drums.empty()) {
        rv.error = "orch.perc.no_drums";
        rv.playable = false;
        rv.summary = "No drum or percussion track to review.";
        return rv;
    }
    const int totalBars = std::max(1, c.totalBars());
    for (const Track* t : drums) {
        rv.drumTracks.push_back(t->name);
        for (int b = 0; b < totalBars; ++b) {
            PercBar pb;
            pb.track = t->name;
            pb.bar = b + 1;
            pb.hits = hitsInBar(c, *t, b);
            if (const Section* s = detail::sectionAtBar(c, b); s && b == s->startBar + s->bars - 1) {
                pb.sectionEnd = true;
                pb.fill = sectionFill(c, *t, *s);
            }
            rv.bars.push_back(pb);
        }
        auto fs = playability(c, *t, 0, std::max<Tick>(1, c.endTick() + 1));
        rv.findings.insert(rv.findings.end(), fs.begin(), fs.end());
    }
    std::stable_sort(rv.findings.begin(), rv.findings.end(), [](const PercFinding& a, const PercFinding& b) {
        if (a.bar != b.bar) return a.bar < b.bar;
        if (a.track != b.track) return a.track < b.track;
        return a.code < b.code;
    });
    if (rv.findings.size() > options.maxFindings) {
        rv.findings.resize(options.maxFindings);
        rv.truncated = true;
    }
    rv.playable = rv.findings.empty();
    if (options.markFillIntents) {  // MG-2373: report the fills the MG-209 rule found, apart from the findings
        for (const Track* t : drums)
            for (const auto& b : rv.bars) {
                if (b.track != t->name || !b.fill) continue;
                const Section* s = detail::sectionAtBar(c, b.bar - 1);
                PercFillIntent fi;
                fi.track = t->name;
                fi.bar = b.bar;
                fi.section = s ? s->label : std::string();
                bool tom = false;
                fi.hits = hitsInBar(c, *t, b.bar - 1, &tom);
                fi.reason = tom ? "toms" : "density";
                if (s && s->bars >= 2) {
                    double others = 0;
                    for (int x = s->startBar; x < s->startBar + s->bars - 1; ++x) others += hitsInBar(c, *t, x);
                    fi.othersMean = std::round(others / (s->bars - 1) * 100.0) / 100.0;
                }
                rv.fillIntents.push_back(std::move(fi));
            }
        std::stable_sort(rv.fillIntents.begin(), rv.fillIntents.end(), [](const PercFillIntent& a, const PercFillIntent& b) {
            if (a.bar != b.bar) return a.bar < b.bar;
            return a.track < b.track;
        });
        for (auto& f : rv.findings)
            f.inFill = std::any_of(rv.fillIntents.begin(), rv.fillIntents.end(),
                                   [&](const PercFillIntent& fi) { return fi.track == f.track && fi.bar == f.bar; });
    }
    int fills = 0, ends = 0;
    for (const auto& b : rv.bars)
        if (b.sectionEnd) {
            ++ends;
            fills += b.fill ? 1 : 0;
        }
    rv.summary = "Reviewed " + std::to_string(drums.size()) + " drum tracks: " + (rv.playable ? std::string("playable") : std::to_string(rv.findings.size()) + " playability findings") +
                 ", fills at " + std::to_string(fills) + " of " + std::to_string(ends) + " section ends.";
    if (ctx.provider) {
        Json brief = Json::object();
        brief["summary"] = rv.summary;
        Json fs = Json::array();
        for (std::size_t i = 0; i < rv.findings.size() && i < 40; ++i) {
            Json o = Json::object();
            o["code"] = rv.findings[i].code;
            o["bar"] = rv.findings[i].bar;
            o["track"] = rv.findings[i].track;
            fs.push(o);
        }
        brief["findings"] = fs;
        rv.commentary = detail::providerCommentary(ctx, "percussion specialist", brief, rv.provenance);
    }
    return rv;
}

Json percussionReviewToJson(const PercReview& r) {
    Json j = Json::object();
    Json dt = Json::array();
    for (const auto& t : r.drumTracks) dt.push(t);
    j["drum_tracks"] = dt;
    j["playable"] = r.playable;
    j["error"] = r.error;
    j["summary"] = r.summary;
    j["commentary"] = r.commentary;
    j["truncated"] = r.truncated;
    j["provenance"] = provenanceToJson(r.provenance);
    Json bs = Json::array();
    for (const auto& b : r.bars) {
        Json o = Json::object();
        o["track"] = b.track;
        o["bar"] = b.bar;
        o["hits"] = b.hits;
        o["section_end"] = b.sectionEnd;
        o["fill"] = b.fill;
        bs.push(o);
    }
    j["bars"] = bs;
    Json fs = Json::array();
    for (const auto& f : r.findings) {
        Json o = Json::object();
        o["code"] = f.code;
        o["severity"] = findingSeverityName(f.severity);
        o["bar"] = f.bar;
        o["track"] = f.track;
        Json ks = Json::array();
        for (int k : f.keys) ks.push(k);
        o["keys"] = ks;
        o["tick"] = static_cast<std::int64_t>(f.tick);
        o["explanation"] = f.explanation;
        if (r.fillIntentsMarked) o["in_fill"] = f.inFill;  // MG-2373
        fs.push(o);
    }
    j["findings"] = fs;
    if (r.fillIntentsMarked) {  // MG-2373
        Json fi = Json::array();
        for (const auto& x : r.fillIntents) {
            Json o = Json::object();
            o["track"] = x.track;
            o["bar"] = x.bar;
            o["section"] = x.section;
            o["reason"] = x.reason;
            o["hits"] = x.hits;
            o["others_mean"] = x.othersMean;
            fi.push(o);
        }
        j["fill_intents"] = fi;
    }
    return j;
}

PercResult proposeGrooves(const Snapshot& snapshot, const PercRequest& request, const RoleContext& ctx) {
    PercResult out;
    out.provenance.role = kPercussionSpecialistRole;
    auto fail = [&](std::string code, std::string message) {
        out.error = bad(std::move(code), std::move(message));
        return out;
    };
    const mgl::Project& base = snapshot.project;
    const Composition& c = base.score;
    if (request.candidates < 1 || request.candidates > kMaxPercCandidates) return fail("orch.perc.bad_request", "candidates must be 1..8");
    if (request.minHitsPerBar < 0 || request.maxHitsPerBar < 0 || (request.maxHitsPerBar > 0 && request.minHitsPerBar > request.maxHitsPerBar))
        return fail("orch.perc.bad_request", "the hits-per-bar range is invalid (0 = unbounded, minimum <= maximum)");
    const Track* drum = nullptr;
    for (const auto& t : c.tracks)
        if (request.track.empty() ? isDrumTrack(t) : t.name == request.track) {
            drum = &t;
            break;
        }
    if (!drum) return fail(request.track.empty() ? "orch.perc.no_drums" : "orch.perc.bad_request", "no drum track '" + request.track + "'");
    if (!isDrumTrack(*drum)) return fail("orch.perc.bad_request", "track '" + drum->name + "' is not a drum or percussion track");
    const mgl::TrackStmt* ts = detail::planTrack(base.plan, drum->name);
    if (!ts) return fail("orch.perc.bad_request", "the plan has no track '" + drum->name + "'");
    const auto sections = detail::planSections(base.plan);
    const bool known = std::any_of(sections.begin(), sections.end(), [&](const detail::PlanSection& s) { return s.name == request.section; });
    const Section* sec = detail::sectionByLabel(c, request.section);
    if (!known || !sec) return fail("orch.perc.bad_request", "the plan has no section '" + request.section + "'");
    std::string genreNote;
    if (!request.genre.empty()) {
        auto profile = gen::findGenreProfile(request.genre);
        if (!profile.ok()) return fail("orch.perc.bad_request", "unknown genre profile '" + request.genre + "'");
        for (const auto& r : profile.value().preset.roles)
            if (r.role == TrackRole::Drums) {
                out.genreStrategy = r.strategy;
                break;
            }
        if (out.genreStrategy.empty()) genreNote = "genre " + request.genre + " has no drum strategy, so the catalog drum strategies are used";
    }
    if (!detail::engineIn(*ts, request.section)) return fail("orch.perc.bad_request", "track '" + drum->name + "' does not play in section '" + request.section + "'");
    if (drum->locked) return fail("orch.perc.locked", "track '" + drum->name + "' is locked; only the user may unlock it");
    if (sec->locked) return fail("orch.perc.locked", "section '" + request.section + "' is locked; only the user may unlock it");

    const auto& registry = gen::GeneratorRegistry::builtin();
    const TrackRole role = drum->role == TrackRole::Percussion ? TrackRole::Percussion : TrackRole::Drums;
    auto compatible = [&](const gen::StrategyInfo& s) { return s.category == "drums" && std::find(s.roles.begin(), s.roles.end(), role) != s.roles.end(); };
    std::vector<std::string> strategies;
    if (!request.strategies.empty()) {
        for (const auto& id : request.strategies) {
            auto info = registry.info(id);
            if (!info.ok() || !compatible(info.value())) return fail("orch.perc.bad_request", "strategy '" + id + "' is not a registered drum strategy for this track");
            strategies.push_back(id);
        }
    } else {
        for (const auto& s : registry.list())
            if (compatible(s)) strategies.push_back(s.id);
        if (strategies.empty()) return fail("orch.perc.infeasible", "no drum strategy is registered");
        if (request.genre.empty()) {
            const std::size_t rot = static_cast<std::size_t>(ctx.seed % strategies.size());
            std::rotate(strategies.begin(), strategies.begin() + static_cast<std::ptrdiff_t>(rot), strategies.end());
        }
    }
    if (!out.genreStrategy.empty()) {
        auto it = std::find(strategies.begin(), strategies.end(), out.genreStrategy);
        if (it != strategies.end()) {
            std::rotate(strategies.begin(), it, it + 1);
        } else if (request.strategies.empty()) {
            genreNote = "the genre's drum strategy " + out.genreStrategy + " does not support this track";
        }
    }

    const Tick s0 = c.timeMap.barToTick(sec->startBar), s1 = c.timeMap.barToTick(sec->startBar + sec->bars);
    const OwnedBars own = ownedBars(c, s0, s1);  // MG-5404
    auto sectionHits = [&](const Composition& comp) {
        std::vector<Note> v;
        if (const Track* t = detail::trackByName(comp, drum->name))
            for (const auto& n : t->notes)
                if (own.contains(n)) v.push_back(n);
        return v;
    };
    auto distance = [](const std::vector<Note>& a, const std::vector<Note>& b) {
        std::set<std::pair<Tick, int>> ea, eb;
        for (const auto& n : a) ea.insert({n.start, n.pitch});
        for (const auto& n : b) eb.insert({n.start, n.pitch});
        std::set<std::pair<Tick, int>> u = ea;
        u.insert(eb.begin(), eb.end());
        if (u.empty()) return 0.0;
        std::size_t inter = 0;
        for (const auto& x : ea) inter += eb.count(x);
        return 1.0 - static_cast<double>(inter) / static_cast<double>(u.size());
    };
    const auto current = sectionHits(c);
    const int bars = std::max(1, sec->bars);
    const double currentMean = static_cast<double>(current.size()) / bars;
    double target = currentMean;
    if (request.minHitsPerBar > 0 && request.maxHitsPerBar > 0) target = (request.minHitsPerBar + request.maxHitsPerBar) / 2;
    else if (request.minHitsPerBar > 0) target = request.minHitsPerBar;
    else if (request.maxHitsPerBar > 0) target = request.maxHitsPerBar;
    const std::string currentEngine = detail::engineIn(*ts, request.section).value_or("");
    const std::size_t maxAttempts = 4 * request.candidates;
    for (std::size_t i = 0; i < maxAttempts && out.candidates.size() < request.candidates; ++i) {
        const std::string& id = strategies[i % strategies.size()];
        const std::uint64_t seed = ctx.seed + i / strategies.size();
        PercCandidate cand;
        cand.strategy = id;
        cand.seed = seed;
        cand.genreMatch = !out.genreStrategy.empty() && id == out.genreStrategy;
        if (currentEngine != id || drum->channel != kPercussionChannel) {
            mgl::TxOp op;
            op.kind = mgl::TxOpKind::AdjustTrack;
            op.track = drum->name;
            if (currentEngine != id) op.engine = id;
            if (drum->channel != kPercussionChannel) op.channel = 10;
            cand.transaction.ops.push_back(op);
        }
        mgl::TxOp regen;
        regen.kind = mgl::TxOpKind::RegeneratePhrase;
        regen.track = drum->name;
        regen.section = request.section;
        regen.seed = seed;
        cand.transaction.ops.push_back(regen);
        const std::string tag = id + " seed " + std::to_string(seed);
        const auto dry = detail::dryRun(base, cand.transaction);
        if (!dry.ok) {
            out.dropped.push_back(tag + ": " + dry.failure);
            continue;
        }
        const Composition& rc = dry.project.score;
        const Track* rt = detail::trackByName(rc, drum->name);
        cand.hits = sectionHits(rc);
        if (cand.hits.empty()) {
            out.dropped.push_back(tag + ": no hits in the section");
            continue;
        }
        const auto problems = playability(rc, *rt, s0, s1);
        if (!problems.empty()) {
            out.dropped.push_back(tag + ": not playable (" + problems.front().code + ": " + problems.front().explanation + ")");
            continue;
        }
        cand.meanHitsPerBar = round4(static_cast<double>(cand.hits.size()) / bars);
        if ((request.minHitsPerBar > 0 && cand.meanHitsPerBar < request.minHitsPerBar) || (request.maxHitsPerBar > 0 && cand.meanHitsPerBar > request.maxHitsPerBar)) {
            out.dropped.push_back(tag + ": " + fmt2(cand.meanHitsPerBar) + " hits per bar is outside the requested range");
            continue;
        }
        const Section* rsec = detail::sectionByLabel(rc, request.section);
        cand.fill = rsec && sectionFill(rc, *rt, *rsec);
        if (request.fill && !cand.fill) {
            out.dropped.push_back(tag + ": no fill in the section's last bar");
            continue;
        }
        cand.distanceToCurrent = round4(distance(cand.hits, current));
        if (cand.distanceToCurrent < kMinPercDistance) {
            out.dropped.push_back(tag + ": too close to the current part");
            continue;
        }
        if (std::any_of(out.candidates.begin(), out.candidates.end(), [&](const PercCandidate& o) { return distance(cand.hits, o.hits) < kMinPercDistance; })) {
            out.dropped.push_back(tag + ": too close to an earlier candidate");
            continue;
        }
        const double fit = target > 0 ? std::clamp(1.0 - std::abs(cand.meanHitsPerBar - target) / std::max(target, 1.0), 0.0, 1.0) : 1.0;
        cand.score = round4(0.4 * (cand.genreMatch ? 1.0 : 0.0) + 0.3 * fit + 0.3 * (cand.fill ? 1.0 : 0.0));
        cand.transaction.baseRevision = snapshot.contentRevision;
        cand.rationale = "percussion specialist: " + drum->name + " in section " + request.section + " with " + id + " (seed " + std::to_string(seed) + ")" +
                         (cand.genreMatch ? ", the drum strategy of genre " + request.genre : std::string()) + ": " + fmt2(cand.meanHitsPerBar) + " hits per bar, " +
                         (cand.fill ? "a fill in the last bar" : "no fill") + ", playable on channel 10 with GM keys and grid timing" +
                         (drum->channel != kPercussionChannel ? " (channel set to 10)" : "") + "." + (genreNote.empty() ? "" : " Note: " + genreNote + ".");
        out.candidates.push_back(std::move(cand));
    }
    for (std::size_t i = 0; i < out.candidates.size(); ++i)
        out.candidates[i].id = "perc-" + std::to_string(i + 1) + "-" + out.candidates[i].strategy + "-s" + std::to_string(out.candidates[i].seed);
    std::stable_sort(out.candidates.begin(), out.candidates.end(), [](const PercCandidate& a, const PercCandidate& b) { return a.score > b.score; });
    if (out.candidates.empty())
        out.error = bad("orch.perc.infeasible", "no drum part was playable, inside the range and distinct within " + std::to_string(maxAttempts) + " attempts");
    return out;
}

ChangeRequest percussionProposal(const Snapshot& snapshot, const PercCandidate& candidate) {
    ChangeRequest r = requestOn(snapshot, kPercussionSpecialistRole, ChangeKind::Transaction);
    r.transaction = candidate.transaction;
    r.transaction.baseRevision = snapshot.contentRevision;
    r.rationale = candidate.rationale.size() > 2000 ? candidate.rationale.substr(0, 2000) : candidate.rationale;
    return r;
}

}  // namespace mg::orch
