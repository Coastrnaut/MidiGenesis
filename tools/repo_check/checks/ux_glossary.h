#pragma once
// Batch R6-270 (MG-846): the glossary model of the ux-glossary check, shared with ux-trust (the Python ux_trust_check.py
// imported parse_glossary, avoided and find_avoided from ux_glossary_check.py).
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace mg::repo_check::glossary {

struct Term {
    std::string name;
    std::map<std::string, std::string> fields;  // Label, Definition, Not, Avoid, Related (present keys only)
    std::string field(const std::string& key) const {
        const auto it = fields.find(key);
        return it == fields.end() ? std::string() : it->second;
    }
};

struct Section {
    std::string body;
    int line = 0;  // line number of the heading
};

struct Parsed {
    std::vector<Term> terms;                     // dict insertion order
    std::vector<std::string> errors;             // parse_glossary errors
    std::vector<std::pair<std::string, Section>> top;  // '## ' sections (later duplicates replace the value in place)
    const Section* section(std::string_view name) const;
};

struct Avoided {
    std::string word;   // avoided word or phrase
    std::string owner;  // the glossary term to use instead
};

Parsed parseGlossary(const std::string& text);
std::vector<Avoided> avoided(const std::vector<Term>& terms);
// (word, owner) for every avoided phrase present in text once `code spans` are removed.
std::vector<Avoided> findAvoided(const std::string& text, const std::vector<Avoided>& avoid);

}  // namespace mg::repo_check::glossary
