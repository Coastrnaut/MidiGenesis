// MG-1364: the tempo and mood words that brief redaction keeps. See include/midigenesis/ai/intent_words.h.
#include "midigenesis/ai/intent_words.h"

#include <algorithm>
#include <cctype>

namespace mg::ai {

const std::vector<std::string>& intentWords() {
    static const std::vector<std::string> words = {
        // tempo words
        "laid-back", "laid back", "slowly", "slow", "largo", "adagio", "up-tempo", "uptempo", "upbeat", "fast", "quick", "allegro",
        "presto", "mid-tempo", "midtempo", "medium tempo", "moderate", "moderato", "andante",
        // mood words
        "dark", "bright", "happy", "sad", "calm", "energetic", "melancholic", "uplifting", "tense", "dreamy", "nostalgic", "epic"};
    return words;
}

bool isIntentWord(std::string_view term) {
    std::string t(term);
    std::transform(t.begin(), t.end(), t.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (std::find(intentWords().begin(), intentWords().end(), t) != intentWords().end()) return true;
    // A tempo number: 2 or 3 digits, then "bpm" or " bpm".
    std::size_t d = 0;
    while (d < t.size() && std::isdigit(static_cast<unsigned char>(t[d]))) ++d;
    if (d < 2 || d > 3) return false;
    const std::string rest = t.substr(d);
    return rest == "bpm" || rest == " bpm";
}

}  // namespace mg::ai
