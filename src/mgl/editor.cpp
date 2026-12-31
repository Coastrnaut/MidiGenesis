// MGL editor support (MG-162): highlighting from the core lexer, completion on incomplete text, the shared plan check and a
// lock probe. Contract: specs/162-mg-162-mgl-studio-editor/contracts/editor.md. No Qt, no I/O.
#include "midigenesis/mgl/editor.h"

#include <algorithm>
#include <cctype>
#include <set>

#include "midigenesis/core/text.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/mgl/arrangement.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/fixits.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/lexer.h"
#include "midigenesis/mgl/name_rules.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/plan_values.h"
#include "midigenesis/mgl/warning_place.h"
#include "midigenesis/theory/theory.h"

namespace mg::mgl {

const char* highlightKindName(HighlightKind k) {
    switch (k) {
        case HighlightKind::Keyword: return "keyword";
        case HighlightKind::Identifier: return "identifier";
        case HighlightKind::Number: return "number";
        case HighlightKind::String: return "string";
        case HighlightKind::Symbol: return "symbol";
        case HighlightKind::Punctuation: return "punctuation";
        case HighlightKind::Comment: return "comment";
    }
    return "identifier";
}

const char* completionKindName(CompletionKind k) {
    switch (k) {
        case CompletionKind::Keyword: return "keyword";
        case CompletionKind::Section: return "section";
        case CompletionKind::Track: return "track";
        case CompletionKind::Theme: return "theme";
        case CompletionKind::Phrase: return "phrase";
        case CompletionKind::Harmony: return "harmony";
        case CompletionKind::Engine: return "engine";
        case CompletionKind::Instrument: return "instrument";
        case CompletionKind::Role: return "role";
        case CompletionKind::Bar: return "bar";
        case CompletionKind::Duration: return "duration";
    }
    return "keyword";
}

namespace {

HighlightKind kindOf(TokenKind k) {
    switch (k) {
        case TokenKind::Keyword: return HighlightKind::Keyword;
        case TokenKind::Identifier: return HighlightKind::Identifier;
        case TokenKind::Symbol: return HighlightKind::Symbol;
        case TokenKind::Integer:
        case TokenKind::Decimal:
        case TokenKind::Fraction: return HighlightKind::Number;
        case TokenKind::String: return HighlightKind::String;
        default: return HighlightKind::Punctuation;
    }
}

// Raw length of a string literal starting at `pos` (the opening quote), bounded by `end`.
std::size_t rawStringLength(std::string_view s, std::size_t pos, std::size_t end) {
    std::size_t i = pos + 1;
    while (i < end) {
        if (s[i] == '\\') { i += 2; continue; }
        if (s[i] == '"') return std::min(i + 1, end) - pos;
        ++i;
    }
    return std::min(i, end) - pos;
}

// Classifies trivia between tokens: comments and (lexically rejected) string fragments. Returns false when the rest of the
// line is consumed by a comment.
bool scanGap(std::string_view line, std::size_t from, std::size_t to, LineHighlight& out) {
    std::size_t i = from;
    while (i < to) {
        if (line[i] == '/' && i + 1 < line.size() && line[i + 1] == '/') {
            out.spans.push_back({i, line.size() - i, HighlightKind::Comment});
            return false;
        }
        if (line[i] == '/' && i + 1 < line.size() && line[i + 1] == '*') {
            const auto e = line.find("*/", i + 2);
            if (e == std::string_view::npos) {
                out.spans.push_back({i, line.size() - i, HighlightKind::Comment});
                out.endsInBlockComment = true;
                return false;
            }
            out.spans.push_back({i, e + 2 - i, HighlightKind::Comment});
            i = e + 2;
            continue;
        }
        if (line[i] == '"') {
            const std::size_t n = rawStringLength(line, i, to);
            out.spans.push_back({i, n, HighlightKind::String});
            i += n;
            continue;
        }
        ++i;
    }
    return true;
}

bool isWordChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '#'; }

std::string lower(std::string_view s) { return mg::text::asciiLower(s); }  // MG-1023: shared helper

bool isTopLevelKeyword(const std::string& k) {
    static const std::set<std::string> top = {"MGL", "COMPOSITION", "PPQ", "PICKUP", "KEY", "TEMPO", "METER", "SECTION",
                                              "HARMONY", "THEME", "PHRASE", "TRACK", "PATCH"};
    return top.count(k) > 0;
}

// Lexes with generous limits; diagnostics are irrelevant here (incomplete text is expected).
std::vector<Token> lexLoose(std::string_view text) {
    LexLimits lim;
    lim.maxDiagnostics = 1000000;
    auto r = lex(text, lim);
    if (!r.tokens.empty() && r.tokens.back().kind == TokenKind::EndOfInput) r.tokens.pop_back();
    return std::move(r.tokens);
}

struct Names {
    std::set<std::string> sections, tracks, themes, phrases, harmonies;
};

// Declaration names at the top level of the whole text; tokens starting inside [skipFrom, skipTo) are ignored (the word
// being completed is not a declaration of itself).
Names declaredNames(std::string_view text, std::size_t skipFrom, std::size_t skipTo) {
    Names n;
    const auto toks = lexLoose(text);
    int depth = 0;
    auto skipped = [&](const Token& t) { return t.loc.offset >= skipFrom && t.loc.offset < skipTo && skipTo > skipFrom; };
    for (std::size_t i = 0; i < toks.size(); ++i) {
        const auto& t = toks[i];
        if (t.kind == TokenKind::LBrace) { ++depth; continue; }
        if (t.kind == TokenKind::RBrace) { depth = std::max(0, depth - 1); continue; }
        if (t.kind != TokenKind::Keyword || i + 1 >= toks.size()) continue;
        const auto& nx = toks[i + 1];
        const bool ident = nx.kind == TokenKind::Identifier && !skipped(nx);
        // SECTION, PHRASE and TRACK (not after FOLLOW/PATCH) only start declarations, so they count at any depth (an
        // unclosed block above them while typing); THEME and HARMONY are references inside blocks.
        const bool afterRef = i > 0 && toks[i - 1].kind == TokenKind::Keyword && (toks[i - 1].text == "PATCH" || toks[i - 1].text == "FOLLOW");
        if (t.text == "SECTION" && ident) n.sections.insert(nx.text);
        else if (t.text == "TRACK" && ident && !afterRef) n.tracks.insert(nx.text);
        else if (t.text == "PHRASE" && ident) n.phrases.insert(nx.text);
        else if (depth != 0) continue;
        else if (t.text == "THEME" && ident) n.themes.insert(nx.text);
        else if (t.text == "HARMONY") {
            if (ident) n.harmonies.insert(nx.text);
            else if (nx.kind == TokenKind::LBrace) n.harmonies.insert("main");
            else if (nx.kind == TokenKind::Keyword && i + 2 < toks.size() && toks[i + 2].kind == TokenKind::LBrace) n.harmonies.insert(nx.text);
        }
    }
    return n;
}

// MG-1412: the lower-case roles written in the plan, without the word being completed.
std::set<std::string> declaredRoles(std::string_view text, std::size_t skipFrom, std::size_t skipTo) {
    std::set<std::string> roles;
    const auto toks = lexLoose(text);
    for (std::size_t i = 0; i + 1 < toks.size(); ++i) {
        const Token& name = toks[i + 1];
        if (toks[i].kind == TokenKind::Keyword && toks[i].text == "ROLE" && name.loc.line == toks[i].loc.line &&
            (name.loc.offset < skipFrom || name.loc.offset >= std::max(skipTo, skipFrom + 1)))
            roles.insert(lower(name.text));
    }
    return roles;
}

// True when `offset` is inside a string or a comment.
bool insideTrivia(std::string_view text, std::size_t offset) {
    enum class S { Code, Str, Line, Block } s = S::Code;
    for (std::size_t i = 0; i < offset; ++i) {
        const char c = text[i];
        switch (s) {
            case S::Code:
                if (c == '"') s = S::Str;
                else if (c == '/' && i + 1 < offset && text[i + 1] == '/') { s = S::Line; ++i; }
                else if (c == '/' && i + 1 < offset && text[i + 1] == '*') { s = S::Block; ++i; }
                break;
            case S::Str:
                if (c == '\\') ++i;
                else if (c == '"' || c == '\n' || c == '\r') s = S::Code;
                break;
            case S::Line:
                if (c == '\n' || c == '\r') s = S::Code;
                break;
            case S::Block:
                if (c == '*' && i + 1 < offset && text[i + 1] == '/') { s = S::Code; ++i; }
                break;
        }
    }
    // "/" immediately before the caret followed by nothing yet is code; a lone "//" or "/*" is handled above.
    return s != S::Code;
}

}  // namespace

LineHighlight highlightLine(std::string_view line, bool startsInBlockComment) {
    LineHighlight out;
    std::size_t pos = 0;
    if (startsInBlockComment) {
        const auto e = line.find("*/");
        if (e == std::string_view::npos) {
            if (!line.empty()) out.spans.push_back({0, line.size(), HighlightKind::Comment});
            out.endsInBlockComment = true;
            return out;
        }
        out.spans.push_back({0, e + 2, HighlightKind::Comment});
        pos = e + 2;
    }
    const std::string_view rest = line.substr(pos);
    const auto toks = lexLoose(rest);
    std::size_t cursor = pos;
    for (const auto& t : toks) {
        const std::size_t start = pos + t.loc.offset;
        if (start < cursor || start >= line.size()) continue;
        if (!scanGap(line, cursor, start, out)) return out;
        const std::size_t len = t.kind == TokenKind::String ? rawStringLength(line, start, line.size()) : std::max<std::size_t>(1, t.text.size());
        const std::size_t clipped = std::min(len, line.size() - start);
        out.spans.push_back({start, clipped, kindOf(t.kind)});
        cursor = start + clipped;
    }
    scanGap(line, cursor, line.size(), out);
    return out;
}

CompletionResult completeAt(std::string_view text, std::size_t offset, const gen::GeneratorRegistry* registry) {
    CompletionResult r;
    offset = std::min(offset, text.size());
    r.replaceFrom = r.replaceTo = offset;
    if (insideTrivia(text, offset)) {
        r.context = "none";
        return r;
    }
    std::size_t from = offset;
    while (from > 0 && isWordChar(text[from - 1])) --from;
    const auto values = planValuesAt(text, offset);  // MG-1412: a half-typed "1/8." is one word there
    if (values) from = values->from;
    r.replaceFrom = from;
    r.prefix = std::string(text.substr(from, offset - from));

    // Context from the tokens before the word.
    const auto toks = lexLoose(text.substr(0, from));
    std::vector<std::string> blocks;  // statement keyword that opened each enclosing block
    std::string stmt;                 // keyword starting the current item at the current depth
    bool itemStart = true;
    for (const auto& t : toks) {
        if (t.kind == TokenKind::LBrace) { blocks.push_back(stmt); stmt.clear(); itemStart = true; continue; }
        if (t.kind == TokenKind::RBrace) { if (!blocks.empty()) blocks.pop_back(); stmt.clear(); itemStart = blocks.empty(); continue; }
        if (t.kind == TokenKind::Semicolon) { stmt.clear(); itemStart = true; continue; }
        if (t.kind == TokenKind::Keyword && (itemStart || (blocks.empty() && isTopLevelKeyword(t.text)))) stmt = t.text;
        itemStart = false;
    }
    const std::size_t depth = blocks.size();
    const Token* prev = toks.empty() ? nullptr : &toks.back();
    const Token* prev2 = toks.size() >= 2 ? &toks[toks.size() - 2] : nullptr;
    auto isKw = [](const Token* t, const char* k) { return t && t->kind == TokenKind::Keyword && t->text == k; };

    std::string ctx = "keyword";
    if (prev && prev->kind == TokenKind::Keyword) {
        const std::string& k = prev->text;
        if (k == "ENGINE") ctx = "engine";
        else if (k == "ROLE") ctx = "role";
        else if (k == "INSTRUMENT") ctx = "instrument";
        else if (k == "SECTIONS" || k == "IN") ctx = "section";
        else if (k == "FROM") ctx = "theme";
        else if (k == "THEME") ctx = depth > 0 ? "track_theme" : "none";  // MG-164: a track's THEME may name a phrase
        else if (k == "HARMONY") ctx = depth > 0 ? "harmony" : "none";
        else if (k == "TRACK") ctx = (isKw(prev2, "FOLLOW") || isKw(prev2, "PATCH")) ? "track" : "none";
        else if ((k == "SECTION" || k == "PHRASE") && depth == 0) ctx = "none";
    } else if (prev && prev->kind == TokenKind::Comma) {
        for (std::size_t i = toks.size(); i-- > 0;) {
            const auto& t = toks[i];
            if (t.kind == TokenKind::Identifier || t.kind == TokenKind::Comma) continue;
            if (t.kind == TokenKind::Keyword && t.text == "SECTIONS") ctx = "section";
            break;
        }
    } else if ((!prev || prev->kind == TokenKind::LBrace || prev->kind == TokenKind::Semicolon) && depth > 0 && blocks.back() == "PHRASE") {
        ctx = "phrase_item";
    }
    if (values) ctx = values->bars ? "bar" : "duration";
    r.context = ctx;
    if (ctx == "none") return r;

    std::vector<CompletionItem> cands;
    auto addAll = [&](const auto& names, CompletionKind k) { for (const auto& s : names) cands.push_back({std::string(s), k}); };
    if (ctx == "keyword") {
        addAll(keywords(), CompletionKind::Keyword);
    } else if (ctx == "engine") {
        const auto& reg = registry ? *registry : gen::GeneratorRegistry::builtin();
        for (const auto& info : reg.list()) cands.push_back({info.id, CompletionKind::Engine});
    } else if (ctx == "role") {
        for (int i = 0; i <= static_cast<int>(TrackRole::Other); ++i) cands.push_back({roleName(static_cast<TrackRole>(i)), CompletionKind::Role});
    } else if (ctx == "instrument") {
        for (const auto& i : theory::instruments()) cands.push_back({i.name, CompletionKind::Instrument});
    } else {
        const Names n = declaredNames(text, from, offset);
        if (ctx == "section") addAll(n.sections, CompletionKind::Section);
        else if (ctx == "theme") addAll(n.themes, CompletionKind::Theme);
        else if (ctx == "track_theme") { addAll(n.themes, CompletionKind::Theme); addAll(n.phrases, CompletionKind::Phrase); }
        else if (ctx == "harmony") addAll(n.harmonies, CompletionKind::Harmony);
        else if (ctx == "track") addAll(n.tracks, CompletionKind::Track);
        else if (ctx == "phrase_item") { addAll(n.themes, CompletionKind::Theme); addAll(n.phrases, CompletionKind::Phrase); }
    }
    const std::string lp = lower(r.prefix);
    if (values) {
        cands.clear();
        addAll(values->items, values->bars ? CompletionKind::Bar : CompletionKind::Duration);
    }
    for (auto& c : cands)
        if (lower(c.text).rfind(lp, 0) == 0) r.items.push_back(std::move(c));
    if (!values) {
        const std::set<std::string> used = ctx == "role" ? declaredRoles(text, from, offset) : std::set<std::string>{};
        std::stable_sort(r.items.begin(), r.items.end(), [&](const CompletionItem& a, const CompletionItem& b) {
            const bool ua = used.count(lower(a.text)) > 0, ub = used.count(lower(b.text)) > 0;
            return ua != ub ? ua : a.text < b.text;
        });
    }
    r.items.erase(std::unique(r.items.begin(), r.items.end(), [](const CompletionItem& a, const CompletionItem& b) { return a.text == b.text; }), r.items.end());
    if (r.items.size() > kMaxCompletionItems) r.items.resize(kMaxCompletionItems);
    return r;
}

PlanLoad loadPlanSource(std::string_view text) {
    PlanLoad out;
    std::size_t i = text.rfind("\xEF\xBB\xBF", 0) == 0 ? 3 : 0;
    while (i < text.size() && (text[i] == ' ' || text[i] == '\t' || text[i] == '\r' || text[i] == '\n')) ++i;
    if (i < text.size() && text[i] == '{') {
        auto j = Json::parse(text);
        if (!j.ok()) {
            Diagnostic d;
            d.code = "mgl.schema.json_parse";
            d.message = j.error().message;
            out.diagnostics.push_back(d);
            return out;
        }
        auto m = migrateJson(j.value());
        out.diagnostics.insert(out.diagnostics.end(), m.diagnostics.begin(), m.diagnostics.end());
        if (!m.ok()) return out;
        auto l = fromJson(*m.json);
        out.diagnostics.insert(out.diagnostics.end(), l.diagnostics.begin(), l.diagnostics.end());
        // Migration and loading each cap their own list; the combined list keeps the same bound as the text path
        // (ParseLimits::maxDiagnostics, 100), so a JSON plan never reports more (found by the MGL fuzz campaign).
        if (out.diagnostics.size() > ParseLimits{}.maxDiagnostics) out.diagnostics.resize(ParseLimits{}.maxDiagnostics);
        out.document = std::move(l.document);
        return out;
    }
    auto r = parseText(text);
    out.diagnostics = std::move(r.diagnostics);
    out.document = std::move(r.document);
    return out;
}

EngineStage runEngineStage(const Document& doc, const Composition* base) {
    CompileOptions c;
    c.base = base;
    c.engineFallback = false;
    const CompileResult r = compile(doc, c);
    EngineStage out;
    for (const auto& d : r.diagnostics)
        if (d.severity == Severity::Error) out.errors.push_back(d);
    if (r.ok()) out.flags = mgl::songFlags(*r.composition);
    return out;
}

std::vector<Diagnostic> engineStageErrors(const Document& doc, const Composition* base) { return runEngineStage(doc, base).errors; }

PlanCheck checkPlan(std::string_view text, const Composition* base) {
    PlanCheck out;
    auto l = loadPlanSource(text);
    out.diagnostics = std::move(l.diagnostics);
    out.document = std::move(l.document);
    PlanPlaces places(out.document ? &*out.document : nullptr, text);  // MG-4024: bar and tick, or the reason why there is none
    if (out.document) {
        PreviewOptions o;
        o.base = base;
        out.preview = previewCompile(*out.document, o);
        // MG-1258: engine stage. The generator-free stages cannot see an engine's own input checks (a bass register
        // under an octave) or a patch that overlaps generated notes; run the strict compile once (engine fallback off,
        // seed 1, same base), only when everything else passed within the limits, and keep its errors, so "ok" implies
        // that the strict compile succeeds. Warnings and notes of that compile are not added.
        if (out.preview->ok && out.preview->estimate.withinLimits) {
            EngineStage stage = runEngineStage(*out.document, base);
            out.flags = std::move(stage.flags);  // MG-1982
            for (auto& d : stage.errors) {
                out.preview->diagnostics.push_back(std::move(d));
                out.preview->ok = false;
            }
        }
        // MG-1972: a REGISTER that the track's engine refuses, as a warning.
        auto registerFits = checkRegisterFit(*out.document, gen::GeneratorRegistry::builtin());
        locateAtTokens(*out.document, registerFits);
        for (auto& d : registerFits) out.preview->diagnostics.push_back(std::move(d));
        // MG-1970: invisible code points in the title and reserved names, as warnings (ok and exit codes unchanged).
        for (auto& d : nameDiagnostics(nameFindings(*out.document))) out.preview->diagnostics.push_back(std::move(d));
        places.apply(out.preview->diagnostics);
        out.diagnostics.insert(out.diagnostics.end(), out.preview->diagnostics.begin(), out.preview->diagnostics.end());
    }
    boundDiagnostics(out.diagnostics);  // MG-166: bounded and sanitized like the CLI
    places.apply(out.diagnostics);      // after the cut, so that the closing line says that the list was cut
    // MG-750: offered fixes (never applied) on the bounded list and on the preview's own copy the CLI lint path prints.
    attachFixes(out.diagnostics, text);
    if (out.preview) attachFixes(out.preview->diagnostics, text);
    return out;
}

bool compositionHasLocks(const Composition& c) {
    for (const auto& s : c.sections) if (s.locked) return true;
    for (const auto& ch : c.chords) if (ch.locked) return true;
    for (const auto& t : c.tracks) {
        if (t.locked) return true;
        for (const auto& n : t.notes) if (n.locked) return true;
    }
    return !regionLockSummaryKeys(c).empty();  // MG-3933: also a record that cannot be read
}

}  // namespace mg::mgl
