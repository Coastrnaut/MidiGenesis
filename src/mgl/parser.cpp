// MGL recursive-descent parser (MG-149). Grammar: specs/149-mg-149-parser-and-ast/contracts/text-grammar.md.
// Recursion only for harmony repeat groups (bounded by ParseLimits::maxDepth); all error recovery is iterative.
#include "midigenesis/core/private_marks.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/core/text.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <limits>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace mg::mgl {
namespace {

constexpr std::array<const char*, 13> kStatementKeywords = {
    "MGL", "COMPOSITION", "PPQ", "PICKUP", "TEMPO", "KEY", "METER", "SECTION", "HARMONY", "THEME", "TRACK", "PHRASE", "PATCH"};
const std::vector<std::string> kArticulationWords = {"normal", "staccato", "legato", "accent", "tenuto", "marcato"};  // MG-155
constexpr std::array<const char*, 7> kSectionItems = {"TYPE", "ENERGY", "TENSION", "HARMONY", "VELOCITY", "BAR", "BARS"};
constexpr std::array<const char*, 7> kThemeItems = {"MOTIF", "RHYTHM", "DEVELOPMENT", "INTERVALS", "TRANSFORM", "METER", "PICKUP"};
const std::vector<std::string> kTransformOps = {"transpose", "invert", "retrograde", "augment", "diminish", "fragment", "diatonic"};  // MG-153, MG-1409
constexpr std::array<const char*, 13> kTrackItems = {"ENGINE", "ROLE",  "FOLLOW",   "REGISTER", "THEME",      "VARIATION", "PARAM",
                                                     "SECTIONS", "CHANNEL", "PROGRAM", "INSTRUMENT", "DENSITY", "IN"};
constexpr std::array<const char*, 7> kOverrideItems = {"ENGINE", "THEME", "DENSITY", "PARAM", "VARIATION", "MUTE", "CC"};  // MG-154, MG-617 THEME
constexpr std::array<const char*, 8> kDevelopments = {
    "none", "sequential", "inversion", "retrograde", "retrograde_inversion", "augmentation", "diminution", "fragmentation"};

enum class Ctx { Section, Theme, Track, Override };

template <std::size_t N>
bool contains(const std::array<const char*, N>& set, const std::string& s) {
    return std::any_of(set.begin(), set.end(), [&](const char* k) { return s == k; });
}

std::string lower(std::string s) { return mg::text::asciiLower(s); }  // MG-1023: shared helper
std::string upper(std::string s) {
    for (char& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return s;
}

class Parser {
public:
    Parser(const std::vector<Token>& tokens, DiagnosticSink& sink, const ParseLimits& limits)
        : t_(tokens), sink_(sink), limits_(limits) {}

    Document run() {
        Document doc;
        doc.loc = cur().loc;
        if (isKw("MGL")) {
            bump();
            if (cur().kind != TokenKind::Integer) {
                expected("the MGL version number (MGL 1)");
            } else {
                if (cur().intValue != kMglVersion) {
                    sink_.error("mgl.parse.unsupported_version",
                                "unsupported MGL version " + cur().text + "; this build supports MGL " + std::to_string(kMglVersion),
                                {}, cur().loc, "write MGL 1 (documents are never silently migrated)");
                }
                bump();
            }
        } else {
            sink_.error("mgl.parse.missing_header", "an MGL text document must start with 'MGL 1'", {}, cur().loc,
                        "add MGL 1 as the first line");
        }
        while (!atEnd() && !sink_.full()) {
            skipSemis();
            if (atEnd()) break;
            const Token& tok = cur();
            // MG-1396, MG-3546, MG-1404, MG-1424: these are not reserved words
            const bool plainWord = tok.kind == TokenKind::Identifier && (tok.text == "GENRE" || tok.text == "STYLE" || tok.text == "CHANNELS" || tok.text == "SCALE" || tok.text == "ARRANGE" || tok.text == "TUNING" || tok.text == "CUE");
            if (plainWord || (tok.kind == TokenKind::Keyword && contains(kStatementKeywords, tok.text))) {
                const int line = tok.loc.line;
                if (!statement(doc)) syncStatement(line);
                continue;
            }
            std::string hint = "statements start with MGL, COMPOSITION, GENRE, STYLE, CHANNELS, ARRANGE, PPQ, PICKUP, TEMPO, KEY, SCALE, TUNING, METER, SECTION, HARMONY, THEME, PHRASE, TRACK or PATCH";
            if ((tok.kind == TokenKind::Identifier) && contains(kStatementKeywords, upper(tok.text)))
                hint = "keywords are uppercase: write " + upper(tok.text);
            sink_.error("mgl.parse.unexpected_token", "unexpected " + describe(tok) + " at the start of a statement", {}, tok.loc, hint);
            const int line = tok.loc.line;
            bump();
            syncStatement(line);
        }
        doc.spans = std::move(spans_);
        doc.nameSpans = std::move(names_);
        return doc;
    }

private:
    const std::vector<Token>& t_;
    DiagnosticSink& sink_;
    const ParseLimits& limits_;
    std::size_t p_ = 0;
    std::set<std::string> seenStatements_;
    bool reportedTooDeep_ = false;
    // MG-881: token positions by JSON pointer (first wins); moved into the document at the end of run().
    std::map<std::string, SourceLocation> spans_, names_;
    void mark(const std::string& ptr, const SourceLocation& loc) { spans_.emplace(ptr, loc); }
    void markName(const std::string& ptr, const SourceLocation& loc) { names_.emplace(ptr, loc); }
    static std::string ix(const char* base, std::size_t i) { return std::string(base) + std::to_string(i); }

    const Token& cur() const { return t_[p_]; }
    bool atEnd() const { return cur().kind == TokenKind::EndOfInput; }
    void bump() { if (!atEnd()) ++p_; }
    bool isKw(const char* k) const { return cur().kind == TokenKind::Keyword && cur().text == k; }
    bool isKind(TokenKind k) const { return cur().kind == k; }
    void skipSemis() { while (isKind(TokenKind::Semicolon)) bump(); }

    static std::string describe(const Token& t) {
        switch (t.kind) {
            case TokenKind::EndOfInput: return "end of input";
            case TokenKind::String: return "string literal";
            case TokenKind::Keyword: return "keyword " + t.text;
            default: return std::string(tokenKindName(t.kind)) + " '" + t.text + "'";
        }
    }

    bool expected(const std::string& what, const std::string& hint = {}) {
        sink_.error("mgl.parse.expected", "expected " + what + ", found " + describe(cur()), {}, cur().loc, hint.empty() ? "see the MGL text grammar" : hint);
        return false;
    }
    void badValue(const char* code, const std::string& message, const std::string& hint) {
        sink_.error(code, message, {}, cur().loc, hint);
        bump();  // the token had a plausible kind: consume it and continue
    }

    // Statement-level recovery: skip to the next statement keyword, or the first token on a later line, at bracket
    // depth 0. Iterative; stray closers at depth 0 are skipped.
    void syncStatement(int errLine) {
        int depth = 0;
        while (!atEnd()) {
            const Token& t = cur();
            if (depth == 0 && ((t.kind == TokenKind::Keyword && contains(kStatementKeywords, t.text)) || t.loc.line > errLine)) return;
            if (t.kind == TokenKind::LBrace || t.kind == TokenKind::LBracket) ++depth;
            else if ((t.kind == TokenKind::RBrace || t.kind == TokenKind::RBracket) && depth > 0) --depth;
            bump();
        }
    }

    bool isItemKeyword(Ctx ctx, const Token& t) const {
        if (ctx == Ctx::Track && t.kind == TokenKind::Identifier)  // MG-1404, MG-3760: not reserved words
            return t.text == "DRUM_MAP" || t.text == "MAX_LEAP" || t.text == "KEY_CHANGE";
        if (ctx == Ctx::Section && t.kind == TokenKind::Identifier) return t.text == "ENDING";  // MG-3759: not a reserved word
        if (ctx == Ctx::Override && t.kind == TokenKind::Identifier) return t.text == "ANCHOR";  // MG-3812: not a reserved word
        if (t.kind != TokenKind::Keyword) return false;
        switch (ctx) {
            case Ctx::Section: return contains(kSectionItems, t.text);
            case Ctx::Theme: return contains(kThemeItems, t.text);
            case Ctx::Track: return contains(kTrackItems, t.text);
            case Ctx::Override: return contains(kOverrideItems, t.text);
        }
        return false;
    }

    void syncItem(Ctx ctx, int errLine) {
        int depth = 0;
        while (!atEnd()) {
            const Token& t = cur();
            if (depth == 0) {
                if (t.kind == TokenKind::Semicolon || t.kind == TokenKind::RBrace || isItemKeyword(ctx, t) || t.loc.line > errLine) return;
                if (t.kind == TokenKind::Keyword && contains(kStatementKeywords, t.text)) return;
            }
            if (t.kind == TokenKind::LBrace || t.kind == TokenKind::LBracket) ++depth;
            else if ((t.kind == TokenKind::RBrace || t.kind == TokenKind::RBracket) && depth > 0) --depth;
            bump();
        }
    }

    // Skips to (and consumes) the '}' closing the block we are inside; iterative.
    void skipToBlockEnd() {
        int depth = 0;
        while (!atEnd()) {
            const Token& t = cur();
            if (t.kind == TokenKind::LBrace || t.kind == TokenKind::LBracket) ++depth;
            else if (t.kind == TokenKind::RBracket && depth > 0) --depth;
            else if (t.kind == TokenKind::RBrace) {
                if (depth == 0) { bump(); return; }
                --depth;
            }
            bump();
        }
    }

    // ---------------- operands ----------------
    bool isNameToken() const { return isKind(TokenKind::Identifier) || isKind(TokenKind::Keyword); }

    std::optional<std::string> name(const char* what) {
        if (!isNameToken()) { expected(what); return std::nullopt; }
        std::string s = cur().text;
        if (!isIdentifier(s)) {
            badValue("mgl.parse.bad_identifier", "invalid name '" + s + "'", "names are 1..64 ASCII letters, digits or '_'");
            return std::nullopt;
        }
        bump();
        return s;
    }

    std::optional<std::string> word(const char* what) {
        if (!isNameToken()) { expected(what); return std::nullopt; }
        std::string s = lower(cur().text);
        if (!isEnumWord(s)) {
            badValue("mgl.parse.bad_enum", "invalid value '" + cur().text + "'", "use a lowercase or uppercase identifier");
            return std::nullopt;
        }
        bump();
        return s;
    }

    std::optional<double> number(const char* what) {
        if (!isKind(TokenKind::Integer) && !isKind(TokenKind::Decimal)) { expected(what); return std::nullopt; }
        const double v = cur().number;
        bump();
        return v;
    }

    std::optional<int> integer(const char* what) {
        if (!isKind(TokenKind::Integer)) { expected(what); return std::nullopt; }
        const std::int64_t v = cur().intValue;
        if (v < std::numeric_limits<int>::min() || v > std::numeric_limits<int>::max()) {
            expected(std::string(what) + " within the 32-bit integer range");
            return std::nullopt;
        }
        bump();
        return static_cast<int>(v);
    }

    bool isSymbolWord() const { return isKind(TokenKind::Identifier) || isKind(TokenKind::Symbol); }

    std::optional<std::string> pitch() {
        if (!isSymbolWord()) { expected("a pitch such as D5 or F#3"); return std::nullopt; }
        const std::string s = cur().text;
        if (!isPitchName(s)) {
            badValue("mgl.parse.bad_pitch", "invalid pitch '" + s + "'", "use scientific pitch notation, e.g. D5, F#3, Bb-1 (C4 = MIDI 60)");
            return std::nullopt;
        }
        bump();
        return s;
    }

    std::optional<Duration> duration() {
        if (!isKind(TokenKind::Fraction)) { expected("a duration such as 1/4, 1/8. or 1/8t"); return std::nullopt; }
        auto d = Duration::parse(cur().text);
        if (!d.ok()) {
            badValue("mgl.parse.bad_duration", d.error().message, "durations are N/D with a power-of-two D, optional dots and tuplet (1/8t3:2)");
            return std::nullopt;
        }
        bump();
        return d.value();
    }

    std::optional<Rational> beat() {
        if (!isKind(TokenKind::Integer) && !isKind(TokenKind::Fraction)) { expected("a beat such as 1 or 5/2"); return std::nullopt; }
        const std::string s = cur().text;
        auto b = (s.find_first_of(".t") == std::string::npos) ? parseBeat(s) : Result<Rational>::fail("mgl.beat", "invalid beat '" + s + "'");
        if (!b.ok()) {
            badValue("mgl.parse.bad_beat", b.error().message, "beats are 1-based: 1 is the downbeat, 5/2 is halfway between beats 2 and 3");
            return std::nullopt;
        }
        bump();
        return b.value();
    }

    std::optional<BeatPosition> position(const std::string& at = {}) {
        if (!isKw("BAR")) { expected("BAR after AT"); return std::nullopt; }
        bump();
        if (!at.empty()) { mark(at, cur().loc); mark(at + "/bar", cur().loc); }
        auto bar = integer("a bar number");
        if (!bar) return std::nullopt;
        BeatPosition p;
        p.bar = *bar;
        if (isKw("BEAT")) {
            bump();
            if (!at.empty()) mark(at + "/beat", cur().loc);
            auto b = beat();
            if (!b) return std::nullopt;
            p.beat = *b;
        }
        return p;
    }

    bool duplicateStatement(const Token& kw) {
        if (seenStatements_.insert(kw.text).second) return false;
        sink_.error("mgl.parse.duplicate_statement", kw.text + " may appear only once", {}, kw.loc, "remove the repeated " + kw.text);
        return true;
    }

    // ---------------- statements ----------------
    bool statement(Document& doc) {
        const Token kw = cur();
        bump();
        const std::string& k = kw.text;
        if (k == "MGL") {
            sink_.error("mgl.parse.duplicate_statement", "MGL header may appear only once, at the start", {}, kw.loc, "remove the repeated header");
            if (isKind(TokenKind::Integer)) bump();
            return true;
        }
        if (k == "COMPOSITION") {
            const bool dup = duplicateStatement(kw);
            if (!isKind(TokenKind::String)) return expected("a quoted title");
            if (!dup) { doc.title = cur().text; doc.titleLoc = kw.loc; }
            bump();
            return true;
        }
        if (k == "GENRE") {
            const bool dup = duplicateStatement(kw);
            if (!dup) mark("/genre", cur().loc);
            auto v = word("a genre id (list them with `midigenesis presets`)");
            if (!v) return false;
            if (!dup) doc.genre = *v;
            return true;
        }
        if (k == "STYLE") {  // MG-1959
            const bool dup = duplicateStatement(kw);
            if (!dup) mark("/style", cur().loc);
            auto v = word("a style word such as LOFI");
            if (!v) return false;
            if (!dup) doc.style = *v;
            return true;
        }
        if (k == "SCALE") {  // MG-1404
            const bool dup = duplicateStatement(kw);
            if (!dup) mark("/scale", cur().loc);
            auto v = word("a scale such as BLUES or MAJOR_PENTATONIC");
            if (!v) return false;
            if (!dup) doc.scale = *v;
            return true;
        }
        if (k == "TUNING") {  // MG-1424
            const bool dup = duplicateStatement(kw);
            if (!dup) mark("/tuning", cur().loc);
            auto name = word("a name for the tuning such as EDO19");
            if (!name) return false;
            TuningStmt t;
            t.name = *name;
            do {
                if (!dup) mark("/tuning/cents/" + std::to_string(t.cents.size()), cur().loc);
                const auto cents = number("the cents of each scale degree above the tonic, such as 0 189.474 378.947");
                if (!cents) return false;
                t.cents.push_back(*cents);
            } while (isKind(TokenKind::Integer) || isKind(TokenKind::Decimal));
            if (!dup) doc.tuning = std::move(t);
            return true;
        }
        if (k == "CHANNELS") {  // MG-3546
            const bool dup = duplicateStatement(kw);
            if (!isNameToken() || cur().text != "REPEAT") return expected("REPEAT", "write CHANNELS REPEAT: more than 15 melodic tracks then share channels");
            if (!dup) {
                mark("/channels", cur().loc);
                doc.repeatChannels = true;
            }
            bump();
            return true;
        }
        if (k == "ARRANGE") {  // MG-3756: ARRANGE ENERGY; ARRANGE is not a reserved word
            const bool dup = duplicateStatement(kw);
            if (!isKw("ENERGY")) return expected("ENERGY", "write ARRANGE ENERGY: section ENERGY then also shapes density, playing roles and register");
            if (!dup) {
                mark("/arrange", cur().loc);
                doc.arrangeEnergy = true;
            }
            bump();
            return true;
        }
        if (k == "CUE") {  // MG-2339: CUE n SECONDS, once, before the first SECTION; CUE is not a reserved word
            const bool dup = duplicateStatement(kw);
            if (!doc.sections.empty()) return expected("CUE before the first SECTION", "write CUE n SECONDS near the tempo lines, before the sections");
            mark("/cue_seconds", cur().loc);
            auto v = number("a cue length in seconds");
            if (!v) return false;
            if (!(isKind(TokenKind::Identifier) && cur().text == "SECONDS")) return expected("SECONDS", "write CUE 42.5 SECONDS");
            bump();
            if (!dup) {
                doc.cueSeconds = *v;
                doc.cueLoc = kw.loc;
            }
            return true;
        }
        if (k == "PPQ") {
            const bool dup = duplicateStatement(kw);
            mark("/ppq", cur().loc);
            auto v = integer("pulses per quarter note");
            if (!v) return false;
            if (!dup) doc.ppq = *v;
            return true;
        }
        if (k == "PICKUP") {
            const bool dup = duplicateStatement(kw);
            if (!isKind(TokenKind::Fraction)) return expected("a pickup duration such as 1/4");
            mark("/pickup", cur().loc);
            auto d = duration();
            if (d && !dup) doc.pickup = *d;
            return true;
        }
        if (k == "TEMPO") {
            TempoStmt t;
            t.loc = kw.loc;
            const std::string tp = ix("/tempos/", doc.tempos.size());
            mark(tp + "/bpm", cur().loc);
            auto bpm = number("a tempo in BPM");
            if (!bpm) return false;
            t.bpm = *bpm;
            if (isKw("BPM")) bump();
            if (isKw("AT")) {
                bump();
                auto pos = position(tp + "/at");
                if (!pos) return false;
                t.at = *pos;
            }
            doc.tempos.push_back(t);
            return true;
        }
        if (k == "KEY") {
            const bool dup = duplicateStatement(kw);
            const Token& v = cur();
            bool ok = false;
            KeySpec ks;
            ks.loc = kw.loc;
            mark("/key", v.loc);
            mark("/key/tonic", v.loc);
            mark("/key/mode", v.loc);
            if (v.kind == TokenKind::Identifier || v.kind == TokenKind::Symbol) {
                const auto us = v.text.find('_');
                if (us != std::string::npos) {
                    ks.tonic = v.text.substr(0, us);
                    ks.mode = lower(v.text.substr(us + 1));
                    ok = isPitchClassName(ks.tonic) && isEnumWord(ks.mode);
                }
            }
            if (!ok) {
                sink_.error("mgl.parse.bad_key", "invalid key " + describe(v), {}, v.loc, "write KEY TONIC_MODE, e.g. KEY D_MINOR or KEY F#_DORIAN");
                if (!atEnd() && !(v.kind == TokenKind::Keyword && contains(kStatementKeywords, v.text))) bump();
                return true;
            }
            bump();
            if (!dup) doc.key = ks;
            return true;
        }
        if (k == "METER") {
            MeterStmt m;
            m.loc = kw.loc;
            const std::string mp = ix("/meters/", doc.meters.size());
            const auto read = meterValue(m, mp);
            if (!read) return false;
            if (!*read) return true;
            if (isKw("AT")) {
                bump();
                if (!isKw("BAR")) return expected("BAR after AT");
                bump();
                mark(mp + "/bar", cur().loc);
                auto bar = integer("a bar number");
                if (!bar) return false;
                m.bar = *bar;
            }
            doc.meters.push_back(m);
            return true;
        }
        if (k == "SECTION") return section(doc, kw);
        if (k == "HARMONY") return harmony(doc, kw);
        if (k == "THEME") return theme(doc, kw);
        if (k == "TRACK") return track(doc, kw);
        if (k == "PHRASE") return phrase(doc, kw);
        if (k == "PATCH") return patch(doc, kw);
        return expected("a statement");
    }

    // Parses '{' items '}' with item-level recovery. Returns false only when '{' is missing.
    template <class ItemFn>
    bool block(Ctx ctx, ItemFn&& item) {
        if (!isKind(TokenKind::LBrace)) return expected("'{'");
        const SourceLocation open = cur().loc;
        bump();
        while (!sink_.full()) {
            skipSemis();
            if (isKind(TokenKind::RBrace)) { bump(); return true; }
            if (atEnd()) {
                sink_.error("mgl.parse.unclosed_block", "block is not closed", {}, open, "add the matching '}'");
                return true;
            }
            const Token& t = cur();
            if (isItemKeyword(ctx, t)) {
                const int line = t.loc.line;
                if (!item()) syncItem(ctx, line);
                continue;
            }
            if (t.kind == TokenKind::Keyword && contains(kStatementKeywords, t.text)) {
                sink_.error("mgl.parse.unclosed_block", "block is not closed before " + t.text, {}, open, "add the matching '}'");
                return true;
            }
            sink_.error("mgl.parse.unexpected_token", "unexpected " + describe(t) + " in block", {}, t.loc, itemHint(ctx));
            const int line = t.loc.line;
            bump();
            syncItem(ctx, line);
        }
        return true;
    }

    static std::string itemHint(Ctx ctx) {
        switch (ctx) {
            case Ctx::Section: return "section items: TYPE, ENERGY, TENSION, VELOCITY, BAR, BARS, HARMONY, ENDING";
            case Ctx::Theme: return "theme items: MOTIF, INTERVALS, RHYTHM, METER, PICKUP, DEVELOPMENT, TRANSFORM";
            case Ctx::Track: return "track items: ENGINE, ROLE, FOLLOW, REGISTER, THEME, VARIATION, PARAM, SECTIONS, CHANNEL, PROGRAM, INSTRUMENT, DENSITY, DRUM_MAP, MAX_LEAP, KEY_CHANGE, IN";
            case Ctx::Override: return "section override items: ENGINE, THEME, DENSITY, PARAM, VARIATION, CC, ANCHOR, MUTE";
        }
        return {};
    }

    bool duplicateItem(std::set<std::string>& seen, const Token& kw) {
        if (seen.insert(kw.text).second) return false;
        sink_.error("mgl.parse.duplicate_item", kw.text + " may appear only once in a block", {}, kw.loc, "remove the repeated " + kw.text);
        return true;
    }

    // MG-1404: BAR n or BARS a..b, then INTENSITY x, POLYPHONY n or both. The two words are not reserved.
    bool barLevel(SectionStmt& s, const Token& kw, const std::string& lp) {
        const auto isWord = [&](const char* w) { return isKind(TokenKind::Identifier) && cur().text == w; };
        BarLevel l;
        mark(lp, kw.loc);
        mark(lp + "/from", cur().loc);
        const auto first = integer("a bar of the section, counted from 1");
        if (!first) return false;
        l.from = l.to = *first;
        if (kw.text == "BARS") {
            if (!isKind(TokenKind::DotDot)) return expected("'..' between the first and last bar (BARS 2..4)");
            bump();
            mark(lp + "/to", cur().loc);
            const auto last = integer("the last bar");
            if (!last) return false;
            l.to = *last;
        }
        if (!isWord("INTENSITY") && !isWord("POLYPHONY")) return expected("INTENSITY or POLYPHONY after the bar (BAR 3 INTENSITY 0.2)");
        if (isWord("INTENSITY")) {
            bump();
            mark(lp + "/intensity", cur().loc);
            l.intensity = number("an intensity 0..1");
            if (!l.intensity) return false;
        }
        if (isWord("POLYPHONY")) {
            bump();
            mark(lp + "/polyphony", cur().loc);
            l.polyphony = integer("a number of notes 1..16");
            if (!l.polyphony) return false;
        }
        s.levels.push_back(l);
        return true;
    }

    // MG-3759: ENDING HIT [AT BEAT b] or ENDING FADE [n BARS|BAR]; HIT and FADE are not reserved words.
    bool ending(SectionStmt& s, const std::string& sp, bool dup) {
        mark(sp + "/ending", cur().loc);
        const bool hit = isKind(TokenKind::Identifier) && cur().text == "HIT";
        const bool fade = isKind(TokenKind::Identifier) && cur().text == "FADE";
        if (!hit && !fade) return expected("HIT or FADE after ENDING (ENDING HIT, ENDING FADE 2 BARS)");
        bump();
        if (!dup) s.ending = hit ? "hit" : "fade";
        if (hit && isKw("AT")) {
            bump();
            if (!isKw("BEAT")) return expected("BEAT after AT (ENDING HIT AT BEAT 3)");
            bump();
            mark(sp + "/ending_beat", cur().loc);
            auto b = beat();
            if (!b) return false;
            if (!dup) s.endingBeat = *b;
        }
        if (fade && isKind(TokenKind::Integer)) {
            mark(sp + "/ending_bars", cur().loc);
            auto n = integer("the number of bars the fade takes");
            if (!n) return false;
            if (!isKw("BARS") && !isKw("BAR")) return expected("BARS after the fade length (ENDING FADE 2 BARS)");
            bump();
            if (!dup) s.endingBars = *n;
        }
        return true;
    }

    bool section(Document& doc, const Token& kw) {
        SectionStmt s;
        s.loc = kw.loc;
        const std::string sp = ix("/sections/", doc.sections.size());
        mark(sp, cur().loc);
        mark(sp + "/name", cur().loc);
        auto n = name("a section name");
        if (!n) return false;
        s.name = *n;
        mark(sp + "/bars", cur().loc);
        auto bars = integer("the section length in bars");
        if (!bars) return false;
        s.bars = *bars;
        if (!isKw("BARS") && !isKw("BAR")) return expected("BARS after the section length");
        bump();
        if (isKind(TokenKind::LBrace)) {
            std::set<std::string> seen;
            block(Ctx::Section, [&]() -> bool {
                const Token ik = cur();
                bump();
                if (ik.text == "BAR" || ik.text == "BARS") return barLevel(s, ik, sp + "/levels/" + std::to_string(s.levels.size()));
                const bool dup = duplicateItem(seen, ik);
                if (ik.text == "ENDING") return ending(s, sp, dup);  // MG-3759
                mark(sp + (ik.text == "TYPE" ? "/type" : ik.text == "ENERGY" ? "/energy" : ik.text == "TENSION" ? "/tension" : ik.text == "VELOCITY" ? "/velocity" : "/harmony"), cur().loc);
                if (ik.text == "TYPE") { auto v = word("a section type"); if (!v) return false; if (!dup) s.type = *v; return true; }
                if (ik.text == "ENERGY") {
                    auto v = number("an energy value");
                    if (!v) return false;
                    if (!dup) s.energy = *v;
                    if (isKw("TO")) {  // MG-154 energy ramp
                        bump();
                        mark(sp + "/energy_to", cur().loc);
                        auto to = number("the energy at the end of the section after TO");
                        if (!to) return false;
                        if (!dup) s.energyTo = *to;
                    }
                    return true;
                }
                if (ik.text == "TENSION") { auto v = number("a tension value"); if (!v) return false; if (!dup) s.tension = *v; return true; }
                if (ik.text == "VELOCITY") {  // MG-1519
                    auto v = integer("the velocity of the first bar, 1..127");
                    if (!v) return false;
                    if (!dup) s.velocity = *v;
                    if (isKw("TO")) {
                        bump();
                        mark(sp + "/velocity_to", cur().loc);
                        auto to = integer("the velocity of the last bar after TO");
                        if (!to) return false;
                        if (!dup) s.velocityTo = *to;
                    }
                    return true;
                }
                auto v = name("a harmony name");
                if (!v) return false;
                if (!dup) s.harmony = *v;
                return true;
            });
        }
        doc.sections.push_back(std::move(s));
        return true;
    }

    // bars := elem { '|' elem }. Returns false on a structural error (already reported).
    bool harmonyBars(std::vector<HarmonyBar>& out, int depth, const std::string& path) {
        mark(path, cur().loc);
        if (!harmonyElem(out, depth, path)) return false;
        while (isKind(TokenKind::Pipe)) {
            bump();
            if (!harmonyElem(out, depth, path)) return false;
        }
        return true;
    }

    bool harmonyElem(std::vector<HarmonyBar>& out, int depth, const std::string& path) {
        HarmonyBar bar;
        bar.loc = cur().loc;
        const std::string bp = path + "/" + std::to_string(out.size());
        mark(bp, cur().loc);
        if (isKind(TokenKind::LBracket)) {
            if (depth + 1 > limits_.maxDepth) {
                if (!reportedTooDeep_) {
                    reportedTooDeep_ = true;
                    sink_.error("mgl.parse.too_deep", "harmony repeat groups nest deeper than " + std::to_string(limits_.maxDepth), {}, cur().loc,
                                "flatten the progression; groups may nest at most " + std::to_string(limits_.maxDepth) + " deep");
                }
                int count = 0;  // skip the whole group iteratively
                while (!atEnd()) {
                    if (isKind(TokenKind::LBracket)) ++count;
                    else if (isKind(TokenKind::RBracket) && --count == 0) { bump(); break; }
                    bump();
                }
                return false;
            }
            bump();
            if (!harmonyBars(bar.group, depth + 1, bp + "/bars")) return false;
            if (!isKind(TokenKind::RBracket)) return expected("']' closing the repeat group");
            bump();
            if (isKind(TokenKind::Identifier)) mark(bp + "/repeat", cur().loc);
            if (isKind(TokenKind::Identifier) && cur().text.size() >= 2 && cur().text[0] == 'x' &&
                std::all_of(cur().text.begin() + 1, cur().text.end(), ::isdigit)) {
                const std::string digits = cur().text.substr(1);
                const long long n = digits.size() > 6 ? 0 : std::stoll(digits);
                if (n < 1) {
                    badValue("mgl.parse.bad_repeat", "invalid repeat count '" + cur().text + "'", "repeat counts are x1..x999999");
                } else {
                    bar.repeat = static_cast<int>(n);
                    bump();
                }
            }
            out.push_back(std::move(bar));
            return true;
        }
        bool badChord = false;
        while (isSymbolWord()) {
            const std::string c = cur().text;
            if (!isChordSymbol(c) && !isRomanNumeral(c)) {
                badChord = true;
                badValue("mgl.parse.bad_chord", "invalid chord symbol '" + c + "'",
                         "use a root A-G with optional #/b, a quality suffix and optional /bass (Dm7, Bb/D) or a roman numeral (iv, V7/V, bVII)");
                continue;
            }
            mark(bp + "/" + std::to_string(bar.chords.size()), cur().loc);
            bar.chords.push_back(c);
            bump();
        }
        if (bar.chords.empty()) return badChord ? true : expected("a chord or '['");
        out.push_back(std::move(bar));
        return true;
    }

    bool harmony(Document& doc, const Token& kw) {
        HarmonyStmt h;
        h.loc = kw.loc;
        const std::string hp = ix("/harmonies/", doc.harmonies.size());
        // MG-156: a keyword may name a harmony when followed by '{' (keeps canonical text round-trippable).
        const bool keywordName = isKind(TokenKind::Keyword) && p_ + 1 < t_.size() && t_[p_ + 1].kind == TokenKind::LBrace;
        if (isKind(TokenKind::Identifier) || keywordName) {
            if (!isIdentifier(cur().text)) { badValue("mgl.parse.bad_identifier", "invalid harmony name", "names are ASCII identifiers"); }
            else { mark(hp + "/name", cur().loc); h.name = cur().text; bump(); }
        }
        if (!isKind(TokenKind::LBrace)) return expected("'{' opening the harmony");
        bump();
        if (!harmonyBars(h.bars, 0, hp + "/bars")) {
            skipToBlockEnd();
            return true;
        }
        // MG-152 items after the bars: '; VOICING v; CADENCE t [AT BAR n]; MODULATE K AT BAR n; LOCK BARS a..b'.
        std::set<std::string> seen;
        while (isKind(TokenKind::Semicolon) && !sink_.full()) {
            skipSemis();
            if (isKind(TokenKind::RBrace)) break;
            if (!harmonyItem(h, seen, hp)) syncHarmonyItem();
        }
        if (!isKind(TokenKind::RBrace)) {
            expected("'}' or '|' in the harmony");
            skipToBlockEnd();
            return true;
        }
        bump();
        doc.harmonies.push_back(std::move(h));
        return true;
    }

    // Skips to the next ';' or '}' of the harmony (or a statement keyword); iterative.
    void syncHarmonyItem() {
        int depth = 0;
        while (!atEnd()) {
            const Token& t = cur();
            if (depth == 0 && (t.kind == TokenKind::Semicolon || t.kind == TokenKind::RBrace)) return;
            if (depth == 0 && t.kind == TokenKind::Keyword && contains(kStatementKeywords, t.text)) return;
            if (t.kind == TokenKind::LBrace || t.kind == TokenKind::LBracket) ++depth;
            else if ((t.kind == TokenKind::RBrace || t.kind == TokenKind::RBracket) && depth > 0) --depth;
            bump();
        }
    }

    std::optional<std::string> enumOf(const char* what, const std::vector<std::string>& allowed, const std::string& hint) {
        auto v = word(what);
        if (!v) return std::nullopt;
        if (std::find(allowed.begin(), allowed.end(), *v) == allowed.end()) {
            sink_.error("mgl.parse.bad_enum", "unknown " + std::string(what) + " '" + t_[p_ - 1].text + "'", {}, t_[p_ - 1].loc, hint);  // MG-2695: as written
            return std::nullopt;
        }
        return v;
    }

    std::optional<int> atBar(const std::string& at = {}) {
        if (!isKw("AT")) { expected("AT BAR <n>"); return std::nullopt; }
        bump();
        if (!isKw("BAR")) { expected("BAR after AT"); return std::nullopt; }
        bump();
        if (!at.empty()) mark(at, cur().loc);
        return integer("a harmony bar number");
    }

    bool harmonyItem(HarmonyStmt& h, std::set<std::string>& seen, const std::string& hp) {
        const Token ik = cur();
        if (ik.kind != TokenKind::Keyword || (ik.text != "VOICING" && ik.text != "CADENCE" && ik.text != "MODULATE" && ik.text != "LOCK"))
            return expected("a harmony item (VOICING, CADENCE, MODULATE or LOCK)");
        bump();
        if (ik.text == "VOICING") {
            const bool dup = duplicateItem(seen, ik);
            mark(hp + "/voicing", cur().loc);
            auto v = enumOf("voicing", {"close", "open", "drop2", "drop3", "spread"}, "use CLOSE, OPEN, DROP2, DROP3 or SPREAD");
            if (!v) return false;
            if (!dup) h.voicing = *v;
            return true;
        }
        if (ik.text == "CADENCE") {
            CadenceGoal g;
            const std::string cp = hp + "/cadences/" + std::to_string(h.cadences.size());
            mark(cp, cur().loc);
            auto t = enumOf("cadence", {"authentic", "half", "plagal", "deceptive"}, "use AUTHENTIC, HALF, PLAGAL or DECEPTIVE");
            if (!t) return false;
            g.type = *t;
            if (isKw("AT")) {
                auto bar = atBar(cp + "/bar");
                if (!bar) return false;
                g.bar = *bar;
            }
            h.cadences.push_back(g);
            return true;
        }
        if (ik.text == "MODULATE") {
            const Token& v = cur();
            Modulation m;
            const std::string mp = hp + "/modulations/" + std::to_string(h.modulations.size());
            mark(mp, ik.loc);
            mark(mp + "/key", v.loc);
            mark(mp + "/key/tonic", v.loc);
            mark(mp + "/key/mode", v.loc);
            bool ok = false;
            if (v.kind == TokenKind::Identifier || v.kind == TokenKind::Symbol) {
                const auto us = v.text.find('_');
                if (us != std::string::npos) {
                    m.tonic = v.text.substr(0, us);
                    m.mode = lower(v.text.substr(us + 1));
                    ok = isPitchClassName(m.tonic) && isEnumWord(m.mode);
                }
            }
            if (!ok) {
                sink_.error("mgl.parse.bad_key", "invalid modulation key " + describe(v), {}, v.loc, "write MODULATE TONIC_MODE AT BAR n, e.g. MODULATE A_MINOR AT BAR 9");
                return false;
            }
            bump();
            auto bar = atBar(mp + "/bar");
            if (!bar) return false;
            m.bar = *bar;
            h.modulations.push_back(m);
            return true;
        }
        LockRange l;
        const std::string lp = hp + "/locks/" + std::to_string(h.locks.size());
        if (isKw("BAR")) {
            bump();
            mark(lp, cur().loc);
            mark(lp + "/from", cur().loc);
            mark(lp + "/to", cur().loc);
            auto b = integer("a harmony bar number");
            if (!b) return false;
            l.from = l.to = *b;
        } else if (isKw("BARS")) {
            bump();
            mark(lp, cur().loc);
            mark(lp + "/from", cur().loc);
            auto a = integer("the first locked harmony bar");
            if (!a) return false;
            if (!isKind(TokenKind::DotDot)) return expected("'..' between the first and last locked bar (LOCK BARS 1..4)");
            bump();
            mark(lp + "/to", cur().loc);
            auto b = integer("the last locked harmony bar");
            if (!b) return false;
            l.from = *a;
            l.to = *b;
        } else {
            return expected("BAR <n> or BARS <a>..<b> after LOCK");
        }
        h.locks.push_back(l);
        return true;
    }

    // MG-155: PATCH TRACK name (BAR n | BARS a..b) '{' op { ';' op } '}'.
    bool patch(Document& doc, const Token& kw) {
        PatchStmt ps;
        ps.loc = kw.loc;
        const std::string pp = ix("/patches/", doc.patches.size());
        if (!isKw("TRACK")) return expected("TRACK after PATCH (PATCH TRACK LEAD BARS 5..6 { ... })");
        bump();
        mark(pp + "/track", cur().loc);
        auto n = name("a track name");
        if (!n) return false;
        ps.track = *n;
        if (isKw("BAR")) {
            bump();
            mark(pp, cur().loc);
            mark(pp + "/from", cur().loc);
            mark(pp + "/to", cur().loc);
            auto b = integer("a bar number");
            if (!b) return false;
            ps.from = ps.to = *b;
        } else if (isKw("BARS")) {
            bump();
            mark(pp, cur().loc);
            mark(pp + "/from", cur().loc);
            auto a = integer("the first bar of the region");
            if (!a) return false;
            if (!isKind(TokenKind::DotDot)) return expected("'..' in BARS a..b");
            bump();
            mark(pp + "/to", cur().loc);
            auto b = integer("the last bar of the region");
            if (!b) return false;
            ps.from = *a;
            ps.to = *b;
        } else {
            return expected("BAR n or BARS a..b after the track name");
        }
        if (!isKind(TokenKind::LBrace)) return expected("'{' opening the patch");
        const SourceLocation open = cur().loc;
        bump();
        while (!sink_.full()) {
            skipSemis();
            if (isKind(TokenKind::RBrace)) { bump(); break; }
            if (atEnd()) {
                sink_.error("mgl.parse.unclosed_block", "patch is not closed", {}, open, "add the matching '}'");
                break;
            }
            if (isKind(TokenKind::Keyword) && contains(kStatementKeywords, cur().text)) {
                expected("a patch operation (CLEAR, NOTE, VELOCITY, ARTICULATION, CC or BEND) or '}'");
                break;
            }
            if (!patchOp(ps, pp)) {
                syncHarmonyItem();
                continue;
            }
            if (!isKind(TokenKind::Semicolon) && !isKind(TokenKind::RBrace)) {
                expected("';' or '}' after a patch operation");
                syncHarmonyItem();
            }
        }
        if (ps.ops.empty()) {
            sink_.error("mgl.parse.expected", "expected at least one patch operation", {}, open, "e.g. PATCH TRACK LEAD BAR 5 { VELOCITY 80 }");
            return true;
        }
        doc.patches.push_back(std::move(ps));
        return true;
    }

    std::optional<BeatPosition> atPosition(const std::string& at = {}) {
        if (!isKw("AT")) { expected("AT BAR n [BEAT b]"); return std::nullopt; }
        bump();
        return position(at);
    }

    std::optional<std::string> articulationWord() {
        return enumOf("articulation", kArticulationWords, "use NORMAL, STACCATO, LEGATO, ACCENT, TENUTO or MARCATO");
    }

    bool patchOp(PatchStmt& ps, const std::string& pp) {
        PatchOp op;
        op.loc = cur().loc;
        const std::string opp = pp + "/ops/" + std::to_string(ps.ops.size());
        mark(opp, cur().loc);
        if (isKw("CLEAR")) {
            bump();
            op.op = "clear";
            op.target = "all";
            if (isKind(TokenKind::Identifier)) {
                auto t = enumOf("clear target", {"notes", "controls", "all"}, "use CLEAR NOTES, CLEAR CONTROLS or CLEAR ALL");
                if (!t) return false;
                op.target = *t;
            }
        } else if (isKw("NOTE")) {
            bump();
            op.op = "note";
            auto p = pitch();
            if (!p) return false;
            op.pitch = *p;
            auto at = atPosition(opp + "/at");
            if (!at) return false;
            op.at = *at;
            if (!isKw("LENGTH")) return expected("LENGTH <duration> after the note position");
            bump();
            mark(opp + "/length", cur().loc);
            auto len = duration();
            if (!len) return false;
            op.length = *len;
            if (isKw("VELOCITY")) {
                bump();
                auto v = integer("a velocity 1..127");
                if (!v) return false;
                op.velocity = *v;
            }
            if (isKw("ARTICULATION")) {
                bump();
                auto a = articulationWord();
                if (!a) return false;
                op.articulation = *a;
            }
        } else if (isKw("VELOCITY")) {
            bump();
            op.op = "velocity";
            auto v = integer("a velocity 1..127");
            if (!v) return false;
            op.velocity = *v;
        } else if (isKw("ARTICULATION")) {
            bump();
            op.op = "articulation";
            auto a = articulationWord();
            if (!a) return false;
            op.articulation = *a;
        } else if (isKw("CC")) {
            bump();
            op.op = "cc";
            auto c = integer("a controller number 0..127");
            if (!c) return false;
            op.controller = *c;
            if (!isKind(TokenKind::Equals)) return expected("'=' after the controller number (CC 64 = 127 AT BAR 5)");
            bump();
            auto v = integer("a controller value 0..127");
            if (!v) return false;
            op.value = *v;
            auto at = atPosition(opp + "/at");
            if (!at) return false;
            op.at = *at;
        } else if (isKw("BEND")) {
            bump();
            op.op = "bend";
            auto v = integer("a pitch bend value -8192..8191");
            if (!v) return false;
            op.value = *v;
            auto at = atPosition(opp + "/at");
            if (!at) return false;
            op.at = *at;
        } else if (isKind(TokenKind::Identifier) && cur().text == "PRESSURE") {  // MG-1393: not a reserved word
            bump();
            op.op = "pressure";
            if (!isKind(TokenKind::Integer)) {
                auto p = pitch();
                if (!p) return false;
                op.pitch = *p;
            }
            auto v = integer("a pressure value 0..127");
            if (!v) return false;
            op.value = *v;
            auto at = atPosition(opp + "/at");
            if (!at) return false;
            op.at = *at;
        } else {
            return expected("a patch operation (CLEAR, NOTE, VELOCITY, ARTICULATION, CC, BEND or PRESSURE)");
        }
        ps.ops.push_back(std::move(op));
        return true;
    }

    // MG-153: positive ratio N or N/D (no dots or tuplets).
    std::optional<Rational> ratio(const char* what) {
        if (!isKind(TokenKind::Integer) && !isKind(TokenKind::Fraction)) { expected(what); return std::nullopt; }
        const std::string s = cur().text;
        auto r = (s.find_first_of(".t") == std::string::npos) ? parseBeat(s) : Result<Rational>::fail("mgl.beat", "invalid ratio '" + s + "'");
        if (!r.ok()) {
            badValue("mgl.parse.bad_beat", r.error().message, "ratios are positive integers or fractions such as 2 or 3/2");
            return std::nullopt;
        }
        bump();
        return r.value();
    }

    // MG-153: op word followed by its arguments (the current token is the op).
    std::optional<MotifTransform> transform(const std::string& tp) {
        mark(tp, cur().loc);
        auto op = enumOf("transform", kTransformOps, "use DIATONIC n, TRANSPOSE n, INVERT <pitch>, RETROGRADE, AUGMENT r, DIMINISH r or FRAGMENT a..b");
        if (!op) return std::nullopt;
        MotifTransform t;
        t.op = *op;
        if (t.op == "transpose") {
            auto n = integer("a semitone amount after TRANSPOSE");
            if (!n) return std::nullopt;
            t.semitones = *n;
        } else if (t.op == "diatonic") {
            auto n = integer("a number of scale steps after DIATONIC");
            if (!n) return std::nullopt;
            t.steps = *n;
        } else if (t.op == "invert") {
            auto p = pitch();
            if (!p) return std::nullopt;
            t.axis = *p;
        } else if (t.op == "augment" || t.op == "diminish") {
            auto f = ratio("a ratio such as 2 or 3/2");
            if (!f) return std::nullopt;
            t.factor = *f;
        } else if (t.op == "fragment") {
            auto a = integer("the first item of the fragment");
            if (!a) return std::nullopt;
            if (!isKind(TokenKind::DotDot)) { expected("'..' in FRAGMENT a..b"); return std::nullopt; }
            bump();
            auto b = integer("the last item of the fragment");
            if (!b) return std::nullopt;
            t.from = *a;
            t.to = *b;
        }
        return t;
    }

    bool isTransformWord() const {
        if (!isKind(TokenKind::Identifier)) return false;
        const std::string w = lower(cur().text);
        return std::find(kTransformOps.begin(), kTransformOps.end(), w) != kTransformOps.end();
    }

    // MG-153: PHRASE name '{' item { ';' item } [';'] '}'.
    bool phrase(Document& doc, const Token& kw) {
        PhraseStmt ph;
        ph.loc = kw.loc;
        const std::string php = ix("/phrases/", doc.phrases.size());
        mark(php, cur().loc);
        mark(php + "/name", cur().loc);
        auto n = name("a phrase name");
        if (!n) return false;
        ph.name = *n;
        if (!isKind(TokenKind::LBrace)) return expected("'{' opening the phrase");
        const SourceLocation open = cur().loc;
        bump();
        while (!sink_.full()) {
            skipSemis();
            if (isKind(TokenKind::RBrace)) { bump(); break; }
            if (atEnd() || (isKind(TokenKind::Keyword) && contains(kStatementKeywords, cur().text))) {
                sink_.error("mgl.parse.unclosed_block", "phrase is not closed", {}, open, "add the matching '}'");
                break;
            }
            if (!phraseItem(ph, php)) {
                syncHarmonyItem();
                continue;
            }
            if (!isKind(TokenKind::Semicolon) && !isKind(TokenKind::RBrace)) {
                expected("';' or '}' after a phrase item");
                syncHarmonyItem();
            }
        }
        if (ph.items.empty()) {
            sink_.error("mgl.parse.expected", "expected at least one phrase item", {}, open, "write PHRASE A { MAIN; REST 1/4; MAIN TRANSPOSE 5 }");
            return true;
        }
        doc.phrases.push_back(std::move(ph));
        return true;
    }

    bool phraseItem(PhraseStmt& ph, const std::string& php) {
        PhraseItem item;
        const std::string ip = php + "/items/" + std::to_string(ph.items.size());
        mark(ip, cur().loc);
        if (isKw("REST")) {
            bump();
            mark(ip + "/rest", cur().loc);
            auto d = duration();
            if (!d) return false;
            item.rest = *d;
        } else {
            mark(ip + "/ref", cur().loc);
            auto ref = name("a theme or phrase name, or REST <duration>");
            if (!ref) return false;
            item.ref = *ref;
            while (isTransformWord()) {
                auto t = transform(ip + "/transforms/" + std::to_string(item.transforms.size()));
                if (!t) return false;
                item.transforms.push_back(*t);
            }
        }
        ph.items.push_back(std::move(item));
        return true;
    }

    // NUMERATOR/DENOMINATOR at the cursor into m: nullopt ends the statement, false is a refused value that was skipped.
    std::optional<bool> meterValue(MeterStmt& m, const std::string& path) {
        if (!isKind(TokenKind::Fraction)) {
            expected("a meter such as 4/4 or 7/8");
            return std::nullopt;
        }
        mark(path + "/numerator", cur().loc);
        mark(path + "/denominator", cur().loc);
        const std::string s = cur().text;
        const auto slash = s.find('/');
        const std::string num = s.substr(0, slash), den = s.substr(slash + 1);
        const bool digitsOnly = !num.empty() && !den.empty() && num.size() <= 6 && den.size() <= 6 &&
                                std::all_of(num.begin(), num.end(), ::isdigit) && std::all_of(den.begin(), den.end(), ::isdigit);
        if (!digitsOnly) {
            badValue("mgl.parse.bad_meter", "invalid meter '" + s + "'", "a meter is NUMERATOR/DENOMINATOR without dots or tuplets, e.g. 6/8");
            return false;
        }
        m.numerator = std::stoi(num);
        m.denominator = std::stoi(den);
        bump();
        return true;
    }

    bool theme(Document& doc, const Token& kw) {
        ThemeStmt t;
        t.loc = kw.loc;
        const std::string tp = ix("/themes/", doc.themes.size());
        mark(tp, cur().loc);
        mark(tp + "/name", cur().loc);
        auto n = name("a theme name");
        if (!n) return false;
        t.name = *n;
        if (isKw("FROM")) {
            bump();
            mark(tp + "/from", cur().loc);
            auto f = name("the source theme name after FROM");
            if (!f) return false;
            t.from = *f;
        }
        std::set<std::string> seen;
        const bool opened = block(Ctx::Theme, [&]() -> bool {
            const Token ik = cur();
            bump();
            if (ik.text == "TRANSFORM") {  // MG-153, repeatable
                auto tr = transform(tp + "/transforms/" + std::to_string(t.transforms.size()));
                if (!tr) return false;
                t.transforms.push_back(*tr);
                return true;
            }
            const bool dup = duplicateItem(seen, ik);
            if (ik.text == "METER") {  // MG-1400
                MeterStmt m;
                m.loc = ik.loc;
                const auto read = meterValue(m, tp + "/meter");
                if (read && *read && !dup) t.meter = m;
                return read.has_value();
            }
            if (ik.text == "PICKUP") {  // MG-1478
                mark(tp + "/pickup", cur().loc);
                const auto d = duration();
                if (d && !dup) t.pickup = *d;
                return d.has_value();
            }
            if (ik.text == "INTERVALS") {  // MG-153
                IntervalMotif m;
                mark(tp + "/intervals", ik.loc);
                mark(tp + "/intervals/start", cur().loc);
                auto start = pitch();
                if (!start) return false;
                m.start = *start;
                while (isKind(TokenKind::Integer) || (isKind(TokenKind::Identifier) && cur().text == "R")) {
                    if (isKind(TokenKind::Identifier)) { m.steps.emplace_back(std::nullopt); bump(); continue; }
                    if (cur().intValue < -127 || cur().intValue > 127) {
                        badValue("mgl.parse.bad_interval", "interval step " + cur().text + " is outside -127..127", "steps are semitones from the previous sounding pitch");
                        continue;
                    }
                    m.steps.emplace_back(static_cast<int>(cur().intValue));
                    bump();
                }
                if (m.steps.empty()) return expected("semitone steps or R after the start pitch (INTERVALS D5 3 R -4)");
                if (!isKind(TokenKind::Semicolon) && !isKind(TokenKind::RBrace) && !isItemKeyword(Ctx::Theme, cur()) && cur().loc.line == ik.loc.line)
                    return expected("an integer semitone step or R");
                if (!dup) t.intervals = std::move(m);
                return true;
            }
            if (ik.text == "MOTIF") {
                std::vector<std::string> motif;
                bool bad = false;
                mark(tp + "/motif", cur().loc);
                while (isSymbolWord()) {
                    const std::string s = cur().text;
                    mark(tp + "/motif/" + std::to_string(motif.size()), cur().loc);
                    if (s == "R") { motif.push_back(kRest); bump(); continue; }
                    if (!isPitchName(s)) {
                        if (!bad) sink_.error("mgl.parse.bad_pitch", "invalid motif pitch '" + s + "'", {}, cur().loc, "use scientific pitch notation (D5) or R for a rest");
                        bad = true;
                        bump();
                        continue;
                    }
                    motif.push_back(s);
                    bump();
                }
                if (motif.empty() && !bad) return expected("motif pitches such as D5 F5 or R");
                if (!dup) t.motif = std::move(motif);
                return true;
            }
            if (ik.text == "RHYTHM") {
                std::vector<Duration> rhythm;
                bool bad = false;
                mark(tp + "/rhythm", cur().loc);
                while (isKind(TokenKind::Fraction)) {
                    mark(tp + "/rhythm/" + std::to_string(rhythm.size()), cur().loc);
                    auto d = Duration::parse(cur().text);
                    if (!d.ok()) {
                        if (!bad) sink_.error("mgl.parse.bad_duration", d.error().message, {}, cur().loc, "durations are N/D with a power-of-two D, optional dots and tuplet (1/8t3:2)");
                        bad = true;
                    } else {
                        rhythm.push_back(d.value());
                    }
                    bump();
                }
                if (rhythm.empty() && !bad) return expected("durations such as 1/4 1/8");
                if (!dup) t.rhythm = std::move(rhythm);
                return true;
            }
            mark(tp + "/development", cur().loc);
            auto dev = word("a development such as SEQUENTIAL");
            if (!dev) return false;
            if (!contains(kDevelopments, *dev)) {
                sink_.error("mgl.parse.bad_enum", "unknown development '" + t_[p_ - 1].text + "'", {}, t_[p_ - 1].loc,  // MG-2695: as written
                            "use NONE, SEQUENTIAL, INVERSION, RETROGRADE, RETROGRADE_INVERSION, AUGMENTATION, DIMINUTION or FRAGMENTATION");
                return true;
            }
            if (!dup) t.development = *dev;
            return true;
        });
        if (!opened) return false;
        doc.themes.push_back(std::move(t));
        return true;
    }

    bool track(Document& doc, const Token& kw) {
        TrackStmt tr;
        tr.loc = kw.loc;
        const std::string trp = ix("/tracks/", doc.tracks.size());
        mark(trp, cur().loc);
        mark(trp + "/name", cur().loc);
        auto n = name("a track name");
        if (!n) return false;
        tr.name = *n;
        std::set<std::string> seen;
        const bool opened = block(Ctx::Track, [&]() -> bool {
            const Token ik = cur();
            bump();
            const std::string& k = ik.text;
            const bool dup = k != "PARAM" && k != "IN" && duplicateItem(seen, ik);
            {
                static const std::map<std::string, const char*> kItems = {{"INSTRUMENT", "/instrument"}, {"DENSITY", "/density"}, {"ENGINE", "/engine"},
                                                                          {"ROLE", "/role"},             {"THEME", "/theme"},     {"VARIATION", "/variation"},
                                                                          {"CHANNEL", "/channel"},       {"PROGRAM", "/program"}, {"REGISTER", "/register"},
                                                                          {"SECTIONS", "/sections"}};
                if (auto it = kItems.find(k); it != kItems.end()) mark(trp + it->second, cur().loc);
            }
            if (k == "INSTRUMENT") {  // MG-154
                auto v = name("an instrument name such as electric_bass");
                if (!v) return false;
                if (!dup) tr.instrument = *v;
                return true;
            }
            if (k == "DENSITY") { auto v = number("a density 0..1"); if (!v) return false; if (!dup) tr.density = *v; return true; }
            if (k == "IN") {  // MG-154 section override: IN <SECTION> { ... }
                const std::string ovp = trp + "/overrides/" + std::to_string(tr.overrides.size());
                mark(ovp, ik.loc);
                mark(ovp + "/section", cur().loc);
                auto sec = name("a section name after IN");
                if (!sec) return false;
                SectionOverride so;
                so.section = *sec;
                std::set<std::string> seenOv;
                const bool ok = block(Ctx::Override, [&]() -> bool {
                    const Token ok2 = cur();
                    bump();
                    if (ok2.text == "CC") {  // MG-1465
                        const std::string cp = ovp + "/controllers/" + std::to_string(so.controllers.size());
                        ControllerCurve curve;
                        mark(cp, ok2.loc);
                        mark(cp + "/controller", cur().loc);
                        auto controller = integer("a controller number 0..119");
                        if (!controller) return false;
                        curve.controller = *controller;
                        if (!isKind(TokenKind::Equals)) return expected("'=' after the controller number (CC 74 = 20 TO 110)");
                        bump();
                        mark(cp + "/from", cur().loc);
                        auto first = integer("the controller value at the start of the section, 0..127");
                        if (!first) return false;
                        curve.from = *first;
                        if (isKw("TO")) {
                            bump();
                            mark(cp + "/to", cur().loc);
                            curve.to = integer("the controller value at the end of the section after TO");
                            if (!curve.to) return false;
                        }
                        so.controllers.push_back(curve);
                        return true;
                    }
                    if (ok2.text == "ANCHOR") {  // MG-3812
                        const std::string ap = ovp + "/anchors/" + std::to_string(so.anchors.size());
                        AnchorStmt anchor;
                        mark(ap, ok2.loc);
                        mark(ap + "/pitch", cur().loc);
                        const auto note = pitch();
                        if (!note) return false;
                        anchor.pitch = *note;
                        const auto start = atPosition(ap + "/at");
                        if (!start) return false;
                        anchor.at = *start;
                        if (!isKw("LENGTH")) return expected("LENGTH <duration> after the anchor position");
                        bump();
                        mark(ap + "/length", cur().loc);
                        const auto length = duration();
                        if (!length) return false;
                        anchor.length = *length;
                        if (isKw("VELOCITY")) {
                            bump();
                            mark(ap + "/velocity", cur().loc);
                            anchor.velocity = integer("a velocity 1..127");
                            if (!anchor.velocity) return false;
                        }
                        so.anchors.push_back(std::move(anchor));
                        return true;
                    }
                    const bool d2 = ok2.text != "PARAM" && duplicateItem(seenOv, ok2);
                    if (ok2.text == "PARAM") mark(ovp + "/params", ok2.loc);
                    else if (ok2.text == "MUTE") mark(ovp + "/mute", ok2.loc);
                    else mark(ovp + (ok2.text == "ENGINE" ? "/engine" : ok2.text == "THEME" ? "/theme" : ok2.text == "DENSITY" ? "/density" : "/variation"), cur().loc);
                    if (ok2.text == "ENGINE") {
                        if (!isKind(TokenKind::Identifier)) return expected("a registered engine id");
                        if (!d2) so.engine = cur().text;
                        bump();
                        return true;
                    }
                    if (ok2.text == "THEME") {  // MG-617; MG-2370: phrase-item transforms may follow the name
                        auto v = name("a theme or phrase name");
                        if (!v) return false;
                        if (!d2) so.theme = *v;
                        std::vector<MotifTransform> transforms;
                        while (isTransformWord()) {
                            auto t = transform(ovp + "/theme_transforms/" + std::to_string(transforms.size()));
                            if (!t) return false;
                            transforms.push_back(*t);
                        }
                        if (!d2) so.themeTransforms = std::move(transforms);
                        return true;
                    }
                    if (ok2.text == "DENSITY") { auto v = number("a density 0..1"); if (!v) return false; if (!d2) so.density = *v; return true; }
                    if (ok2.text == "VARIATION") { auto v = number("a variation amount"); if (!v) return false; if (!d2) so.variation = *v; return true; }
                    if (ok2.text == "MUTE") { so.mute = true; return true; }
                    if (!isKind(TokenKind::Identifier)) return expected("a parameter name");
                    const Token pk = cur();
                    bump();
                    if (!isKind(TokenKind::Equals)) return expected("'=' after the parameter name");
                    bump();
                    markName(ovp + "/params/" + pk.text, pk.loc);
                    mark(ovp + "/params/" + pk.text, cur().loc);
                    auto v = number("a numeric parameter value");
                    if (!v) return false;
                    if (so.params.count(pk.text)) {
                        sink_.error("mgl.parse.duplicate_item", "parameter '" + pk.text + "' is set twice", {}, pk.loc, "remove one PARAM line");
                        return true;
                    }
                    so.params[pk.text] = *v;
                    return true;
                });
                if (!ok) return false;
                tr.overrides.push_back(std::move(so));
                return true;
            }
            if (k == "ENGINE") {
                if (isKind(TokenKind::Symbol)) { badValue("mgl.parse.bad_identifier", "invalid engine id '" + cur().text + "'", "engine ids are registered snake_case identifiers"); return true; }
                if (!isKind(TokenKind::Identifier)) return expected("a registered engine id such as bass_octave");
                if (!dup) tr.engine = cur().text;
                bump();
                return true;
            }
            if (k == "ROLE") { auto v = word("a track role such as bass"); if (!v) return false; if (!dup) tr.role = *v; return true; }
            if (k == "FOLLOW") {
                FollowSpec f;
                if (isKw("HARMONY")) {
                    bump();
                    f.kind = FollowKind::Harmony;
                    f.target = "main";
                    if (isKind(TokenKind::Identifier)) {
                        mark(trp + "/follow", cur().loc);
                        mark(trp + "/follow/target", cur().loc);
                        f.target = cur().text;
                        bump();
                        // MG-620: optional realization mode after an explicit harmony name (contextual words, not reserved)
                        if (isKind(TokenKind::Identifier)) {
                            const std::string m = upper(cur().text);
                            if (m == "SNAP") f.mode = FollowMode::Snap;
                            else if (m == "TRANSPOSE") f.mode = FollowMode::Transpose;
                            else if (m == "RELATIVE") f.mode = FollowMode::Relative;  // MG-2592
                            else return expected("SNAP, TRANSPOSE or RELATIVE after the followed harmony name");
                            bump();
                        }
                    }
                } else if (isKw("TRACK")) {
                    bump();
                    f.kind = FollowKind::Track;
                    mark(trp + "/follow", cur().loc);
                    mark(trp + "/follow/target", cur().loc);
                    auto target = name("the followed track name");
                    if (!target) return false;
                    f.target = *target;
                } else {
                    return expected("HARMONY or TRACK after FOLLOW");
                }
                mark(trp + "/follow", ik.loc);
                if (!dup) tr.follow = f;
                return true;
            }
            if (k == "REGISTER") {
                mark(trp + "/register/low", cur().loc);
                auto lo = pitch();
                if (!lo) return false;
                if (!isKind(TokenKind::DotDot)) return expected("'..' between the low and high pitch (REGISTER D2..D3)");
                bump();
                mark(trp + "/register/high", cur().loc);
                auto hi = pitch();
                if (!hi) return false;
                if (!dup) { tr.registerLow = *lo; tr.registerHigh = *hi; }
                return true;
            }
            if (k == "THEME") { auto v = name("a theme name"); if (!v) return false; if (!dup) tr.theme = *v; return true; }
            if (k == "VARIATION") { auto v = number("a variation amount"); if (!v) return false; if (!dup) tr.variation = *v; return true; }
            if (k == "PARAM") {
                mark(trp + "/params", ik.loc);
                if (!isKind(TokenKind::Identifier)) return expected("a parameter name");
                const Token pk = cur();
                bump();
                if (!isKind(TokenKind::Equals)) return expected("'=' after the parameter name");
                bump();
                markName(trp + "/params/" + pk.text, pk.loc);
                mark(trp + "/params/" + pk.text, cur().loc);
                auto v = number("a numeric parameter value");
                if (!v) return false;
                if (tr.params.count(pk.text)) {
                    sink_.error("mgl.parse.duplicate_item", "parameter '" + pk.text + "' is set twice", {}, pk.loc, "remove one PARAM line");
                    return true;
                }
                tr.params[pk.text] = *v;
                return true;
            }
            if (k == "SECTIONS") {
                std::vector<std::string> names;
                mark(trp + "/sections/0", cur().loc);
                auto first = name("a section name");
                if (!first) return false;
                names.push_back(*first);
                while (isKind(TokenKind::Comma)) {
                    bump();
                    mark(trp + "/sections/" + std::to_string(names.size()), cur().loc);
                    auto next = name("a section name after ','");
                    if (!next) return false;
                    names.push_back(*next);
                }
                if (!dup) tr.sections = std::move(names);
                return true;
            }
            if (k == "DRUM_MAP") {  // MG-1404
                std::vector<int> notes;
                mark(trp + "/drum_map", cur().loc);
                do {
                    mark(trp + "/drum_map/" + std::to_string(notes.size()), cur().loc);
                    const auto note = integer("drum notes 0..127 such as 36 38 42");
                    if (!note) return false;
                    notes.push_back(*note);
                } while (isKind(TokenKind::Integer));
                if (!dup) tr.drumMap = std::move(notes);
                return true;
            }
            if (k == "KEY_CHANGE") {  // MG-3760
                mark(trp + "/key_change", cur().loc);
                const bool follow = isKind(TokenKind::Identifier) && cur().text == "FOLLOW";
                const bool keep = isKind(TokenKind::Identifier) && cur().text == "KEEP";
                if (!isKw("FOLLOW") && !follow && !keep) return expected("FOLLOW or KEEP after KEY_CHANGE");
                if (!dup) tr.keyChange = keep ? "keep" : "follow";
                bump();
                return true;
            }
            if (k == "MAX_LEAP") {
                mark(trp + "/max_leap", cur().loc);
                auto v = integer("the largest leap in semitones, 1..127");
                if (!v) return false;
                if (!dup) tr.maxLeap = *v;
                return true;
            }
            if (k == "CHANNEL") { auto v = integer("a MIDI channel 1..16"); if (!v) return false; if (!dup) tr.channel = *v; return true; }
            auto v = integer("a GM program 0..127");
            if (!v) return false;
            if (!dup) tr.program = *v;
            return true;
        });
        if (!opened) return false;
        doc.tracks.push_back(std::move(tr));
        return true;
    }
};

SourceLocation locationForPath(const Document& d, const std::string& path) {
    auto index = [&](const std::string& prefix) -> std::optional<std::size_t> {
        if (path.rfind(prefix, 0) != 0) return std::nullopt;
        std::size_t i = prefix.size(), v = 0;
        bool any = false;
        while (i < path.size() && std::isdigit(static_cast<unsigned char>(path[i]))) { v = v * 10 + static_cast<std::size_t>(path[i] - '0'); ++i; any = true; }
        if (!any) return std::nullopt;
        return v;
    };
    if (auto i = index("/tracks/"); i && *i < d.tracks.size()) return d.tracks[*i].loc;
    if (auto i = index("/themes/"); i && *i < d.themes.size()) return d.themes[*i].loc;
    if (auto i = index("/phrases/"); i && *i < d.phrases.size()) return d.phrases[*i].loc;
    if (auto i = index("/patches/"); i && *i < d.patches.size()) return d.patches[*i].loc;
    if (auto i = index("/harmonies/"); i && *i < d.harmonies.size()) return d.harmonies[*i].loc;
    if (auto i = index("/sections/"); i && *i < d.sections.size()) return d.sections[*i].loc;
    if (auto i = index("/tempos/"); i && *i < d.tempos.size()) return d.tempos[*i].loc;
    if (auto i = index("/meters/"); i && *i < d.meters.size()) return d.meters[*i].loc;
    if (path.rfind("/key", 0) == 0 && d.key) return d.key->loc;
    if (path == "/title" && d.titleLoc.known()) return d.titleLoc;
    return d.loc.known() ? d.loc : SourceLocation{1, 1, 0};
}

}  // namespace

ParseResult parseText(std::string_view source, const ParseLimits& limits) {
    LexResult lexed = lex(source, limits.lex);
    DiagnosticSink sink(limits.maxDiagnostics);
    bool unusable = false;
    for (auto& d : lexed.diagnostics) {
        unusable = unusable || d.code == "mgl.lex.too_large" || d.code == "mgl.lex.invalid_utf8" || d.code == "mgl.lex.too_many_tokens";
        sink.report(std::move(d));
    }
    ParseResult result;
    if (unusable) {
        result.diagnostics = sink.take();
        return result;
    }
    Parser parser(lexed.tokens, sink, limits);
    Document doc = parser.run();
    doc.privateText = isPrivateText(source);  // MG-4340: the remark is a comment, so it is read from the text
    if (!sink.hasErrors()) {
        // One validation rule set: re-check the canonical form with the MG-147 schema loader.
        LoadResult check = fromJson(toJson(doc));
        for (auto& d : check.diagnostics) {
            d.location = locationForPath(doc, d.path);
            sink.report(std::move(d));
        }
    }
    if (!sink.hasErrors()) result.document = std::move(doc);
    result.diagnostics = sink.take();
    return result;
}

ParseResult parseAny(std::string_view source, const ParseLimits& limits) {
    std::size_t i = source.substr(0, 3) == "\xEF\xBB\xBF" ? 3 : 0;
    while (i < source.size() && (source[i] == ' ' || source[i] == '\t' || source[i] == '\n' || source[i] == '\r')) ++i;
    if (i < source.size() && source[i] == '{') {
        LoadLimits ll;
        ll.maxBytes = limits.lex.maxBytes;
        ll.maxDiagnostics = limits.maxDiagnostics;
        LoadResult r = loadJson(source.substr(i), ll);
        ParseResult out;
        out.document = std::move(r.document);
        if (out.document) out.document->privateText = isPrivateText(source);  // MG-4340
        out.diagnostics = std::move(r.diagnostics);
        return out;
    }
    return parseText(source, limits);
}

}  // namespace mg::mgl
