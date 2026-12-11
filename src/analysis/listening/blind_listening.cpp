// MG-284 blind listening protocol tooling: stimulus preparation (same renderer, trim, fade, RMS matching),
// blinding codes and sealed key, per-rater randomized schedules without consecutive shared prompts, rating forms,
// filled-form import and long-format data export. Pure C++20, no Qt, no network. Never fabricates participants.
#include "midigenesis/analysis/blind_listening.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <tuple>
#include <filesystem>
#include <set>
#include <sstream>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/random.h"
#include "midigenesis/midi/smf.h"

namespace mg::blind {

namespace {
namespace fs = std::filesystem;
constexpr const char* kCodeAlphabet = "CDFGHJKLMNPQRTVWXY3479";  // no vowels, no 0/1/2/5/6/8: codes never spell arm ids
constexpr int kCodeLength = 6;

std::string raterId(int i) { char b[16]; std::snprintf(b, sizeof b, "R%03d", i + 1); return b; }

double toDb(double lin) { return lin > 1e-6 ? 20.0 * std::log10(lin) : -120.0; }

double peakOf(const audio::Buffer& b) { double p = 0; for (float s : b.samples) p = std::max(p, static_cast<double>(std::abs(s))); return p; }

std::string csvField(const std::string& s) {
    if (s.find_first_of(",\"\n\r") == std::string::npos) return s;
    std::string o = "\"";
    for (char c : s) { if (c == '"') o += '"'; o += c; }
    return o + "\"";
}

std::vector<std::string> splitCsvLine(const std::string& line) {
    std::vector<std::string> out;
    std::string cur;
    bool q = false;
    for (std::size_t i = 0; i < line.size(); ++i) {
        const char c = line[i];
        if (q) {
            if (c == '"' && i + 1 < line.size() && line[i + 1] == '"') { cur += '"'; ++i; }
            else if (c == '"') q = false;
            else cur += c;
        } else if (c == '"') q = true;
        else if (c == ',') { out.push_back(cur); cur.clear(); }
        else cur += c;
    }
    out.push_back(cur);
    return out;
}

std::vector<std::string> lines(const std::string& text) {
    std::vector<std::string> v;
    std::string cur;
    for (char c : text) {
        if (c == '\n') { if (!cur.empty() && cur.back() == '\r') cur.pop_back(); v.push_back(cur); cur.clear(); }
        else cur += c;
    }
    if (!cur.empty()) { if (cur.back() == '\r') cur.pop_back(); v.push_back(cur); }
    return v;
}

// Can the multiset `left` (prompt -> count, m items in total) follow an item of prompt `prev` without two
// neighbours sharing a prompt? A prompt may fill at most ceil(m/2) slots, and the previous prompt at most floor(m/2).
bool feasible(const std::map<std::string, std::size_t>& left, std::size_t m, const std::string& prev) {
    for (const auto& [p, c] : left) {
        const std::size_t cap = p == prev ? m / 2 : (m + 1) / 2;
        if (c > cap) return false;
    }
    return true;
}

// Fisher-Yates shuffle with the project RNG, then a greedy rebuild that takes, at each position, the first
// remaining stimulus (in shuffled order) whose prompt differs from the previous one and keeps the rest feasible.
// Returns false when no order without consecutive shared prompts exists.
bool orderFor(std::vector<const PreparedStimulus*>& v, RandomStream& rng) {
    for (std::size_t i = v.size(); i > 1; --i) std::swap(v[i - 1], v[static_cast<std::size_t>(rng.below(i))]);
    std::map<std::string, std::size_t> left;
    for (auto* s : v) ++left[s->promptId];
    if (!feasible(left, v.size(), std::string())) return false;
    std::vector<const PreparedStimulus*> rest = v, out;
    while (!rest.empty()) {
        const std::string prev = out.empty() ? std::string() : out.back()->promptId;
        std::size_t pick = rest.size();
        for (std::size_t i = 0; i < rest.size(); ++i) {
            const std::string& q = rest[i]->promptId;
            if (!out.empty() && q == prev) continue;
            --left[q];
            const bool ok = feasible(left, rest.size() - 1, q);
            ++left[q];
            if (ok) { pick = i; break; }
        }
        if (pick == rest.size()) return false;
        --left[rest[pick]->promptId];
        out.push_back(rest[pick]);
        rest.erase(rest.begin() + static_cast<std::ptrdiff_t>(pick));
    }
    v = out;
    return true;
}
}  // namespace

const std::vector<RatingScale>& preregisteredScales() {
    static const std::vector<RatingScale> s = {
        {"R1", "How coherent does this piece sound as a whole?", kRatingLevels},
        {"R2", "How well does this piece match its written description?", kRatingLevels},
    };
    return s;
}

std::string orderModeName(OrderMode m) { return m == OrderMode::Independent ? "independent" : "reverse_pairs"; }

Status validateDesign(const StudyDesign& d) {
    auto bad = [](const std::string& m) { return Status::fail("blind.bad_design", m); };
    if (d.prompts.empty() || d.prompts.size() > 200) return bad("1..200 prompts are required");
    if (d.arms.size() < 2 || d.arms.size() > 8) return bad("2..8 arms are required");
    if (d.seeds.empty() || d.seeds.size() > 10) return bad("1..10 seeds are required");
    if (d.raters < 1 || d.raters > kMaxRaters) return bad("1..500 rater slots are required");
    if (!(d.trimSeconds >= 1.0 && d.trimSeconds <= 600.0)) return bad("trimSeconds must be 1..600");
    if (!(d.targetRmsDbfs >= -60.0 && d.targetRmsDbfs <= -6.0)) return bad("targetRmsDbfs must be -60..-6");
    if (!(d.peakCeilingDbfs >= -20.0 && d.peakCeilingDbfs <= 0.0)) return bad("peakCeilingDbfs must be -20..0");
    if (!(d.fadeOutSeconds >= 0.0 && d.fadeOutSeconds <= 5.0 && d.fadeOutSeconds < d.trimSeconds)) return bad("fadeOutSeconds must be 0..5 and shorter than the trim");
    std::set<std::string> ids;
    for (const auto& p : d.prompts) {
        if (p.id.empty() || p.id.size() > 32 || p.text.empty() || p.text.size() > 1000) return bad("prompt ids 1..32 chars and texts 1..1000 chars are required");
        if (!ids.insert(p.id).second) return bad("duplicate prompt id '" + p.id + "'");
    }
    std::set<std::string> arms(d.arms.begin(), d.arms.end());
    if (arms.size() != d.arms.size()) return bad("duplicate arm id");
    for (const auto& a : d.arms) if (a.empty() || a.size() > 32) return bad("arm ids must be 1..32 characters");
    if (std::set<std::uint64_t>(d.seeds.begin(), d.seeds.end()).size() != d.seeds.size()) return bad("duplicate seed");
    if (d.arms.size() * d.prompts.size() * d.seeds.size() > kMaxStimuli) return bad("more than 2000 stimuli");
    return okStatus();
}

double rmsDbfs(const audio::Buffer& b) {
    if (b.samples.empty()) return -120.0;
    double s = 0;
    for (float x : b.samples) s += static_cast<double>(x) * x;
    return toDb(std::sqrt(s / static_cast<double>(b.samples.size())));
}

Result<PreparedStimulus> prepareStimulus(const StimulusSource& src, const StudyDesign& d) {
    using R = Result<PreparedStimulus>;
    if (auto st = validateDesign(d); !st) return st.error();
    std::size_t notes = 0;
    for (const auto& t : src.composition.tracks) notes += t.notes.size();
    if (notes == 0) return R::fail("blind.silent_stimulus", "stimulus " + src.arm + "/" + src.promptId + " has no notes and cannot be loudness-matched");
    audio::RenderOptions ro;
    ro.maxSeconds = std::max(d.trimSeconds + 5.0, 30.0);
    auto rendered = audio::render(src.composition, ro);
    if (!rendered) return R::fail("blind.render_failed", rendered.error().message);
    audio::Buffer b = std::move(rendered).take();
    const std::size_t frames = static_cast<std::size_t>(std::llround(d.trimSeconds * b.sampleRate));
    b.samples.resize(frames * static_cast<std::size_t>(b.channels), 0.0f);  // trim, or pad with silence
    const std::size_t fade = static_cast<std::size_t>(std::llround(d.fadeOutSeconds * b.sampleRate));
    for (std::size_t f = 0; f < fade && f < frames; ++f) {
        const double g = static_cast<double>(f) / static_cast<double>(std::max<std::size_t>(1, fade));
        const std::size_t frame = frames - 1 - f;
        for (int c = 0; c < b.channels; ++c) b.samples[frame * static_cast<std::size_t>(b.channels) + static_cast<std::size_t>(c)] *= static_cast<float>(g);
    }
    PreparedStimulus p;
    p.arm = src.arm;
    p.promptId = src.promptId;
    p.seed = src.seed;
    p.instrumentSet = audio::kInstrumentSetId;
    p.rmsBeforeDbfs = rmsDbfs(b);
    if (p.rmsBeforeDbfs <= -119.0) return R::fail("blind.silent_stimulus", "stimulus " + src.arm + "/" + src.promptId + " is silent and cannot be loudness-matched");
    double gainDb = d.targetRmsDbfs - p.rmsBeforeDbfs;
    const double peakDb = toDb(peakOf(b));
    if (peakDb + gainDb > d.peakCeilingDbfs) { gainDb = d.peakCeilingDbfs - peakDb; p.peakLimited = true; }
    const float g = static_cast<float>(std::pow(10.0, gainDb / 20.0));
    for (auto& s : b.samples) s *= g;
    p.gainDb = gainDb;
    p.rmsAfterDbfs = rmsDbfs(b);
    p.peakAfterDbfs = toDb(peakOf(b));
    p.seconds = b.seconds();
    p.audio = std::move(b);
    p.wavSha256 = sha256Hex(audio::encodeWav16(p.audio));
    return p;
}

Result<ExcerptAudio> cutExcerpt(const audio::Buffer& whole, const ExcerptOptions& o) {
    using R = Result<ExcerptAudio>;
    if (whole.channels < 1 || whole.sampleRate <= 0 || !(o.startSeconds >= 0) || !(o.lengthSeconds > 0) ||
        !(o.fadeInSeconds >= 0) || !(o.fadeOutSeconds >= 0) || o.fadeInSeconds + o.fadeOutSeconds > o.lengthSeconds)
        return R::fail("listen.bad_excerpt", "excerpt options or buffer out of range");
    const auto ch = static_cast<std::size_t>(whole.channels);
    const double rate = whole.sampleRate;
    ExcerptAudio e;
    e.startFrame = static_cast<std::size_t>(std::llround(o.startSeconds * rate));
    const auto frames = static_cast<std::size_t>(std::llround(o.lengthSeconds * rate));
    e.fadeInFrames = static_cast<std::size_t>(std::llround(o.fadeInSeconds * rate));
    e.fadeOutFrames = static_cast<std::size_t>(std::llround(o.fadeOutSeconds * rate));
    audio::Buffer& b = e.audio;
    b.sampleRate = whole.sampleRate;
    b.channels = whole.channels;
    b.samples.assign(frames * ch, 0.0f);
    const std::size_t have = whole.frames() > e.startFrame ? std::min(frames, whole.frames() - e.startFrame) : 0;
    std::copy_n(whole.samples.begin() + static_cast<std::ptrdiff_t>(std::min(e.startFrame, whole.frames()) * ch),
                have * ch, b.samples.begin());
    e.padFrames = frames - have;
    e.padSeconds = static_cast<double>(e.padFrames) / rate;
    for (std::size_t f = 0; f < e.fadeInFrames && f < frames; ++f) {
        const double g = static_cast<double>(f) / static_cast<double>(e.fadeInFrames);
        for (std::size_t c = 0; c < ch; ++c) b.samples[f * ch + c] = static_cast<float>(b.samples[f * ch + c] * g);
    }
    for (std::size_t f = 0; f < e.fadeOutFrames && f < frames; ++f) {  // MG-284's fade loop: last frame gain 0
        const double g = static_cast<double>(f) / static_cast<double>(std::max<std::size_t>(1, e.fadeOutFrames));
        const std::size_t frame = frames - 1 - f;
        for (std::size_t c = 0; c < ch; ++c) b.samples[frame * ch + c] *= static_cast<float>(g);
    }
    e.rmsBeforeDbfs = rmsDbfs(b);
    if (e.rmsBeforeDbfs <= o.silenceDbfs) {
        e.silent = true;
        e.rmsAfterDbfs = e.rmsBeforeDbfs;
        e.peakAfterDbfs = toDb(peakOf(b));
        return e;
    }
    double gainDb = o.targetRmsDbfs - e.rmsBeforeDbfs;
    const double peakDb = toDb(peakOf(b));
    if (peakDb + gainDb > o.peakCeilingDbfs) {
        gainDb = o.peakCeilingDbfs - peakDb;
        e.peakLimited = true;
    }
    const float g = static_cast<float>(std::pow(10.0, gainDb / 20.0));
    for (auto& s : b.samples) s *= g;
    e.gainDb = gainDb;
    e.rmsAfterDbfs = rmsDbfs(b);
    e.peakAfterDbfs = toDb(peakOf(b));
    for (float s : b.samples)
        if (std::abs(s) > 1.0f) return R::fail("listen.clipping", "a sample is beyond full scale after the gain");
    return e;
}

Result<StudyPackage> buildStudy(const StudyDesign& d, std::vector<PreparedStimulus> stimuli) {
    using R = Result<StudyPackage>;
    if (auto st = validateDesign(d); !st) return st.error();
    std::set<std::string> want, have;
    for (const auto& a : d.arms) for (const auto& p : d.prompts) for (auto s : d.seeds) want.insert(a + "\x1f" + p.id + "\x1f" + std::to_string(s));
    for (const auto& s : stimuli) {
        const std::string k = s.arm + "\x1f" + s.promptId + "\x1f" + std::to_string(s.seed);
        if (!want.count(k)) return R::fail("blind.incomplete_set", "stimulus " + s.arm + "/" + s.promptId + "/" + std::to_string(s.seed) + " is not part of the design");
        if (!have.insert(k).second) return R::fail("blind.incomplete_set", "duplicate stimulus " + s.arm + "/" + s.promptId + "/" + std::to_string(s.seed));
    }
    if (have.size() != want.size()) return R::fail("blind.incomplete_set", std::to_string(want.size() - have.size()) + " stimuli of the arm x prompt x seed design are missing");
    for (const auto& s : stimuli) {
        if (s.instrumentSet != stimuli.front().instrumentSet) return R::fail("blind.mixed_instruments", "all stimuli must use the same renderer and instrument set");
        if (s.audio.frames() != stimuli.front().audio.frames() || s.audio.sampleRate != stimuli.front().audio.sampleRate)
            return R::fail("blind.unequal_length", "all stimuli must have the same length and sample rate");
    }
    // Deterministic code assignment: stimuli in design order, codes drawn from the randomization seed.
    std::sort(stimuli.begin(), stimuli.end(), [](const PreparedStimulus& a, const PreparedStimulus& b) {
        return std::tie(a.arm, a.promptId, a.seed) < std::tie(b.arm, b.promptId, b.seed);
    });
    RandomStream rng(d.randomizationSeed);
    std::set<std::string> codes;
    const std::string alphabet = kCodeAlphabet;
    for (auto& s : stimuli) {
        std::string code;
        do {
            code.clear();
            for (int i = 0; i < kCodeLength; ++i) code += alphabet[static_cast<std::size_t>(rng.below(alphabet.size()))];
        } while (!codes.insert(code).second);
        s.code = code;
    }
    std::sort(stimuli.begin(), stimuli.end(), [](const PreparedStimulus& a, const PreparedStimulus& b) { return a.code < b.code; });
    StudyPackage pkg;
    pkg.design = d;
    pkg.stimuli = std::move(stimuli);
    std::map<std::string, std::string> promptText;
    for (const auto& p : d.prompts) promptText[p.id] = p.text;
    std::map<std::string, double> posSum;
    std::map<std::string, int> posCount;
    std::vector<const PreparedStimulus*> prev;
    for (int r = 0; r < d.raters; ++r) {
        std::vector<const PreparedStimulus*> order;
        if (d.order == OrderMode::ReversePairs && r % 2 == 1) {
            order.assign(prev.rbegin(), prev.rend());
        } else {
            for (const auto& s : pkg.stimuli) order.push_back(&s);
            RandomStream rr(d.randomizationSeed ^ (0x9E3779B97F4A7C15ull * static_cast<std::uint64_t>(r + 1)));
            if (!orderFor(order, rr)) return R::fail("blind.order_infeasible", "no order without consecutive shared prompts exists (one prompt holds more than half of the stimuli)");
        }
        prev = order;
        RaterSchedule sch;
        sch.rater = raterId(r);
        for (std::size_t i = 0; i < order.size(); ++i) {
            sch.trials.push_back({static_cast<int>(i) + 1, order[i]->code, order[i]->promptId, promptText[order[i]->promptId]});
            posSum[order[i]->arm] += static_cast<double>(i);
            ++posCount[order[i]->arm];
        }
        pkg.schedules.push_back(std::move(sch));
    }
    const double centre = (static_cast<double>(pkg.stimuli.size()) - 1.0) / 2.0;
    for (const auto& [arm, sum] : posSum) {
        const double m = sum / posCount[arm];
        pkg.meanPositionByArm[arm] = m;
        pkg.maxArmPositionImbalance = std::max(pkg.maxArmPositionImbalance, std::abs(m - centre));
    }
    return pkg;
}

Json manifestJson(const StudyPackage& p) {
    Json j = Json::object();
    j["schema"] = kManifestSchema;
    j["version"] = kProtocolVersion;
    j["studyId"] = p.design.studyId;
    j["preregistration"] = "docs/lab/engineering/protocol/preregistration-v1.json";
    j["preregistrationVersion"] = kPreregistrationVersion;
    j["participants"] = Json::array();
    j["raterSlots"] = p.design.raters;
    j["responses"] = "none collected by this tool; rater slots are placeholders, not participants";
    j["order"] = orderModeName(p.design.order);
    j["instrumentSet"] = p.stimuli.empty() ? std::string() : p.stimuli.front().instrumentSet;
    j["trimSeconds"] = p.design.trimSeconds;
    j["targetRmsDbfs"] = p.design.targetRmsDbfs;
    j["peakCeilingDbfs"] = p.design.peakCeilingDbfs;
    j["loudness"] = "RMS over the trimmed stimulus (not an ITU-R BS.1770 loudness measurement)";
    Json scales = Json::array();
    for (const auto& s : preregisteredScales()) { Json o = Json::object(); o["id"] = s.id; o["question"] = s.question; o["levels"] = s.levels; scales.push(o); }
    j["scales"] = scales;
    Json prompts = Json::array();
    for (const auto& pr : p.design.prompts) { Json o = Json::object(); o["id"] = pr.id; o["text"] = pr.text; prompts.push(o); }
    j["prompts"] = prompts;
    Json st = Json::array();
    for (const auto& s : p.stimuli) {
        Json o = Json::object();
        o["code"] = s.code;
        o["file"] = "stimuli/" + s.code + ".wav";
        o["promptId"] = s.promptId;
        o["seconds"] = s.seconds;
        o["rmsDbfs"] = s.rmsAfterDbfs;
        o["wavSha256"] = s.wavSha256;
        st.push(o);
    }
    j["stimuli"] = st;
    Json sch = Json::array();
    for (const auto& r : p.schedules) {
        Json o = Json::object();
        o["rater"] = r.rater;
        Json codes = Json::array();
        for (const auto& t : r.trials) codes.push(t.code);
        o["order"] = codes;
        sch.push(o);
    }
    j["schedules"] = sch;
    j["key"] = "sealed/key.json (open only after every rating form is locked)";
    return j;
}

Json keyJson(const StudyPackage& p) {
    Json j = Json::object();
    j["schema"] = kKeySchema;
    j["version"] = kProtocolVersion;
    j["studyId"] = p.design.studyId;
    j["sealed"] = "Open only after all ratings are locked (preregistration v1 blinding).";
    j["randomizationSeed"] = static_cast<std::uint64_t>(p.design.randomizationSeed);
    Json arr = Json::array();
    for (const auto& s : p.stimuli) {
        Json o = Json::object();
        o["code"] = s.code; o["arm"] = s.arm; o["promptId"] = s.promptId; o["seed"] = static_cast<std::uint64_t>(s.seed);
        o["rmsBeforeDbfs"] = s.rmsBeforeDbfs; o["gainDb"] = s.gainDb; o["peakLimited"] = s.peakLimited;
        arr.push(o);
    }
    j["stimuli"] = arr;
    return j;
}

std::string ratingFormCsv(const StudyPackage& p, const std::string& rater) {
    std::ostringstream o;
    o << "# MidiGenesis blind listening rating form; study " << p.design.studyId << "; rater slot " << rater << "\n";
    o << "# provenance: owner-run\n";
    for (const auto& s : preregisteredScales()) o << "# " << s.id << ": " << s.question << " (1 = not at all, " << s.levels << " = completely)\n";
    o << "rater,position,code,file,prompt,R1,R2\n";
    for (const auto& r : p.schedules) {
        if (r.rater != rater) continue;
        for (const auto& t : r.trials)
            o << rater << ',' << t.position << ',' << t.code << ",stimuli/" << t.code << ".wav," << csvField(t.promptText) << ",,\n";
    }
    return o.str();
}

Status writeStudyPackage(const StudyPackage& p, const std::string& dir) {
    std::error_code ec;
    const fs::path root = pathFromUtf8(dir);
    for (const char* sub : {"stimuli", "forms", "sealed"}) fs::create_directories(root / sub, ec);
    if (auto st = writeTextAtomic(pathToUtf8(root / "manifest.json"), manifestJson(p).dump(1), false); !st) return st;
    if (auto st = writeTextAtomic(pathToUtf8(root / "sealed" / "key.json"), keyJson(p).dump(1), false); !st) return st;
    for (const auto& s : p.stimuli)
        if (auto st = midi::writeFileAtomic(pathToUtf8(root / "stimuli" / (s.code + ".wav")), audio::encodeWav16(s.audio)); !st) return st;
    for (const auto& r : p.schedules)
        if (auto st = writeTextAtomic(pathToUtf8(root / "forms" / (r.rater + ".csv")), ratingFormCsv(p, r.rater), false); !st) return st;
    return okStatus();
}

Result<ResponseSet> parseFilledForm(const StudyPackage& p, const std::string& rater, const std::string& csv) {
    using R = Result<ResponseSet>;
    auto bad = [&](const std::string& m) { return R::fail("blind.bad_form", "form of rater slot " + rater + ": " + m); };
    const RaterSchedule* sch = nullptr;
    for (const auto& r : p.schedules) if (r.rater == rater) sch = &r;
    if (!sch) return bad("unknown rater slot");
    ResponseSet rs;
    bool header = false;
    std::set<std::string> seen;
    for (const auto& line : lines(csv)) {
        if (line.empty()) continue;
        if (line[0] == '#') {
            const std::string tag = "# provenance: ";
            if (line.rfind(tag, 0) == 0) rs.provenance = line.substr(tag.size());
            continue;
        }
        auto f = splitCsvLine(line);
        if (!header) {
            if (line != "rater,position,code,file,prompt,R1,R2") return bad("unexpected header");
            header = true;
            continue;
        }
        if (f.size() != 7) return bad("row needs 7 fields");
        if (f[0] != rater) return bad("row belongs to rater '" + f[0] + "'");
        Rating r;
        r.rater = rater;
        r.code = f[2];
        try { r.position = std::stoi(f[1]); } catch (...) { return bad("bad position"); }
        const TrialEntry* t = nullptr;
        for (const auto& e : sch->trials) if (e.code == r.code) t = &e;
        if (!t || t->position != r.position) return bad("code '" + r.code + "' is not at position " + f[1] + " of this schedule");
        if (!seen.insert(r.code).second) return bad("code '" + r.code + "' rated twice");
        for (std::size_t k = 0; k < 2; ++k) {
            const std::string& cell = f[5 + k];
            if (cell.size() != 1 || cell[0] < '1' || cell[0] > '0' + kRatingLevels) return bad("rating '" + cell + "' for " + r.code + " must be an integer 1..7");
            r.scores[preregisteredScales()[k].id] = cell[0] - '0';
        }
        rs.ratings.push_back(r);
    }
    if (!header) return bad("missing header");
    if (rs.provenance != "owner-run" && rs.provenance != "synthetic-test") return bad("provenance must be 'owner-run' or 'synthetic-test'");
    if (seen.size() != sch->trials.size()) return bad(std::to_string(sch->trials.size() - seen.size()) + " stimuli are not rated");
    return rs;
}

Result<DataExport> exportData(const StudyPackage& p, const std::vector<ResponseSet>& responses) {
    using R = Result<DataExport>;
    std::map<std::string, const ResponseSet*> byRater;
    for (const auto& rs : responses) {
        if (rs.ratings.empty()) continue;
        if (!byRater.emplace(rs.ratings.front().rater, &rs).second) return R::fail("blind.duplicate_rater", "two response sets for rater slot " + rs.ratings.front().rater);
    }
    for (const auto& sch : p.schedules) {
        auto it = byRater.find(sch.rater);
        if (it == byRater.end() || it->second->ratings.size() != sch.trials.size())
            return R::fail("blind.not_locked", "rater slot " + sch.rater + " has no complete, locked form; the key stays sealed");
    }
    std::map<std::string, const PreparedStimulus*> byCode;
    for (const auto& s : p.stimuli) byCode[s.code] = &s;
    DataExport out;
    std::set<std::string> provs;
    std::ostringstream csv;
    csv << "rater,position,code,arm,prompt,seed,R1,R2\n";
    Json rows = Json::array();
    for (const auto& sch : p.schedules) {
        const ResponseSet& rs = *byRater.at(sch.rater);
        provs.insert(rs.provenance);
        std::vector<Rating> sorted = rs.ratings;
        std::sort(sorted.begin(), sorted.end(), [](const Rating& a, const Rating& b) { return a.position < b.position; });
        for (const auto& r : sorted) {
            const PreparedStimulus* s = byCode.at(r.code);
            csv << r.rater << ',' << r.position << ',' << r.code << ',' << csvField(s->arm) << ',' << csvField(s->promptId) << ',' << s->seed << ','
                << r.scores.at("R1") << ',' << r.scores.at("R2") << '\n';
            Json o = Json::object();
            o["rater"] = r.rater; o["position"] = r.position; o["code"] = r.code; o["arm"] = s->arm; o["prompt"] = s->promptId;
            o["seed"] = static_cast<std::uint64_t>(s->seed); o["R1"] = r.scores.at("R1"); o["R2"] = r.scores.at("R2"); o["provenance"] = rs.provenance;
            rows.push(o);
            ++out.ratings;
        }
        ++out.raters;
    }
    out.provenance = provs.size() == 1 ? *provs.begin() : "mixed";
    out.humanEvidenceEligible = out.provenance == "owner-run";
    out.csv = csv.str();
    Json j = Json::object();
    j["schema"] = kDataSchema;
    j["version"] = kProtocolVersion;
    j["studyId"] = p.design.studyId;
    j["preregistrationVersion"] = kPreregistrationVersion;
    j["provenance"] = out.provenance;
    j["humanEvidenceEligible"] = out.humanEvidenceEligible;
    j["note"] = out.humanEvidenceEligible
                    ? "Owner-run ratings. Record them in docs/lab/engineering/protocol/human-evidence.json only through the owner's own study entry."
                    : "Not human evidence: contains synthetic test ratings. Never record these in docs/lab/engineering/protocol/human-evidence.json.";
    j["analysisPlan"] = "Preregistration v1: Wilcoxon signed-rank on paired (prompt, seed) differences of rater-mean ratings, Holm step-down across primary comparisons, rank-biserial effect sizes with bootstrap CIs (10000 resamples, seed 20261130).";
    j["raters"] = out.raters;
    j["ratings"] = out.ratings;
    j["rows"] = rows;
    out.json = j;
    return out;
}

}  // namespace mg::blind
