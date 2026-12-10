#pragma once
// Helpers shared by the subcommands of batch R6-284 (MG-859): goldens, repin-cause, lab-bin and
// model-ref-single-source. Header-only, standard C++20; no subcommand is registered here and no process is started.
#include <algorithm>
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <unordered_map>
#include <utility>
#include <vector>

#include "midigenesis/core/project.h"  // MG-1026: product SHA-256 (was the oracle copy)
#include "helpers/py_json.h"
#include "repo_check.h"

namespace mg::repo_check::r284 {

// ---- bytes and text
inline std::optional<std::string> readBytes(const fs::path& p) {
    std::error_code ec;
    if (!fs::is_regular_file(p, ec)) return std::nullopt;
    return readText(p);
}

// data.replace(b"\r\n", b"\n")
inline std::string norm(std::string_view s) {
    std::string out;
    out.reserve(s.size());
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\r' && i + 1 < s.size() && s[i + 1] == '\n') continue;
        out += s[i];
    }
    return out;
}

inline std::string sha(std::string_view bytes) { return mg::sha256Hex(std::string(bytes)); }

// str(Path(p)) on the host: the preferred separator.
inline std::string nativePath(const fs::path& p) {
    fs::path q = p;
    q.make_preferred();
    return q.string();
}

inline bool startsWith(std::string_view s, std::string_view p) { return s.substr(0, p.size()) == p; }
inline bool endsWith(std::string_view s, std::string_view p) {
    return s.size() >= p.size() && s.substr(s.size() - p.size()) == p;
}

inline std::string join(const std::vector<std::string>& items, std::string_view sep) {
    std::string out;
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (i) out += sep;
        out += items[i];
    }
    return out;
}

inline std::vector<std::string> splitOn(std::string_view s, char sep) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : s) {
        if (c == sep) {
            out.push_back(cur);
            cur.clear();
        } else {
            cur += c;
        }
    }
    out.push_back(cur);
    return out;
}

// repr() of a list of str: ['a', 'b']
inline std::string reprList(const std::vector<std::string>& items) {
    std::string out = "[";
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (i) out += ", ";
        out += py::reprString(items[i]);
    }
    return out + "]";
}

// ---- difflib: number of changed lines between two line lists (SequenceMatcher(autojunk=False) opcodes; an added,
// removed or replaced line counts once: sum over non-equal opcodes of max(i2 - i1, j2 - j1)).
inline int changedLines(const std::vector<std::string>& a, const std::vector<std::string>& b) {
    std::unordered_map<std::string, std::vector<int>> b2j;
    for (int j = 0; j < static_cast<int>(b.size()); ++j) b2j[b[j]].push_back(j);
    struct Block {
        int i, j, n;
    };
    const auto longest = [&](int alo, int ahi, int blo, int bhi) {
        int besti = alo, bestj = blo, bestsize = 0;
        std::unordered_map<int, int> j2len;
        for (int i = alo; i < ahi; ++i) {
            std::unordered_map<int, int> newj2len;
            const auto it = b2j.find(a[i]);
            if (it != b2j.end()) {
                for (int j : it->second) {
                    if (j < blo) continue;
                    if (j >= bhi) break;
                    const auto prev = j2len.find(j - 1);
                    const int k = (prev == j2len.end() ? 0 : prev->second) + 1;
                    newj2len[j] = k;
                    if (k > bestsize) {
                        besti = i - k + 1;
                        bestj = j - k + 1;
                        bestsize = k;
                    }
                }
            }
            j2len = std::move(newj2len);
        }
        while (besti > alo && bestj > blo && a[besti - 1] == b[bestj - 1]) {
            --besti;
            --bestj;
            ++bestsize;
        }
        while (besti + bestsize < ahi && bestj + bestsize < bhi && a[besti + bestsize] == b[bestj + bestsize]) ++bestsize;
        return Block{besti, bestj, bestsize};
    };
    std::vector<Block> blocks;
    std::vector<std::array<int, 4>> queue{{0, static_cast<int>(a.size()), 0, static_cast<int>(b.size())}};
    while (!queue.empty()) {
        const auto q = queue.back();
        queue.pop_back();
        const Block m = longest(q[0], q[1], q[2], q[3]);
        if (m.n) {
            blocks.push_back(m);
            if (q[0] < m.i && q[2] < m.j) queue.push_back({q[0], m.i, q[2], m.j});
            if (m.i + m.n < q[1] && m.j + m.n < q[3]) queue.push_back({m.i + m.n, q[1], m.j + m.n, q[3]});
        }
    }
    std::sort(blocks.begin(), blocks.end(), [](const Block& x, const Block& y) {
        return x.i != y.i ? x.i < y.i : x.j != y.j ? x.j < y.j : x.n < y.n;
    });
    blocks.push_back(Block{static_cast<int>(a.size()), static_cast<int>(b.size()), 0});
    int changed = 0, i = 0, j = 0;
    for (const Block& m : blocks) {
        changed += std::max(m.i - i, m.j - j);
        i = m.i + m.n;
        j = m.j + m.n;
    }
    return changed;
}

// norm(data).decode("utf-8", "replace").splitlines()
inline std::vector<std::string> lines(std::string_view data) { return splitLines(norm(data)); }

// ---- JSON layouts
inline py::Value sortedKeys(const py::Value& v) {
    if (v.isArr()) {
        py::Value out = py::Value::array();
        for (const auto& it : v.items()) out.push(sortedKeys(it));
        return out;
    }
    if (!v.isObj()) return v;
    std::vector<std::size_t> idx(v.keys().size());
    for (std::size_t i = 0; i < idx.size(); ++i) idx[i] = i;
    std::sort(idx.begin(), idx.end(), [&](std::size_t x, std::size_t y) { return v.keys()[x] < v.keys()[y]; });
    py::Value out = py::Value::object();
    for (std::size_t i : idx) out.set(v.keys()[i], sortedKeys(v.values()[i]));
    return out;
}

// json.dumps(v, separators=(",", ":"), ensure_ascii=True) (keys in the value's order)
inline void dumpCompact(std::string& out, const py::Value& v) {
    if (v.isArr()) {
        out += '[';
        bool first = true;
        for (const auto& it : v.items()) {
            if (!first) out += ',';
            first = false;
            dumpCompact(out, it);
        }
        out += ']';
    } else if (v.isObj()) {
        out += '{';
        for (std::size_t i = 0; i < v.keys().size(); ++i) {
            if (i) out += ',';
            py::dumpString(out, v.keys()[i], true);
            out += ':';
            dumpCompact(out, v.values()[i]);
        }
        out += '}';
    } else {
        out += py::dumps(v);
    }
}

inline std::string compact(const py::Value& v) {
    std::string out;
    dumpCompact(out, v);
    return out;
}

inline py::Value strList(const std::vector<std::string>& items) {
    py::Value out = py::Value::array();
    for (const auto& s : items) out.push(py::Value::string(s));
    return out;
}

// ---- key=value plan files (one entry per line; values never hold a newline)
using Plan = std::map<std::string, std::string>;

inline std::optional<Plan> readPlan(const fs::path& p) {
    const auto text = readBytes(p);
    if (!text) return std::nullopt;
    Plan out;
    for (const auto& line : splitLines(*text)) {
        const auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        out[line.substr(0, eq)] = line.substr(eq + 1);
    }
    return out;
}

inline bool writePlan(const fs::path& p, const std::vector<std::pair<std::string, std::string>>& entries) {
    std::string text;
    for (const auto& [k, v] : entries) text += k + "=" + v + "\n";
    return writeText(p, text);
}

// Option value after `name` in args ("" when absent); flag presence.
inline std::optional<std::string> opt(const std::vector<std::string>& args, std::string_view name) {
    for (std::size_t i = 0; i + 1 < args.size(); ++i)
        if (args[i] == name) return args[i + 1];
    return std::nullopt;
}
inline bool flag(const std::vector<std::string>& args, std::string_view name) {
    return std::find(args.begin(), args.end(), name) != args.end();
}

// Python sorted() of str: code point order equals UTF-8 byte order.
inline std::vector<std::string> sortedUnique(std::vector<std::string> v) {
    std::sort(v.begin(), v.end());
    v.erase(std::unique(v.begin(), v.end()), v.end());
    return v;
}

// fnmatch.fnmatch on Windows (case-insensitive, '/' and '\\' equal): *, ?, [seq], [!seq].
inline bool fnmatch(std::string_view name, std::string_view pat) {
    const auto low = [](char c) {
        if (c == '\\') c = '/';
        return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
    };
    std::size_t n = 0, p = 0, starP = std::string_view::npos, starN = 0;
    while (n < name.size()) {
        if (p < pat.size() && pat[p] == '*') {
            starP = p++;
            starN = n;
            continue;
        }
        if (p < pat.size() && pat[p] == '[') {
            std::size_t q = p + 1;
            bool neg = q < pat.size() && pat[q] == '!';
            if (neg) ++q;
            std::size_t close = pat.find(']', q + 1 > pat.size() ? pat.size() : q + 1);
            if (close != std::string_view::npos) {
                bool hit = false;
                for (std::size_t k = q; k < close; ++k) {
                    if (k + 2 < close && pat[k + 1] == '-') {
                        if (low(name[n]) >= low(pat[k]) && low(name[n]) <= low(pat[k + 2])) hit = true;
                        k += 2;
                    } else if (low(pat[k]) == low(name[n])) {
                        hit = true;
                    }
                }
                if (hit != neg) {
                    ++n;
                    p = close + 1;
                    continue;
                }
            } else if (low(name[n]) == '[') {
                ++n;
                ++p;
                continue;
            }
        } else if (p < pat.size() && (pat[p] == '?' || low(pat[p]) == low(name[n]))) {
            ++n;
            ++p;
            continue;
        }
        if (starP == std::string_view::npos) return false;
        p = starP + 1;
        n = ++starN;
    }
    while (p < pat.size() && pat[p] == '*') ++p;
    return p == pat.size();
}

}  // namespace mg::repo_check::r284
