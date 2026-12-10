// MG-093 blind A/B listening sessions and MG-094 local preference learning.
#include "midigenesis/analysis/listening.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>

#include "midigenesis/core/project.h"

namespace mg::listening {

const std::vector<std::string>& ListeningSession::rubric() {
    static const std::vector<std::string> r = {"overall", "melody", "harmony", "rhythm", "originality", "production"};
    return r;
}

Result<ListeningSession> ListeningSession::create(const std::vector<Stimulus>& stimuli, int trials, std::uint64_t seed) {
    if (stimuli.size() < 2) return Result<ListeningSession>::fail("listen.too_few", "need at least two stimuli");
    if (trials < 1 || trials > 1000) return Result<ListeningSession>::fail("listen.bad_trials", "trials must be 1..1000");
    ListeningSession s;
    s.stimuli_ = stimuli;
    s.seed_ = seed;
    RandomStream rng(seed);
    for (std::size_t i = 0; i < stimuli.size(); ++i) {
        std::string tok;
        do { char buf[8]; std::snprintf(buf, sizeof buf, "%06llx", static_cast<unsigned long long>(rng.next() & 0xffffffull)); tok = buf; } while (s.tokenToStimulus_.count(tok));
        s.tokenToStimulus_[tok] = i;
    }
    std::vector<std::string> tokens;
    for (auto& [t, i] : s.tokenToStimulus_) tokens.push_back(t);
    std::vector<std::pair<std::string, std::string>> pairs;
    for (std::size_t a = 0; a < tokens.size(); ++a) for (std::size_t b = a + 1; b < tokens.size(); ++b) pairs.push_back({tokens[a], tokens[b]});
    std::vector<std::pair<std::string, std::string>> schedule;
    while (static_cast<int>(schedule.size()) < trials) {
        auto round = pairs;
        rng.shuffle(round);
        for (auto& p : round) { if (rng.chance(0.5)) std::swap(p.first, p.second); schedule.push_back(p); if (static_cast<int>(schedule.size()) == trials) break; }
    }
    for (int i = 0; i < trials; ++i) s.trials_.push_back({i, schedule[static_cast<std::size_t>(i)].first, schedule[static_cast<std::size_t>(i)].second});
    return s;
}

std::string ListeningSession::presentation(const std::string& token) const {
    auto it = tokenToStimulus_.find(token);
    if (it == tokenToStimulus_.end()) return "unknown";
    return "Sample " + token + " -> " + stimuli_[it->second].audioPath;
}

Status ListeningSession::record(const Choice& c) {
    if (c.trial < 0 || c.trial >= static_cast<int>(trials_.size())) return Status::fail("listen.bad_trial", "unknown trial");
    const auto& t = trials_[static_cast<std::size_t>(c.trial)];
    if (c.preferredToken != t.leftToken && c.preferredToken != t.rightToken) return Status::fail("listen.bad_choice", "preferred sample is not part of this trial");
    for (const auto& [k, v] : c.rubric) {
        if (std::find(rubric().begin(), rubric().end(), k) == rubric().end()) return Status::fail("listen.bad_rubric", "unknown rubric item '" + k + "'");
        if (v < 1 || v > 5) return Status::fail("listen.bad_rubric", "rubric scores are 1..5");
    }
    choices_.erase(std::remove_if(choices_.begin(), choices_.end(), [&](const Choice& x) { return x.trial == c.trial; }), choices_.end());
    choices_.push_back(c);
    return okStatus();
}

namespace {
Json choicesJson(const std::vector<Choice>& cs) {
    Json a = Json::array();
    for (const auto& c : cs) {
        Json e = Json::object();
        e["trial"] = c.trial; e["preferred"] = c.preferredToken; e["comment"] = c.comment;
        Json r = Json::object(); for (auto& [k, v] : c.rubric) r[k] = v;
        e["rubric"] = r;
        a.push(e);
    }
    return a;
}
Json trialsJson(const std::vector<Trial>& ts) {
    Json a = Json::array();
    for (const auto& t : ts) { Json e = Json::object(); e["index"] = t.index; e["left"] = t.leftToken; e["right"] = t.rightToken; a.push(e); }
    return a;
}
}  // namespace

Status ListeningSession::save(const std::string& path) const {
    Json j = Json::object();
    j["schema"] = "midigenesis.listening-session";
    j["seed"] = static_cast<std::int64_t>(seed_);
    Json st = Json::array();
    for (const auto& s : stimuli_) { Json e = Json::object(); e["candidate"] = s.candidateId; e["engine"] = s.engine; e["audio"] = s.audioPath; st.push(e); }
    j["stimuli"] = st;
    Json keys = Json::object();
    for (auto& [t, i] : tokenToStimulus_) keys[t] = static_cast<std::int64_t>(i);
    j["privateKey"] = keys;
    j["trials"] = trialsJson(trials_);
    j["choices"] = choicesJson(choices_);
    return writeTextAtomic(path, j.dump(1) + "\n");
}

Result<ListeningSession> ListeningSession::load(const std::string& path) {
    using R = Result<ListeningSession>;
    auto text = readText(path, 16 * 1024 * 1024);
    if (!text) return text.error();
    auto j = Json::parse(text.value());
    if (!j || j.value()["schema"].asString() != "midigenesis.listening-session") return R::fail("listen.bad_file", "not a listening session file");
    ListeningSession s;
    s.seed_ = static_cast<std::uint64_t>(j.value()["seed"].asInt());
    for (const auto& e : j.value()["stimuli"].asArray()) s.stimuli_.push_back({e["candidate"].asString(), e["engine"].asString(), e["audio"].asString()});
    for (const auto& [t, i] : j.value()["privateKey"].asObject()) {
        if (i.asInt() < 0 || i.asInt() >= static_cast<std::int64_t>(s.stimuli_.size())) return R::fail("listen.bad_file", "invalid key");
        s.tokenToStimulus_[t] = static_cast<std::size_t>(i.asInt());
    }
    for (const auto& e : j.value()["trials"].asArray()) s.trials_.push_back({static_cast<int>(e["index"].asInt()), e["left"].asString(), e["right"].asString()});
    for (const auto& e : j.value()["choices"].asArray()) {
        Choice c{static_cast<int>(e["trial"].asInt()), e["preferred"].asString(), {}, e["comment"].asString()};
        for (const auto& [k, v] : e["rubric"].asObject()) c.rubric[k] = static_cast<int>(v.asInt());
        if (auto st = s.record(c); !st) return st.error();
    }
    return s;
}

Json ListeningSession::exportAnonymized() const {
    Json j = Json::object();
    j["schema"] = "midigenesis.listening-results.anonymized";
    j["rubric"] = [] { Json a = Json::array(); for (auto& r : rubric()) a.push(r); return a; }();
    j["trials"] = trialsJson(trials_);
    j["choices"] = choicesJson(choices_);
    j["note"] = "Tokens are anonymized; engine identity and file paths are kept only in the local session file.";
    return j;
}

std::vector<std::pair<std::string, std::string>> ListeningSession::resolvedPairs() const {
    std::vector<std::pair<std::string, std::string>> out;
    for (const auto& c : choices_) {
        const auto& t = trials_[static_cast<std::size_t>(c.trial)];
        const std::string& loser = c.preferredToken == t.leftToken ? t.rightToken : t.leftToken;
        out.push_back({stimuli_[tokenToStimulus_.at(c.preferredToken)].candidateId, stimuli_[tokenToStimulus_.at(loser)].candidateId});
    }
    return out;
}

// ---------------- MG-094 ----------------
PreferenceModel::PreferenceModel(analysis::WeightProfile baseline) : baseline_(std::move(baseline)) {}

void PreferenceModel::train(const std::vector<std::pair<std::vector<analysis::MetricResult>, std::vector<analysis::MetricResult>>>& pairs, int epochs, double lr) {
    auto valueOf = [](const std::vector<analysis::MetricResult>& m, const std::string& id) {
        for (auto& r : m) if (r.id == id && !r.unknown) return r.value;
        return 0.0;
    };
    std::set<std::string> ids;
    for (auto& [a, b] : pairs) { for (auto& r : a) if (!r.unknown) ids.insert(r.id); for (auto& r : b) if (!r.unknown) ids.insert(r.id); }
    for (int e = 0; e < epochs; ++e) {
        std::map<std::string, double> grad;
        for (auto& [a, b] : pairs) {
            double z = 0;
            for (auto& id : ids) z += w_[id] * (valueOf(a, id) - valueOf(b, id));
            double p = 1.0 / (1.0 + std::exp(-z));
            for (auto& id : ids) grad[id] += (1.0 - p) * (valueOf(a, id) - valueOf(b, id));
        }
        for (auto& id : ids) w_[id] += lr * grad[id] / double(std::max<std::size_t>(1, pairs.size())) - lr * 0.001 * w_[id];  // small L2
    }
    trained_ += static_cast<int>(pairs.size());
}

double PreferenceModel::score(const std::vector<analysis::MetricResult>& m) const {
    double base = analysis::compositeScore(m, baseline_).score;
    double u = 0;
    for (const auto& r : m) { auto it = w_.find(r.id); if (it != w_.end() && !r.unknown) u += it->second * r.value; }
    return base + u;
}

void PreferenceModel::reset() { w_.clear(); trained_ = 0; }

Json PreferenceModel::exportJson() const {
    Json j = Json::object();
    j["schema"] = "midigenesis.preferences";
    j["baseline"] = baseline_.name;
    j["trainedPairs"] = trained_;
    Json w = Json::object(); for (auto& [k, v] : w_) w[k] = v;
    j["weights"] = w;
    j["note"] = "Stored locally only; never uploaded.";
    return j;
}

Status PreferenceModel::importJson(const Json& j) {
    if (!j.isObject() || j["schema"].asString() != "midigenesis.preferences") return Status::fail("prefs.bad_file", "not a preferences document");
    std::map<std::string, double> w;
    for (const auto& [k, v] : j["weights"].asObject()) { if (!v.isNumber() || !std::isfinite(v.asDouble())) return Status::fail("prefs.bad_file", "invalid weight"); w[k] = v.asDouble(); }
    w_ = std::move(w);
    trained_ = static_cast<int>(j["trainedPairs"].asInt());
    return okStatus();
}

}  // namespace mg::listening
