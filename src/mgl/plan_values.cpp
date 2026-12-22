#include "midigenesis/mgl/plan_values.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <map>
#include <set>

#include "midigenesis/core/time.h"
#include "midigenesis/mgl/lexer.h"

namespace mg::mgl {
namespace {

bool digit(char c) { return std::isdigit(static_cast<unsigned char>(c)) != 0; }
bool isWord(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '#'; }

struct Range {
    int first = 1, last = 0;
};

struct Block {
    std::size_t header = 0;  // token index of its keyword
    std::size_t open = 0;    // token index of '{'
};

class PlanText {
public:
    PlanText(std::string_view text, std::size_t word) {
        LexLimits limits;
        limits.maxDiagnostics = 1000000;
        t_ = lex(text, limits).tokens;
        if (!t_.empty() && t_.back().kind == TokenKind::EndOfInput) t_.pop_back();
        while (at_ < t_.size() && t_[at_].loc.offset < word) ++at_;
        findBlocks();
        readGlobals();
    }

    std::optional<PlanValues> values() const {
        if (at_ == 0) return std::nullopt;
        PlanValues v;
        if (const auto r = barPlace()) {
            v.bars = true;
            for (int b = r->first; b <= r->last; ++b) v.items.push_back(std::to_string(b));
            return v;
        }
        if (!durationPlace()) return std::nullopt;
        v.items = durations();
        return v;
    }

private:
    std::vector<Token> t_;
    std::size_t at_ = 0;  // index of the first token at or after the word being completed
    std::vector<Block> blocks_;
    std::size_t statement_ = 0;  // index of the first token of the statement around the caret
    std::int64_t ppq_ = 480;
    Rational meter_{1};                    // length of a bar in whole notes
    std::map<int, Rational> meterChanges_;  // by bar
    std::map<std::string, Range> sections_;  // song bars of each section
    int songBars_ = 0;

    bool key(std::size_t i, const char* word) const { return i < t_.size() && t_[i].kind == TokenKind::Keyword && t_[i].text == word; }
    bool is(std::size_t i, TokenKind k) const { return i < t_.size() && t_[i].kind == k; }
    int number(std::size_t i) const {
        return is(i, TokenKind::Integer) ? static_cast<int>(std::clamp<std::int64_t>(t_[i].intValue, 0, 100000)) : 0;
    }

    static bool startsStatement(const std::string& k) {
        static const std::set<std::string> top = {"COMPOSITION", "PPQ", "PICKUP", "KEY", "TEMPO", "METER", "SECTION",
                                                  "HARMONY", "THEME", "PHRASE", "TRACK", "PATCH"};
        return top.count(k) > 0;
    }

    void findBlocks() {
        for (std::size_t i = 0; i < at_; ++i) {
            const Token& tok = t_[i];
            if (tok.kind == TokenKind::LBrace) {
                blocks_.push_back({statement_, i});
                statement_ = i + 1;
            } else if (tok.kind == TokenKind::RBrace) {
                if (!blocks_.empty()) blocks_.pop_back();
                statement_ = i + 1;
            } else if (tok.kind == TokenKind::Semicolon) {
                statement_ = i + 1;
            } else if (blocks_.empty() && tok.kind == TokenKind::Keyword && startsStatement(tok.text) && !key(i - 1, "PATCH")) {
                statement_ = i;
            }
        }
    }

    static Rational fraction(const std::string& s) {
        const auto slash = s.find('/');
        const auto read = [](const std::string& x) { return x.empty() || x.size() > 6 || !std::all_of(x.begin(), x.end(), digit) ? 0 : std::stoi(x); };
        const int n = slash == std::string::npos ? 0 : read(s.substr(0, slash));
        const int d = slash == std::string::npos ? 0 : read(s.substr(slash + 1));
        return n > 0 && d > 0 ? Rational(n, d) : Rational(1);
    }

    void readGlobals() {
        int depth = 0;
        for (std::size_t i = 0; i < t_.size(); ++i) {
            if (is(i, TokenKind::LBrace)) ++depth;
            if (is(i, TokenKind::RBrace)) depth = std::max(0, depth - 1);
            if (key(i, "SECTION") && i + 3 < t_.size() && is(i + 2, TokenKind::Integer) && (key(i + 3, "BARS") || key(i + 3, "BAR"))) {
                const int bars = std::min(number(i + 2), 1024);
                sections_.emplace(t_[i + 1].text, Range{songBars_ + 1, songBars_ + bars});
                songBars_ += bars;
            }
            if (depth > 0 || i == 0) continue;
            if (key(i, "PPQ") && number(i + 1) > 0) ppq_ = number(i + 1);
            if (key(i, "METER") && is(i + 1, TokenKind::Fraction)) {
                if (key(i + 2, "AT") && key(i + 3, "BAR")) meterChanges_[number(i + 4)] = fraction(t_[i + 1].text);
                else meter_ = fraction(t_[i + 1].text);
            }
        }
    }

    Rational barLength(int bar) const {
        Rational r = meter_;
        for (const auto& [from, m] : meterChanges_)
            if (from <= bar) r = m;
        return r;
    }

    // Bars of the harmony written from token i on: elements between '|', a bracket group counts its bars times xN.
    int harmonyBars(std::size_t& i) const {
        int bars = 0;
        while (i < t_.size()) {
            if (is(i, TokenKind::LBracket)) {
                ++i;
                int inner = harmonyBars(i);
                if (is(i, TokenKind::RBracket)) ++i;
                if (i < t_.size() && t_[i].text.size() > 1 && t_[i].text.size() < 5 && t_[i].text[0] == 'x' &&
                    std::all_of(t_[i].text.begin() + 1, t_[i].text.end(), digit))
                    inner *= std::stoi(t_[i].text.substr(1));
                bars = std::min(bars + inner, 100000);
            } else if (!is(i, TokenKind::Pipe) && !is(i, TokenKind::RBracket) && !is(i, TokenKind::Semicolon) && !is(i, TokenKind::RBrace)) {
                ++bars;
            }
            while (i < t_.size() && !is(i, TokenKind::Pipe) && !is(i, TokenKind::RBracket) && !is(i, TokenKind::Semicolon) && !is(i, TokenKind::RBrace)) ++i;
            if (!is(i, TokenKind::Pipe)) return bars;
            ++i;
        }
        return bars;
    }

    // The bars that exist around the caret, and the bars that other statements beside the caret's own already use.
    std::optional<Range> barsHere() const {
        if (blocks_.empty()) return Range{1, songBars_};
        const std::size_t h = blocks_.back().header;
        if (key(h, "SECTION") || key(h, "IN")) {
            const auto s = h + 1 < t_.size() ? sections_.find(t_[h + 1].text) : sections_.end();
            if (s == sections_.end()) return std::nullopt;
            return Range{1, s->second.last - s->second.first + 1};
        }
        if (key(h, "PATCH")) {
            const int a = number(h + 4);
            return key(h + 3, "BARS") ? Range{a, number(h + 6)} : Range{a, a};
        }
        if (key(h, "HARMONY")) {
            std::size_t i = blocks_.back().open + 1;
            return Range{1, harmonyBars(i)};
        }
        return std::nullopt;
    }

    // Marks the bars that BAR n and BARS a..b name in the tokens [a, b).
    void markBars(std::size_t a, std::size_t b, std::set<int>& used) const {
        for (std::size_t i = a; i < b; ++i) {
            if (key(i, "BAR") && number(i + 1) > 0) used.insert(number(i + 1));
            if (key(i, "BARS") && number(i + 1) > 0)
                for (int n = number(i + 1); n <= std::min(number(i + 3), number(i + 1) + 1024); ++n) used.insert(n);
        }
    }

    std::set<int> usedBars() const {
        std::set<int> used;
        const bool top = blocks_.empty();
        const std::string word = top ? (statement_ < at_ ? t_[statement_].text : std::string()) : std::string();
        if (top ? (word != "TEMPO" && word != "METER") : !(key(blocks_.back().header, "SECTION") || key(blocks_.back().header, "HARMONY")))
            return used;  // a patch or a track may name a bar again
        std::size_t begin = top ? 0 : blocks_.back().open + 1;
        int depth = 0;
        for (std::size_t i = begin; i <= t_.size(); ++i) {
            const bool end = i == t_.size() || is(i, TokenKind::Semicolon) || is(i, TokenKind::RBrace) ||
                             (top && depth == 0 && i > begin && t_[i].kind == TokenKind::Keyword && startsStatement(t_[i].text));
            if (end && depth == 0) {
                const bool same = !top || key(begin, word.c_str());
                if (same && begin != statement_) markBars(begin, i, used);
                if (same && top && begin != statement_ && !key(begin + 2, "AT") && !key(begin + 3, "AT")) used.insert(1);  // TEMPO 100, METER 4/4
                if (i == t_.size() || (!top && is(i, TokenKind::RBrace))) break;
                begin = is(i, TokenKind::Semicolon) || is(i, TokenKind::RBrace) ? i + 1 : i;
            }
            if (is(i, TokenKind::LBrace)) ++depth;
            if (is(i, TokenKind::RBrace)) depth = std::max(0, depth - 1);
        }
        return used;
    }

    std::optional<Range> barPlace() const {
        const bool rangeEnd = at_ >= 3 && is(at_ - 1, TokenKind::DotDot) && is(at_ - 2, TokenKind::Integer) && key(at_ - 3, "BARS");
        const bool number1 = (key(at_ - 1, "BAR") || key(at_ - 1, "BARS")) && !(at_ >= 2 && is(at_ - 2, TokenKind::Integer));
        if (!rangeEnd && !number1) return std::nullopt;
        return rangeEnd ? lastBars(number(at_ - 2)) : firstBars();
    }

    std::optional<Range> firstBars() const { return barsHere(); }
    std::optional<Range> lastBars(int from) const {
        auto r = barsHere();
        if (r) r->first = std::max(r->first, from);
        return r;
    }

public:
    // The offered bars: those that exist and are free. The end of a range stops before the next used bar.
    void dropUsed(PlanValues& v) const {
        const std::set<int> used = usedBars();
        if (used.empty()) return;
        if (is(at_ - 1, TokenKind::DotDot)) {
            const auto stop = used.lower_bound(number(at_ - 2));
            if (stop != used.end()) std::erase_if(v.items, [&](const std::string& s) { return std::stoi(s) >= *stop; });
            return;
        }
        std::erase_if(v.items, [&](const std::string& s) { return used.count(std::stoi(s)) > 0; });
    }

private:
    bool durationPlace() const {
        if (key(at_ - 1, "REST") || key(at_ - 1, "PICKUP") || key(at_ - 1, "LENGTH") || key(at_ - 1, "RHYTHM")) return true;
        std::size_t i = at_;
        while (i > 0 && is(i - 1, TokenKind::Fraction)) --i;
        return i < at_ && i > 0 && key(i - 1, "RHYTHM");
    }

    // The length left for a note: from its AT position to the end of the patch region or of the section.
    std::optional<Rational> roomForNote() const {
        const auto here = barsHere();
        if (!here || blocks_.empty() || !key(at_ - 1, "LENGTH")) return std::nullopt;
        for (std::size_t i = statement_; i + 2 < at_; ++i) {
            if (!key(i, "AT") || !key(i + 1, "BAR")) continue;
            const int bar = number(i + 2);
            int offset = 0;  // section bars count from the section's own start
            if (key(blocks_.back().header, "IN")) offset = sections_.at(t_[blocks_.back().header + 1].text).first - 1;
            Rational left{0};
            for (int b = bar; b <= here->last; ++b) left = left + barLength(b + offset);
            if (key(i + 3, "BEAT") && i + 4 < at_) {
                const std::string& beat = t_[i + 4].text;
                const Rational position = is(i + 4, TokenKind::Fraction) ? fraction(beat) : Rational(std::max(1, number(i + 4)));
                left = left - (position - Rational(1)) * beatLength(bar + offset);
            }
            return left;
        }
        return std::nullopt;
    }

    // The length of a written duration in whole notes: 1/8. = 3/16, 1/8t = 1/12 (other forms count as written N/D).
    static Rational written(const std::string& s) {
        Rational r = fraction(s.substr(0, s.find_first_of(".t")));
        const auto dot = s.find('.');
        if (dot != std::string::npos) {
            Rational add = r;
            for (std::size_t i = dot; i < s.size() && s[i] == '.'; ++i) {
                add = add * Rational(1, 2);
                r = r + add;
            }
        }
        if (s.find('t') != std::string::npos) r = r * Rational(2, 3);
        return r;
    }

    Rational beatLength(int bar) const {
        std::string written;
        int best = 0;
        for (std::size_t i = 0; i + 1 < t_.size(); ++i) {
            if (!key(i, "METER") || !is(i + 1, TokenKind::Fraction)) continue;
            const int from = key(i + 2, "AT") ? number(i + 4) : 1;
            if (from <= bar && from >= best) {
                best = from;
                written = t_[i + 1].text;
            }
        }
        const auto slash = written.find('/');
        return slash == std::string::npos ? Rational(1, 4) : Rational(1, std::max(1, std::atoi(written.c_str() + slash + 1)));
    }

    std::vector<std::string> durations() const {
        const bool pickup = key(at_ - 1, "PICKUP");
        const Rational limit = meter_;
        // A theme's upbeat is its first notes and rests, not all of them, and a theme with its own METER has none.
        std::optional<std::set<std::pair<std::int64_t, std::int64_t>>> upbeats;
        if (pickup && !blocks_.empty()) {
            std::vector<Rational> rhythm;
            for (std::size_t i = blocks_.back().open + 1; i < t_.size() && !is(i, TokenKind::RBrace); ++i) {
                if (key(i, "METER")) return {};
                if (key(i, "RHYTHM"))
                    for (std::size_t j = i + 1; is(j, TokenKind::Fraction); ++j) rhythm.push_back(written(t_[j].text));
            }
            if (!rhythm.empty()) {
                upbeats.emplace();
                Rational sum{0};
                for (std::size_t k = 0; k + 1 < rhythm.size(); ++k) {
                    sum = sum + rhythm[k];
                    upbeats->insert({sum.num, sum.den});
                }
            }
        }
        const auto room = roomForNote();
        std::vector<std::pair<Rational, std::string>> out;  // from long to short
        for (const int d : {1, 2, 4, 8, 16, 32}) {
            const struct { const char* suffix; Rational factor; } forms[] = {{".", {3, 2}}, {"", {1}}, {"t", {2, 3}}};
            for (const auto& form : forms) {
                const Rational length = Rational(1, d) * form.factor;
                if ((length * Rational(4 * ppq_)).den != 1) continue;
                if (pickup && (*form.suffix == 't' || !(length < limit))) continue;
                if (upbeats && !upbeats->count({length.num, length.den})) continue;
                if (room && *room < length) continue;
                out.push_back({length, "1/" + std::to_string(d) + form.suffix});
            }
        }
        std::stable_sort(out.begin(), out.end(), [](const auto& a, const auto& b) { return b.first < a.first; });
        std::vector<std::string> names;
        for (auto& [length, name] : out) names.push_back(std::move(name));
        return names;
    }
};

}  // namespace

std::optional<PlanValues> planValuesAt(std::string_view text, std::size_t offset) {
    offset = std::min(offset, text.size());
    std::size_t word = offset;
    while (word > 0 && isWord(text[word - 1])) --word;
    std::size_t whole = offset;  // "1/8." or "1/": letters, digits, '/', '.' and ':'
    while (whole > 0 && (isWord(text[whole - 1]) || text[whole - 1] == '/' || text[whole - 1] == '.' || text[whole - 1] == ':')) --whole;
    if (whole < word && digit(text[whole]) && text.substr(whole, offset - whole).find('/') != std::string_view::npos) {
        if (auto v = PlanText(text, whole).values(); v && !v->bars) {
            v->from = whole;
            return v;
        }
    }
    const PlanText plan(text, word);
    auto v = plan.values();
    if (!v) return std::nullopt;
    v->from = word;
    if (v->bars) plan.dropUsed(*v);
    return v;
}

}  // namespace mg::mgl
