// MG-1254 Qt-free check: optional grammar-constrained MGL decoding. Contract:
// specs/1254-mg-1254-optional-grammar-constrained-mgl-decoding-for-the-local-mode/contracts/grammar-decoding.md.
//   AC-1 option on + a mock backend advertising grammar support: the sent request carries the generated MGL grammar
//        and the record says on.
//   AC-2 option off (default): the request is untouched (same audit digest, no grammar) for every backend; no shipped
//        capability factory advertises support.
//   AC-3 a backend without support gets no grammar, the record says unsupported with the announcement, and the same
//        backend receives the send (no switch).
//   AC-4 the GBNF form (for llama.cpp's server) accepts every sentence of the production table and refuses other text.
//   AC-5 a provider refuses a grammar format it does not take, and the studio's plan route refuses instead of going on.
// Prints "grammar_decoding_check: OK".
#include "mg_test_main.h"

#include <cctype>
#include <cstddef>
#include <cstdio>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/grammar_decoding.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/grammar_export.h"

using namespace mg;
using namespace mg::ai;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

class MockBackend final : public ModelProvider {
public:
    MockBackend(std::string name, bool grammar) : name_(std::move(name)) {
        caps_ = localCompatibleCapabilities(false);
        caps_.grammarConstrained = grammar;
    }
    std::string name() const override { return name_; }
    bool isMock() const override { return true; }
    ProviderCapabilities capabilities() const override { return caps_; }
    void cancel() override {}
    void resetCancel() override {}
    StructuredResponse send(const StructuredRequest& req) override {
        requests.push_back(req);
        StructuredResponse r;
        r.ok = true;
        r.text = "{}";
        r.stopReason = StopReason::EndTurn;
        r.stopReasonRaw = "end_turn";
        return r;
    }
    std::vector<StructuredRequest> requests;

private:
    std::string name_;
    ProviderCapabilities caps_;
};

StructuredRequest baseRequest() {
    StructuredRequest r;
    r.model = "qwen/qwen3.8-27b";
    r.system = "Write MGL only.";
    ChatTurn t;
    t.role = "user";
    t.text = "A short waltz in D minor.";
    r.turns = {t};
    r.maxTokens = 900;
    return r;
}

// Runs one call the way a run would: apply the option, then send to the SAME provider.
GrammarDecodingRecord run(ModelProvider& p, StructuredRequest req, GrammarOption opt) {
    const auto rec = applyGrammarOption(req, p.capabilities(), opt);
    p.send(req);
    return rec;
}
}  // namespace

namespace {
// A small GBNF reader (llama.cpp's grammars/README.md), so the generated text is checked by something that did not write it.
// It knows rule names, "text", [set], ( ), |, * ? and {m,n}. accepts() says whether the whole text can be read from root.
struct Gbnf {
    struct Node {
        enum class Kind { Text, Set, Rule, Sequence, Choice, Repeat };
        Kind kind = Kind::Sequence;
        std::string text;         // Text: the literal; Rule: the name
        std::set<char> chars;     // Set
        std::vector<Node> items;
        int low = 1, high = 1;    // Repeat; high -1 = no limit
    };
    using Ends = std::set<std::size_t>;  // the positions where a node can end

    std::map<std::string, Node> rules;
    std::map<std::pair<std::string, std::size_t>, Ends> known;
    std::string error, line;
    std::size_t at = 0;

    explicit Gbnf(const std::string& text) {
        std::istringstream in(text);
        for (std::string l; std::getline(in, l);) {
            if (l.empty() || l[0] == '#') continue;
            const auto sep = l.find(" ::= ");
            if (sep == std::string::npos) {
                error = "no ::= in: " + l;
                return;
            }
            line = l;
            at = sep + 5;
            rules[l.substr(0, sep)] = choice();
            if (at < line.size()) error = "left over: " + l.substr(at);
        }
    }

    char here() const { return at < line.size() ? line[at] : '\0'; }
    char peek() {
        while (here() == ' ') ++at;
        return here();
    }
    char character() {  // one character of a literal or a set, escapes resolved
        const char c = here();
        ++at;
        if (c != '\\') return c;
        const char e = here();
        ++at;
        return e == 'n' ? '\n' : e == 't' ? '\t' : e == 'r' ? '\r' : e;
    }
    Node choice() {
        Node n;
        n.kind = Node::Kind::Choice;
        n.items.push_back(sequence());
        while (peek() == '|') {
            ++at;
            n.items.push_back(sequence());
        }
        return n;
    }
    Node set() {
        Node n;
        n.kind = Node::Kind::Set;
        ++at;
        const bool inverse = here() == '^';
        if (inverse) ++at;
        std::set<char> listed;
        while (here() && here() != ']') {
            const char first = character();
            char last = first;
            if (here() == '-' && at + 1 < line.size() && line[at + 1] != ']') {
                ++at;
                last = character();
            }
            for (int c = first; c <= last; ++c) listed.insert(static_cast<char>(c));
        }
        ++at;
        for (int c = 1; c < 127; ++c)
            if ((listed.count(static_cast<char>(c)) > 0) != inverse) n.chars.insert(static_cast<char>(c));
        return n;
    }
    Node sequence() {
        Node n;
        for (char c = peek(); c && c != '|' && c != ')'; c = peek()) {
            Node item;
            if (c == '"') {
                item.kind = Node::Kind::Text;
                ++at;
                while (here() && here() != '"') item.text += character();
                ++at;
            } else if (c == '[') {
                item = set();
            } else if (c == '(') {
                ++at;
                item = choice();
                if (peek() != ')') error = "no ) in: " + line;
                ++at;
            } else if (std::isalpha(static_cast<unsigned char>(c))) {
                item.kind = Node::Kind::Rule;
                while (std::isalnum(static_cast<unsigned char>(here())) || here() == '-') item.text += character();
            } else {
                error = "unexpected text: " + line.substr(at);
                at = line.size();
                return n;
            }
            Node repeat;
            repeat.kind = Node::Kind::Repeat;
            const char mark = here();
            if (mark == '*' || mark == '?') {
                repeat.low = 0;
                repeat.high = mark == '*' ? -1 : 1;
                ++at;
            } else if (mark == '{') {
                repeat.low = std::stoi(line.substr(at + 1));
                repeat.high = std::stoi(line.substr(line.find(',', at) + 1));
                at = line.find('}', at) + 1;
            } else {
                n.items.push_back(std::move(item));
                continue;
            }
            repeat.items.push_back(std::move(item));
            n.items.push_back(std::move(repeat));
        }
        return n;
    }

    Ends ends(const Node& n, const std::string& s, std::size_t from) {
        Ends out;
        switch (n.kind) {
            case Node::Kind::Text:
                if (s.compare(from, n.text.size(), n.text) == 0) out.insert(from + n.text.size());
                break;
            case Node::Kind::Set:
                if (from < s.size() && n.chars.count(s[from])) out.insert(from + 1);
                break;
            case Node::Kind::Rule: {
                const auto key = std::make_pair(n.text, from);
                if (const auto it = known.find(key); it != known.end()) return it->second;
                const auto rule = rules.find(n.text);
                if (rule == rules.end()) error = "no rule named " + n.text;
                else out = ends(rule->second, s, from);
                known[key] = out;
                break;
            }
            case Node::Kind::Choice:
                for (const auto& i : n.items) out.merge(ends(i, s, from));
                break;
            case Node::Kind::Sequence:
                out.insert(from);
                for (const auto& i : n.items) {
                    Ends next;
                    for (const auto p : out) next.merge(ends(i, s, p));
                    out = std::move(next);
                }
                break;
            case Node::Kind::Repeat: {
                Ends round{from};
                if (n.low == 0) out.insert(from);
                for (int k = 1; !round.empty() && (n.high < 0 || k <= n.high); ++k) {
                    Ends next;
                    for (const auto p : round)
                        for (const auto e : ends(n.items[0], s, p))
                            if (e > p && !out.count(e)) next.insert(e);
                    if (k >= n.low) out.insert(next.begin(), next.end());
                    round = std::move(next);
                }
                break;
            }
        }
        return out;
    }
    bool accepts(const std::string& s) {
        known.clear();
        const auto root = rules.find("root");
        return root != rules.end() && ends(root->second, s, 0).count(s.size()) > 0;
    }
};

}  // namespace

MG_TEST_MAIN(grammar_decoding_check) {
    const std::string ebnf = mgl::mglGrammarEbnf();
    const std::string ebnfSha = sha256Hex(ebnf);
    const std::string plainHash = requestHash(baseRequest());

    // ---- AC-1 ----
    {
        MockBackend backend("mock-grammar", true);
        const auto rec = run(backend, baseRequest(), GrammarOption{true});
        check(backend.requests.size() == 1, "AC-1 one send");
        if (backend.requests.size() == 1) {
            const auto& sent = backend.requests.front();
            check(sent.grammar.has_value(), "AC-1 grammar attached");
            if (sent.grammar) {
                check(sent.grammar->text == ebnf, "AC-1 grammar text equals the MG-724 export");
                check(sent.grammar->id == "midigenesis.mgl.grammar.v1" && sent.grammar->format == "iso-14977-ebnf", "AC-1 id and format");
                check(sent.grammar->sha256 == ebnfSha, "AC-1 sha256 of the text");
            }
            check(requestHash(sent) != plainHash, "AC-1 a constrained request has its own digest");
        }
        check(rec.constrained == GrammarConstrained::On && rec.grammarId == mgl::kMglGrammarId && rec.grammarSha256 == ebnfSha, "AC-1 record on");
        const Json j = grammarRecordToJson(rec);
        check(j["schema"].asString() == "mg.grammar_decoding/1" && j["constrained"].asString() == "on", "AC-1 record JSON");
        check(j.dump().find("document") == std::string::npos && !j.contains("announcement"), "AC-1 record holds no grammar text, no announcement");
    }

    // ---- AC-2 ----
    {
        check(!GrammarOption{}.enabled, "AC-2 option off by default");
        for (bool support : {true, false}) {
            MockBackend backend("mock", support);
            const auto rec = run(backend, baseRequest(), GrammarOption{});
            const auto& sent = backend.requests.front();
            check(!sent.grammar && requestHash(sent) == plainHash, "AC-2 untouched request, same digest (support=" + std::to_string(support) + ")");
            check(rec.constrained == GrammarConstrained::Off && grammarRecordToJson(rec).dump() == "{\"constrained\":\"off\",\"schema\":\"mg.grammar_decoding/1\"}",
                  "AC-2 record off");
        }
        check(!offlineCapabilities().grammarConstrained && !localCompatibleCapabilities(false).grammarConstrained &&
                  !localCompatibleCapabilities(true).grammarConstrained && !claudeCapabilities().grammarConstrained,
              "AC-2 no shipped backend advertises grammar support");
        check(!baseRequest().grammar.has_value(), "AC-2 a request carries no grammar by default");
    }

    // ---- AC-3 ----
    {
        MockBackend backend("mock-plain", false);
        const auto rec = run(backend, baseRequest(), GrammarOption{true});
        check(backend.requests.size() == 1 && !backend.requests.front().grammar, "AC-3 no grammar sent, same backend got the call");
        check(requestHash(backend.requests.front()) == plainHash, "AC-3 unchanged digest");
        check(rec.constrained == GrammarConstrained::Unsupported && rec.announcement == kGrammarUnsupportedAnnouncement, "AC-3 record unsupported");
        const Json j = grammarRecordToJson(rec);
        check(j["announcement"].asString() == kGrammarUnsupportedAnnouncement && !j.contains("grammar_id"), "AC-3 record JSON");
        for (const auto& caps : {claudeCapabilities(), offlineCapabilities()}) {
            StructuredRequest r = baseRequest();
            check(applyGrammarOption(r, caps, GrammarOption{true}).constrained == GrammarConstrained::Unsupported && !r.grammar,
                  "AC-3 Claude and offline are unsupported");
        }
        // An existing grammar is never replaced.
        StructuredRequest own = baseRequest();
        own.grammar = StructuredRequest::Grammar{"other.grammar", "iso-14977-ebnf", "x = 'a' ;", sha256Hex(std::string("x = 'a' ;"))};
        MockBackend g("mock-grammar", true);
        const auto r2 = applyGrammarOption(own, g.capabilities(), GrammarOption{true});
        check(own.grammar->id == "other.grammar" && r2.grammarId == "other.grammar", "existing grammar left as is");
    }

    // ---- AC-4: the GBNF form --------------------------------------------------------------------------------------
    const std::string gbnf = mgl::mglGrammarGbnf();
    check(gbnf.find('\r') == std::string::npos, "AC-4 LF line ends");
    {
        Gbnf g(gbnf);
        check(g.error.empty(), "AC-4 the text reads as GBNF: " + g.error);
        for (const auto& p : mgl::grammarProductions())
            for (const auto& s : p.sentences) {
                const std::string text = mgl::grammarSentenceText(p, s);
                if (p.context.rfind("PATCH", 0) == 0 || p.name == "patch" || text.rfind("PATCH", 0) == 0) continue;  // not a plan
                check(g.accepts(text), "AC-4 accepts " + p.name + ": " + text);
            }
        for (const std::string bad : {"", "Here is the plan:\nMGL 1\nTEMPO 90", "MGL 1\nTEMPO", "MGL 1\nVOLUME 5", "```\nMGL 1\n```"})
            check(!g.accepts(bad), "AC-4 refuses: " + bad);
        check(g.error.empty(), "AC-4 every rule is defined: " + g.error);
    }
    // ---- AC-5: the right format or a refusal ------------------------------------------------------------------------
    {
        ProviderCapabilities caps = MockBackend("mock-gbnf", true).capabilities();
        caps.grammarFormat = kGrammarFormatGbnf;
        StructuredRequest r = baseRequest();
        const auto rec = applyGrammarOption(r, caps, GrammarOption{true});
        check(rec.constrained == GrammarConstrained::On && r.grammar && r.grammar->format == "gbnf" && r.grammar->text == gbnf &&
                  r.grammar->sha256 == sha256Hex(gbnf),
              "AC-5 a GBNF backend gets the GBNF text");
        check(!validateRequest(r, caps), "AC-5 the right format is valid");
        caps.grammarFormat.clear();
        check(validateRequest(r, caps).has_value(), "AC-5 another format is refused");
        check(!grammarRefusal(caps, GrammarOption{true}), "AC-5 support: the plan route goes on");
        for (const auto& c : {localCompatibleCapabilities(false), claudeCapabilities()}) {
            check(validateRequest(r, c).has_value(), "AC-5 no support: the provider refuses");
            check(grammarRefusal(c, GrammarOption{true}) == std::optional<std::string>(kGrammarRefusal), "AC-5 no support: the plan route refuses");
            check(!grammarRefusal(c, GrammarOption{}), "AC-5 option off: no refusal");
        }
    }

    if (failures) {
        std::printf("grammar_decoding_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("grammar_decoding_check: OK\n");
    return 0;
}
