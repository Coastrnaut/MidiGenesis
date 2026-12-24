// MG-726 (R6-167): grammar-based sentence generator and fuzz harness over the MG-724 production table. Core module: no Qt,
// no I/O, no threads; the measured case time is the only wall-clock use.
#include "midigenesis/mgl/grammar_fuzz.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <exception>
#include <limits>
#include <memory>
#include <set>
#include <stdexcept>

#include "midigenesis/core/project.h"
#include "midigenesis/core/random.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/lint.h"
#include "midigenesis/mgl/preview.h"

namespace mg::mgl {

namespace {

using Clock = std::chrono::steady_clock;

// ---------------- right-hand side trees ----------------
struct Node {
    enum class Kind { Seq, Alt, Opt, Rep, Term } kind = Kind::Seq;
    char quote = 0;     // Term: '"', '\'' or 0 (production or token class name)
    std::string text;   // Term
    std::vector<Node> kids;
    std::vector<std::string> altIds;  // Alt: one id per branch
};

class RhsParser {
public:
    RhsParser(const std::string& rhs, std::string production) : s_(rhs), prod_(std::move(production)) {}
    bool parse(Node& out) {
        out = alt();
        skip();
        return ok_ && i_ == s_.size();
    }

private:
    const std::string& s_;
    std::string prod_;
    std::size_t i_ = 0;
    bool ok_ = true;

    void skip() {
        while (i_ < s_.size() && (s_[i_] == ' ' || s_[i_] == '\t' || s_[i_] == '\n' || s_[i_] == '\r')) ++i_;
    }
    bool at(char c) {
        skip();
        return i_ < s_.size() && s_[i_] == c;
    }
    Node alt() {
        std::vector<Node> branches;
        branches.push_back(seq());
        while (at('|')) {
            ++i_;
            branches.push_back(seq());
        }
        if (branches.size() == 1) return std::move(branches.front());
        Node n;
        n.kind = Node::Kind::Alt;
        n.kids = std::move(branches);
        return n;
    }
    Node seq() {
        Node n;
        n.kind = Node::Kind::Seq;
        n.kids.push_back(item());
        while (at(',')) {
            ++i_;
            n.kids.push_back(item());
        }
        if (n.kids.size() == 1) return std::move(n.kids.front());
        return n;
    }
    Node group(char close, Node::Kind kind) {
        ++i_;
        Node inner = alt();
        if (!at(close)) {
            ok_ = false;
            return inner;
        }
        ++i_;
        if (kind == Node::Kind::Seq) return inner;
        Node n;
        n.kind = kind;
        n.kids.push_back(std::move(inner));
        return n;
    }
    Node item() {
        skip();
        Node n;
        n.kind = Node::Kind::Term;
        if (i_ >= s_.size()) {
            ok_ = false;
            return n;
        }
        const char c = s_[i_];
        if (c == '"' || c == '\'') {
            const auto end = s_.find(c, i_ + 1);
            if (end == std::string::npos) {
                ok_ = false;
                i_ = s_.size();
                return n;
            }
            n.quote = c;
            n.text = s_.substr(i_ + 1, end - i_ - 1);
            i_ = end + 1;
            return n;
        }
        if (c == '[') return group(']', Node::Kind::Opt);
        if (c == '{') return group('}', Node::Kind::Rep);
        if (c == '(') return group(')', Node::Kind::Seq);
        std::size_t j = i_;
        while (j < s_.size() && (std::isalnum(static_cast<unsigned char>(s_[j])) || s_[j] == '_')) ++j;
        if (j == i_) {
            ok_ = false;
            i_ = s_.size();
            return n;
        }
        n.text = s_.substr(i_, j - i_);
        i_ = j;
        return n;
    }
};

void numberAlternatives(Node& n, const std::string& prod, int& counter) {
    if (n.kind == Node::Kind::Alt) {
        n.altIds.clear();
        for (std::size_t b = 0; b < n.kids.size(); ++b) n.altIds.push_back(prod + "#" + std::to_string(counter++));
    }
    for (auto& k : n.kids) numberAlternatives(k, prod, counter);
}

bool hasRep(const Node& n) {
    if (n.kind == Node::Kind::Rep) return true;
    return std::any_of(n.kids.begin(), n.kids.end(), [](const Node& k) { return hasRep(k); });
}

const std::set<std::string>& tokenClasses() {
    static const std::set<std::string> s = {"Integer", "Decimal", "Fraction", "String", "Identifier", "Symbol", "Keyword"};
    return s;
}

bool isWord(const std::string& s) { return !s.empty() && (std::isalpha(static_cast<unsigned char>(s[0])) || s[0] == '_'); }

struct Grammar {
    std::vector<const GrammarProduction*> order;
    std::map<std::string, const GrammarProduction*> byName;
    std::map<std::string, Node> trees;
    std::map<std::string, bool> opensScope;
    std::map<std::string, int> minHeight;  // minimal derivation height (production nesting)
    std::vector<std::string> altIds;       // every alternative id, table order
    std::set<std::string> badRhs;          // productions whose rhs does not parse

    explicit Grammar(const std::vector<GrammarProduction>& ps) {
        for (const auto& p : ps) {
            order.push_back(&p);
            byName[p.name] = &p;
            Node root;
            RhsParser parser(p.rhs, p.name);
            if (!parser.parse(root)) badRhs.insert(p.name);
            int counter = 0;
            numberAlternatives(root, p.name, counter);
            collectIds(root);
            opensScope[p.name] = hasRep(root);
            trees.emplace(p.name, std::move(root));
        }
        computeHeights();
    }

    void collectIds(const Node& n) {
        for (const auto& id : n.altIds) altIds.push_back(id);
        for (const auto& k : n.kids) collectIds(k);
    }

    int nodeHeight(const Node& n) const {
        constexpr int kInf = 1 << 20;
        switch (n.kind) {
            case Node::Kind::Term: {
                if (n.quote) return 0;
                if (tokenClasses().count(n.text)) return 0;
                auto it = minHeight.find(n.text);
                return it == minHeight.end() || it->second >= kInf ? kInf : it->second + 1;
            }
            case Node::Kind::Opt:
            case Node::Kind::Rep: return 0;
            case Node::Kind::Seq: {
                int h = 0;
                for (const auto& k : n.kids) h = std::max(h, nodeHeight(k));
                return h;
            }
            case Node::Kind::Alt: {
                int h = kInf;
                for (const auto& k : n.kids) h = std::min(h, nodeHeight(k));
                return h;
            }
        }
        return kInf;
    }

    void computeHeights() {
        constexpr int kInf = 1 << 20;
        for (const auto* p : order) minHeight[p->name] = kInf;
        for (bool changed = true; changed;) {
            changed = false;
            for (const auto* p : order) {
                const int h = nodeHeight(trees.at(p->name));
                if (h < minHeight[p->name]) {
                    minHeight[p->name] = h;
                    changed = true;
                }
            }
        }
    }
};

// ---------------- derivation ----------------
struct Tok {
    std::string text;
    bool required = false;
    bool keyword = false;  // double-quoted alphabetic terminal (reserved keyword)
    bool punct = false;    // double-quoted non-alphabetic terminal
};

struct Forcing {
    std::map<std::string, std::string> value;  // production -> raw text, first expansion
    std::map<std::string, int> branch;         // production -> top-level branch index, first expansion
};

class Deriver {
public:
    Deriver(const Grammar& g, const GrammarFuzzOptions& o, const std::map<std::string, int>& global, RandomStream& rng)
        : g_(g), o_(o), global_(global), rng_(rng) {}

    bool derive(const std::string& production, Forcing forcing = {}) {
        toks_.clear();
        alts_.clear();
        prods_.clear();
        undo_.clear();
        scopes_.assign(1, {});
        bytes_ = 0;
        lastWord_.clear();
        prevInt_ = 0;
        forcing_ = std::move(forcing);
        usedValue_.clear();
        usedBranch_.clear();
        return expandProd(production, 0, true);
    }

    const std::vector<Tok>& tokens() const { return toks_; }
    const std::vector<std::string>& alternatives() const { return alts_; }
    const std::vector<std::string>& productions() const { return prods_; }
    static std::string join(const std::vector<Tok>& ts) {
        std::string s;
        for (const auto& t : ts) {
            if (!s.empty()) s += ' ';
            s += t.text;
        }
        return s;
    }

private:
    const Grammar& g_;
    const GrammarFuzzOptions& o_;
    const std::map<std::string, int>& global_;
    RandomStream& rng_;
    std::vector<Tok> toks_;
    std::vector<std::string> alts_;
    std::vector<std::string> prods_;
    std::vector<std::set<std::string>> scopes_;
    std::vector<std::pair<std::size_t, std::string>> undo_;  // scope index, keyword inserted
    std::size_t bytes_ = 0;
    std::string lastWord_;
    long long prevInt_ = 0;
    Forcing forcing_;
    std::set<std::string> usedValue_, usedBranch_;

    struct Mark {
        std::size_t toks, alts, prods, undo, bytes;
        std::string lastWord;
        long long prevInt;
        std::set<std::string> usedValue, usedBranch;
    };
    Mark mark() const { return {toks_.size(), alts_.size(), prods_.size(), undo_.size(), bytes_, lastWord_, prevInt_, usedValue_, usedBranch_}; }
    void rollback(const Mark& m) {
        toks_.resize(m.toks);
        alts_.resize(m.alts);
        prods_.resize(m.prods);
        while (undo_.size() > m.undo) {
            scopes_[undo_.back().first].erase(undo_.back().second);
            undo_.pop_back();
        }
        bytes_ = m.bytes;
        lastWord_ = m.lastWord;
        prevInt_ = m.prevInt;
        usedValue_ = m.usedValue;
        usedBranch_ = m.usedBranch;
    }

    void emit(std::string text, bool required, bool keyword, bool punct) {
        bytes_ += text.size() + 1;
        toks_.push_back({std::move(text), required, keyword, punct});
    }

    template <class T>
    const T& pick(const std::vector<T>& v) { return v[static_cast<std::size_t>(rng_.below(v.size()))]; }

    std::string intText(long long v) {
        prevInt_ = v;
        return std::to_string(v);
    }

    // Plausible value of a token class in a production slot (the last grammar word decides the slot).
    std::string terminal(const std::string& cls, const std::string& prod) {
        const std::string& kw = lastWord_;
        if (cls == "Integer") {
            if (prod == "number") return kw == "TEMPO" ? intText(pick<long long>({90, 100, 120, 132})) : kw == "CUE" ? intText(pick<long long>({5, 8, 12, 30})) : kw == "=" ? intText(pick<long long>({1, 2, 4})) : intText(rng_.range(0, 1));
            if (prod == "interval_step") return intText(pick<long long>({-5, -3, -2, -1, 1, 2, 3, 4}));
            if (prod == "ratio") return intText(pick<long long>({2, 3}));
            if (prod == "beat") return intText(rng_.range(1, 4));
            if (kw == "MGL") return intText(1);
            if (kw == "PPQ") return intText(pick<long long>({96, 480, 960}));
            if (kw == "SECTION") return intText(pick<long long>({2, 4, 8}));
            if (kw == "BAR") return intText(rng_.range(1, 4));
            if (kw == "BARS") return intText(rng_.range(1, 2));
            if (kw == "..") return intText(prevInt_ + rng_.range(1, 2));
            if (kw == "CHANNEL") return intText(rng_.range(1, 16));
            if (kw == "PROGRAM") return intText(rng_.range(0, 127));
            if (kw == "VELOCITY") return intText(rng_.range(40, 120));
            if (kw == "CC" || kw == "=") return intText(rng_.range(0, 127));
            if (kw == "BEND") return intText(rng_.range(-512, 512));
            if (kw == "TRANSPOSE") return intText(pick<long long>({-7, -5, -2, 2, 5, 7}));
            if (kw == "TUNING") return "0";  // MG-1424
            if (kw == "DRUM_MAP") return intText(pick<long long>({36, 38, 42, 46}));
            if (kw == "FRAGMENT") return intText(rng_.range(1, 2));
            return intText(rng_.range(1, 4));
        }
        if (cls == "Decimal") return kw == "TEMPO" ? pick<std::string>({"88.5", "101.5"}) : kw == "=" ? pick<std::string>({"0.5", "0.25"}) : pick<std::string>({"0.2", "0.4", "0.6", "0.8"});
        if (cls == "Fraction") {
            if (prod == "meter" || kw == "METER") return pick<std::string>({"4/4", "3/4", "6/8", "7/8"});
            if (prod == "beat") return pick<std::string>({"3/2", "5/2"});
            if (prod == "ratio") return pick<std::string>({"3/2", "1/2"});
            return pick<std::string>({"1/4", "1/8", "1/2", "1/16", "1/8."});
        }
        if (cls == "String") return pick<std::string>({"\"Fuzz Song\"", "\"Night Bus\""});
        if (cls == "Symbol") {
            if (prod == "chord") return pick<std::string>({"C/E", "G/B", "F#m", "Bb/D"});
            if (prod == "tonic_mode") return pick<std::string>({"F#_DORIAN", "F#_MINOR", "C#_MINOR"});
            return pick<std::string>({"F#3", "C#5", "F#4", "G#4"});  // pitch
        }
        if (cls == "Keyword") return pick<std::string>({"BPM", "BEAT", "LENGTH"});
        // Identifier
        if (prod == "chord") return pick<std::string>({"C", "Dm", "Em", "F", "G", "Am", "G7", "Dm7"});
        if (prod == "repeat_count") return pick<std::string>({"x2", "x3", "x4"});
        if (prod == "tonic_mode") return pick<std::string>({"C_MAJOR", "A_MINOR", "D_DORIAN", "G_MAJOR"});
        if (prod == "pitch") return pick<std::string>({"C4", "D4", "E4", "G4", "A4", "C5", "E5", "G3", "A3", "C3"});
        if (prod == "word" && kw == "GENRE") return pick<std::string>({"pop", "jazz", "house"});
        if (prod == "word" && kw == "STYLE") return pick<std::string>({"LOFI", "DREAMY", "DUB"});  // MG-1959
        if (prod == "word" && kw == "TUNING") return pick<std::string>({"EDO19", "JUST"});  // MG-1424
        if (prod == "word" && kw == "SCALE") return pick<std::string>({"BLUES", "DORIAN", "MAJOR_PENTATONIC"});
        if (prod == "word") return pick<std::string>({"VERSE", "CHORUS", "INTRO", "OUTRO", "BASS", "PIANO", "LEAD", "PAD"});
        if (prod == "param") return pick<std::string>({"density", "length", "rate", "octave_jump"});
        if (prod == "follow") return "main";
        if (kw == "ENGINE") return pick<std::string>({"bass_octave", "comp_block", "arp_up", "pad_voice_led"});
        if (prod == "name") {
            if (kw == "SECTION" || kw == "IN" || kw == "SECTIONS" || kw == ",") return pick<std::string>({"A", "B", "VERSE_1"});
            if (kw == "THEME" || kw == "FROM") return pick<std::string>({"MAIN", "HOOK"});
            if (kw == "PHRASE") return pick<std::string>({"LINE", "CELL"});
            if (kw == "TRACK") return pick<std::string>({"LEAD", "BASS", "KEYS"});
            if (kw == "HARMONY") return "main";
            if (kw == "INSTRUMENT") return pick<std::string>({"electric_bass", "piano"});
            return pick<std::string>({"MAIN", "A", "LEAD"});
        }
        return "main";
    }

    // Order in which the branches of an alternation are tried.
    std::vector<std::size_t> branchOrder(const Node& n, int depth) {
        std::vector<std::size_t> idx(n.kids.size());
        for (std::size_t i = 0; i < idx.size(); ++i) idx[i] = i;
        rng_.shuffle(idx);
        if (depth >= o_.maxDepth || bytes_ > o_.maxBytes) {
            std::stable_sort(idx.begin(), idx.end(), [&](std::size_t a, std::size_t b) { return g_.nodeHeight(n.kids[a]) < g_.nodeHeight(n.kids[b]); });
            return idx;
        }
        if (o_.mode == "uniform") return idx;
        auto visits = [&](std::size_t b) {
            const auto& id = n.altIds[b];
            auto it = global_.find(id);
            int c = it == global_.end() ? 0 : it->second;
            c += static_cast<int>(std::count(alts_.begin(), alts_.end(), id));
            return c;
        };
        std::stable_sort(idx.begin(), idx.end(), [&](std::size_t a, std::size_t b) { return visits(a) < visits(b); });
        return idx;
    }

    // `ownerScope`: scope index against which the production's own limited keywords are checked.
    bool expandNode(const Node& n, const GrammarProduction& p, int depth, bool required, std::size_t ownerScope, bool topLevel) {
        switch (n.kind) {
            case Node::Kind::Term: {
                if (n.quote) {
                    const bool word = isWord(n.text);
                    if (word) {  // a contextual word such as GENRE may have a limit too
                        auto lim = p.limits.find(n.text);
                        if (lim != p.limits.end() && (lim->second == "once" || lim->second == "once_per_document")) {
                            auto& scope = scopes_[ownerScope];
                            if (scope.count(n.text)) return false;
                            scope.insert(n.text);
                            undo_.push_back({ownerScope, n.text});
                        }
                    }
                    emit(n.text, required, n.quote == '"' && word, n.quote == '"' && !word);
                    lastWord_ = n.text;
                    return true;
                }
                if (tokenClasses().count(n.text)) {
                    emit(terminal(n.text, p.name), required, false, false);
                    return true;
                }
                return expandProd(n.text, depth + 1, required);
            }
            case Node::Kind::Seq:
                for (const auto& k : n.kids)
                    if (!expandNode(k, p, depth, required, ownerScope, false)) return false;
                return true;
            case Node::Kind::Opt: {
                if (depth >= o_.maxDepth || bytes_ > o_.maxBytes || !rng_.chance(0.5)) return true;
                const Mark m = mark();
                if (!expandNode(n.kids.front(), p, depth, false, ownerScope, false)) rollback(m);
                return true;
            }
            case Node::Kind::Rep: {
                const int count = depth >= o_.maxDepth || bytes_ > o_.maxBytes ? 0 : rng_.range(0, 3);
                for (int i = 0; i < count; ++i) {
                    const Mark m = mark();
                    if (!expandNode(n.kids.front(), p, depth, false, ownerScope, false)) {
                        rollback(m);
                        break;
                    }
                }
                return true;
            }
            case Node::Kind::Alt: {
                std::vector<std::size_t> order;
                auto forced = forcing_.branch.find(p.name);
                if (topLevel && forced != forcing_.branch.end() && !usedBranch_.count(p.name)) {
                    usedBranch_.insert(p.name);
                    order.push_back(static_cast<std::size_t>(forced->second));
                } else {
                    order = branchOrder(n, depth);
                }
                for (const auto b : order) {
                    if (b >= n.kids.size()) continue;
                    const Mark m = mark();
                    alts_.push_back(n.altIds[b]);
                    // An alternative that is one production (theme_item -> theme_meter) counts its limits in the same block.
                    const Node& kid = n.kids[b];
                    const bool production = kid.kind == Node::Kind::Term && !kid.quote && !tokenClasses().count(kid.text);
                    if (production ? expandProd(kid.text, depth + 1, required, ownerScope) : expandNode(kid, p, depth, required, ownerScope, false)) return true;
                    rollback(m);
                }
                return false;
            }
        }
        return false;
    }

    bool expandProd(const std::string& name, int depth, bool required) { return expandProd(name, depth, required, scopes_.size() - 1); }
    bool expandProd(const std::string& name, int depth, bool required, std::size_t owner) {
        auto pit = g_.byName.find(name);
        if (pit == g_.byName.end() || g_.badRhs.count(name)) return false;
        const GrammarProduction& p = *pit->second;
        auto fv = forcing_.value.find(name);
        if (fv != forcing_.value.end() && !usedValue_.count(name)) {
            usedValue_.insert(name);
            emit(fv->second, required, false, false);
            prods_.push_back(name);
            return true;
        }
        const bool opens = g_.opensScope.at(name);
        if (opens) scopes_.emplace_back();
        const Mark m = mark();
        const bool ok = expandNode(g_.trees.at(name), p, depth, required, owner, true);
        if (opens) scopes_.pop_back();
        if (!ok) {
            rollback(m);
            return false;
        }
        prods_.insert(prods_.begin() + static_cast<std::ptrdiff_t>(m.prods), name);
        return true;
    }
};

// ---------------- running a case ----------------
int lineOfPlaceholder(const std::string& context) {
    const auto pos = context.find("%s");
    if (pos == std::string::npos) return 1;
    return 1 + static_cast<int>(std::count(context.begin(), context.begin() + static_cast<std::ptrdiff_t>(pos), '\n'));
}

std::string locator(int line, int sentenceLine) {
    if (line <= 0) return "-";
    if (line < sentenceLine) return "b" + std::to_string(line);
    return "s+" + std::to_string(line - sentenceLine);
}

struct Diag {
    std::string code;
    int line = 0;
    bool error = false;
};

struct PassResult {
    std::vector<Diag> diags;   // parse, semantic, lint (and compile when run)
    std::vector<GrammarFuzzFinding> findings;
    bool parsed = false;
};

// MG-1407: a finding with its identity (code from the kind only, the offending name beside the case number).
GrammarFuzzFinding finding(const std::string& kind, const std::string& stage, std::size_t caseIndex, std::string detail, std::string name) {
    return {kind, stage, caseIndex, std::move(detail), "mgl.fuzz." + kind, std::move(name)};
}

// A diagnostic code (dotted, no spaces) or "" for free text.
bool looksLikeCode(const std::string& s) { return !s.empty() && s.find('.') != std::string::npos && s.find(' ') == std::string::npos; }

PassResult diagnosticPass(const std::string& text, const FuzzCase& c, const GrammarFuzzOptions& o, bool compileToo, bool withHook) {
    PassResult r;
    auto add = [&](const char* kind, const char* stage, std::string detail) {
        std::string name = std::string(kind) == "unsanitized" && looksLikeCode(detail) ? detail : c.production;
        r.findings.push_back(finding(kind, stage, c.index, std::move(detail), std::move(name)));
    };
    auto bounded = [&](const char* stage, const std::vector<Diagnostic>& ds) {
        if (ds.size() > 101) add("unbounded", stage, std::to_string(ds.size()) + " diagnostics");
        for (const auto& d : ds)
            if (!isSanitized(d, o.robustness.maxDiagnosticBytes)) {
                add("unsanitized", stage, d.code);
                break;
            }
        for (const auto& d : ds) r.diags.push_back({d.code, d.location.line, d.severity == Severity::Error});
    };
    auto guarded = [&](const char* stage, const std::function<void()>& fn) {
        try {
            fn();
        } catch (const std::exception& e) {
            add("exception", stage, e.what());
        } catch (...) {
            add("exception", stage, "non-standard exception");
        }
    };
    PlanLoad loaded;
    guarded("parse", [&] {
        if (withHook && o.parseFaultHook) o.parseFaultHook(c);
        loaded = loadPlanSource(text);
        bounded("parse", loaded.diagnostics);
    });
    if (!loaded.document) return r;
    r.parsed = true;
    const Document& doc = *loaded.document;
    PreviewReport pv;
    guarded("semantic", [&] {
        PreviewOptions po;
        po.limits.maxNotes = o.robustness.maxNotes;
        pv = previewCompile(doc, po);
        bounded("semantic", pv.diagnostics);
    });
    guarded("lint", [&] {
        auto lr = lintPlan(doc);
        if (lr.findings.size() > 101) add("unbounded", "lint", std::to_string(lr.findings.size()) + " findings");
        for (const auto& f : lr.findings) r.diags.push_back({f.rule, f.location.line, f.severity == Severity::Error});
    });
    if (compileToo && pv.ok && pv.estimate.noteUpperBound <= o.robustness.maxNotes * 4) {
        guarded("compile", [&] {
            CompileOptions co;
            co.seed = 1;
            co.limits.maxNotes = o.robustness.maxNotes;
            auto cr = compile(doc, co);
            bounded("compile", cr.diagnostics);
        });
    }
    return r;
}

std::vector<std::string> codesOf(const std::vector<Diag>& ds, int sentenceLine) {
    std::vector<std::string> out;
    for (const auto& d : ds) out.push_back(d.code + "@" + locator(d.line, sentenceLine));
    std::sort(out.begin(), out.end());
    return out;
}

// Inserts `insert` at the start of the given 1-based line.
std::string insertAtLine(const std::string& text, int line, const std::string& insert) {
    std::size_t pos = 0;
    for (int l = 1; l < line && pos != std::string::npos; ++l) {
        pos = text.find('\n', pos);
        if (pos != std::string::npos) ++pos;
    }
    if (pos == std::string::npos) pos = text.size();
    return text.substr(0, pos) + insert + text.substr(pos);
}

bool startsWith(const std::string& s, const std::string& p) { return s.compare(0, p.size(), p) == 0; }

bool codeMatches(const std::string& code, const std::vector<std::string>& expected) {
    for (const auto& e : expected)
        if (!e.empty() && e.back() == '.' ? startsWith(code, e) : code == e) return true;
    return false;
}

std::string clip(const std::string& s, std::size_t n = 160) {
    std::string out;
    for (char ch : s.substr(0, n)) out += ch == '\n' ? '|' : ch;
    return s.size() > n ? out + "..." : out;
}

}  // namespace

// ---------------- public helpers ----------------
const std::vector<std::string>& grammarMutationClasses() {
    static const std::vector<std::string> c = {"token_deletion",      "wrong_keyword",        "swapped_items", "unclosed_block",
                                               "duplicate_singleton", "out_of_range_number",  "undeclared_reference",
                                               "bad_duration",        "bad_chord",            "excess_nesting"};
    return c;
}

MutationLabel grammarMutationLabel(const std::string& c) {
    if (c == "duplicate_singleton") return {"", {"mgl.parse.duplicate_statement", "mgl.parse.duplicate_item"}};
    if (c == "out_of_range_number") return {"number", {"mgl.sem.range"}};
    if (c == "undeclared_reference") return {"track_item", {"mgl.sem.unknown_reference"}};
    if (c == "bad_duration") return {"duration", {"mgl.parse.bad_duration"}};
    if (c == "bad_chord") return {"chord", {"mgl.parse.bad_chord"}};
    if (c == "excess_nesting") return {"harmony_element", {"mgl.parse.too_deep"}};
    return {"", {"mgl.parse."}};
}

std::vector<std::string> grammarAlternativeIds(const GrammarProduction& p) {
    Node root;
    RhsParser parser(p.rhs, p.name);
    if (!parser.parse(root)) return {};
    int counter = 0;
    numberAlternatives(root, p.name, counter);
    std::vector<std::string> out;
    std::function<void(const Node&)> walk = [&](const Node& n) {
        for (const auto& id : n.altIds) out.push_back(id);
        for (const auto& k : n.kids) walk(k);
    };
    walk(root);
    return out;
}

double GrammarFuzzReport::productionCoverage() const {
    if (productionCounts.empty()) return 0;
    std::size_t ok = 0;
    for (const auto& [n, c] : productionCounts) ok += c >= k ? 1 : 0;
    return static_cast<double>(ok) / static_cast<double>(productionCounts.size());
}

double GrammarFuzzReport::alternativeCoverage() const {
    if (alternativeCounts.empty()) return 1;
    std::size_t ok = 0;
    for (const auto& [n, c] : alternativeCounts) ok += c >= k ? 1 : 0;
    return static_cast<double>(ok) / static_cast<double>(alternativeCounts.size());
}

std::vector<std::string> GrammarFuzzReport::uncovered() const {
    std::vector<std::string> out;
    for (const auto& [n, c] : productionCounts)
        if (c < k) out.push_back(n);
    for (const auto& [n, c] : alternativeCounts)
        if (c < k) out.push_back(n);
    return out;
}

std::size_t GrammarFuzzReport::findingsOfKind(const std::string& kind) const {
    return static_cast<std::size_t>(std::count_if(findings.begin(), findings.end(), [&](const GrammarFuzzFinding& f) { return f.kind == kind; }));
}

Json GrammarFuzzReport::reportJson() const {
    Json o = Json::object();
    o["schema"] = Json(kGrammarFuzzSchema);
    o["seed"] = Json(static_cast<std::int64_t>(seed));
    o["k"] = Json(k);
    o["mode"] = Json(mode);
    std::size_t valid = 0;
    for (const auto& c : cases) valid += c.mode == "valid" ? 1 : 0;
    o["cases"] = Json(static_cast<std::int64_t>(cases.size()));
    o["valid"] = Json(static_cast<std::int64_t>(valid));
    o["invalid"] = Json(static_cast<std::int64_t>(cases.size() - valid));
    o["production_coverage"] = Json(productionCoverage());
    o["alternative_coverage"] = Json(alternativeCoverage());
    Json unc = Json::array();
    for (const auto& u : uncovered()) unc.push(Json(u));
    o["uncovered"] = std::move(unc);
    Json un = Json::array();
    for (const auto& u : unreachable) un.push(Json(u));
    o["unreachable"] = std::move(un);
    auto counts = [](const std::map<std::string, int>& m) {
        Json j = Json::object();
        for (const auto& [n, c] : m) j[n] = Json(c);
        return j;
    };
    o["production_counts"] = counts(productionCounts);
    o["alternative_counts"] = counts(alternativeCounts);
    o["class_counts"] = counts(classCounts);
    o["label_hits"] = counts(labelHits);
    Json fs = Json::array();
    for (const auto& f : findings)
        fs.push(Json(JsonObject{{"kind", Json(f.kind)}, {"stage", Json(f.stage)}, {"case", Json(static_cast<std::int64_t>(f.caseIndex))}, {"detail", Json(f.detail)},
                                {"code", Json(f.code)}, {"name", Json(f.name)}}));  // MG-1407
    o["findings"] = std::move(fs);
    Json rs = Json::array();
    for (const auto& r : records) {
        Json codes = Json::array();
        for (const auto& c : r.codes) codes.push(Json(c));
        rs.push(Json(JsonObject{{"index", Json(static_cast<std::int64_t>(r.index))},
                                {"mode", Json(r.mode)},
                                {"class", Json(r.mutationClass)},
                                {"production", Json(r.production)},
                                {"bytes", Json(static_cast<std::int64_t>(r.bytes))},
                                {"sha256", Json(r.sha256)},
                                {"expected", Json(r.expected)},
                                {"codes", std::move(codes)}}));
    }
    o["case_records"] = std::move(rs);
    return o;
}

Json GrammarFuzzReport::timingsJson() const {
    Json o = Json::object();
    Json cs = Json::array();
    double maxSeconds = 0;
    int slow = 0;
    for (const auto& r : records) {
        cs.push(Json(JsonObject{{"index", Json(static_cast<std::int64_t>(r.index))}, {"bytes", Json(static_cast<std::int64_t>(r.bytes))}, {"seconds", Json(r.seconds)}}));
        maxSeconds = std::max(maxSeconds, r.seconds);
        slow += r.seconds > softSeconds ? 1 : 0;
    }
    o["cases"] = std::move(cs);
    o["max_seconds"] = Json(maxSeconds);
    o["slow"] = Json(slow);
    o["soft_seconds"] = Json(softSeconds);
    return o;
}

std::string GrammarFuzzReport::caseListText() const {
    std::string s;
    for (const auto& r : records)
        s += std::to_string(r.index) + "\t" + r.mode + "\t" + r.mutationClass + "\t" + r.production + "\t" + std::to_string(r.bytes) + "\t" + r.sha256 + "\n";
    return s;
}

// ---------------- the campaign ----------------
namespace {

class Campaign {
public:
    explicit Campaign(const GrammarFuzzOptions& o) : o_(o), g_(o.productions ? *o.productions : grammarProductions()) {
        report_.seed = o.seed;
        report_.k = o.k;
        report_.mode = o.mode;
        report_.softSeconds = o.caseSoftSeconds;
        for (const auto* p : g_.order) report_.productionCounts[p->name] = 0;
        for (const auto& id : g_.altIds) report_.alternativeCounts[id] = 0;
    }

    GrammarFuzzReport run() {
        if (o_.valid) runValid();
        if (o_.invalid) runInvalid();
        return std::move(report_);
    }

private:
    const GrammarFuzzOptions& o_;
    Grammar g_;
    GrammarFuzzReport report_;

    int minCount(const GrammarProduction& p) const {
        int m = report_.productionCounts.at(p.name);
        for (const auto& [id, c] : report_.alternativeCounts)
            if (startsWith(id, p.name + "#")) m = std::min(m, c);
        return m;
    }

    FuzzCase makeCase(const std::string& production, const std::string& sentence, const Deriver& d, const std::string& mode) {
        const auto& p = *g_.byName.at(production);
        FuzzCase c;
        c.index = report_.cases.size();
        c.mode = mode;
        c.production = production;
        c.text = grammarSentenceText(p, sentence);
        c.alternatives = d.alternatives();
        c.productions = d.productions();
        c.sentenceLine = lineOfPlaceholder(p.context);
        return c;
    }

    void execute(FuzzCase c) {
        const auto t0 = Clock::now();
        // MG-166 bounded-failure oracle (its compile is replaced by the diagnostic pass's compile).
        FuzzOptions fo = o_.robustness;
        fo.compile = false;
        FuzzReport fr;
        checkInput(c.text, fo, c.index, fr);
        for (const auto& f : fr.findings)
            report_.findings.push_back(finding(f.kind, f.stage, c.index, f.detail, f.kind == "unsanitized" && looksLikeCode(f.detail) ? f.detail : c.production));
        PassResult pr = diagnosticPass(c.text, c, o_, true, true);
        for (auto& f : pr.findings) report_.findings.push_back(std::move(f));
        GrammarFuzzCaseRecord rec;
        rec.index = c.index;
        rec.mode = c.mode;
        rec.mutationClass = c.mutationClass;
        rec.production = c.production;
        rec.bytes = c.text.size();
        rec.sha256 = sha256Hex(c.text);
        rec.codes = codesOf(pr.diags, c.sentenceLine);
        if (c.mode == "valid") {
            for (const auto& d : pr.diags)
                if (d.error && (startsWith(d.code, "mgl.parse.") || startsWith(d.code, "mgl.lex."))) {
                    report_.findings.push_back(finding("disagreement", "parse", c.index, d.code + " on a derived sentence: " + clip(c.text), d.code));
                    break;
                }
            if (o_.stability) stability(c, pr);
        } else {
            rec.expected = c.expectedCode + "@" + std::to_string(c.expectedLineFrom) + ".." + std::to_string(c.expectedLineTo);
            std::vector<std::string> want = {c.expectedCode};
            bool hit = false;
            for (const auto& d : pr.diags)
                if (codeMatches(d.code, want) && d.line >= c.expectedLineFrom && d.line <= c.expectedLineTo) hit = true;
            if (hit) ++report_.labelHits[c.mutationClass];
            else report_.findings.push_back(finding("expectation", "label", c.index, c.mutationClass + ": expected " + rec.expected + ", got [" + joinCodes(pr.diags) + "] in " + clip(c.text), c.mutationClass));
        }
        rec.seconds = std::chrono::duration<double>(Clock::now() - t0).count();
        if (rec.seconds > fo.caseSeconds) report_.findings.push_back(finding("timeout", "all", c.index, "case over the hard cap", c.production));
        report_.records.push_back(std::move(rec));
        report_.cases.push_back(std::move(c));
    }

    static std::string joinCodes(const std::vector<Diag>& ds) {
        std::string s;
        for (const auto& d : ds) s += (s.empty() ? "" : ", ") + d.code + "@" + std::to_string(d.line);
        return s;
    }

    // Diagnostic codes and relative locators must not change under rerun and whitespace and comment perturbation.
    void stability(const FuzzCase& c, const PassResult& first) {
        auto stableCodes = [&](const std::string& text, int sentenceLine) {
            FuzzCase pc = c;
            pc.sentenceLine = sentenceLine;
            auto r = diagnosticPass(text, pc, o_, false, false);
            return codesOf(r.diags, sentenceLine);
        };
        (void)first;  // the stable set excludes compile diagnostics: the reference is recomputed without compile
        const auto ref = stableCodes(c.text, c.sentenceLine);
        const auto& p = *g_.byName.at(c.production);
        const std::string sentence = sentenceOf(c, p);
        std::string spaced;
        for (char ch : sentence) spaced += ch == ' ' ? std::string("  ") : std::string(1, ch);
        struct Variant {
            const char* name;
            std::string text;
            int line;
        };
        const std::vector<Variant> variants = {
            {"rerun", c.text, c.sentenceLine},
            {"spaces", grammarSentenceText(p, spaced), c.sentenceLine},
            {"blank_line", insertAtLine(c.text, c.sentenceLine, "\n"), c.sentenceLine + 1},
            {"comment_line", insertAtLine(c.text, c.sentenceLine, "// fuzz perturbation\n"), c.sentenceLine + 1},
        };
        for (const auto& v : variants) {
            const auto got = stableCodes(v.text, v.line);
            if (got != ref) {
                std::string a, b;
                for (const auto& x : ref) a += x + " ";
                for (const auto& x : got) b += x + " ";
                report_.findings.push_back(finding("stability", "parse", c.index, std::string(v.name) + ": [" + a + "] vs [" + b + "]", v.name));
            }
        }
    }

    static std::string sentenceOf(const FuzzCase& c, const GrammarProduction& p) {
        const auto pos = p.context.find("%s");
        if (pos == std::string::npos) return c.text;
        const std::size_t tail = p.context.size() - pos - 2;
        return c.text.substr(pos, c.text.size() - pos - tail);
    }

    void record(const FuzzCase& c) {
        for (const auto& n : c.productions) ++report_.productionCounts[n];
        for (const auto& a : c.alternatives) ++report_.alternativeCounts[a];
    }

    void runValid() {
        RandomStream rng = RandomStream(o_.seed).substream("mgl/grammar-fuzz/valid");
        std::map<std::string, int> failures;
        std::set<std::string> unreachable;
        while (report_.cases.size() < o_.maxCases) {
            const GrammarProduction* target = nullptr;
            int best = std::numeric_limits<int>::max();
            for (const auto* p : g_.order) {
                if (unreachable.count(p->name)) continue;
                const int m = minCount(*p);
                if (m < best) {
                    best = m;
                    target = p;
                }
            }
            if (!target || best >= o_.k) break;
            Deriver d(g_, o_, report_.alternativeCounts, rng);
            if (!d.derive(target->name)) {
                if (++failures[target->name] >= 50) unreachable.insert(target->name);
                continue;
            }
            FuzzCase c = makeCase(target->name, Deriver::join(d.tokens()), d, "valid");
            if (c.text.size() > o_.maxBytes + 256) continue;
            record(c);
            execute(std::move(c));
        }
        report_.unreachable.assign(unreachable.begin(), unreachable.end());
    }

    // ---- invalid mode ----
    std::vector<const GrammarProduction*> hostsOfKind(std::initializer_list<const char*> kinds) const {
        std::vector<const GrammarProduction*> out;
        for (const auto* p : g_.order)
            for (const char* k : kinds)
                if (p->kind == k && p->context.find("%s") != std::string::npos) out.push_back(p);
        return out;
    }

    bool deriveIn(Deriver& d, const std::string& prod, Forcing f = {}) {
        if (!g_.byName.count(prod)) return false;
        return d.derive(prod, std::move(f));
    }

    void addInvalid(const std::string& cls, const std::string& production, const std::string& sentence, const Deriver& d, const std::string& code,
                    int lineFrom, int lineTo, const std::string* wholeText = nullptr) {
        FuzzCase c = makeCase(production, sentence, d, "invalid");
        if (wholeText) c.text = *wholeText;
        c.mutationClass = cls;
        c.expectedCode = code;
        c.expectedLineFrom = lineFrom;
        c.expectedLineTo = lineTo;
        ++report_.classCounts[cls];
        execute(std::move(c));
    }

    void runInvalid() {
        const int perClass = std::max(1, o_.k);
        const auto statementHosts = hostsOfKind({"statement", "item"});
        std::vector<const GrammarProduction*> blockHosts;
        for (const auto* p : hostsOfKind({"statement"}))
            if (p->rhs.find("\"{\"") != std::string::npos && p->rhs.find("[ \"{\"") == std::string::npos) blockHosts.push_back(p);
        const std::vector<std::string> safeWrong = {"BPM", "BEAT", "LENGTH", "FROM"};
        for (const auto& cls : grammarMutationClasses()) {
            RandomStream rng = RandomStream(o_.seed).substream("mgl/grammar-fuzz/invalid/" + cls);
            const auto label = grammarMutationLabel(cls);
            int made = 0;
            for (int attempt = 0; made < perClass && attempt < perClass * 20; ++attempt) {
                Deriver d(g_, o_, report_.alternativeCounts, rng);
                if (cls == "token_deletion" || cls == "wrong_keyword" || cls == "swapped_items") {
                    if (statementHosts.empty()) break;
                    const auto* host = statementHosts[static_cast<std::size_t>(attempt) % statementHosts.size()];
                    if (!deriveIn(d, host->name)) continue;
                    std::vector<Tok> ts = d.tokens();
                    std::vector<std::size_t> sites;
                    for (std::size_t i = 0; i < ts.size(); ++i) {
                        if (!ts[i].required) continue;
                        if (cls == "token_deletion" && (ts[i].keyword || ts[i].punct) && ts.size() > 1) sites.push_back(i);
                        if (cls == "wrong_keyword" && ts[i].keyword) sites.push_back(i);
                        if (cls == "swapped_items" && ts[i].keyword && i + 1 < ts.size() && ts[i + 1].text != ts[i].text) sites.push_back(i);
                    }
                    if (sites.empty()) continue;
                    const std::size_t at = sites[static_cast<std::size_t>(rng.below(sites.size()))];
                    if (cls == "token_deletion") ts.erase(ts.begin() + static_cast<std::ptrdiff_t>(at));
                    else if (cls == "wrong_keyword") {
                        std::string w;
                        for (const auto& s : safeWrong)
                            if (s != ts[at].text) {
                                w = s;
                                break;
                            }
                        ts[at].text = w;
                    } else std::swap(ts[at], ts[at + 1]);
                    const int line = lineOfPlaceholder(host->context);
                    addInvalid(cls, host->name, Deriver::join(ts), d, label.codes.front(), line, line + 1);
                    ++made;
                } else if (cls == "unclosed_block") {
                    if (blockHosts.empty()) break;
                    const auto* host = blockHosts[static_cast<std::size_t>(attempt) % blockHosts.size()];
                    if (!deriveIn(d, host->name)) continue;
                    std::vector<Tok> ts = d.tokens();
                    std::size_t last = ts.size();
                    for (std::size_t i = 0; i < ts.size(); ++i)
                        if (ts[i].text == "}" && ts[i].required) last = i;
                    if (last == ts.size()) continue;
                    ts.erase(ts.begin() + static_cast<std::ptrdiff_t>(last));
                    const int line = lineOfPlaceholder(host->context);
                    addInvalid(cls, host->name, Deriver::join(ts), d, label.codes.front(), line, line + 1);
                    ++made;
                } else if (cls == "duplicate_singleton") {
                    if (attempt % 2 == 0) {
                        // statement level: two once_per_document statements
                        std::vector<const GrammarProduction*> once;
                        for (const auto* p : hostsOfKind({"statement"}))
                            for (const auto& [kw, lim] : p->limits)
                                if (lim == "once_per_document") once.push_back(p);
                        if (once.empty()) continue;
                        const auto* host = once[static_cast<std::size_t>(attempt / 2) % once.size()];
                        if (!deriveIn(d, host->name)) continue;
                        const std::string s1 = Deriver::join(d.tokens());
                        Deriver d2(g_, o_, report_.alternativeCounts, rng);
                        if (!deriveIn(d2, host->name)) continue;
                        const std::string s2 = Deriver::join(d2.tokens());
                        const std::string text = "MGL 1\n" + s1 + "\n" + s2 + "\n";
                        addInvalid(cls, host->name, s1, d, "mgl.parse.duplicate_statement", 3, 3, &text);
                    } else {
                        // item level: one item alternative whose keyword is limited `once`, twice in one block
                        std::vector<std::pair<const GrammarProduction*, int>> once;
                        for (const auto* p : hostsOfKind({"item"})) {
                            const Node& root = g_.trees.at(p->name);
                            if (root.kind != Node::Kind::Alt) continue;
                            for (std::size_t b = 0; b < root.kids.size(); ++b) {
                                const Node* first = &root.kids[b];
                                while (first->kind == Node::Kind::Seq && !first->kids.empty()) first = &first->kids.front();
                                if (first->kind != Node::Kind::Term || first->quote != '"') continue;
                                auto lim = p->limits.find(first->text);
                                if (lim != p->limits.end() && lim->second == "once") once.push_back({p, static_cast<int>(b)});
                            }
                        }
                        if (once.empty()) continue;
                        const auto& pick = once[static_cast<std::size_t>(attempt / 2) % once.size()];
                        Forcing f;
                        f.branch[pick.first->name] = pick.second;
                        if (!deriveIn(d, pick.first->name, f)) continue;
                        const std::string s1 = Deriver::join(d.tokens());
                        Deriver d2(g_, o_, report_.alternativeCounts, rng);
                        if (!deriveIn(d2, pick.first->name, f)) continue;
                        const int line = lineOfPlaceholder(pick.first->context);
                        addInvalid(cls, pick.first->name, s1 + "; " + Deriver::join(d2.tokens()), d, "mgl.parse.duplicate_item", line, line + 1);
                    }
                    ++made;
                } else {
                    // value-forcing classes on a host production in its context
                    std::string host;
                    Forcing f;
                    if (cls == "out_of_range_number") {
                        host = "tempo";
                        f.value["number"] = std::vector<std::string>{"0", "1000", "5000", "-20"}[static_cast<std::size_t>(rng.below(4))];
                    } else if (cls == "undeclared_reference") {
                        host = "track_item";
                        const auto it = g_.byName.find(host);
                        int theme = -1;
                        if (it != g_.byName.end()) {
                            const Node& root = g_.trees.at(host);
                            for (std::size_t b = 0; b < root.kids.size(); ++b) {
                                const Node* first = &root.kids[b];
                                while (first->kind == Node::Kind::Seq && !first->kids.empty()) first = &first->kids.front();
                                if (first->kind == Node::Kind::Term && first->text == "THEME") theme = static_cast<int>(b);
                            }
                        }
                        if (theme < 0) break;
                        f.branch[host] = theme;
                        f.value["name"] = "UNDECLARED_" + std::to_string(made);
                    } else if (cls == "bad_duration") {
                        host = "pickup";
                        f.value["duration"] = std::vector<std::string>{"1/3", "1/6", "1/12", "3/10"}[static_cast<std::size_t>(rng.below(4))];
                    } else if (cls == "bad_chord") {
                        host = "harmony";
                        f.value["harmony_bars"] = "C | " + std::vector<std::string>{"H7", "J9", "Qm", "Zb9"}[static_cast<std::size_t>(rng.below(4))] + " | G";
                    } else if (cls == "excess_nesting") {
                        host = "harmony";
                        const int depth = 9 + static_cast<int>(rng.below(4));
                        std::string open, close;
                        for (int i = 0; i < depth; ++i) {
                            open += "[ ";
                            close += " ]";
                        }
                        f.value["harmony_bars"] = open + "C" + close;
                    }
                    if (host.empty() || !deriveIn(d, host, f)) continue;
                    const int line = lineOfPlaceholder(g_.byName.at(host)->context);
                    addInvalid(cls, host, Deriver::join(d.tokens()), d, label.codes.front(), line, line + 1);
                    ++made;
                }
            }
        }
    }
};

}  // namespace

std::vector<std::string> findingIdentities(const GrammarFuzzReport& report) {
    std::set<std::string> ids;
    for (const auto& f : report.findings) ids.insert(f.code + "\t" + f.name);
    return {ids.begin(), ids.end()};
}

GrammarFuzzReport runGrammarFuzz(const GrammarFuzzOptions& options) {
    try {
        Campaign c(options);
        return c.run();
    } catch (const std::exception& e) {
        GrammarFuzzReport r;
        r.seed = options.seed;
        r.k = options.k;
        r.mode = options.mode;
        r.findings.push_back(finding("exception", "all", 0, std::string("harness: ") + e.what(), "harness"));
        return r;
    }
}

}  // namespace mg::mgl
