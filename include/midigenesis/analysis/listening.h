#pragma once
// Blind A/B listening sessions (MG-093) and local preference learning (MG-094). Choices are stored locally only.
#include <map>
#include <string>
#include <vector>

#include "midigenesis/analysis/analysis.h"

namespace mg::listening {

struct Stimulus { std::string candidateId; std::string engine; std::string audioPath; };  // engine is never shown
struct Trial { int index; std::string leftToken; std::string rightToken; };              // anonymized tokens
struct Choice { int trial; std::string preferredToken; std::map<std::string, int> rubric; std::string comment; };

class ListeningSession {
public:
    static Result<ListeningSession> create(const std::vector<Stimulus>& stimuli, int trials, std::uint64_t seed);
    const std::vector<Trial>& trials() const { return trials_; }
    // What a listener may see for a token: an anonymized label and the audio path (no engine, no candidate id).
    std::string presentation(const std::string& token) const;
    Status record(const Choice& c);
    const std::vector<Choice>& choices() const { return choices_; }
    Status save(const std::string& path) const;      // includes the private key (token -> candidate/engine) locally
    static Result<ListeningSession> load(const std::string& path);
    Json exportAnonymized() const;                    // tokens + choices + rubric only; no engine or candidate ids
    // Resolves choices to candidate ids (local analysis only).
    std::vector<std::pair<std::string, std::string>> resolvedPairs() const;  // (winner candidate, loser candidate)
    static const std::vector<std::string>& rubric();

private:
    std::vector<Stimulus> stimuli_;
    std::map<std::string, std::size_t> tokenToStimulus_;
    std::vector<Trial> trials_;
    std::vector<Choice> choices_;
    std::uint64_t seed_ = 0;
};

// Bradley-Terry style logistic model over metric feature differences.
class PreferenceModel {
public:
    explicit PreferenceModel(analysis::WeightProfile baseline);
    // pairs: (preferred metrics, rejected metrics)
    void train(const std::vector<std::pair<std::vector<analysis::MetricResult>, std::vector<analysis::MetricResult>>>& pairs, int epochs = 200, double lr = 0.5);
    double score(const std::vector<analysis::MetricResult>& m) const;  // baseline composite blended with learned utility
    void reset();
    Json exportJson() const;
    Status importJson(const Json& j);
    const std::map<std::string, double>& learned() const { return w_; }
    int trainedPairs() const { return trained_; }

private:
    analysis::WeightProfile baseline_;
    std::map<std::string, double> w_;
    int trained_ = 0;
};

}  // namespace mg::listening
