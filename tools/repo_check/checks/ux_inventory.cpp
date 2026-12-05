// ux-inventory (CTest ux.inventory_drift through tests/repo_check/r6-268/ux_inventory_driver.cmake, and
// ux.inventory_negative; batch R6-268, MG-844): MG-302 baseline UX inventory. Port of scripts/ux_inventory.py: merge
// the live studio enumeration with a source scan, render and drift-check it, with the same output bytes and lines.
// The program starts no process: the CMake driver runs the studio enumeration tool (three times, offscreen, without
// the developer API key variable) and passes the live JSON files here.
//   mg_repo_check ux-inventory check     --live FILE [--live FILE ...]
//   mg_repo_check ux-inventory generate  --live FILE [--live FILE ...]
//   mg_repo_check ux-inventory screenshots --stage DIR [--stage DIR ...]
//   mg_repo_check ux-inventory build --live FILE --out-json FILE --out-md FILE
// generate writes docs/lab/engineering/rounds/round3/ux/inventory.json and inventory.md. check rebuilds both in memory
// and exits 1 with "DRIFT ..." lines when they differ from the committed files, "UNRESOLVED <id>" for review
// references (baseline-review.md, task-analysis.md when present) that are not inventory ids, and "ORACLE ..." when
// the menus/actions/docks declared in src/gui/mainwindow.cpp differ from the live enumeration. screenshots copies
// captured PNGs of at most 200 KB to docs/lab/engineering/rounds/round3/ux/screenshots/ and larger ones to
// .autonomy/evidence/MG-302/screenshots/ (the manifest lists both). Errors print "ERROR <message>" and exit 2.
#include <algorithm>
#include <array>
#include <cstdint>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <sstream>

#include "repo_check.h"
#include "ux_json.h"

namespace mg::repo_check::ux {
namespace {

struct UxError {
    std::string msg;
};

const char* kUxRel = "docs/lab/engineering/rounds/round3/ux";
const char* kEvidenceShots = ".autonomy/evidence/MG-302/screenshots";
const std::vector<std::string> kReviewFiles = {"baseline-review.md", "task-analysis.md"};
constexpr std::uintmax_t kShotLimit = 200 * 1024;
const std::vector<std::string> kPrefixes = {"menu", "action", "dock", "control", "dialog", "shortcut"};
const std::vector<std::string> kRoleWords = {"button", "check box", "checkbox", "combo box", "edit", "list", "table",
                                             "slider", "spin box", "tab"};
const std::vector<std::string> kSections = {"menus", "actions", "docks", "controls", "dialogs", "local_shortcuts"};
const std::vector<std::string> kControlKeys = {"type", "kind", "text", "tool_tip", "accessible_name", "spoken_name",
                                               "has_object_name", "has_accessible_name", "enabled", "hidden", "focusable"};
const char* kFixHint =
    "FAIL: %d problem(s); if the UI change is intended run: cmake -DMODE=generate -DTOOL=<mg_studio_tests> "
    "-DREPO_CHECK=<mg_repo_check> -DROOT=<source> -DWORK=<dir> -P tests/repo_check/r6-268/ux_inventory_driver.cmake";

// ---------------------------------------------------------------- sha256 (screenshot manifest hashes)

std::string sha256Hex(const std::string& data) {
    static const std::uint32_t k[64] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98,
        0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786,
        0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8,
        0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13,
        0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819,
        0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a,
        0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7,
        0xc67178f2};
    std::uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    std::string msg = data;
    const std::uint64_t bits = static_cast<std::uint64_t>(data.size()) * 8;
    msg += static_cast<char>(0x80);
    while (msg.size() % 64 != 56) msg += static_cast<char>(0);
    for (int s = 56; s >= 0; s -= 8) msg += static_cast<char>((bits >> s) & 0xff);
    const auto rotr = [](std::uint32_t x, int n) { return (x >> n) | (x << (32 - n)); };
    for (std::size_t off = 0; off < msg.size(); off += 64) {
        std::uint32_t w[64];
        for (int t = 0; t < 16; ++t)
            w[t] = (static_cast<std::uint32_t>(static_cast<unsigned char>(msg[off + 4 * t])) << 24) |
                   (static_cast<std::uint32_t>(static_cast<unsigned char>(msg[off + 4 * t + 1])) << 16) |
                   (static_cast<std::uint32_t>(static_cast<unsigned char>(msg[off + 4 * t + 2])) << 8) |
                   static_cast<std::uint32_t>(static_cast<unsigned char>(msg[off + 4 * t + 3]));
        for (int t = 16; t < 64; ++t) {
            const std::uint32_t s0 = rotr(w[t - 15], 7) ^ rotr(w[t - 15], 18) ^ (w[t - 15] >> 3);
            const std::uint32_t s1 = rotr(w[t - 2], 17) ^ rotr(w[t - 2], 19) ^ (w[t - 2] >> 10);
            w[t] = w[t - 16] + s0 + w[t - 7] + s1;
        }
        std::uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
        for (int t = 0; t < 64; ++t) {
            const std::uint32_t S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
            const std::uint32_t ch = (e & f) ^ (~e & g);
            const std::uint32_t t1 = hh + S1 + ch + k[t] + w[t];
            const std::uint32_t S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
            const std::uint32_t mj = (a & b) ^ (a & c) ^ (b & c);
            const std::uint32_t t2 = S0 + mj;
            hh = g;
            g = f;
            f = e;
            e = d + t1;
            d = c;
            c = b;
            b = a;
            a = t1 + t2;
        }
        h[0] += a;
        h[1] += b;
        h[2] += c;
        h[3] += d;
        h[4] += e;
        h[5] += f;
        h[6] += g;
        h[7] += hh;
    }
    static const char* hex = "0123456789abcdef";
    std::string out;
    for (const std::uint32_t v : h)
        for (int s = 28; s >= 0; s -= 4) out += hex[(v >> s) & 0xf];
    return out;
}

std::optional<std::string> readBytes(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return std::nullopt;
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

// ---------------------------------------------------------------- small helpers

std::string shortName(const std::string& cls) {
    const auto p = cls.rfind("::");
    return p == std::string::npos ? cls : cls.substr(p + 2);
}

PJ getOr(const PJ& o, std::string_view key, PJ def) {
    const PJ* v = o.get(key);
    return v ? *v : def;
}

std::string sget(const PJ& o, std::string_view key) {
    const PJ* v = o.get(key);
    return v ? pyStr(*v) : "";
}

const std::vector<PJ>& lst(const PJ& o, std::string_view key) {
    static const std::vector<PJ> empty;
    const PJ* v = o.get(key);
    return v ? v->list() : empty;
}

PJ readJsonFile(const fs::path& p) {
    const auto text = readUniversal(p);
    if (!text) throw UxError{notFoundError(p)};
    auto parsed = parse(*text);
    if (!parsed.value) throw UxError{parsed.error};
    return std::move(*parsed.value);
}

std::string rel(const fs::path& root, const fs::path& p) { return relPosix(root, p); }

// ---------------------------------------------------------------- source scan

bool inPrefixClass(char c) { return isWord(c) || c == ':' || c == '<' || c == '>' || c == ',' || isSpace(c) || c == '*' || c == '&'; }
bool inEndClass(char c) { return isSpace(c) || c == '*' || c == '&'; }

// ^(?:[\w:<>,\s\*&]*?[\s\*&])?<tail>
template <typename Tail>
bool matchPrefixed(const std::string& ln, Tail tail) {
    for (std::size_t k = 0; k < ln.size() && inPrefixClass(ln[k]); ++k)
        if (inEndClass(ln[k]) && tail(k + 1)) return true;
    return tail(0);
}

// FUNC_RE tail: (\w+)::(~?\w+)\s*\(
bool funcTail(const std::string& ln, std::size_t p, std::string* cls, std::string* fn) {
    const std::size_t e1 = wordEnd(ln, p);
    if (e1 == p || ln.compare(e1, 2, "::") != 0) return false;
    std::size_t s2 = e1 + 2;
    if (s2 < ln.size() && ln[s2] == '~') {
        const std::size_t e2 = wordEnd(ln, s2 + 1);
        if (e2 > s2 + 1) {
            const std::size_t q = skipSpace(ln, e2);
            if (q < ln.size() && ln[q] == '(') {
                *cls = ln.substr(p, e1 - p);
                *fn = ln.substr(s2, e2 - s2);
                return true;
            }
        }
        return false;
    }
    const std::size_t e2 = wordEnd(ln, s2);
    if (e2 == s2) return false;
    const std::size_t q = skipSpace(ln, e2);
    if (q >= ln.size() || ln[q] != '(') return false;
    *cls = ln.substr(p, e1 - p);
    *fn = ln.substr(s2, e2 - s2);
    return true;
}

// FREE_FUNC_RE tail: (\w+)\s*\(
bool freeTail(const std::string& ln, std::size_t p, std::string* fn) {
    const std::size_t e = wordEnd(ln, p);
    if (e == p) return false;
    const std::size_t q = skipSpace(ln, e);
    if (q >= ln.size() || ln[q] != '(') return false;
    *fn = ln.substr(p, e - p);
    return true;
}

struct Enclosing {
    std::string cls;  // empty: None
    std::string fn;   // empty: None
    std::size_t start = 0;
};

Enclosing enclosing(const std::vector<std::string>& lines, std::size_t i) {
    for (std::size_t jj = i + 1; jj-- > 0;) {
        const std::string& ln = lines[jj];
        if (ln.empty() || std::string_view(" \t}#/").find(ln[0]) != std::string_view::npos) continue;
        std::string cls, fn;
        if (matchPrefixed(ln, [&](std::size_t p) { return funcTail(ln, p, &cls, &fn); })) return {cls, fn, jj};
        std::string free;
        if (matchPrefixed(ln, [&](std::size_t p) { return freeTail(ln, p, &free); })) {
            bool skip = false;
            for (const char* w : {"namespace", "using", "class", "struct", "return"}) skip = skip || startsWith(ln, w);
            if (!skip) return {"", free, jj};
        }
    }
    return {"", "", 0};
}

// ACTION_LIT_RE = "(action\w+)" findall
std::vector<std::string> actionLits(const std::string& ln) {
    std::vector<std::string> out;
    std::size_t pos = 0;
    while ((pos = ln.find("\"action", pos)) != std::string::npos) {
        const std::size_t e = wordEnd(ln, pos + 7);
        if (e > pos + 7 && e < ln.size() && ln[e] == '"') {
            out.push_back(ln.substr(pos + 1, e - pos - 1));
            pos = e + 1;
        } else {
            ++pos;
        }
    }
    return out;
}

std::string entryOf(const std::vector<std::string>& lines, std::size_t i, const Enclosing& enc, const std::string& title,
                    const std::map<std::string, std::string>& dockByClass) {
    if (title == "Unsaved changes") return "close";
    if (title == "Recover") return "startup";
    if (enc.cls == "MainWindow" && enc.fn == "buildMenus") {
        for (std::size_t j = i + 1; j-- > enc.start;) {
            const auto m = actionLits(lines[j]);
            if (!m.empty()) return "action:" + m.back();
            if (j == 0) break;
        }
    }
    if (!enc.cls.empty() && dockByClass.count(enc.cls)) return dockByClass.at(enc.cls);
    if (!enc.cls.empty()) return "function:" + enc.cls + "::" + enc.fn;
    return !enc.fn.empty() ? "function:" + enc.fn : "unknown";
}

struct SourceDialog {
    std::string id, cls, call, title, entry, file;
};

bool cppFile(const std::string& name) { return endsWith(pyLower(name), ".cpp"); }

// STD_DIALOG_RE = \b(QFileDialog|QMessageBox|QInputDialog)::(\w+)\(\s*[^,()]+,\s*tr\("((?:[^"\\]|\\.)*)"\)
void stdDialogs(const std::string& ln, std::vector<std::array<std::string, 3>>& out) {
    for (std::size_t p = 0; p < ln.size(); ++p) {
        if (p > 0 && isWord(ln[p - 1])) continue;
        std::string cls;
        for (const char* c : {"QFileDialog", "QMessageBox", "QInputDialog"})
            if (ln.compare(p, std::string_view(c).size(), c) == 0) cls = c;
        if (cls.empty()) continue;
        std::size_t q = p + cls.size();
        if (ln.compare(q, 2, "::") != 0) continue;
        const std::size_t fe = wordEnd(ln, q + 2);
        if (fe == q + 2 || fe >= ln.size() || ln[fe] != '(') continue;
        const std::string fn = ln.substr(q + 2, fe - q - 2);
        const auto stop = ln.find_first_of(",()", fe + 1);
        if (stop == std::string::npos || stop == fe + 1 || ln[stop] != ',') continue;
        std::size_t r = skipSpace(ln, stop + 1);
        if (ln.compare(r, 4, "tr(\"") != 0) continue;
        r += 4;
        const std::size_t bodyStart = r;
        bool ok = false;
        while (r < ln.size()) {
            if (ln[r] == '\\') {
                if (r + 1 >= ln.size() || ln[r + 1] == '\n') break;
                r += 2;
                continue;
            }
            if (ln[r] == '"') {
                ok = r + 1 < ln.size() && ln[r + 1] == ')';
                break;
            }
            ++r;
        }
        if (!ok) continue;
        out.push_back({cls, fn, ln.substr(bodyStart, r - bodyStart)});
        p = r + 1;  // non-overlapping: resume after the match
    }
}

// EXEC_RE = \b(\w+)(?:\.|->)exec\(\)
std::vector<std::string> execVars(const std::string& ln) {
    std::vector<std::string> out;
    std::size_t pos = 0, resume = 0;
    while ((pos = ln.find("exec()", pos)) != std::string::npos) {
        std::size_t sep = std::string::npos;
        if (pos >= 1 && ln[pos - 1] == '.') sep = pos - 1;
        else if (pos >= 2 && ln.compare(pos - 2, 2, "->") == 0) sep = pos - 2;
        if (sep != std::string::npos) {
            std::size_t b = sep;
            while (b > 0 && isWord(ln[b - 1])) --b;
            if (b < sep && b >= resume) {
                out.push_back(ln.substr(b, sep - b));
                resume = pos + 6;
            }
        }
        pos += 6;
    }
    return out;
}

// re.search(r"\b([A-Z]\w+)\s+" + re.escape(var) + r"\s*[\(\{;]", line)
std::optional<std::string> declaredClass(const std::string& ln, const std::string& var) {
    for (std::size_t i = 0; i < ln.size(); ++i) {
        if (!isUpper(ln[i]) || (i > 0 && isWord(ln[i - 1]))) continue;
        const std::size_t k = wordEnd(ln, i);
        if (k - i < 2) continue;
        const std::size_t m = skipSpace(ln, k);
        if (m == k || ln.compare(m, var.size(), var) != 0) continue;
        const std::size_t r = skipSpace(ln, m + var.size());
        if (r < ln.size() && (ln[r] == '(' || ln[r] == '{' || ln[r] == ';')) return ln.substr(i, k - i);
    }
    return std::nullopt;
}

std::vector<SourceDialog> sourceDialogs(const fs::path& srcRoot, const std::map<std::string, std::string>& dockByClass) {
    std::vector<SourceDialog> out;
    for (const auto& path : listDir(srcRoot / "src" / "gui", &cppFile)) {
        const auto u8 = path.filename().u8string();
        if (std::string(u8.begin(), u8.end()) == "main.cpp") continue;
        const auto text = readUniversal(path);
        if (!text) throw UxError{notFoundError(path)};
        const auto lines = splitLines(*text);
        const std::string relPath = rel(srcRoot, path);
        for (std::size_t i = 0; i < lines.size(); ++i) {
            std::vector<std::array<std::string, 3>> dialogs;
            stdDialogs(lines[i], dialogs);
            for (const auto& d : dialogs) {
                const Enclosing enc = enclosing(lines, i);
                out.push_back({"dialog:" + d[0] + ":" + d[2], d[0], d[0] + "::" + d[1], d[2],
                               entryOf(lines, i, enc, d[2], dockByClass), relPath});
            }
            for (const auto& var : execVars(lines[i])) {
                std::optional<std::string> dcls;
                for (std::size_t j = i + 1; j-- > 0 && j + 40 > i;) {
                    dcls = declaredClass(lines[j], var);
                    if (dcls) break;
                }
                if (!dcls) continue;
                const Enclosing enc = enclosing(lines, i);
                out.push_back({"dialog:" + *dcls, *dcls, var + ".exec()", "", entryOf(lines, i, enc, "", dockByClass), relPath});
            }
        }
    }
    return out;
}

struct SourceCounts {
    std::vector<std::string> menus, actions, docks;
};

// Independent oracle: menus, actions and docks declared in src/gui/mainwindow.cpp.
SourceCounts sourceCounts(const fs::path& srcRoot) {
    const fs::path mw = srcRoot / "src" / "gui" / "mainwindow.cpp";
    const auto textOpt = readUniversal(mw);
    if (!textOpt) throw UxError{notFoundError(mw)};
    const std::string& t = *textOpt;
    SourceCounts sc;
    // menuBar\(\)->addMenu\(tr\("([^"]*)"\)
    const std::string mk = "menuBar()->addMenu(tr(\"";
    for (std::size_t p = t.find(mk); p != std::string::npos;) {
        const std::size_t b = p + mk.size();
        const auto close = t.find('"', b);
        if (close != std::string::npos && close + 1 < t.size() && t[close + 1] == ')') {
            sc.menus.push_back(replaceAll(t.substr(b, close - b), "&", ""));
            p = t.find(mk, close + 2);
        } else {
            p = t.find(mk, p + 1);
        }
    }
    // \bact\(\w+,\s*tr\("[^"]*"\),\s*"(\w+)"
    for (std::size_t p = t.find("act("); p != std::string::npos;) {
        std::size_t end = std::string::npos;
        if (p == 0 || !isWord(t[p - 1])) {
            std::size_t q = wordEnd(t, p + 4);
            if (q > p + 4 && q < t.size() && t[q] == ',') {
                q = skipSpace(t, q + 1);
                if (t.compare(q, 4, "tr(\"") == 0) {
                    const auto close = t.find('"', q + 4);
                    if (close != std::string::npos && t.compare(close, 3, "\"),") == 0) {
                        const std::size_t r = skipSpace(t, close + 3);
                        if (r < t.size() && t[r] == '"') {
                            const std::size_t we = wordEnd(t, r + 1);
                            if (we > r + 1 && we < t.size() && t[we] == '"') {
                                sc.actions.push_back(t.substr(r + 1, we - r - 1));
                                end = we + 1;
                            }
                        }
                    }
                }
            }
        }
        p = t.find("act(", end != std::string::npos ? end : p + 1);
    }
    // MG-535: the View > Text size submenu is built in src/gui/text_scale.cpp with literal action names.
    const fs::path ts = srcRoot / "src" / "gui" / "text_scale.cpp";
    std::error_code ec;
    if (fs::exists(ts, ec)) {
        const auto tsText = readUniversal(ts);
        if (!tsText) throw UxError{notFoundError(ts)};
        const std::string key = "setObjectName(QStringLiteral(\"action";
        for (std::size_t p = tsText->find(key); p != std::string::npos;) {
            const std::size_t b = p + key.size();
            const std::size_t we = wordEnd(*tsText, b);
            if (we > b && tsText->compare(we, 3, "\"))") == 0) {
                sc.actions.push_back(tsText->substr(b - 6, we - b + 6));
                p = tsText->find(key, we + 3);
            } else {
                p = tsText->find(key, p + 1);
            }
        }
    }
    // \bdock\([^;]*?,\s*"(\w+)",\s*Qt::\w+DockWidgetArea\)
    for (std::size_t p = t.find("dock("); p != std::string::npos;) {
        std::size_t end = std::string::npos;
        if (p == 0 || !isWord(t[p - 1])) {
            for (std::size_t q = p + 5; q < t.size() && t[q] != ';'; ++q) {
                if (t[q] != ',') continue;
                std::size_t r = skipSpace(t, q + 1);
                if (r >= t.size() || t[r] != '"') continue;
                const std::size_t we = wordEnd(t, r + 1);
                if (we == r + 1 || t.compare(we, 2, "\",") != 0) continue;
                std::size_t s = skipSpace(t, we + 2);
                if (t.compare(s, 4, "Qt::") != 0) continue;
                const std::size_t ae = wordEnd(t, s + 4);
                const std::string area = t.substr(s + 4, ae - s - 4);
                if (area.size() > 14 && endsWith(area, "DockWidgetArea") && ae < t.size() && t[ae] == ')') {
                    sc.docks.push_back(t.substr(r + 1, we - r - 1));
                    end = ae + 1;
                    break;
                }
            }
        }
        p = t.find("dock(", end != std::string::npos ? end : p + 1);
    }
    return sc;
}

// ---------------------------------------------------------------- build

std::vector<std::string> splitShortcuts(const std::string& s) {
    std::vector<std::string> out;
    std::size_t start = 0;
    for (std::size_t k = 0; k <= s.size(); ++k)
        if (k == s.size() || s[k] == ',') {
            const std::string x = pyStrip(std::string_view(s).substr(start, k - start));
            if (!x.empty()) out.push_back(x);
            start = k + 1;
        }
    return out;
}

std::string upper(const std::string& s) {
    std::string out = s;
    for (char& c : out)
        if (isLower(c)) c = static_cast<char>(c - 'a' + 'A');
    return out;
}

using Ordered = std::vector<std::pair<std::string, std::vector<std::string>>>;
void ordAppend(Ordered& o, const std::string& k, const std::string& v) {
    for (auto& kv : o)
        if (kv.first == k) {
            kv.second.push_back(v);
            return;
        }
    o.push_back({k, {v}});
}
Ordered sortedOrd(Ordered o) {
    std::stable_sort(o.begin(), o.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    return o;
}

PJ controlRecord(const std::string& id, const std::string& owner, const PJ& c) {
    PJ rec = PJ::obj();
    rec.set("id", PJ::string(id));
    rec.set("owner", PJ::string(owner));
    for (const auto& k : kControlKeys)
        if (const PJ* v = c.get(k)) rec.set(k, *v);
    return rec;
}

bool weakSpokenName(const PJ& c) {  // MG-529: the name Qt exposes must be actionable
    const PJ* sv = c.get("spoken_name");
    const std::string n = sv && sv->truthy() ? pyStrip(pyStr(*sv)) : "";
    const std::string low = pyLower(n);
    const bool anyAlpha = std::any_of(n.begin(), n.end(), [](char ch) { return isAlpha(ch) || static_cast<unsigned char>(ch) >= 0x80; });
    return n.empty() || codePoints(n) < 2 || !anyAlpha ||
           std::any_of(kRoleWords.begin(), kRoleWords.end(), [&](const std::string& r) { return low == r || endsWith(low, " " + r); });
}

bool truthyKey(const PJ& o, std::string_view k) {
    const PJ* v = o.get(k);
    return v && v->truthy();
}

PJ dupMnemonics(const std::string& scope, const std::vector<std::pair<std::string, PJ>>& items) {
    Ordered by;
    for (const auto& [i, mn] : items)
        if (mn.truthy()) ordAppend(by, upper(pyStr(mn)), i);
    PJ out = PJ::arr();
    for (const auto& [k, v] : sortedOrd(by))
        if (v.size() > 1) {
            PJ d = PJ::obj();
            d.set("scope", PJ::string(scope));
            d.set("mnemonic", PJ::string(k));
            d.set("ids", PJ::strList(v));
            out.push(std::move(d));
        }
    return out;
}

PJ build(const PJ& live, const fs::path& srcRoot) {
    PJ inv = PJ::obj();
    inv.set("schema_version", PJ::integer(1));
    inv.set("generator", PJ::string("tests/tools/ux_inventory.cpp + scripts/ux_inventory.py"));
    inv.set("platform", getOr(live, "platform", PJ::string("")));
    inv.set("qt_version", getOr(live, "qt_version", PJ::string("")));
    inv.set("dialog_discovery", getOr(live, "dialog_discovery", PJ::string("")));
    if (!live.get("window")) throw UxError{"live enumeration has no window"};
    inv.set("window", *live.get("window"));
    std::map<std::string, std::string> dockTitle, dockByClass;
    for (const auto& d : lst(live, "docks")) {
        dockTitle[sget(d, "title")] = "dock:" + sget(d, "objectName");
        if (truthyKey(d, "panel_type")) dockByClass[shortName(sget(d, "panel_type"))] = "dock:" + sget(d, "objectName");
    }
    PJ menus = PJ::arr();
    for (const auto& m : lst(live, "menus")) {
        PJ rec = PJ::obj();
        rec.set("id", PJ::string("menu:" + sget(m, "title")));
        rec.set("title", getOr(m, "title", PJ()));
        rec.set("mnemonic", getOr(m, "mnemonic", PJ::string("")));
        PJ acts = PJ::arr();
        for (const auto& a : lst(m, "actions")) acts.push(PJ::string("action:" + pyStr(a)));
        rec.set("actions", acts);
        menus.push(std::move(rec));
    }
    inv.set("menus", menus);
    PJ actions = PJ::arr();
    for (const auto& a : lst(live, "actions")) {
        const std::string menu = sget(a, "menu");
        std::string shows;
        if (menu == "View" || startsWith(menu, "View/")) {
            const auto it = dockTitle.find(sget(a, "text"));
            shows = it == dockTitle.end() ? "" : it->second;
        }
        PJ rec = PJ::obj();
        rec.set("id", PJ::string("action:" + sget(a, "objectName")));
        rec.set("menu", PJ::string("menu:" + menu));
        rec.set("text", getOr(a, "text", PJ()));
        rec.set("objectName", getOr(a, "objectName", PJ()));
        rec.set("mnemonic", getOr(a, "mnemonic", PJ::string("")));
        rec.set("shortcut", getOr(a, "shortcut", PJ::string("")));
        rec.set("shortcut_native", getOr(a, "shortcut_native", PJ::string("")));
        rec.set("checkable", getOr(a, "checkable", PJ::boolean(false)));
        rec.set("status_tip", getOr(a, "status_tip", PJ::string("")));
        rec.set("shows_dock", PJ::string(shows));
        actions.push(std::move(rec));
    }
    inv.set("actions", actions);
    std::map<std::string, std::string> shownBy;
    for (const auto& a : actions.a)
        if (truthyKey(a, "shows_dock")) shownBy[a.str("shows_dock")] = a.str("id");
    std::set<std::string> dockNames;
    for (const auto& d : lst(live, "docks")) dockNames.insert(sget(d, "objectName"));
    const auto ownerId = [&](const std::string& owner) -> std::string {
        if (owner == "central") return "central";
        if (dockNames.count(owner)) return "dock:" + owner;
        return "dialog:" + owner;
    };
    std::vector<PJ> controls;
    for (const auto& c : lst(live, "controls"))
        controls.push_back(controlRecord("control:" + sget(c, "owner") + "/" + sget(c, "key"), ownerId(sget(c, "owner")), c));
    PJ docks = PJ::arr();
    for (const auto& d : lst(live, "docks")) {
        const std::string did = "dock:" + sget(d, "objectName");
        PJ rec = PJ::obj();
        rec.set("id", PJ::string(did));
        rec.set("title", getOr(d, "title", PJ()));
        rec.set("objectName", getOr(d, "objectName", PJ()));
        rec.set("area", getOr(d, "area", PJ::string("")));
        PJ tg = PJ::arr();
        for (const auto& t : lst(d, "tab_group")) tg.push(PJ::string("dock:" + pyStr(t)));
        rec.set("tab_group", tg);
        rec.set("visible", getOr(d, "visible", PJ::boolean(true)));
        rec.set("raised", getOr(d, "raised", PJ::boolean(false)));
        rec.set("panel_type", getOr(d, "panel_type", PJ::string("")));
        rec.set("accessible_name", getOr(d, "accessible_name", PJ::string("")));
        rec.set("closable", getOr(d, "closable", PJ::boolean(true)));
        rec.set("floatable", getOr(d, "floatable", PJ::boolean(true)));
        rec.set("menu_action", PJ::string(shownBy.count(did) ? shownBy[did] : ""));
        PJ ctl = PJ::arr();
        for (const auto& c : controls)
            if (c.str("owner") == did) ctl.push(PJ::string(c.str("id")));
        rec.set("controls", ctl);
        docks.push(std::move(rec));
    }
    inv.set("docks", docks);
    std::vector<std::string> dialogOrder;
    std::map<std::string, PJ> dialogs;
    const auto appendUnique = [](PJ& rec, const char* key, const std::string& v) {
        PJ& l = *rec.get(key);
        for (const auto& x : l.a)
            if (x.isStr() && x.s == v) return;
        l.push(PJ::string(v));
    };
    for (const auto& d : lst(live, "dialogs")) {
        const std::string did = "dialog:" + sget(d, "name");
        if (!dialogs.count(did)) {
            PJ rec = PJ::obj();
            rec.set("id", PJ::string(did));
            rec.set("kind", PJ::string("live"));
            rec.set("class", getOr(d, "class", PJ()));
            rec.set("title", getOr(d, "title", PJ::string("")));
            rec.set("modal", getOr(d, "modal", PJ::boolean(false)));
            rec.set("entries", PJ::arr());
            rec.set("files", PJ::arr());
            rec.set("controls", PJ::arr());
            dialogs[did] = rec;
            dialogOrder.push_back(did);
        }
        PJ& rec = dialogs[did];
        if (truthyKey(d, "entry")) appendUnique(rec, "entries", sget(d, "entry"));
        for (const auto& c : lst(d, "controls")) {
            const std::string cid = "control:" + sget(c, "owner") + "/" + sget(c, "key");
            bool present = false;
            for (const auto& x : rec.get("controls")->a) present = present || (x.isStr() && x.s == cid);
            if (!present) {
                rec.get("controls")->push(PJ::string(cid));
                controls.push_back(controlRecord(cid, did, c));
            }
        }
    }
    for (const auto& s : sourceDialogs(srcRoot, dockByClass)) {
        if (!dialogs.count(s.id)) {
            PJ rec = PJ::obj();
            rec.set("id", PJ::string(s.id));
            rec.set("kind", PJ::string("source-scan"));
            rec.set("class", PJ::string(s.cls));
            rec.set("title", PJ::string(s.title));
            rec.set("modal", PJ::boolean(true));
            rec.set("entries", PJ::arr());
            rec.set("files", PJ::arr());
            rec.set("controls", PJ::arr());
            dialogs[s.id] = rec;
            dialogOrder.push_back(s.id);
        }
        appendUnique(dialogs[s.id], "entries", s.entry);
        appendUnique(dialogs[s.id], "files", s.file);
    }
    std::vector<PJ> dialogList;
    for (const auto& id : dialogOrder) {
        PJ rec = dialogs[id];
        for (const char* key : {"entries", "files"}) {
            auto& l = rec.get(key)->a;
            std::stable_sort(l.begin(), l.end(), [](const PJ& a, const PJ& b) { return pyStr(a) < pyStr(b); });
        }
        dialogList.push_back(std::move(rec));
    }
    std::stable_sort(dialogList.begin(), dialogList.end(), [](const PJ& a, const PJ& b) { return a.str("id") < b.str("id"); });
    inv.set("dialogs", PJ::arr(dialogList));
    inv.set("controls", PJ::arr(controls));

    Ordered seqs;
    for (const auto& a : actions.a)
        for (const auto& s : splitShortcuts(a.str("shortcut"))) ordAppend(seqs, s, a.str("id"));
    PJ local = PJ::arr();
    for (const auto& s : lst(live, "local_shortcuts")) {
        const std::string sid = "shortcut:" + sget(s, "owner") + "/" + sget(s, "sequence");
        PJ rec = PJ::obj();
        rec.set("id", PJ::string(sid));
        rec.set("owner", getOr(s, "owner", PJ()));
        rec.set("kind", getOr(s, "kind", PJ::string("")));
        rec.set("sequence", getOr(s, "sequence", PJ()));
        rec.set("sequence_native", getOr(s, "sequence_native", PJ::string("")));
        rec.set("context", getOr(s, "context", PJ::string("")));
        local.push(std::move(rec));
        for (const auto& x : splitShortcuts(sget(s, "sequence"))) ordAppend(seqs, x, sid);
    }
    inv.set("local_shortcuts", local);
    PJ shortcuts = PJ::arr();
    PJ dupShortcuts = PJ::arr();
    for (const auto& [k, v] : sortedOrd(seqs)) {
        PJ rec = PJ::obj();
        rec.set("sequence", PJ::string(k));
        rec.set("ids", PJ::strList(v));
        if (v.size() > 1) dupShortcuts.push(rec);
        shortcuts.push(std::move(rec));
    }
    inv.set("shortcuts", shortcuts);

    std::vector<std::pair<std::string, PJ>> barItems;
    for (const auto& m : menus.a)
        if (sget(m, "title").find('/') == std::string::npos) barItems.emplace_back(m.str("id"), getOr(m, "mnemonic", PJ()));
    PJ mnemonicDups = dupMnemonics("menubar", barItems);
    for (const auto& m : menus.a) {
        std::vector<std::pair<std::string, PJ>> items;
        for (const auto& a : actions.a)
            if (a.str("menu") == m.str("id")) items.emplace_back(a.str("id"), getOr(a, "mnemonic", PJ()));
        for (auto& d : dupMnemonics(m.str("id"), items).a) mnemonicDups.push(std::move(d));
    }
    const auto ids = [](const std::vector<PJ>& v, const std::function<bool(const PJ&)>& pred) {
        PJ out = PJ::arr();
        for (const auto& x : v)
            if (pred(x)) out.push(PJ::string(x.str("id")));
        return out;
    };
    PJ gaps = PJ::obj();
    gaps.set("docks_without_menu_action", ids(docks.a, [](const PJ& d) { return !truthyKey(d, "menu_action"); }));
    gaps.set("actions_without_shortcut", ids(actions.a, [](const PJ& a) { return !truthyKey(a, "shortcut"); }));
    gaps.set("controls_without_accessible_name",
             ids(controls, [](const PJ& c) { return !truthyKey(c, "has_accessible_name") && !truthyKey(c, "text"); }));
    gaps.set("controls_without_actionable_name", ids(controls, [](const PJ& c) { return c.has("spoken_name") && weakSpokenName(c); }));
    gaps.set("controls_without_object_name", ids(controls, [](const PJ& c) { return !truthyKey(c, "has_object_name"); }));
    gaps.set("duplicate_shortcuts", dupShortcuts);
    gaps.set("duplicate_mnemonics", mnemonicDups);
    PJ shadow = PJ::arr();
    for (const auto& s : local.a)
        for (const auto& m : menus.a) {
            if (sget(m, "title").find('/') != std::string::npos) continue;
            if (truthyKey(m, "mnemonic") && upper(sget(s, "sequence")) == "ALT+" + upper(sget(m, "mnemonic"))) {
                PJ rec = PJ::obj();
                rec.set("sequence", getOr(s, "sequence", PJ()));
                rec.set("id", PJ::string(s.str("id")));
                rec.set("menu", PJ::string(m.str("id")));
                shadow.push(std::move(rec));
            }
        }
    gaps.set("local_shortcuts_shadowing_menu_mnemonics", shadow);
    gaps.set("modal_dialog_sites", ids(dialogList, [](const PJ& d) { return d.str("kind") == "source-scan"; }));
    inv.set("gaps", gaps);
    PJ counts = PJ::obj();
    counts.set("menus", PJ::integer(static_cast<std::int64_t>(menus.a.size())));
    counts.set("actions", PJ::integer(static_cast<std::int64_t>(actions.a.size())));
    counts.set("docks", PJ::integer(static_cast<std::int64_t>(docks.a.size())));
    counts.set("controls", PJ::integer(static_cast<std::int64_t>(controls.size())));
    counts.set("dialogs", PJ::integer(static_cast<std::int64_t>(dialogList.size())));
    inv.set("counts", counts);
    return inv;
}

std::vector<std::string> allIds(const PJ& inv) {
    std::vector<std::string> out;
    for (const char* sec : {"menus", "actions", "docks", "controls", "dialogs", "local_shortcuts"})
        for (const auto& x : lst(inv, sec)) out.push_back(sget(x, "id"));
    return out;
}

// REF_RE = `((?:menu|action|dock|control|dialog|shortcut):[^`\n]+)` findall, first occurrence order, unique
std::vector<std::string> refsIn(const std::string& text) {
    std::vector<std::string> seen;
    std::size_t p = 0;
    while ((p = text.find('`', p)) != std::string::npos) {
        std::size_t matchedEnd = std::string::npos;
        for (const auto& pre : kPrefixes) {
            if (text.compare(p + 1, pre.size(), pre) != 0 || p + 1 + pre.size() >= text.size() || text[p + 1 + pre.size()] != ':')
                continue;
            const std::size_t b = p + 2 + pre.size();
            std::size_t q = b;
            while (q < text.size() && text[q] != '`' && text[q] != '\n') ++q;
            if (q > b && q < text.size() && text[q] == '`') {
                const std::string r = text.substr(p + 1, q - p - 1);
                if (std::find(seen.begin(), seen.end(), r) == seen.end()) seen.push_back(r);
                matchedEnd = q + 1;
            }
            break;
        }
        p = matchedEnd != std::string::npos ? matchedEnd : p + 1;
    }
    return seen;
}

std::vector<std::string> checkRefs(const PJ& inv, const std::string& text) {
    const auto idv = allIds(inv);
    const std::set<std::string> known(idv.begin(), idv.end());
    std::vector<std::string> out;
    for (const auto& r : refsIn(text))
        if (!known.count(r)) out.push_back(r);
    return out;
}

bool leaks(const std::string& s) {
    const std::string low = pyLower(s);
    for (std::size_t p = 0; p < s.size(); ++p) {
        if (isAlpha(s[p]) && (p == 0 || !isAlpha(s[p - 1])) && p + 2 < s.size() && s[p + 1] == ':' && (s[p + 2] == '\\' || s[p + 2] == '/'))
            return true;
        if (s[p] == '\\' && p + 2 < s.size() && s[p + 1] == '\\' && isAlnum(s[p + 2])) return true;
        if (s[p] == '/' && (p == 0 || isSpace(s[p - 1]) || s[p - 1] == '"' || s[p - 1] == '\'' || s[p - 1] == '('))
            for (const char* d : {"home/", "users/", "tmp/", "var/", "mnt/"})
                if (low.compare(p + 1, std::string_view(d).size(), d) == 0) return true;
    }
    return low.find("\\users\\") != std::string::npos;
}

void findPathLeaks(const PJ& v, const std::string& where, std::vector<std::string>& out) {
    if (v.isObj()) {
        for (const auto& [k, x] : v.o) findPathLeaks(x, where + "." + k, out);
    } else if (v.isArr()) {
        for (std::size_t i = 0; i < v.a.size(); ++i) findPathLeaks(v.a[i], where + "[" + std::to_string(i) + "]", out);
    } else if (v.isStr() && leaks(v.s)) {
        out.push_back(where);
    }
}

std::vector<std::string> diffInventories(const PJ& oldInv, const PJ& newInv) {
    std::vector<std::string> out;
    const auto byId = [](const PJ& inv, const std::string& sec) {
        PJ m = PJ::obj();
        for (const auto& x : lst(inv, sec)) m.set(sget(x, "id"), x);
        return m;
    };
    for (const auto& sec : kSections) {
        const PJ a = byId(oldInv, sec), b = byId(newInv, sec);
        for (const auto& [i, x] : a.o)
            if (!b.has(i)) out.push_back("DRIFT removed " + i);
        for (const auto& [i, x] : b.o)
            if (!a.has(i)) out.push_back("DRIFT added " + i);
        for (const auto& [i, x] : a.o)
            if (b.has(i) && !pyEqual(x, *b.get(i))) out.push_back("DRIFT changed " + i);
        if (out.empty()) {
            bool sameOrder = a.o.size() == b.o.size();
            for (std::size_t k = 0; sameOrder && k < a.o.size(); ++k) sameOrder = a.o[k].first == b.o[k].first;
            if (!sameOrder) out.push_back("DRIFT order " + sec);
        }
    }
    std::set<std::string> keys;
    for (const auto& kv : oldInv.o) keys.insert(kv.first);
    for (const auto& kv : newInv.o) keys.insert(kv.first);
    for (const auto& k : keys) {
        if (std::find(kSections.begin(), kSections.end(), k) != kSections.end()) continue;
        const PJ x = getOr(oldInv, k, PJ()), y = getOr(newInv, k, PJ());
        if (!pyEqual(x, y)) out.push_back("DRIFT changed " + k);
    }
    return out;
}

// ---------------------------------------------------------------- markdown

std::string cell(const PJ* v) {
    const std::string s = !v || v->isNull() ? "" : pyStr(*v);
    return replaceAll(replaceAll(s, "|", "\\|"), "\n", " ");
}
std::string cellS(const std::string& s) { return replaceAll(replaceAll(s, "|", "\\|"), "\n", " "); }
std::string yn(const PJ* v) { return v && v->truthy() ? "yes" : "no"; }
std::string tail5(const std::string& s) { return s.size() > 5 ? s.substr(5) : ""; }

std::string renderMd(const PJ& inv) {
    const PJ& counts = *inv.get("counts");
    const PJ* dd = inv.get("dialog_discovery");
    std::vector<std::string> o = {
        "# MG-302 Baseline UX inventory (generated)", "",
        "Generated by `python -I scripts/ux_inventory.py generate` from the live studio window (platform `" + sget(inv, "platform") +
            "`; dialogs: " + (dd && dd->truthy() ? pyStr(*dd) : "n/a") +
            ") plus a source scan of `src/gui/*.cpp`. Do not edit by hand: CTest `ux.inventory_drift` regenerates this file "
            "and fails on any difference. Curated workflows, duplicates and gaps: [baseline-review.md](baseline-review.md).",
        "", "## Counts", "", "| Menus | Actions | Docks | Controls | Dialogs |", "|---:|---:|---:|---:|---:|",
        "| " + sget(counts, "menus") + " | " + sget(counts, "actions") + " | " + sget(counts, "docks") + " | " +
            sget(counts, "controls") + " | " + sget(counts, "dialogs") + " |",
        "", "## Menus and actions", "", "| Id | Menu | Text | Mnemonic | Shortcut (portable) | Checkable | Shows dock | Status tip |",
        "|---|---|---|---|---|---|---|---|"};
    for (const auto& a : lst(inv, "actions")) {
        const std::string shows = sget(a, "shows_dock");
        o.push_back("| `" + sget(a, "id") + "` | " + cellS(tail5(sget(a, "menu"))) + " | " + cell(a.get("text")) + " | " +
                    cell(a.get("mnemonic")) + " | " + cell(a.get("shortcut")) + " | " + yn(a.get("checkable")) + " | " +
                    (truthyKey(a, "shows_dock") ? "`" + shows + "`" : "") + " | " + cell(a.get("status_tip")) + " |");
    }
    o.insert(o.end(), {"", "## Docks", "", "| Id | Title | Area | Tab group | Open | Front tab | Panel | Menu action | Controls |",
                       "|---|---|---|---|---|---|---|---|---:|"});
    for (const auto& d : lst(inv, "docks")) {
        std::vector<std::string> tg;
        for (const auto& t : lst(d, "tab_group")) tg.push_back(tail5(pyStr(t)));
        o.push_back("| `" + sget(d, "id") + "` | " + cell(d.get("title")) + " | " + sget(d, "area") + " | " + cellS(join(tg, ", ")) +
                    " | " + yn(d.get("visible")) + " | " + yn(d.get("raised")) + " | " + cellS(shortName(sget(d, "panel_type"))) +
                    " | " + (truthyKey(d, "menu_action") ? "`" + sget(d, "menu_action") + "`" : "none") + " | " +
                    std::to_string(lst(d, "controls").size()) + " |");
    }
    std::vector<std::string> central;
    for (const auto& c : lst(*inv.get("window"), "central")) central.push_back(pyStr(c));
    o.insert(o.end(), {"", "## Central area", "", "Splitter (vertical): " + join(central, ", ") + ".", ""});
    o.insert(o.end(), {"## Dialogs", "", "| Id | Found | Modal | Entry points | Source files | Controls |", "|---|---|---|---|---|---:|"});
    for (const auto& d : lst(inv, "dialogs")) {
        std::vector<std::string> entries, files;
        for (const auto& e : lst(d, "entries")) entries.push_back(pyStr(e));
        for (const auto& f : lst(d, "files")) files.push_back(pyStr(f));
        o.push_back("| `" + sget(d, "id") + "` | " + sget(d, "kind") + " | " + yn(d.get("modal")) + " | " + cellS(join(entries, ", ")) +
                    " | " + cellS(join(files, ", ")) + " | " + std::to_string(lst(d, "controls").size()) + " |");
    }
    std::vector<std::string> mn;
    for (const auto& m : lst(inv, "menus"))
        if (truthyKey(m, "mnemonic")) mn.push_back(sget(m, "title") + " (Alt+" + sget(m, "mnemonic") + ")");
    o.insert(o.end(), {"", "## Keyboard paths", "", "Menu mnemonics: " + join(mn, ", ") + ".", "", "| Sequence | Bound to |", "|---|---|"});
    const auto ticks = [](const std::vector<PJ>& ids) {
        std::vector<std::string> out;
        for (const auto& i : ids) out.push_back("`" + pyStr(i) + "`");
        return out;
    };
    for (const auto& s : lst(inv, "shortcuts")) o.push_back("| " + cell(s.get("sequence")) + " | " + join(ticks(lst(s, "ids")), ", ") + " |");
    o.insert(o.end(), {"", "## Computed gaps", ""});
    const PJ& g = *inv.get("gaps");
    const auto orNone = [](const std::string& s) { return s.empty() ? std::string("none") : s; };
    for (const char* k : {"docks_without_menu_action", "actions_without_shortcut", "modal_dialog_sites"})
        o.push_back("- **" + replaceAll(k, "_", " ") + "** (" + std::to_string(lst(g, k).size()) + "): " + orNone(join(ticks(lst(g, k)), ", ")));
    {
        std::vector<std::string> parts;
        for (const auto& d : lst(g, "duplicate_shortcuts")) parts.push_back(sget(d, "sequence") + " -> " + join(ticks(lst(d, "ids")), ", "));
        o.push_back("- **duplicate shortcuts** (" + std::to_string(parts.size()) + "): " + orNone(join(parts, "; ")));
    }
    {
        std::vector<std::string> parts;
        for (const auto& d : lst(g, "duplicate_mnemonics"))
            parts.push_back("Alt+" + sget(d, "mnemonic") + " in " + sget(d, "scope") + " -> " + join(ticks(lst(d, "ids")), ", "));
        o.push_back("- **duplicate mnemonics** (" + std::to_string(parts.size()) + "): " + orNone(join(parts, "; ")));
    }
    {
        std::vector<std::string> parts;
        for (const auto& d : lst(g, "local_shortcuts_shadowing_menu_mnemonics"))
            parts.push_back("`" + sget(d, "id") + "` vs `" + sget(d, "menu") + "`");
        o.push_back("- **local shortcuts shadowing a menu mnemonic** (" + std::to_string(parts.size()) + "): " + orNone(join(parts, "; ")));
    }
    const std::string nControls = sget(counts, "controls");
    o.push_back("- **controls without accessible name and without visible text**: " +
                std::to_string(lst(g, "controls_without_accessible_name").size()) + " of " + nControls + " (listed per owner below)");
    {
        std::string extra;
        for (const auto& x : lst(g, "controls_without_actionable_name")) extra += " `" + pyStr(x) + "`";
        o.push_back("- **controls without an actionable spoken name** (MG-529): " +
                    std::to_string(lst(g, "controls_without_actionable_name").size()) + " of " + nControls + extra);
    }
    o.push_back("- **controls without internal object name**: " + std::to_string(lst(g, "controls_without_object_name").size()) +
                " of " + nControls);
    o.insert(o.end(), {"", "## Controls by owner", ""});
    std::vector<std::string> owners;
    for (const auto& c : lst(inv, "controls")) {
        const std::string ow = sget(c, "owner");
        if (std::find(owners.begin(), owners.end(), ow) == owners.end()) owners.push_back(ow);
    }
    for (const auto& ow : owners) {
        o.insert(o.end(), {"### " + ow, "", "| Id | Type | Text / tabs | Accessible name | Object name | Hidden |", "|---|---|---|---|---|---|"});
        for (const auto& c : lst(inv, "controls")) {
            if (sget(c, "owner") != ow) continue;
            const PJ* text = c.get("text");
            std::string acc = cell(c.get("accessible_name"));
            if (acc.empty()) acc = text && text->truthy() ? "" : "**missing**";
            o.push_back("| `" + sget(c, "id") + "` | " + cellS(shortName(sget(c, "type"))) + " | " + cell(text) + " | " + acc + " | " +
                        yn(c.get("has_object_name")) + " | " + yn(c.get("hidden")) + " |");
        }
        o.push_back("");
    }
    std::string out = join(o, "\n");
    while (!out.empty() && out.back() == '\n') out.pop_back();
    return out + "\n";
}

// ---------------------------------------------------------------- commands

fs::path uxDir(const fs::path& root) { return root / pathFromUtf8(kUxRel); }

// generate(): merge the live runs (dialog lists united), build, refuse path-like text.
PJ generate(const fs::path& root, const std::vector<fs::path>& liveFiles) {
    if (liveFiles.empty()) throw UxError{"no live enumeration (--live FILE)"};
    std::optional<PJ> live;
    for (const auto& f : liveFiles) {
        PJ run = readJsonFile(f);
        if (!live) {
            live = std::move(run);
            continue;
        }
        if (!live->get("dialogs")) live->set("dialogs", PJ::arr());
        std::set<std::string> seen;
        for (const auto& d : live->get("dialogs")->a) seen.insert(canonical(d));
        for (const auto& d : lst(run, "dialogs")) {
            if (seen.count(canonical(d))) continue;
            bool same = false;
            for (const auto& x : live->get("dialogs")->a)
                same = same || (pyEqual(getOr(x, "name", PJ()), getOr(d, "name", PJ())) &&
                                pyEqual(getOr(x, "entry", PJ()), getOr(d, "entry", PJ())));
            if (!same) live->get("dialogs")->push(d);
        }
    }
    PJ inv = build(*live, root);
    std::vector<std::string> found;
    findPathLeaks(inv, "$", found);
    if (!found.empty()) {
        found.resize(std::min<std::size_t>(found.size(), 5));
        throw UxError{"path-like text in inventory at " + join(found, ", ")};
    }
    return inv;
}

std::vector<std::string> sortedStrings(std::vector<std::string> v) {
    std::sort(v.begin(), v.end());
    return v;
}

std::vector<std::string> oracle(const fs::path& root, const PJ& inv) {
    const SourceCounts src = sourceCounts(root);
    std::vector<std::string> errs, liveActions, liveDocks, liveMenus;
    for (const auto& a : lst(inv, "actions")) liveActions.push_back(sget(a, "objectName"));
    for (const auto& d : lst(inv, "docks")) liveDocks.push_back(sget(d, "objectName"));
    for (const auto& m : lst(inv, "menus"))
        if (sget(m, "title").find('/') == std::string::npos) liveMenus.push_back(sget(m, "title"));
    if (sortedStrings(src.actions) != sortedStrings(liveActions)) {
        const std::set<std::string> s(src.actions.begin(), src.actions.end()), l(liveActions.begin(), liveActions.end());
        std::vector<std::string> so, lo;
        std::set_difference(s.begin(), s.end(), l.begin(), l.end(), std::back_inserter(so));
        std::set_difference(l.begin(), l.end(), s.begin(), s.end(), std::back_inserter(lo));
        errs.push_back("ORACLE actions differ: source-only " + pyReprList(so) + ", live-only " + pyReprList(lo));
    }
    if (sortedStrings(src.docks) != sortedStrings(liveDocks))
        errs.push_back("ORACLE docks differ: source " + pyReprList(sortedStrings(src.docks)) + " live " + pyReprList(sortedStrings(liveDocks)));
    if (src.menus != liveMenus) errs.push_back("ORACLE menus differ: source " + pyReprList(src.menus) + " live " + pyReprList(liveMenus));
    return errs;
}

std::string countsText(const PJ& inv) {
    std::vector<std::string> parts;
    for (const auto& [k, v] : inv.get("counts")->o) parts.push_back(k + "=" + pyStr(v));
    return join(parts, ", ");
}

int cmdGenerate(const fs::path& root, const std::vector<fs::path>& live) {
    const PJ inv = generate(root, live);
    writeLf(uxDir(root) / "inventory.json", dumps(inv, 2) + "\n");
    writeLf(uxDir(root) / "inventory.md", renderMd(inv));
    for (const auto& e : oracle(root, inv)) std::cout << e << "\n";
    std::cout << "generated: " << countsText(inv) << "\n";
    return kExitOk;
}

std::string qtMinor(const PJ* v) {
    const std::string s = v ? pyStr(*v) : "";
    const auto a = s.find('.');
    if (a == std::string::npos) return s;
    const auto b = s.find('.', a + 1);
    return b == std::string::npos ? s : s.substr(0, b);
}

PJ stripShortcuts(PJ inv) {
    for (const char* sec : {"actions", "controls", "menus"})
        if (PJ* l = inv.get(sec))
            for (auto& a : l->a) {
                if (!a.isObj()) continue;
                std::vector<std::string> drop;
                for (const auto& kv : a.o)
                    if (pyLower(kv.first).find("shortcut") != std::string::npos || kv.first == "mnemonic") drop.push_back(kv.first);
                for (const auto& k : drop) a.erase(k);
            }
    for (const char* k : {"shortcuts", "gaps", "local_shortcuts", "qt_version", "counts"}) inv.erase(k);
    return inv;
}

int cmdCheck(const fs::path& root, const std::vector<fs::path>& live) {
    const PJ inv = generate(root, live);
    std::vector<std::string> errs = oracle(root, inv);
    const fs::path jpath = uxDir(root) / "inventory.json", mpath = uxDir(root) / "inventory.md";
    const auto jtext = readUniversal(jpath);
    std::optional<PJ> committed;
    std::string readError;
    if (!jtext) {
        readError = notFoundError(jpath);
    } else {
        auto parsed = parse(*jtext);
        if (parsed.value) committed = std::move(*parsed.value);
        else readError = parsed.error;
    }
    if (!committed) {
        std::cout << "DRIFT cannot read " << rel(root, jpath) << ": " << readError << "\n";
        return kExitDefects;
    }
    const PJ* cq = committed->get("qt_version");
    const PJ* lq = inv.get("qt_version");
    if (qtMinor(cq) != qtMinor(lq)) {
        // Standard key sequences and the derived conflict list depend on the Qt release, so a build against another
        // Qt compares everything except shortcut text; the committed files stay authoritative.
        std::cout << "NOTE: Qt " << (lq && lq->truthy() ? pyStr(*lq) : "?") << " differs from the recorded Qt "
                  << (cq && cq->truthy() ? pyStr(*cq) : "?") << "; shortcut texts and shortcut-derived gaps are not compared\n";
        for (auto& e : diffInventories(stripShortcuts(*committed), stripShortcuts(inv))) errs.push_back(std::move(e));
    } else {
        for (auto& e : diffInventories(*committed, inv)) errs.push_back(std::move(e));
        if (*jtext != dumps(inv, 2) + "\n")
            errs.push_back("DRIFT file docs/lab/engineering/rounds/round3/ux/inventory.json differs from the regenerated inventory");
        const auto mtext = readUniversal(mpath);
        if (!mtext || *mtext != renderMd(inv))
            errs.push_back("DRIFT file docs/lab/engineering/rounds/round3/ux/inventory.md differs from the regenerated rendering");
    }
    for (const auto& name : kReviewFiles) {
        const auto text = readUniversal(uxDir(root) / name);
        if (!text) continue;
        for (const auto& r : checkRefs(inv, *text)) errs.push_back("UNRESOLVED " + r + " (in " + name + ")");
    }
    if (!errs.empty()) {
        for (const auto& e : errs) std::cout << e << "\n";
        char buf[512];
        std::snprintf(buf, sizeof buf, kFixHint, static_cast<int>(errs.size()));
        std::cout << buf << "\n";
        return kExitDefects;
    }
    std::cout << "OK: inventory matches the live studio (" << countsText(inv) << ")\n";
    return kExitOk;
}

int cmdScreenshots(const fs::path& root, const std::vector<fs::path>& stages) {
    const fs::path shotDir = uxDir(root) / "screenshots";
    const fs::path evidence = root / pathFromUtf8(kEvidenceShots);
    PJ manifest = PJ::arr();
    std::vector<std::pair<fs::path, fs::path>> staged;
    // Every platform first; committed files are replaced only when all runs succeeded (FR-013).
    for (const auto& out : stages) {
        const PJ m = readJsonFile(out / "manifest.json");
        for (PJ entry : m.list()) {
            const std::string file = sget(entry, "file");
            const fs::path src = out / pathFromUtf8(file);
            const auto data = readBytes(src);
            if (!data) throw UxError{notFoundError(src)};
            if (sha256Hex(*data) != sget(entry, "sha256")) throw UxError{"hash mismatch for " + file};
            const fs::path dest = data->size() <= kShotLimit ? shotDir : evidence;
            entry.set("location", PJ::string(rel(root, dest)));
            manifest.push(entry);
            staged.emplace_back(src, dest);
        }
    }
    std::error_code ec;
    fs::create_directories(shotDir, ec);
    for (const auto& old : listDir(shotDir, [](const std::string& n) { return endsWith(pyLower(n), ".png"); })) fs::remove(old, ec);
    fs::remove_all(evidence, ec);
    for (const auto& [src, dest] : staged) {
        fs::create_directories(dest, ec);
        fs::copy_file(src, dest / src.filename(), fs::copy_options::overwrite_existing, ec);
        if (ec) throw UxError{notFoundError(src)};
    }
    writeLf(shotDir / "manifest.json", dumps(manifest, 2) + "\n");
    std::size_t small = 0;
    for (const auto& m : manifest.a)
        if (startsWith(m.str("location"), "docs/")) ++small;
    std::cout << "screenshots: " << manifest.a.size() << " captured, " << small << " committed (<= 200 KB), "
              << manifest.a.size() - small << " kept in evidence\n";
    return kExitOk;
}

int cmdBuild(const fs::path& root, const std::vector<fs::path>& live, const std::optional<fs::path>& outJson,
             const std::optional<fs::path>& outMd) {
    if (live.size() != 1 || !outJson || !outMd) throw UxError{"build needs one --live FILE, --out-json FILE and --out-md FILE"};
    const PJ inv = build(readJsonFile(live[0]), root);
    writeLf(*outJson, dumps(inv, 2) + "\n");
    writeLf(*outMd, renderMd(inv));
    std::vector<std::string> found;
    findPathLeaks(inv, "$", found);
    for (const auto& l : found) std::cout << "LEAK " << l << "\n";
    std::cout << "built: " << countsText(inv) << "\n";
    return kExitOk;
}

int writePlants(const fs::path& dir);
void selfTest(Cases& c, const Context& ctx);

int run(const Context& ctx) {
    std::string mode;
    std::vector<fs::path> live, stages;
    std::optional<fs::path> outJson, outMd, plantDir;
    for (std::size_t k = 0; k < ctx.args.size(); ++k) {
        const std::string& a = ctx.args[k];
        const bool hasValue = k + 1 < ctx.args.size();
        if (a == "--live" && hasValue) live.push_back(pathFromUtf8(ctx.args[++k]));
        else if (a == "--stage" && hasValue) stages.push_back(pathFromUtf8(ctx.args[++k]));
        else if (a == "--out-json" && hasValue) outJson = pathFromUtf8(ctx.args[++k]);
        else if (a == "--out-md" && hasValue) outMd = pathFromUtf8(ctx.args[++k]);
        else if (a == "--plant" && hasValue) plantDir = pathFromUtf8(ctx.args[++k]);
        else if (mode.empty() && !startsWith(a, "--")) mode = a;
    }
    if (plantDir) return writePlants(*plantDir);
    try {
        if (mode == "check") return cmdCheck(ctx.root, live);
        if (mode == "generate") return cmdGenerate(ctx.root, live);
        if (mode == "screenshots") return cmdScreenshots(ctx.root, stages);
        if (mode == "build") return cmdBuild(ctx.root, live, outJson, outMd);
    } catch (const UxError& e) {
        std::cout << "ERROR " << e.msg << "\n";
        return kExitError;
    }
    std::cout << "usage: mg_repo_check ux-inventory check|generate --live FILE... | screenshots --stage DIR... | "
                 "build --live FILE --out-json FILE --out-md FILE\n";
    return kExitError;
}

// ---------------------------------------------------------------- planted cases (former tests/scripts/test_ux_inventory.py
// plus drift-check plants)

PJ J(const char* text) { return *parse(text).value; }

PJ liveFixture() {
    return J(R"({
 "platform": "offscreen",
 "window": {"objectName": "MidiGenesisMainWindow", "title": "MidiGenesis Studio", "accessibleName": "MidiGenesis Studio",
            "central": ["TimelineWidget", "PianoRollWidget"]},
 "menus": [{"title": "File", "actions": ["actionNew", "actionSave"]}, {"title": "View", "actions": ["actionShowA"]}],
 "actions": [
  {"objectName": "actionNew", "menu": "File", "text": "New", "mnemonic": "N", "shortcut": "Ctrl+N", "shortcut_native": "Ctrl+N", "checkable": false, "status_tip": ""},
  {"objectName": "actionSave", "menu": "File", "text": "Save", "mnemonic": "S", "shortcut": "Ctrl+N", "shortcut_native": "Ctrl+N", "checkable": false, "status_tip": ""},
  {"objectName": "actionShowA", "menu": "View", "text": "Panel A", "mnemonic": "", "shortcut": "", "shortcut_native": "", "checkable": false, "status_tip": ""}],
 "docks": [
  {"objectName": "dockA", "title": "Panel A", "area": "right", "tab_group": ["dockB"], "visible": true, "raised": true, "panel_type": "mg::gui::PanelA"},
  {"objectName": "dockB", "title": "Panel B", "area": "right", "tab_group": ["dockA"], "visible": true, "raised": false, "panel_type": "mg::gui::PanelB"}],
 "controls": [
  {"owner": "dockA", "key": "runButton", "type": "QPushButton", "text": "Run", "accessible_name": "", "has_object_name": true, "has_accessible_name": false, "enabled": true},
  {"owner": "dockB", "key": "QToolButton#1", "type": "QToolButton", "text": "", "accessible_name": "", "has_object_name": false, "has_accessible_name": false, "enabled": true}],
 "local_shortcuts": [],
 "dialogs": [{"name": "CompositionWizard", "class": "mg::gui::CompositionWizard", "title": "Compose", "entry": "action:actionNew", "controls": []}]
})");
}

const char* kSrc = R"SRC(
void MainWindow::buildMenus() {
    act(file, tr("&Open..."), "actionOpen", QKeySequence::Open, [this] {
        QString p = QFileDialog::getOpenFileName(this, tr("Open project"), QString(), tr("x"));
    });
}
void PanelB::exportIt() {
    const QString p = QFileDialog::getSaveFileName(this, tr("Export evaluation"), QString(), tr("JSON (*.json)"));
}
)SRC";

// A main window source that agrees with liveFixture() (menus, actions, docks) for the drift-check plants.
const char* kConsistentSrc = R"SRC(
void MainWindow::buildMenus() {
    QMenu* file = menuBar()->addMenu(tr("&File"));
    act(file, tr("&New"), "actionNew", QKeySequence::New, [this] {});
    act(file, tr("&Save"), "actionSave", QKeySequence::Save, [this] {});
    QMenu* view = menuBar()->addMenu(tr("&View"));
    act(view, tr("Panel A"), "actionShowA", QKeySequence(), [this] {});
}
void MainWindow::buildDocks() {
    dock(a_, tr("Panel A"), "dockA", Qt::RightDockWidgetArea);
    dock(b_, tr("Panel B"), "dockB", Qt::RightDockWidgetArea);
}
)SRC";

struct DriftPlant {
    std::string name;
    std::string mode;  // check, generate, screenshots
    int exit;
    std::string needle;
    std::function<void(const fs::path& root)> setup;  // after the clean seed
    int liveRuns = 1;
};

PJ checkLive() {
    PJ live = liveFixture();
    live.set("qt_version", PJ::string("6.11.1"));
    return live;
}

// Seeds a planted root for a drift-check case: consistent source, live files, committed inventory built from them.
void seedDrift(const fs::path& root) {
    writeLf(root / "src/gui/mainwindow.cpp", kConsistentSrc);
    writeLf(root / "live/live0.json", dumps(checkLive(), 2));
    const PJ inv = build(checkLive(), root);
    writeLf(uxDir(root) / "inventory.json", dumps(inv, 2) + "\n");
    writeLf(uxDir(root) / "inventory.md", renderMd(inv));
}

void editCommitted(const fs::path& root, const std::function<void(PJ&)>& f) {
    PJ inv = readJsonFile(uxDir(root) / "inventory.json");
    f(inv);
    writeLf(uxDir(root) / "inventory.json", dumps(inv, 2) + "\n");
}

std::string pngBytes(char fill, std::size_t n) { return std::string("\x89PNG\r\n\x1a\n", 8) + std::string(n, fill); }

void stageShots(const fs::path& root, bool corrupt) {
    const std::string a = pngBytes('a', 64), big = pngBytes('b', kShotLimit + 10);
    writeLf(root / "stage/windows/a.png", a);
    writeLf(root / "stage/windows/big.png", big);
    PJ m = PJ::arr();
    for (const auto& [file, data] : std::vector<std::pair<std::string, std::string>>{{"a.png", a}, {"big.png", big}}) {
        PJ e = PJ::obj();
        e.set("file", PJ::string(file));
        e.set("sha256", PJ::string(corrupt && file == "a.png" ? std::string(64, '0') : sha256Hex(data)));
        m.push(std::move(e));
    }
    writeLf(root / "stage/windows/manifest.json", dumps(m, 2));
    writeLf(uxDir(root) / "screenshots/stale.png", "old");
}

const std::vector<DriftPlant>& driftPlants() {
    static const std::vector<DriftPlant> p = {
        {"check_clean", "check", 0, "OK: inventory matches the live studio (menus=2, actions=3, docks=2, controls=2, dialogs=1)",
         [](const fs::path&) {}},
        {"check_changed_entry", "check", 1, "DRIFT changed action:actionNew",
         [](const fs::path& r) { editCommitted(r, [](PJ& inv) { inv.get("actions")->a[0].set("text", PJ::string("Neu")); }); }},
        {"check_removed_entry", "check", 1, "DRIFT added dock:dockB",
         [](const fs::path& r) { editCommitted(r, [](PJ& inv) { inv.get("docks")->a.pop_back(); }); }},
        {"check_stale_md", "check", 1, "DRIFT file docs/lab/engineering/rounds/round3/ux/inventory.md differs from the regenerated rendering",
         [](const fs::path& r) { writeLf(uxDir(r) / "inventory.md", "hand edited\n"); }},
        {"check_unreadable_json", "check", 1, "DRIFT cannot read docs/lab/engineering/rounds/round3/ux/inventory.json: Expecting value",
         [](const fs::path& r) { writeLf(uxDir(r) / "inventory.json", "not json\n"); }},
        {"check_missing_json", "check", 1, "DRIFT cannot read docs/lab/engineering/rounds/round3/ux/inventory.json: [Errno 2]",
         [](const fs::path& r) {
             std::error_code ec;
             fs::remove(uxDir(r) / "inventory.json", ec);
         }},
        {"check_unresolved_reference", "check", 1, "UNRESOLVED action:actionInvented (in baseline-review.md)",
         [](const fs::path& r) { writeLf(uxDir(r) / "baseline-review.md", "Uses `action:actionNew` and `action:actionInvented`.\n"); }},
        {"check_oracle_mismatch", "check", 1, "ORACLE actions differ: source-only ['actionGhost'], live-only []",
         [](const fs::path& r) {
             writeLf(r / "src/gui/mainwindow.cpp",
                     std::string(kConsistentSrc) + "void MainWindow::more() {\n    act(view, tr(\"Ghost\"), \"actionGhost\", {}, [] {});\n}\n");
         }},
        {"check_other_qt_minor", "check", 0, "NOTE: Qt 6.11.1 differs from the recorded Qt 6.10.2; shortcut texts and shortcut-derived gaps are not compared",
         [](const fs::path& r) {
             editCommitted(r, [](PJ& inv) {
                 inv.set("qt_version", PJ::string("6.10.2"));
                 inv.get("actions")->a[0].set("shortcut", PJ::string("Ctrl+Shift+N"));
             });
         }},
        {"check_path_leak", "check", 2, "ERROR path-like text in inventory at $.actions[0].status_tip",
         [](const fs::path& r) {
             PJ live = checkLive();
             live.get("actions")->a[0].set("status_tip", PJ::string("D:/tmp/x"));
             writeLf(r / "live/live0.json", dumps(live, 2));
         }},
        {"check_missing_main_window", "check", 2, "ERROR [Errno 2] No such file or directory",
         [](const fs::path& r) {
             std::error_code ec;
             fs::remove(r / "src/gui/mainwindow.cpp", ec);
         }},
        {"generate_merges_dialogs", "generate", 0, "generated: menus=2, actions=3, docks=2, controls=2, dialogs=2",
         [](const fs::path& r) {
             writeLf(uxDir(r) / "inventory.json", "{}\n");
             writeLf(uxDir(r) / "inventory.md", "old\n");
             PJ live = checkLive();
             PJ extra = J(R"({"name": "AboutDialog", "class": "mg::gui::AboutDialog", "title": "About", "entry": "action:actionSave", "controls": []})");
             live.get("dialogs")->push(extra);
             writeLf(r / "live/live1.json", dumps(live, 2));
         },
         3},
        {"screenshots_split_by_size", "screenshots", 0, "screenshots: 2 captured, 1 committed (<= 200 KB), 1 kept in evidence",
         [](const fs::path& r) { stageShots(r, false); }},
        {"screenshots_hash_mismatch", "screenshots", 2, "ERROR hash mismatch for a.png", [](const fs::path& r) { stageShots(r, true); }},
    };
    return p;
}

// Arguments of a drift plant run (beside --root): three live files as the driver passes them.
std::vector<std::string> driftArgs(const DriftPlant& p, const fs::path& root) {
    if (p.mode == "screenshots") return {"screenshots", "--stage", utf8(root / "stage/windows")};
    std::vector<std::string> args = {p.mode};
    const fs::path second = p.liveRuns > 1 ? root / "live/live1.json" : root / "live/live0.json";
    for (const auto& f : {root / "live/live0.json", second, root / "live/live0.json"}) {
        args.push_back("--live");
        args.push_back(utf8(f));
    }
    return args;
}

int writePlants(const fs::path& dir) {
    for (const auto& p : driftPlants()) {
        const fs::path dest = dir / p.name;
        std::error_code ec;
        fs::remove_all(dest, ec);
        seedDrift(dest);
        p.setup(dest);
        writeLf(dest / "args.txt", join(driftArgs(p, dest), "\n") + "\n");
        writeLf(dest / "expect.txt", std::to_string(p.exit) + "\n" + p.needle + "\n");
    }
    // Unit-level fixtures for build parity: the synthetic live enumerations of the former harness.
    const fs::path units = dir / "build";
    std::error_code ec;
    fs::remove_all(units, ec);
    writeLf(units / "src/gui/mainwindow.cpp", kSrc);
    PJ spoken = liveFixture();
    spoken.get("controls")->a[0].set("spoken_name", PJ::string("Run the selected strategy"));
    spoken.get("controls")->a[1].set("spoken_name", PJ::string("+"));
    spoken.get("controls")->push(J(R"({"owner": "dockA", "key": "saveBtn", "type": "QPushButton", "text": "Save button", "spoken_name": "Save button", "accessible_name": "", "has_object_name": true, "has_accessible_name": false, "enabled": true})"));
    spoken.get("controls")->push(J(R"({"owner": "dockA", "key": "blank", "type": "QPushButton", "text": "", "spoken_name": "", "accessible_name": "", "has_object_name": true, "has_accessible_name": false, "enabled": true})"));
    PJ mnem = liveFixture();
    mnem.get("menus")->a[1].set("mnemonic", PJ::string("F"));
    mnem.get("menus")->a[0].set("mnemonic", PJ::string("F"));
    mnem.get("actions")->a[1].set("mnemonic", PJ::string("N"));
    PJ shadow = liveFixture();
    shadow.get("menus")->a[0].set("mnemonic", PJ::string("F"));
    shadow.set("local_shortcuts", J(R"([{"owner": "dock:dockB", "kind": "QShortcut", "sequence": "Alt+F", "context": "widget"}])"));
    PJ url = liveFixture();
    url.get("actions")->a[0].set("status_tip", PJ::string("http://127.0.0.1:1234/v1 (a URL is not a file path)"));
    std::vector<std::pair<std::string, PJ>> lives = {{"base", liveFixture()}, {"spoken_names", spoken}, {"duplicate_mnemonics", mnem},
                                                     {"local_shortcut_shadow", shadow}, {"url_status_tip", url}};
    const std::string profile = std::string("C:") + "\\" + "Users\\someone\\x";
    int n = 0;
    for (const std::string leak : {profile, std::string("D:/tmp/x"), "/" + std::string("home/u/x"), std::string("\\\\server\\share")}) {
        PJ bad = liveFixture();
        bad.get("actions")->a[0].set("status_tip", PJ::string(leak));
        lives.emplace_back("leak" + std::to_string(n++), bad);
    }
    for (const auto& [name, live] : lives) writeLf(units / "live" / (name + ".json"), dumps(live, 2));
    std::cout << "ux-inventory: " << driftPlants().size() << " planted drift cases and " << lives.size()
              << " build fixtures written to " << utf8(dir) << "\n";
    return kExitOk;
}

bool hasId(const PJ& list, const std::string& id) {
    for (const auto& x : list.list())
        if ((x.isStr() && x.s == id) || (x.isObj() && x.str("id") == id)) return true;
    return false;
}

void selfTest(Cases& c, const Context&) {
    TempTree t("uxinv");
    writeLf(t.root() / "src/gui/mainwindow.cpp", kSrc);
    const PJ inv = build(liveFixture(), t.root());
    // test_ids_are_prefixed_and_unique
    {
        const auto idv = allIds(inv);
        bool ok = std::set<std::string>(idv.begin(), idv.end()).size() == idv.size();
        for (const char* want : {"menu:File", "action:actionNew", "dock:dockA", "control:dockA/runButton", "control:dockB/QToolButton#1",
                                 "dialog:CompositionWizard"})
            ok = ok && std::find(idv.begin(), idv.end(), want) != idv.end();
        c.expect("ids_are_prefixed_and_unique", ok);
    }
    // test_view_action_maps_to_dock_and_gap_lists_dock_without_menu
    c.expect("view_action_maps_to_dock", inv.get("actions")->a[2].str("shows_dock") == "dock:dockA" &&
                                             dumps(*inv.get("gaps")->get("docks_without_menu_action"), -1) == "[\"dock:dockB\"]");
    // test_gaps
    {
        const PJ& g = *inv.get("gaps");
        c.expect("gaps", hasId(*g.get("actions_without_shortcut"), "action:actionShowA") &&
                             hasId(*g.get("controls_without_accessible_name"), "control:dockB/QToolButton#1") &&
                             !hasId(*g.get("controls_without_accessible_name"), "control:dockA/runButton") &&
                             hasId(*g.get("controls_without_object_name"), "control:dockB/QToolButton#1") &&
                             dumps(*g.get("duplicate_shortcuts"), -1) ==
                                 R"([{"sequence": "Ctrl+N", "ids": ["action:actionNew", "action:actionSave"]}])");
    }
    // test_actionable_spoken_names (MG-529)
    {
        PJ d = liveFixture();
        d.get("controls")->a[0].set("spoken_name", PJ::string("Run the selected strategy"));
        d.get("controls")->a[1].set("spoken_name", PJ::string("+"));
        d.get("controls")->push(J(R"({"owner": "dockA", "key": "saveBtn", "type": "QPushButton", "text": "Save button", "spoken_name": "Save button", "accessible_name": "", "has_object_name": true, "has_accessible_name": false, "enabled": true})"));
        d.get("controls")->push(J(R"({"owner": "dockA", "key": "blank", "type": "QPushButton", "text": "", "spoken_name": "", "accessible_name": "", "has_object_name": true, "has_accessible_name": false, "enabled": true})"));
        const PJ b = build(d, t.root());
        std::vector<std::string> got;
        for (const auto& x : b.get("gaps")->get("controls_without_actionable_name")->a) got.push_back(x.s);
        std::sort(got.begin(), got.end());
        c.expect("actionable_spoken_names",
                 got == std::vector<std::string>{"control:dockA/blank", "control:dockA/saveBtn", "control:dockB/QToolButton#1"} &&
                     renderMd(b).find("controls without an actionable spoken name") != std::string::npos);
    }
    // test_duplicate_mnemonics
    {
        PJ d = liveFixture();
        d.get("menus")->a[1].set("mnemonic", PJ::string("F"));
        d.get("menus")->a[0].set("mnemonic", PJ::string("F"));
        d.get("actions")->a[1].set("mnemonic", PJ::string("N"));
        const std::string g = dumps(*build(d, t.root()).get("gaps")->get("duplicate_mnemonics"), -1);
        c.expect("duplicate_mnemonics",
                 g.find(R"({"scope": "menubar", "mnemonic": "F", "ids": ["menu:File", "menu:View"]})") != std::string::npos &&
                     g.find(R"({"scope": "menu:File", "mnemonic": "N", "ids": ["action:actionNew", "action:actionSave"]})") != std::string::npos &&
                     inv.get("gaps")->get("duplicate_mnemonics")->a.empty(),
                 g);
    }
    // test_local_shortcut_shadowing_menu_mnemonic
    {
        PJ d = liveFixture();
        d.get("menus")->a[0].set("mnemonic", PJ::string("F"));
        d.set("local_shortcuts", J(R"([{"owner": "dock:dockB", "kind": "QShortcut", "sequence": "Alt+F", "context": "widget"}])"));
        const PJ b = build(d, t.root());
        const auto idv = allIds(b);
        c.expect("local_shortcut_shadowing_menu_mnemonic",
                 dumps(*b.get("gaps")->get("local_shortcuts_shadowing_menu_mnemonics"), -1) ==
                         R"([{"sequence": "Alt+F", "id": "shortcut:dock:dockB/Alt+F", "menu": "menu:File"}])" &&
                     std::find(idv.begin(), idv.end(), "shortcut:dock:dockB/Alt+F") != idv.end());
    }
    // test_source_scan_dialogs_with_entry
    {
        std::map<std::string, const PJ*> d;
        for (const auto& x : inv.get("dialogs")->a) d[x.str("id")] = &x;
        const auto* open = d["dialog:QFileDialog:Open project"];
        const auto* exp = d["dialog:QFileDialog:Export evaluation"];
        const auto* wiz = d["dialog:CompositionWizard"];
        c.expect("source_scan_dialogs_with_entry",
                 open && exp && wiz && dumps(*open->get("entries"), -1) == "[\"action:actionOpen\"]" && open->str("kind") == "source-scan" &&
                     dumps(*open->get("files"), -1) == "[\"src/gui/mainwindow.cpp\"]" && dumps(*exp->get("entries"), -1) == "[\"dock:dockB\"]" &&
                     wiz->str("kind") == "live" && dumps(*wiz->get("entries"), -1) == "[\"action:actionNew\"]" &&
                     dumps(*inv.get("gaps")->get("modal_dialog_sites"), -1) ==
                         R"(["dialog:QFileDialog:Export evaluation", "dialog:QFileDialog:Open project"])");
    }
    // test_counts
    c.expect("counts", dumps(*inv.get("counts"), -1) == R"({"menus": 2, "actions": 3, "docks": 2, "controls": 2, "dialogs": 3})");
    // test_deterministic_render
    c.expect("deterministic_render", dumps(inv, 2) == dumps(build(liveFixture(), t.root()), 2) &&
                                         renderMd(inv) == renderMd(build(liveFixture(), t.root())) &&
                                         renderMd(inv).find("| `action:actionNew` |") != std::string::npos);
    // test_drift_names_changed_entry
    {
        PJ other = inv;
        other.get("actions")->a[0].set("text", PJ::string("Neu"));
        const auto d1 = diffInventories(inv, other);
        PJ fewer = inv;
        fewer.get("docks")->a.pop_back();
        const auto d2 = diffInventories(inv, fewer);
        c.expect("drift_names_changed_entry",
                 std::any_of(d1.begin(), d1.end(), [](const std::string& x) { return x.find("action:actionNew") != std::string::npos; }) &&
                     std::any_of(d2.begin(), d2.end(), [](const std::string& x) { return x.find("dock:dockB") != std::string::npos; }) &&
                     diffInventories(inv, inv).empty());
    }
    // test_reference_check
    {
        const std::string good = "Uses `action:actionNew` and `dock:dockA` and `control:dockA/runButton`; code `x` ignored.";
        c.expect("reference_check", checkRefs(inv, good).empty() &&
                                        checkRefs(inv, good + " Also `action:actionInvented` and `dock:nope`.") ==
                                            std::vector<std::string>{"action:actionInvented", "dock:nope"});
    }
    // test_path_leak_guard
    {
        std::vector<std::string> found;
        findPathLeaks(inv, "$", found);
        bool ok = found.empty();
        PJ fine = liveFixture();
        fine.get("actions")->a[0].set("status_tip", PJ::string("http://127.0.0.1:1234/v1 (a URL is not a file path)"));
        findPathLeaks(build(fine, t.root()), "$", found);
        ok = ok && found.empty();
        const std::string profile = std::string("C:") + "\\" + "Users\\someone\\x";
        for (const std::string leak : {profile, std::string("D:/tmp/x"), "/" + std::string("home/u/x"), std::string("\\\\server\\share")}) {
            PJ bad = liveFixture();
            bad.get("actions")->a[0].set("status_tip", PJ::string(leak));
            std::vector<std::string> f2;
            findPathLeaks(build(bad, t.root()), "$", f2);
            ok = ok && !f2.empty();
        }
        c.expect("path_leak_guard", ok);
    }
    // test_source_oracle_counts
    c.expect("source_oracle_counts", sourceCounts(t.root()).actions == std::vector<std::string>{"actionOpen"});
    // drift-check plants (whole command runs on planted roots)
    for (const auto& p : driftPlants()) {
        TempTree r("uxdrift");
        seedDrift(r.root());
        p.setup(r.root());
        Context planted;
        planted.root = r.root();
        planted.args = driftArgs(p, r.root());
        const auto o = runCaptured(&run, planted);
        bool ok = o.exit == p.exit && o.contains(p.needle);
        if (ok && p.name == "generate_merges_dialogs") {
            const auto text = readUniversal(uxDir(r.root()) / "inventory.json");
            ok = text && text->find("\"id\": \"dialog:AboutDialog\"") != std::string::npos;
        }
        if (ok && p.name == "screenshots_split_by_size") {
            std::error_code ec;
            ok = fs::exists(uxDir(r.root()) / "screenshots/a.png", ec) && !fs::exists(uxDir(r.root()) / "screenshots/stale.png", ec) &&
                 fs::exists(r.root() / pathFromUtf8(kEvidenceShots) / "big.png", ec);
        }
        if (ok && p.name == "screenshots_hash_mismatch") {
            std::error_code ec;
            ok = fs::exists(uxDir(r.root()) / "screenshots/stale.png", ec);  // nothing replaced
        }
        c.expect(p.name, ok, "exit " + std::to_string(o.exit) + ", expected " + std::to_string(p.exit) + " with: " + p.needle);
    }
    c.expect("sha256", sha256Hex("abc") == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
}

}  // namespace

MG_REPO_CHECK(ux_inventory, "ux-inventory", "MG-302 baseline UX inventory: build, render and drift check", run, selfTest);

}  // namespace mg::repo_check::ux
