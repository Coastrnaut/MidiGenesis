// MG-1254: the MGL 1 text grammar in GBNF, the grammar notation of llama.cpp's server (ggml-org/llama.cpp,
// grammars/README.md). It is generated from the same production table as the EBNF export (grammar_export.cpp), so there is
// still one grammar to maintain. GBNF describes single characters, so this file adds what the MGL lexer does: the token
// classes and the white space between two tokens. Part of mg_core: no Qt, no I/O.
//
// The GBNF accepts a little more than the MGL parser: it cannot say "this word is reserved", "at most once" or "this name
// must exist". Every reply is therefore still checked by the MGL parser and validator, as without a grammar.
#include <cctype>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/mgl/grammar_export.h"

namespace mg::mgl {
namespace {

// One right-hand side as a tree. Term: quote and text as in GrammarTerm. The other kinds use `items`.
struct Node {
    enum class Kind { Term, Sequence, Choice, Option, Repeat };
    Kind kind = Kind::Term;
    char quote = 0;
    std::string text;
    std::vector<Node> items;
};

// Reads the ISO 14977 subset of the production table: , | [ ] { } ( ) "..." '...' and names.
class RhsReader {
public:
    explicit RhsReader(const std::string& rhs) : s_(rhs) {}

    Node choice() {
        Node n;
        n.kind = Node::Kind::Choice;
        n.items.push_back(sequence());
        while (take('|')) n.items.push_back(sequence());
        return n.items.size() == 1 ? Node(n.items.front()) : n;
    }

private:
    Node sequence() {
        Node n;
        n.kind = Node::Kind::Sequence;
        n.items.push_back(item());
        while (take(',')) n.items.push_back(item());
        return n.items.size() == 1 ? Node(n.items.front()) : n;
    }

    Node item() {
        if (take('(')) return closed(')');
        if (take('[')) return wrapped(Node::Kind::Option, ']');
        if (take('{')) return wrapped(Node::Kind::Repeat, '}');
        Node n;
        const char c = peek();
        if (c == '"' || c == '\'') {
            n.quote = c;
            ++at_;
            while (at_ < s_.size() && s_[at_] != c) n.text += s_[at_++];
            ++at_;  // the closing quote
            return n;
        }
        while (at_ < s_.size() && (std::isalnum(static_cast<unsigned char>(s_[at_])) || s_[at_] == '_')) n.text += s_[at_++];
        if (n.text.empty()) ++at_;  // never reached with the checked table; keeps the reader moving
        return n;
    }

    Node closed(char end) {
        Node n = choice();
        take(end);
        return n;
    }

    Node wrapped(Node::Kind kind, char end) {
        Node n;
        n.kind = kind;
        n.items.push_back(closed(end));
        return n;
    }

    char peek() {
        while (at_ < s_.size() && std::isspace(static_cast<unsigned char>(s_[at_]))) ++at_;
        return at_ < s_.size() ? s_[at_] : '\0';
    }

    bool take(char c) {
        if (peek() != c) return false;
        ++at_;
        return true;
    }

    const std::string& s_;
    std::size_t at_ = 0;
};

bool isPunctuation(const Node& n) {
    return n.kind == Node::Kind::Term && n.quote == '"' && !n.text.empty() && !std::isalpha(static_cast<unsigned char>(n.text.front()));
}

// True when every text of the node ends with punctuation, so no space is needed after it.
bool endsWithPunctuation(const Node& n) {
    switch (n.kind) {
        case Node::Kind::Term: return isPunctuation(n);
        case Node::Kind::Choice:
            for (const auto& i : n.items)
                if (!endsWithPunctuation(i)) return false;
            return true;
        case Node::Kind::Sequence: {
            const Node& last = n.items.back();
            if (last.kind == Node::Kind::Option || last.kind == Node::Kind::Repeat) return false;  // it may be absent
            return endsWithPunctuation(last);
        }
        case Node::Kind::Option:
        case Node::Kind::Repeat: return endsWithPunctuation(n.items.front());
    }
    return false;
}

std::string ruleName(const std::string& name) {  // GBNF rule names use lower case letters, digits and '-'
    std::string out;
    for (char c : name) out += c == '_' ? '-' : static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

std::string lowerCase(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

std::string termText(const Node& n) {
    if (n.quote == '"') return "\"" + n.text + "\"";
    // An identifier value may be written in any case; the upper and the lower case form are offered.
    if (n.quote == '\'') return "( \"" + n.text + "\" | \"" + lowerCase(n.text) + "\" )";
    return ruleName(n.text);
}

// The node as GBNF. `gap`: something stands before it, so white space comes first: "ws" (at least one character), or
// "ows" (may be empty) next to punctuation. `afterPunctuation`: the text before it ends with punctuation.
std::string render(const Node& n, bool gap, bool afterPunctuation) {
    switch (n.kind) {
        case Node::Kind::Term: {
            const std::string space = !gap ? "" : (afterPunctuation || isPunctuation(n)) ? "ows " : "ws ";
            return space + termText(n);
        }
        case Node::Kind::Choice: {
            std::string out;
            for (const auto& i : n.items) {
                if (i.kind == Node::Kind::Term && i.quote == 0 && i.text == "Keyword") continue;  // Identifier matches those words too
                out += (out.empty() ? "( " : " | ") + render(i, gap, afterPunctuation);
            }
            return out + " )";
        }
        case Node::Kind::Option: return "( " + render(n.items.front(), gap, afterPunctuation) + " )?";
        case Node::Kind::Repeat:  // the text before it is the previous round or what stands before the whole repetition
            return "( " + render(n.items.front(), true, afterPunctuation && endsWithPunctuation(n.items.front())) + " )*";
        case Node::Kind::Sequence: {
            std::string out;
            for (const auto& i : n.items) {
                out += (out.empty() ? "" : " ") + render(i, gap, afterPunctuation);
                const bool mayBeAbsent = i.kind == Node::Kind::Option || i.kind == Node::Kind::Repeat;
                afterPunctuation = endsWithPunctuation(i) && (!mayBeAbsent || afterPunctuation);
                gap = true;
            }
            return out;
        }
    }
    return {};
}

}  // namespace

std::string mglGrammarGbnf() {
    std::string g = "# MGL 1 in GBNF, generated from " + std::string(kMglGrammarId) + " (table " + mglGrammarTableSha256() + ")\n";
    g += "root ::= ows document ows\n";
    for (const auto& p : grammarProductions()) {
        RhsReader reader(p.rhs);
        g += ruleName(p.name) + " ::= " + render(reader.choice(), false, false) + "\n";
    }
    // Token classes (grammarTerminals) and white space. The lengths keep a model from writing one endless token.
    g += "integer ::= \"-\"? [0-9]{1,18}\n";
    g += "decimal ::= \"-\"? [0-9]{1,18} \".\" [0-9]{1,18}\n";
    g += "fraction ::= [0-9]{1,18} \"/\" [0-9]{1,18} \".\"{0,2} ( \"t\" ( [0-9]{1,2} ( \":\" [0-9]{1,2} )? )? )?\n";
    g += "string ::= \"\\\"\" [^\"\\\\\\r\\n]{0,256} \"\\\"\"\n";
    g += "identifier ::= [A-Za-z_] [A-Za-z0-9_]{0,63}\n";
    g += "symbol ::= [A-Za-z_#] ( [A-Za-z0-9_#+()] | \"/\" [A-GIViv] | \"-\" [0-9] ){0,63}\n";
    g += "ws ::= [ \\t\\n]{1,20}\n";
    g += "ows ::= [ \\t\\n]{0,20}\n";
    return g;
}

}  // namespace mg::mgl
