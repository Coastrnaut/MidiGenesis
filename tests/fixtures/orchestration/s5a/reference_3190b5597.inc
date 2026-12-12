constexpr std::size_t kPlanBound = 48000;     // canonical plan text (S1, S2, revised)
constexpr std::size_t kFactBound = 300;       // one guard fact
constexpr std::size_t kMaxFacts = 12;
constexpr const char* kS5aSystem =
    "You are the first-pass critic of one original song in MidiGenesis. You get its MGL plan and measured facts (guards, not "
    "quality judgements); facts marked ! are outside their band. Name at most 3 problems, each citing fact ids, with a "
    "concrete change to the plan. Never claim to have listened. Reply with one JSON object only: "
    "{\"findings\":[{\"facts\":[\"F1\"],\"problem\":string,\"change\":string}]}";
std::string bounded(std::string s, std::size_t n) {
    if (s.size() > n) s.resize(n);
    return s;
}
std::optional<double> metricValue(const std::vector<analysis::MetricResult>& ms, const std::string& id) {
    for (const auto& m : ms)
        if (m.id == id) return m.unknown || !std::isfinite(m.value) ? std::nullopt : std::optional<double>(m.value);
    return std::nullopt;
}
struct GuardSet {
    Json values = Json::object();
    std::vector<std::pair<std::string, bool>> facts;  // text, outside its band
    int flags = 0;
    double score = 0;
};
GuardSet measure(const Composition& c, double targetSeconds) {
    GuardSet g;
    const auto gate = analysis::hardGate(c, analysis::GateConfig{});
    std::int64_t gateErrors = 0;
    for (const auto& d : gate.diagnostics) gateErrors += d.severity == mg::Severity::Error ? 1 : 0;
    const auto ms = analysis::computeMetrics(c);
    const double seconds = c.timeMap.tickToSeconds(c.endTick());
    g.values["hard_gate_passed"] = gate.passed;
    g.values["hard_gate_reasons"] = gateErrors;
    g.values["bars"] = c.totalBars();
    g.values["seconds"] = seconds;
    g.values["target_seconds"] = targetSeconds;
    auto fact = [&](const std::string& text, bool out) {
        g.facts.emplace_back(bounded(text, kFactBound), out);
        g.flags += out ? 1 : 0;
    };
    fact("hard gate " + std::string(gate.passed ? "passed" : "failed") + " (" + std::to_string(gateErrors) + " reasons); band: pass", !gate.passed);
    const double dev = targetSeconds > 0 ? std::abs(seconds - targetSeconds) / targetSeconds : 0.0;
    fact("length " + std::to_string(c.totalBars()) + " bars = " + std::to_string(static_cast<int>(seconds)) + " s against " +
             std::to_string(static_cast<int>(targetSeconds)) + " s; band: within 10%",
         dev > 0.10);
    struct Band {
        const char* id;
        const char* name;
        double lo, hi;
    };
    const Band bands[] = {{"arrangement.register_collisions", "register collisions", 0.0, 0.20},
                          {"melody.stepwise_ratio", "melody stepwise ratio", 0.60, 0.75},
                          {"melody.interval_entropy", "melody interval entropy", 0.50, 1.0},
                          {"harmony.chord_tone_ratio", "chord-tone ratio", 0.90, 1.0},
                          {"longform.theme_recurrence", "theme recurrence", 0.30, 1.0},
                          {"melody.range_usage", "melody range usage", 0.0, 1.0}};
    double collisions = 0;
    for (const auto& b : bands) {
        const auto v = metricValue(ms, b.id);
        if (!v) {
            g.values[b.id] = Json();
            fact(std::string(b.name) + " unknown (not enough material)", false);
            continue;
        }
        g.values[b.id] = *v;
        if (std::string(b.id) == "arrangement.register_collisions") collisions = *v;
        char buf[64];
        std::snprintf(buf, sizeof buf, "%.3f (band %.2f..%.2f)", *v, b.lo, b.hi);
        fact(std::string(b.name) + " " + buf, *v < b.lo || *v > b.hi);
    }
    g.score = (gate.passed ? 100.0 : 0.0) - 10.0 * g.flags - collisions;
    g.values["flags"] = g.flags;
    g.values["score"] = g.score;
    return g;
}

std::vector<orch::CriticFact> factsFromS4(const Json& s4) {
    std::vector<orch::CriticFact> f;
    for (const auto& x : s4["facts"].asArray()) {
        if (f.size() >= kMaxFacts) break;
        f.push_back(orch::CriticFact{"F" + std::to_string(f.size() + 1), bounded(x["text"].asString(), kFactBound), x["flagged"].asBool()});
    }
    return f;
}
std::string factsText(const std::vector<orch::CriticFact>& facts) {
    std::string t;
    for (const auto& f : facts) t += f.id + (f.flagged ? " ! " : "   ") + f.text + "\n";
    return t;
}
struct Compiled {
    std::optional<Composition> score;
    std::vector<std::string> errors;
};
Compiled compilePlan(const std::string& text, std::uint64_t seed) {
    Compiled c;
    auto parsed = mgl::parseText(text);
    if (!parsed.ok()) {
        for (const auto& d : parsed.diagnostics)
            if (d.severity == mgl::Severity::Error && c.errors.size() < 5) c.errors.push_back(bounded(d.code + ": " + d.message, 200));
        if (c.errors.empty()) c.errors.push_back("mgl.parse");
        return c;
    }
    mgl::CompileOptions o;
    o.seed = seed;
    auto r = mgl::compile(*parsed.document, o);
    for (const auto& d : r.diagnostics)
        if (d.severity == mgl::Severity::Error && c.errors.size() < 5) c.errors.push_back(bounded(d.code + ": " + d.message, 200));
    c.score = std::move(r.composition);
    return c;
}
Json factsJson(const GuardSet& g) {
    Json fs = Json::array();
    for (const auto& [t, out] : g.facts) {
        Json f = Json::object();
        f["text"] = t;
        f["flagged"] = out;
        fs.push(f);
    }
    return fs;
}
