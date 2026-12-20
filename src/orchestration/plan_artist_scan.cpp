// MG-1977 plan artist-name scan (see the header). Plain character comparisons, no regular expressions.
#include "midigenesis/orchestration/plan_artist_scan.h"

#include <algorithm>

namespace mg::orch {
namespace {

char lowerAscii(char c) { return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c; }
bool isBlank(char c) { return c == ' ' || c == '\t'; }
bool isWordChar(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'); }

std::string_view trimView(std::string_view s) {
    while (!s.empty() && (isBlank(s.front()) || s.front() == '\r' || s.front() == '\n')) s.remove_prefix(1);
    while (!s.empty() && (isBlank(s.back()) || s.back() == '\r' || s.back() == '\n')) s.remove_suffix(1);
    return s;
}

// An entry as its words, lower case (the spaces between them match any run of blanks).
std::vector<std::string> wordsOf(std::string_view entry) {
    std::vector<std::string> words;
    std::string cur;
    for (char c : entry) {
        if (isBlank(c)) {
            if (!cur.empty()) words.push_back(cur), cur.clear();
        } else {
            cur.push_back(lowerAscii(c));
        }
    }
    if (!cur.empty()) words.push_back(cur);
    return words;
}

// The length of the match of `words` in `line` starting at `at`, or 0 when it does not match there.
std::size_t matchAt(std::string_view line, std::size_t at, const std::vector<std::string>& words) {
    std::size_t i = at;
    for (std::size_t w = 0; w < words.size(); ++w) {
        if (w > 0) {
            if (i >= line.size() || !isBlank(line[i])) return 0;
            while (i < line.size() && isBlank(line[i])) ++i;
        }
        const std::string& word = words[w];
        if (line.size() - i < word.size()) return 0;
        for (std::size_t k = 0; k < word.size(); ++k)
            if (lowerAscii(line[i + k]) != word[k]) return 0;
        i += word.size();
    }
    return i - at;
}

struct Pattern {
    std::vector<std::string> words;
    bool phrase = false;
};

}  // namespace

const std::vector<std::string>& planImitationPhrases() {
    static const std::vector<std::string> v = {"in the style of", "in the manner of", "sounds like", "like the band", "like the song", "a cover of"};
    return v;
}

std::vector<std::string> artistDenyListFromText(std::string_view text) {
    std::vector<std::string> out;
    std::size_t start = 0;
    while (start <= text.size()) {
        std::size_t end = text.find('\n', start);
        if (end == std::string_view::npos) end = text.size();
        const std::string_view entry = trimView(text.substr(start, end - start));
        if (!entry.empty() && entry.front() != '#' && entry.size() >= 2) out.emplace_back(entry);
        start = end + 1;
    }
    return out;
}

std::vector<ArtistHit> scanPlanForArtists(std::string_view planText, const std::vector<std::string>& denyList) {
    std::vector<Pattern> patterns;
    for (const auto& p : planImitationPhrases()) patterns.push_back({wordsOf(p), true});
    for (const auto& e : denyList) {
        const std::string_view t = trimView(e);
        if (t.size() < 2) continue;
        auto words = wordsOf(t);
        if (!words.empty()) patterns.push_back({std::move(words), false});
    }
    std::vector<ArtistHit> hits;
    int lineNo = 0;
    std::size_t start = 0;
    while (start <= planText.size()) {
        std::size_t end = planText.find('\n', start);
        if (end == std::string_view::npos) end = planText.size();
        const std::string_view line = planText.substr(start, end - start);
        ++lineNo;
        for (std::size_t at = 0; at < line.size(); ++at) {
            if (at > 0 && isWordChar(line[at - 1])) continue;  // a match starts a word
            for (const auto& p : patterns) {
                const std::size_t len = matchAt(line, at, p.words);
                if (len == 0) continue;
                if (at + len < line.size() && isWordChar(line[at + len])) continue;  // and ends one
                ArtistHit h;
                h.line = lineNo;
                h.matched = std::string(line.substr(at, std::min(len, kMaxArtistHitBytes)));
                h.phrase = p.phrase;
                hits.push_back(std::move(h));
                break;  // one hit per position
            }
        }
        start = end + 1;
    }
    return hits;
}

}  // namespace mg::orch
