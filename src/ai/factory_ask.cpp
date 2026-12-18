// MG-3665: the batch request parser. See factory_ask.h.
#include "midigenesis/ai/factory_ask.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <charconv>
#include <cstdio>

#include "midigenesis/ai/brief.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"

namespace mg::ai {

namespace {
std::vector<std::string> splitWords(std::string_view s) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : s) {
        if (std::isspace(static_cast<unsigned char>(c))) {
            if (!cur.empty()) out.push_back(std::move(cur));
            cur.clear();
        } else {
            cur.push_back(c);
        }
    }
    if (!cur.empty()) out.push_back(std::move(cur));
    return out;
}

// Lower case, with leading and trailing punctuation removed ("Songs." -> "songs").
std::string bare(const std::string& w) {
    std::size_t a = 0, b = w.size();
    while (a < b && std::ispunct(static_cast<unsigned char>(w[a]))) ++a;
    while (b > a && std::ispunct(static_cast<unsigned char>(w[b - 1]))) --b;
    std::string out = w.substr(a, b - a);
    for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

// A count token: digits (any size, so 2000 is read and refused) or one..twenty.
std::optional<long long> countOf(const std::string& word) {
    static const std::array<const char*, 20> names = {"one",     "two",     "three",     "four",     "five",
                                                      "six",     "seven",   "eight",     "nine",     "ten",
                                                      "eleven",  "twelve",  "thirteen",  "fourteen", "fifteen",
                                                      "sixteen", "seventeen", "eighteen", "nineteen", "twenty"};
    if (word.empty()) return std::nullopt;
    if (std::all_of(word.begin(), word.end(), [](char c) { return c >= '0' && c <= '9'; })) {
        if (word.size() > 9) return 1'000'000'000LL;  // far out of range
        long long v = 0;
        std::from_chars(word.data(), word.data() + word.size(), v);
        return v;
    }
    for (std::size_t i = 0; i < names.size(); ++i)
        if (word == names[i]) return static_cast<long long>(i + 1);
    return std::nullopt;
}

const BatchKind* kindOf(const std::string& word, const std::vector<BatchKind>& kinds) {
    for (const auto& k : kinds)
        if (std::find(k.words.begin(), k.words.end(), word) != k.words.end()) return &k;
    return nullptr;
}

bool isRequestWord(const std::string& w) {
    static const std::array<const char*, 8> words = {"make", "write", "create", "generate", "compose", "give", "me", "please"};
    return std::any_of(words.begin(), words.end(), [&](const char* x) { return w == x; });
}
}  // namespace

std::vector<BatchKind> batchKinds() {
    std::vector<BatchKind> out;
    for (const auto& p : brief::profiles()) {
        BatchKind k{p.id, p.genreWords};
        if (std::find(k.words.begin(), k.words.end(), p.id) == k.words.end()) k.words.push_back(p.id);
        out.push_back(std::move(k));
    }
    return out;
}

Result<std::optional<BatchRequest>> parseBatchRequest(std::string_view sentence, const std::vector<BatchKind>& kinds) {
    const std::vector<std::string> words = splitWords(sentence);
    std::vector<std::string> low;
    low.reserve(words.size());
    for (const auto& w : words) low.push_back(bare(w));
    for (std::size_t i = 0; i < words.size(); ++i) {
        const auto n = countOf(low[i]);
        if (!n) continue;
        std::size_t k = i + 1;
        const BatchKind* kind = k < low.size() ? kindOf(low[k], kinds) : nullptr;
        if (!kind && i + 2 < low.size()) {
            k = i + 2;
            kind = kindOf(low[k], kinds);
        }
        if (!kind) continue;
        if (*n < 1 || *n > kBatchMaxCount)
            return Error{"factory.ask.count", "a batch is 1 to 1000 songs; " + words[i] + " was asked for, so nothing was planned"};
        // The kind's further words ("industrial metal") and "song"/"songs" belong to the kind, not the note.
        std::size_t end = k + 1;
        while (end < low.size() && std::find(kind->words.begin(), kind->words.end(), low[end]) != kind->words.end()) ++end;
        if (end < low.size() && (low[end] == "song" || low[end] == "songs")) ++end;
        std::vector<std::string> note;
        for (std::size_t j = 0; j < words.size(); ++j) {
            if (j == i || j == k || (j > k && j < end)) continue;
            if (j < i && isRequestWord(low[j])) continue;
            note.push_back(words[j]);
        }
        BatchRequest r;
        r.count = static_cast<int>(*n);
        r.profile = kind->profile;
        r.sentence = std::string(sentence);
        for (std::size_t j = 0; j < note.size(); ++j) r.note += (j ? " " : "") + note[j];
        return std::optional<BatchRequest>(std::move(r));
    }
    return std::optional<BatchRequest>();
}

Result<std::optional<BatchRequest>> parseBatchRequest(std::string_view sentence) { return parseBatchRequest(sentence, batchKinds()); }

int pilotSize(int n) { return std::max(0, std::min(kBatchPilot, n)); }

std::string runFolderName(std::int64_t epochSeconds, std::string_view profile, int n) {
    // UTC civil date from days since 1970-01-01 (Howard Hinnant's days_from_civil inverse); no platform time calls.
    std::int64_t days = epochSeconds / 86400, secs = epochSeconds % 86400;
    if (secs < 0) {
        secs += 86400;
        --days;
    }
    days += 719468;
    const std::int64_t era = (days >= 0 ? days : days - 146096) / 146097;
    const std::int64_t doe = days - era * 146097;
    const std::int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const std::int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const std::int64_t mp = (5 * doy + 2) / 153;
    const int day = static_cast<int>(doy - (153 * mp + 2) / 5 + 1);
    const int month = static_cast<int>(mp < 10 ? mp + 3 : mp - 9);
    const int year = static_cast<int>(yoe + era * 400 + (month <= 2 ? 1 : 0));
    char buf[40];
    std::snprintf(buf, sizeof buf, "%04d%02d%02d-%02d%02d%02d", year, month, day, static_cast<int>(secs / 3600),
                  static_cast<int>(secs % 3600 / 60), static_cast<int>(secs % 60));
    return std::string(buf) + "-" + std::string(profile) + "-" + std::to_string(n);
}

}  // namespace mg::ai
