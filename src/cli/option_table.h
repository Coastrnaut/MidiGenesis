// Per-command option tables for the midigenesis and midigenesis_ws command lines (research bug audit RP-178, F6-01
// and F6-02). Header-only and Qt-free: both programs include it. A command names the options that take a value and
// the flags that take none; everything else is refused with the usage exit code (2), naming the option and, when an
// obvious near match exists, the option that was probably meant. A value option followed by nothing or by another
// option ("--out" at the end, "--title --json") is refused instead of being read as "true" or as the next option.
#pragma once

#include <algorithm>
#include <cstddef>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace mg::cli {

struct OptionTable {
    std::set<std::string> valued;  // --name VALUE
    std::set<std::string> flags;   // --name
    std::set<std::string> repeatable;  // MG-1646: options documented as repeatable; any other option given twice is refused
};

struct ParsedOptions {
    std::vector<std::string> positional;
    std::map<std::string, std::string> values;               // last value of each option; flags hold "true"
    std::map<std::string, std::vector<std::string>> all;     // every value of a repeated option (--root)
    std::set<std::string> flags;
    bool help = false;                                        // --help was given (the caller prints its usage)
    std::string error;                                        // non-empty: a usage error naming the option
};

inline std::size_t optionDistance(const std::string& a, const std::string& b) {
    std::vector<std::size_t> prev(b.size() + 1), cur(b.size() + 1);
    for (std::size_t j = 0; j <= b.size(); ++j) prev[j] = j;
    for (std::size_t i = 1; i <= a.size(); ++i) {
        cur[0] = i;
        for (std::size_t j = 1; j <= b.size(); ++j) {
            const std::size_t sub = prev[j - 1] + (a[i - 1] == b[j - 1] ? 0 : 1);
            cur[j] = std::min({prev[j] + 1, cur[j - 1] + 1, sub});
        }
        std::swap(prev, cur);
    }
    return prev[b.size()];
}

// The known option closest to `name` (edit distance at most 2, or at most a third of the name for long names), or a
// known option that starts with it; empty when nothing is close enough to be an obvious typo.
inline std::string nearestOption(const std::string& name, const OptionTable& t) {
    std::string best;
    std::size_t bestD = static_cast<std::size_t>(-1);
    auto consider = [&](const std::string& k) {
        const std::size_t d = optionDistance(name, k);
        if (d < bestD) { bestD = d; best = k; }
    };
    for (const auto& k : t.valued) consider(k);
    for (const auto& k : t.flags) consider(k);
    const std::size_t limit = std::max<std::size_t>(2, name.size() / 3);
    if (!best.empty() && bestD <= limit && bestD < name.size()) return best;
    for (const auto& k : t.valued) if (name.size() >= 3 && k.rfind(name, 0) == 0) return k;
    for (const auto& k : t.flags) if (name.size() >= 3 && k.rfind(name, 0) == 0) return k;
    return {};
}

// The name in front of "=": what follows it may be a key or another secret and is never printed.
inline std::string optionNameOnly(const std::string& name) { return name.substr(0, name.find('=')); }
inline std::string spaceHint(const std::string& name) {
    return name.find('=') == std::string::npos ? std::string() : "; write --name VALUE, not --name=VALUE";
}

inline std::string unknownOptionMessage(const std::string& name, const std::string& command, const OptionTable& t) {
    const std::string shown = optionNameOnly(name);
    std::string m = "unknown option --" + shown + (shown == name ? "" : "=") + " for " + command;
    const std::string near = nearestOption(shown, t);
    if (!near.empty() && near != shown) m += " (did you mean --" + near + "?)";
    else if (t.valued.empty() && t.flags.empty()) m += " (it takes no options)";
    return m + spaceHint(name);
}

inline bool looksLikeOption(const std::string& s) { return s.size() >= 2 && s.rfind("--", 0) == 0; }

// MG-1646: one rule for a repeated option on every song command line. The refusal names the option and the command,
// never a value (a value may be a key).
inline std::string repeatedOptionMessage(const std::string& name, const std::string& command) {
    return "option --" + optionNameOnly(name) + " was given more than once for " + command +
           "; give it once (only options documented as repeatable may repeat)";
}

// MG-1646: the first option name (without its dashes) that appears more than once in args[from..] and is not in
// `repeatable`; empty when there is none. Every word that starts with "--" counts as an option name, except "--" and
// "--help". Used before a command reads anything, so the refusal never depends on a file.
inline std::string firstRepeatedOption(const std::vector<std::string>& args, std::size_t from, const std::set<std::string>& repeatable = {}) {
    std::set<std::string> seen;
    for (std::size_t i = from; i < args.size(); ++i) {
        const std::string& s = args[i];
        if (!looksLikeOption(s) || s == "--" || s == "--help") continue;
        const std::string k = optionNameOnly(s.substr(2));
        if (repeatable.count(k)) continue;
        if (!seen.insert(k).second) return k;
    }
    return {};
}

// Parses args[from..]. Words that start with "--" are options; every other word is positional ("-" stays a positional
// word, so "--request -" keeps reading standard input). "--help" is accepted by every command and only sets `help`.
inline ParsedOptions parseOptions(const std::vector<std::string>& args, std::size_t from, const OptionTable& t, const std::string& command) {
    ParsedOptions p;
    for (std::size_t i = from; i < args.size(); ++i) {
        const std::string& s = args[i];
        if (!looksLikeOption(s) || s == "--") {
            if (s == "--") { p.error = "option name missing after '--' for " + command; return p; }
            p.positional.push_back(s);
            continue;
        }
        const std::string k = s.substr(2);
        if (k == "help") { p.help = true; continue; }
        if (p.all.count(k) && !t.repeatable.count(k)) { p.error = repeatedOptionMessage(k, command); return p; }  // MG-1646
        if (t.flags.count(k)) {
            p.flags.insert(k);
            p.values[k] = "true";
            p.all[k].push_back("true");
            continue;
        }
        if (!t.valued.count(k)) { p.error = unknownOptionMessage(k, command, t); return p; }
        if (i + 1 >= args.size() || looksLikeOption(args[i + 1])) {
            p.error = "option --" + k + " needs a value";
            return p;
        }
        p.values[k] = args[++i];
        p.all[k].push_back(p.values[k]);
    }
    return p;
}

}  // namespace mg::cli
