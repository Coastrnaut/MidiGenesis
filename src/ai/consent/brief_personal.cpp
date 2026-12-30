// MG-3450 personal details in the brief (see include/midigenesis/ai/brief_personal.h). Plain scanning over the bytes of
// the sentence: words are runs of letters, digits, apostrophes and hyphens (bytes above 127 count as letters).
#include "midigenesis/ai/brief_personal.h"

#include <algorithm>
#include <array>
#include <cctype>

#include "midigenesis/core/project.h"

namespace mg::ai::personal {

std::string kindName(Kind k) {
    switch (k) {
        case Kind::Name: return "name";
        case Kind::Health: return "health";
        case Kind::Place: return "place";
        case Kind::Contact: return "contact";
    }
    return "name";
}

std::string suggestion(Kind k) {
    switch (k) {
        case Kind::Name: return "[a name]";
        case Kind::Health: return "[a health detail]";
        case Kind::Place: return "[a place]";
        case Kind::Contact: return "[contact details]";
    }
    return "[a name]";
}

std::string choiceName(Choice c) {
    switch (c) {
        case Choice::Keep: return "keep";
        case Choice::Sanitise: return "sanitise";
        case Choice::Edit: return "edit";
        case Choice::Cancel: return "cancel";
    }
    return "cancel";
}

namespace {

struct Word {
    std::size_t begin = 0, end = 0;
    std::string lower;
    bool capital = false;  // starts with A-Z
};

bool wordByte(unsigned char c) { return std::isalnum(c) || c == '\'' || c == '-' || c >= 128; }

std::vector<Word> splitWords(std::string_view s) {
    std::vector<Word> out;
    std::size_t i = 0;
    while (i < s.size()) {
        if (!wordByte(static_cast<unsigned char>(s[i]))) {
            ++i;
            continue;
        }
        Word w;
        w.begin = i;
        while (i < s.size() && wordByte(static_cast<unsigned char>(s[i]))) ++i;
        // A trailing apostrophe or hyphen is punctuation, not part of the word.
        std::size_t e = i;
        while (e > w.begin && (s[e - 1] == '\'' || s[e - 1] == '-')) --e;
        if (e == w.begin) continue;
        w.end = e;
        w.capital = s[w.begin] >= 'A' && s[w.begin] <= 'Z';
        for (std::size_t k = w.begin; k < e; ++k) w.lower += static_cast<char>(std::tolower(static_cast<unsigned char>(s[k])));
        out.push_back(std::move(w));
    }
    return out;
}

bool oneOf(const std::string& w, std::initializer_list<const char*> list) {
    for (const char* x : list)
        if (w == x) return true;
    return false;
}

// True when only spaces lie between two words (a comma or full stop ends a name or a place).
bool spaceBetween(std::string_view s, const Word& a, const Word& b) {
    for (std::size_t k = a.end; k < b.begin; ++k)
        if (s[k] != ' ') return false;
    return true;
}

// A capitalised word that can be part of a name or a place: two or more bytes, not a music or common word.
bool properWord(const Word& w) {
    if (!w.capital || w.end - w.begin < 2) return false;
    return !oneOf(w.lower, {"i", "i'm", "the", "a", "an", "and", "in", "on", "at", "of", "for", "to", "with", "bpm", "verse",
                            "chorus", "bridge", "intro", "outro", "major", "minor", "street", "road", "lane"});
}

// Up to `max` capitalised words from index i joined only by spaces; returns the count (0 when none).
std::size_t properRun(std::string_view s, const std::vector<Word>& w, std::size_t i, std::size_t max) {
    std::size_t n = 0;
    while (i + n < w.size() && n < max && properWord(w[i + n]) && (n == 0 || spaceBetween(s, w[i + n - 1], w[i + n]))) ++n;
    return n;
}

void add(std::vector<Finding>& out, std::string_view s, Kind k, std::size_t begin, std::size_t end) {
    Finding f;
    f.kind = k;
    f.offset = begin;
    f.length = end - begin;
    f.words = std::string(s.substr(begin, end - begin));
    f.suggestion = suggestion(k);
    out.push_back(std::move(f));
}

bool relationWord(const std::string& w) {
    return oneOf(w, {"sister", "brother", "mother", "father", "mom", "mum", "dad", "son", "daughter", "wife", "husband",
                     "partner", "friend", "girlfriend", "boyfriend", "grandmother", "grandfather", "grandma", "grandpa",
                     "nan", "aunt", "uncle", "cousin", "niece", "nephew", "boss", "colleague", "neighbour", "neighbor",
                     "fiance", "fiancee", "teacher", "child", "baby"});
}

bool relationAdjective(const std::string& w) {
    return oneOf(w, {"late", "dear", "little", "best", "older", "younger", "big", "baby", "old", "eldest", "youngest"});
}

void scanNames(std::string_view s, const std::vector<Word>& w, std::vector<Finding>& out) {
    for (std::size_t i = 0; i < w.size(); ++i) {
        std::size_t next = 0;  // index of the first word after the cue
        if (w[i].lower == "my") {
            std::size_t j = i + 1;
            while (j < w.size() && relationAdjective(w[j].lower) && !relationWord(w[j].lower)) ++j;
            if (j < w.size() && relationWord(w[j].lower)) next = j + 1;
            // "my baby sister": "baby" is both; take the longest relation phrase.
            if (next && next < w.size() && relationWord(w[next].lower) && !properWord(w[next])) ++next;
        } else if (w[i].lower == "named") {
            next = i + 1;
        } else if (oneOf(w[i].lower, {"mr", "mrs", "ms", "dr"}) && w[i].capital) {
            next = i + 1;
        }
        if (!next || next >= w.size()) continue;
        if (!spaceBetween(s, w[next - 1], w[next]) && s[w[next - 1].end] != '.') continue;  // "Dr. Name" allowed
        const std::size_t n = properRun(s, w, next, 2);
        if (n) add(out, s, Kind::Name, w[next].begin, w[next + n - 1].end);
    }
}

void scanHealth(std::string_view s, const std::vector<Word>& w, std::vector<Finding>& out) {
    for (const auto& x : w)
        if (oneOf(x.lower, {"chemotherapy", "chemo", "radiotherapy", "cancer", "tumour", "tumor", "leukemia", "leukaemia",
                            "diabetes", "diabetic", "diagnosis", "diagnosed", "surgery", "depression", "depressed", "anxiety",
                            "dementia", "alzheimer's", "alzheimers", "hiv", "hospital", "hospice", "therapy", "therapist",
                            "illness", "disease", "pregnant", "pregnancy", "miscarriage", "rehab", "overdose", "seizure",
                            "seizures", "epilepsy", "asthma", "autism", "adhd", "ptsd", "bipolar", "schizophrenia",
                            "medication", "prescription", "insulin", "transplant", "dialysis", "terminal", "disability"}))
            add(out, s, Kind::Health, x.begin, x.end);
}

bool streetWord(const std::string& w) {
    return oneOf(w, {"street", "st", "road", "rd", "lane", "ln", "avenue", "ave", "drive", "court", "close", "way", "boulevard",
                     "blvd", "place", "terrace", "crescent"});
}

void scanPlaces(std::string_view s, const std::vector<Word>& w, std::vector<Finding>& out) {
    for (std::size_t i = 0; i < w.size(); ++i) {
        // Cues: live(s) in, living in, born in, from my home in.
        std::size_t next = 0;
        if (i + 1 < w.size() && w[i + 1].lower == "in" && oneOf(w[i].lower, {"live", "lives", "living", "born"})) next = i + 2;
        if (i + 3 < w.size() && w[i].lower == "from" && w[i + 1].lower == "my" && w[i + 2].lower == "home" && w[i + 3].lower == "in")
            next = i + 4;
        if (next && next < w.size()) {
            const std::size_t n = properRun(s, w, next, 3);
            if (n) add(out, s, Kind::Place, w[next].begin, w[next + n - 1].end);
        }
        // A street address: a house number, one to three capitalised words, a street word.
        const auto& num = w[i];
        if (!std::isdigit(static_cast<unsigned char>(s[num.begin])) || num.end - num.begin > 6) continue;
        std::size_t j = i + 1, caps = 0;
        while (j < w.size() && caps < 3 && w[j].capital && !streetWord(w[j].lower) && spaceBetween(s, w[j - 1], w[j])) ++j, ++caps;
        if (caps && j < w.size() && w[j].capital && streetWord(w[j].lower) && spaceBetween(s, w[j - 1], w[j]))
            add(out, s, Kind::Place, num.begin, w[j].end);
    }
}

bool emailLocal(unsigned char c) { return std::isalnum(c) || c == '.' || c == '_' || c == '%' || c == '+' || c == '-'; }
bool emailDomain(unsigned char c) { return std::isalnum(c) || c == '.' || c == '-'; }

void scanContacts(std::string_view s, std::vector<Finding>& out) {
    // E-mail: local@domain with a dot in the domain.
    for (std::size_t at = s.find('@'); at != std::string_view::npos; at = s.find('@', at + 1)) {
        std::size_t b = at, e = at + 1;
        while (b > 0 && emailLocal(static_cast<unsigned char>(s[b - 1]))) --b;
        while (e < s.size() && emailDomain(static_cast<unsigned char>(s[e]))) ++e;
        while (e > at + 1 && (s[e - 1] == '.' || s[e - 1] == '-')) --e;
        const std::string_view domain = s.substr(at + 1, e - at - 1);
        if (b < at && domain.find('.') != std::string_view::npos && domain.front() != '.') add(out, s, Kind::Contact, b, e);
    }
    // Phone: a run of digits and separators (space . - ( ) and a leading +) holding 7 to 15 digits; two groups of four
    // digits (a span of years such as 1999-2004) are not a phone.
    std::size_t i = 0;
    while (i < s.size()) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        const bool startsRun = std::isdigit(c) || ((c == '+' || c == '(') && i + 1 < s.size() && std::isdigit(static_cast<unsigned char>(s[i + 1])));
        if (!startsRun || (i > 0 && std::isalnum(static_cast<unsigned char>(s[i - 1])))) {
            ++i;
            continue;
        }
        std::size_t e = i, digits = 0, groups = 0;  // groups: runs of digits
        std::vector<std::size_t> groupSizes;
        bool inGroup = false;
        while (e < s.size()) {
            const unsigned char d = static_cast<unsigned char>(s[e]);
            if (std::isdigit(d)) {
                if (!inGroup) groupSizes.push_back(0), ++groups;
                ++groupSizes.back();
                inGroup = true;
                ++digits;
            } else if (d == ' ' || d == '.' || d == '-' || d == '(' || d == ')' || (d == '+' && e == i)) {
                inGroup = false;
            } else {
                break;
            }
            ++e;
        }
        std::size_t end = e;
        while (end > i && !std::isdigit(static_cast<unsigned char>(s[end - 1])) && s[end - 1] != ')') --end;
        const bool years = groups == 2 && groupSizes[0] == 4 && groupSizes[1] == 4;
        if (digits >= 7 && digits <= 15 && !years) add(out, s, Kind::Contact, i, end);
        i = std::max(e, i + 1);
    }
}

}  // namespace

Review scan(std::string_view sentence) {
    Review r;
    r.sentenceSha256 = sha256Hex(std::string(sentence));
    const auto words = splitWords(sentence);
    std::vector<Finding> all;
    scanNames(sentence, words, all);
    scanHealth(sentence, words, all);
    scanPlaces(sentence, words, all);
    scanContacts(sentence, all);
    // Longer spans first, then earlier; a span that overlaps a kept one is dropped. Then sorted by offset.
    std::stable_sort(all.begin(), all.end(), [](const Finding& a, const Finding& b) {
        return a.length != b.length ? a.length > b.length : a.offset < b.offset;
    });
    for (auto& f : all) {
        bool overlaps = false;
        for (const auto& k : r.findings) overlaps = overlaps || (f.offset < k.offset + k.length && k.offset < f.offset + f.length);
        if (!overlaps) r.findings.push_back(std::move(f));
    }
    std::sort(r.findings.begin(), r.findings.end(), [](const Finding& a, const Finding& b) { return a.offset < b.offset; });
    return r;
}

std::string sanitise(std::string_view sentence, const Review& review) {
    std::string out(sentence);
    for (auto it = review.findings.rbegin(); it != review.findings.rend(); ++it)
        if (it->field.empty() && it->offset + it->length <= out.size()) out.replace(it->offset, it->length, it->suggestion);
    return out;
}

// ---------------- MG-5360: a whole brief ----------------

namespace {

struct FreeText {
    const char* field;  // "" = the sentence
    std::string* text;
};

bool isChecksum(const std::string& s) {
    return s.size() == 64 && std::all_of(s.begin(), s.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); });
}

// The one list of the brief's texts that a person or an AI words freely. Every other text must be one of the profile's own
// words before Write goes on (brief::readyToWrite).
std::vector<FreeText> freeTexts(brief::Brief& b) {
    std::vector<FreeText> t{{"", &b.sentence}, {"intent", &b.intent}, {"tuning", &b.tuning}, {"feel", &b.feel}};
    for (auto& s : b.sections) t.push_back({"sections", &s.name});
    for (auto& l : b.lanes) t.push_back({"lanes", &l.role});
    if (!isChecksum(b.parent)) t.push_back({"parent", &b.parent});
    return t;
}

// The profile whose local intent this brief holds; null when the intent is not a copy of the sentence.
const brief::Profile* copiedIntentOf(const brief::Brief& b) {
    for (const auto& p : brief::profiles())
        if (b.intent == brief::localIntent(p, b.sentence)) return &p;
    return nullptr;
}

bool letterByte(unsigned char c) { return std::isalnum(c) || c >= 128; }

// `words` stand at `at` as whole words: no letter or digit touches them.
bool wholeAt(std::string_view text, std::size_t at, std::string_view words) {
    if (words.empty() || text.substr(at, words.size()) != words) return false;
    const std::size_t end = at + words.size();
    return (at == 0 || !letterByte(static_cast<unsigned char>(text[at - 1]))) &&
           (end == text.size() || !letterByte(static_cast<unsigned char>(text[end])));
}

bool holdsWhole(std::string_view text, std::string_view words) {
    for (std::size_t at = 0; at < text.size(); ++at)
        if (wholeAt(text, at, words)) return true;
    return false;
}

struct Piece {
    std::string words, suggestion;
};

void addPieces(const Review& review, std::vector<Piece>& out) {
    for (const auto& f : review.findings) {
        out.push_back(Piece{f.words, f.suggestion});
        if (f.kind != Kind::Name || f.words.find(' ') == std::string::npos) continue;
        for (const auto& w : splitWords(f.words))  // "Maren Holloway": each of the two words too
            if (w.end - w.begin >= 3) out.push_back(Piece{f.words.substr(w.begin, w.end - w.begin), f.suggestion});
    }
}

void longestFirst(std::vector<Piece>& pieces) {
    std::stable_sort(pieces.begin(), pieces.end(), [](const Piece& x, const Piece& y) { return x.words.size() > y.words.size(); });
}

// Every piece that stands in `text` as whole words, replaced; the longest first (`pieces` is sorted). A suggestion that is
// already there stays.
std::string replacePieces(std::string_view text, const std::vector<Piece>& pieces) {
    static const std::array<std::string, 4> placed{suggestion(Kind::Name), suggestion(Kind::Health), suggestion(Kind::Place),
                                                   suggestion(Kind::Contact)};
    std::string out;
    std::size_t at = 0;
    while (at < text.size()) {
        std::size_t taken = 0;
        for (const auto& p : placed)
            if (text.substr(at, p.size()) == p) {
                out += p;
                taken = p.size();
                break;
            }
        for (std::size_t i = 0; !taken && i < pieces.size(); ++i)
            if (wholeAt(text, at, pieces[i].words)) {
                out += pieces[i].suggestion;
                taken = pieces[i].words.size();
            }
        if (!taken) {
            out += text[at];
            taken = 1;
        }
        at += taken;
    }
    return out;
}

// At most `max` characters, never a part of one.
void cutToChars(std::string& s, std::size_t max) {
    std::size_t chars = 0;
    for (std::size_t i = 0; i < s.size(); ++i)
        if ((static_cast<unsigned char>(s[i]) & 0xC0) != 0x80 && ++chars > max) {
            s.resize(i);
            return;
        }
}

}  // namespace

std::string cleanSentence(std::string_view sentence) {
    const Review review = scan(sentence);
    std::vector<Piece> pieces;
    addPieces(review, pieces);
    longestFirst(pieces);
    return replacePieces(sanitise(sentence, review), pieces);
}

Review reviewBrief(const brief::Brief& b) {
    brief::Brief copy = b;
    const bool copied = copiedIntentOf(copy) != nullptr;
    const auto texts = freeTexts(copy);
    Review r = scan(b.sentence);
    bool added = false;
    for (const auto& t : texts) {
        if (t.text == &copy.sentence || (copied && t.text == &copy.intent)) continue;  // a copied intent is the sentence's own text
        for (auto& f : scan(*t.text).findings) {
            if (std::any_of(r.findings.begin(), r.findings.end(), [&](const Finding& k) { return holdsWhole(k.words, f.words); })) continue;
            f.field = t.field;
            r.findings.push_back(std::move(f));
            added = true;
        }
    }
    if (!added) return r;
    std::string all = "mg.brief-personal/1\n";
    for (const auto& t : texts)
        all += std::string(*t.field ? t.field : "sentence") + " " + std::to_string(t.text->size()) + "\n" + *t.text + "\n";
    r.sentenceSha256 = sha256Hex(all);
    return r;
}

brief::Brief cleanBrief(brief::Brief b) {
    const brief::Profile* copied = copiedIntentOf(b);
    const auto texts = freeTexts(b);
    std::vector<Review> reviews;
    std::vector<Piece> pieces;
    for (const auto& t : texts) {
        reviews.push_back(copied && t.text == &b.intent ? Review{} : scan(*t.text));
        addPieces(reviews.back(), pieces);
    }
    if (pieces.empty()) return b;
    longestFirst(pieces);
    for (std::size_t i = 0; i < texts.size(); ++i) *texts[i].text = replacePieces(sanitise(*texts[i].text, reviews[i]), pieces);
    if (copied) b.intent = brief::localIntent(*copied, b.sentence);
    cutToChars(b.intent, brief::kMaxIntentChars);
    return b;
}

Status checkSend(const Review& review, const std::vector<std::string>& kept) {
    if (!review.flagged()) return okStatus();
    if (!review.sentenceSha256.empty() && std::find(kept.begin(), kept.end(), review.sentenceSha256) != kept.end()) return okStatus();
    return Status::fail(kUnreviewedCode, "the brief holds " + std::to_string(review.findings.size()) +
                                             " possible personal detail(s) the person has not reviewed; nothing was sent");
}

namespace {
std::array<int, 4> counts(const Review& review) {
    std::array<int, 4> n{};
    for (const auto& f : review.findings) ++n[static_cast<std::size_t>(f.kind)];
    return n;
}
constexpr std::array<Kind, 4> kKinds{Kind::Name, Kind::Health, Kind::Place, Kind::Contact};
}  // namespace

std::string summaryLine(const Review& review, std::string_view choice) {
    const auto n = counts(review);
    std::string s = std::to_string(review.findings.size()) + (review.findings.size() == 1 ? " personal detail" : " personal details");
    std::string parts;
    for (Kind k : kKinds)
        if (n[static_cast<std::size_t>(k)]) parts += (parts.empty() ? "" : ", ") + kindName(k) + " " + std::to_string(n[static_cast<std::size_t>(k)]);
    if (!parts.empty()) s += ": " + parts;
    if (!choice.empty()) s += "; " + std::string(choice);
    return s;
}

Json rowRecord(const Review& review, std::string_view choice) {
    const auto n = counts(review);
    Json kinds = Json::object();
    for (Kind k : kKinds)
        if (n[static_cast<std::size_t>(k)]) kinds[kindName(k)] = Json(n[static_cast<std::size_t>(k)]);
    Json o = Json::object();
    o["count"] = Json(static_cast<std::int64_t>(review.findings.size()));
    o["kinds"] = kinds;
    o["choice"] = Json(std::string(choice));
    return o;
}

std::string questionText(const Review& review) {
    std::string q = "The brief may hold personal details that would be sent to the AI:\n";
    for (const auto& f : review.findings) q += "- " + kindName(f.kind) + ": \"" + f.words + "\" -> " + f.suggestion + "\n";
    q += "\nKeep sends the brief as written. Sanitise sends it with only these words replaced by the suggestions. Edit lets "
         "you change it first. Cancel sends nothing.\nThis check looks for common cues only and can miss a detail; the "
         "outbound text is still shown before the send.";
    return q;
}

}  // namespace mg::ai::personal
