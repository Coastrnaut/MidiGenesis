// ux-wireframes (CTest ux.wireframes, ux.wireframes_negative): MG-311 render and check of the Studio 2.0 conceptual
// wireframes, ported from scripts/ux_wireframes.py with the same layout rules, byte-exact SVG output, checks and
// messages (MG-845, R6-269); the negative harness tests/scripts/test_ux_wireframes.py is folded into --self-test.
//   mg_repo_check ux-wireframes render [--root DIR]   screens.json -> 14 SVGs + generated section of wireframes.md
//   mg_repo_check ux-wireframes check  [--root DIR]   exit 0 ok, 1 defects, 2 unreadable input
// The layout specifications in docs/lab/engineering/rounds/round3/ux/wireframes/screens.json are written by hand; this
// check only draws them with the documented responsive rules. Output is deterministic; check re-renders in memory and
// fails on any drift. Neutral greys only, text >= 12 px.
#include <algorithm>
#include <functional>
#include <iostream>
#include <map>
#include <regex>
#include <set>
#include <tuple>

#include "helpers/py_json.h"
#include "helpers/xml_lite.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

using py::ErrorKind;
using py::Value;
using ll = long long;

const std::vector<std::pair<ll, ll>> kSizes = {{1280, 720}, {1920, 1080}};
const std::vector<std::string> kScreens = {"compose", "edit", "arrange", "analyze", "history", "first-run", "recovery"};
const std::set<std::string> kWorkspaces = {"compose", "edit", "arrange", "analyze", "history"};
const std::string kLabel = "Conceptual wireframe \xE2\x80\x94 not built UI";
const std::vector<std::string> kHeaderFull = {"song", "revision", "save", "state", "tasks", "transport", "tempo"};
const std::vector<std::string> kHeaderReduced = {"song", "save", "transport"};
constexpr int kMinCallouts = 5;
constexpr int kMinFont = 12;
const std::map<std::string, std::vector<std::string>> kKeywords = {
    {"recovery", {"nothing is sent", "new revision", "retry", "discard"}}, {"first-run", {"offline", "consent"}}};
const std::string kSvgNs = "http://www.w3.org/2000/svg";
const std::string kBegin = "<!-- wireframes:begin -->", kEnd = "<!-- wireframes:end -->";
const std::string kBg = "#FFFFFF", kRegion = "#EFEFEF", kElem = "#FFFFFF", kStroke = "#6B6B6B", kText = "#1F1F1F",
                  kText2 = "#4D4D4D", kMark = "#1F1F1F";
constexpr ll kHeaderH = 56, kTabsH = 36, kStatusH = 28;
const std::string kDot = "\xC2\xB7";     // middle dot
const std::string kArrow = "\xE2\x86\x92";  // rightwards arrow
constexpr const char* kUxRel = "docs/lab/engineering/rounds/round3/ux";

ll floorDiv(ll a, ll b) {
    ll q = a / b;
    if ((a % b != 0) && ((a < 0) != (b < 0))) --q;
    return q;
}
ll floorMod(ll a, ll b) { return a - floorDiv(a, b) * b; }
std::string S(ll v) { return std::to_string(v); }

std::string esc(const std::string& s) {
    std::string o;
    for (char c : s) {
        if (c == '&') o += "&amp;";
        else if (c == '<') o += "&lt;";
        else if (c == '>') o += "&gt;";
        else if (c == '"') o += "&quot;";
        else o += c;
    }
    return o;
}
// The str argument the script passes to esc(): a str or AttributeError (modelled as TypeError).
const std::string& txt(const Value& v) { return v.str(); }

struct Canvas {
    std::vector<std::string> parts;
    void rect(ll x, ll y, ll w, ll h, const std::string& fill = kElem, const std::string& stroke = kStroke, bool dash = false,
              ll rx = 2, const std::string& extra = "", ll sw = 1) {
        const std::string d = dash ? " stroke-dasharray=\"6 4\"" : "";
        parts.push_back("<rect x=\"" + S(x) + "\" y=\"" + S(y) + "\" width=\"" + S(w) + "\" height=\"" + S(h) + "\" rx=\"" +
                        S(rx) + "\" fill=\"" + fill + "\" stroke=\"" + stroke + "\" stroke-width=\"" + S(sw) + "\"" + d + extra +
                        "/>");
    }
    void text(ll x, ll y, const std::string& s, ll size = 12, const std::string& weight = "normal",
              const std::string& fill = kText, const std::string& anchor = "start", const std::string& extra = "") {
        parts.push_back("<text x=\"" + S(x) + "\" y=\"" + S(y) + "\" font-family=\"Segoe UI, sans-serif\" font-size=\"" + S(size) +
                        "\" font-weight=\"" + weight + "\" fill=\"" + fill + "\" text-anchor=\"" + anchor + "\"" + extra + ">" +
                        esc(s) + "</text>");
    }
    void raw(const std::string& s) { parts.push_back(s); }
};

std::vector<std::string> wrap(const std::string& s, ll widthPx, ll size = 12) {
    const ll cap = std::max<ll>(10, static_cast<ll>(static_cast<double>(widthPx) / (static_cast<double>(size) * 0.56)));
    std::vector<std::string> lines;
    std::string cur;
    for (const auto& w : py::split(s)) {
        if (!cur.empty() && static_cast<ll>(py::cpLen(cur) + 1 + py::cpLen(w)) > cap) {
            lines.push_back(cur);
            cur = w;
        } else {
            cur = py::strip(cur + " " + w);
        }
    }
    if (!cur.empty()) lines.push_back(cur);
    return lines;
}

using Box = std::tuple<ll, ll, ll, ll>;
using Boxes = std::map<std::string, Box>;

std::string keyOf(const Value& v) { return py::repr(v); }  // dict key of boxes (ids are normally str)

void header(Canvas& cv, ll W, const Value& scr, Boxes& boxes) {
    cv.rect(0, 0, W, kHeaderH, kRegion, kStroke, false, 0);
    const bool full = py::eq(scr.get("header", Value::string("full")), Value::string("full"));
    const auto& items = full ? kHeaderFull : kHeaderReduced;
    const Value h = scr.get("headerText", Value::object());
    std::map<std::string, std::string> texts = {
        {"song", txt(h.get("song", Value::string("Untitled song " + kDot + " Version: Unnamed version")))},
        {"revision", txt(h.get("revision", Value::string("Revision 42 " + kDot + " 10:14")))},
        {"save", txt(h.get("save", Value::string("Saved")))},
        {"state", txt(h.get("state", Value::string("Accepted")))},
        {"tasks", txt(h.get("tasks", Value::string("Tasks: 0 queued " + kDot + " 0 running")))},
        {"transport", "Play  Stop  Loop  17:1"},
        {"tempo", txt(h.get("tempo", Value::string("96 BPM " + kDot + " A minor " + kDot + " 4/4")))},
    };
    const std::map<std::string, double> widths = {{"song", 0.24},  {"revision", 0.11},  {"save", 0.09}, {"state", 0.09},
                                                  {"tasks", 0.17}, {"transport", 0.14}, {"tempo", 0.16}};
    double sum = 0;
    for (const auto& i : items) sum += widths.at(i);
    const double scale = 1.0 / sum;
    ll x = 8;
    for (const auto& it : items) {
        const ll w = static_cast<ll>(static_cast<double>(W - 16) * widths.at(it) * scale) - 8;
        cv.raw("<g class=\"header-item\" data-item=\"" + it + "\">");
        cv.rect(x, 10, w, 36);
        if (it == "save") {
            cv.raw("<path d=\"M" + S(x + 10) + " " + S(28) + " l5 6 l10 -12\" fill=\"none\" stroke=\"" + kMark +
                   "\" stroke-width=\"2\"/>");
            cv.text(x + 32, 33, texts[it], 12, "600");
        } else if (it == "state") {
            const bool dashed = py::startsWith(py::lowerAscii(texts[it]), "draft");
            cv.rect(x + 10, 21, 12, 12, dashed ? kElem : kMark, kMark, dashed, 0);
            cv.text(x + 30, 33, texts[it], 12, "600");
        } else {
            cv.text(x + 10, 33, texts[it]);
        }
        cv.raw("</g>");
        boxes[py::reprString("hdr-" + it)] = {x, 10, w, 36};
        x += w + 8;
    }
    if (full) {
        const ll y = kHeaderH;
        cv.rect(0, y, W, kTabsH, kBg, kStroke, false, 0);
        ll tx = 8;
        const std::vector<std::string> names = {"Compose", "Edit", "Arrange", "Analyze", "History"};
        for (std::size_t i = 0; i < names.size(); ++i) {
            const Value ws = scr.get("workspace");
            const bool active = ws.isStr() && ws.str() == names[i];
            cv.rect(tx, y + 4, 120, 28, active ? kRegion : kElem);
            cv.text(tx + 60, y + 23, names[i] + " Ctrl+" + S(static_cast<ll>(i) + 1), 12, active ? "600" : "normal", kText, "middle");
            tx += 128;
        }
        boxes[py::reprString("hdr-tabs")] = {8, y + 4, tx - 16, 28};
        cv.rect(W - 420, y + 4, 200, 28);
        cv.text(W - 410, y + 23, "Search commands (Ctrl+K)", 12, "normal", kText2);
        boxes[py::reprString("hdr-search")] = {W - 420, y + 4, 200, 28};
        cv.rect(W - 212, y + 4, 204, 28);
        const std::string lvl = py::str(scr.get("level", Value::string("AI-first")));
        cv.text(W - 202, y + 23, "Level: " + lvl + " (Ctrl+Shift+L)");
        boxes[py::reprString("hdr-level")] = {W - 212, y + 4, 204, 28};
    }
}

void drawElement(Canvas& cv, const Value& el, ll x, ll y, ll w, ll h) {
    const std::string k = el["kind"].str();
    const std::string label = txt(el.get("label", Value::string("")));
    if (k == "button") {
        cv.rect(x, y, w, h, kElem, kStroke, false, 4);
        cv.text(x + floorDiv(w, 2), y + floorDiv(h, 2) + 5, label, 12, "600", kText, "middle");
    } else if (k == "text") {
        const auto lines = wrap(label, w);
        for (std::size_t i = 0; i < lines.size(); ++i) cv.text(x, y + 16 + 18 * static_cast<ll>(i), lines[i]);
    } else if (k == "tabs") {
        std::vector<std::string> parts;
        std::size_t start = 0;
        for (;;) {
            const auto bar = label.find('|', start);
            parts.push_back(label.substr(start, bar == std::string::npos ? std::string::npos : bar - start));
            if (bar == std::string::npos) break;
            start = bar + 1;
        }
        const ll n = static_cast<ll>(parts.size());
        const ll tw = std::max<ll>(60, floorDiv(w - 4 * (n - 1), std::max<ll>(1, n)));
        for (ll i = 0; i < n; ++i) {
            cv.rect(x + i * (tw + 4), y, tw, h, i == 0 ? kRegion : kElem);
            cv.text(x + i * (tw + 4) + 8, y + floorDiv(h, 2) + 5, py::strip(parts[static_cast<std::size_t>(i)]));
        }
    } else if (k == "banner") {
        cv.raw("<g class=\"banner\" data-id=\"" + py::str(el["id"]) + "\">");
        cv.rect(x, y, w, h, kElem, kMark, false, 2, "", 3);
        cv.raw("<path d=\"M" + S(x + 14) + " " + S(y + 30) + " l10 -18 l10 18 z\" fill=\"none\" stroke=\"" + kMark +
               "\" stroke-width=\"2\"/>");
        std::vector<std::string> parts;
        std::size_t start = 0;
        for (;;) {
            const auto bar = label.find('|', start);
            parts.push_back(label.substr(start, bar == std::string::npos ? std::string::npos : bar - start));
            if (bar == std::string::npos) break;
            start = bar + 1;
        }
        for (std::size_t i = 0; i < parts.size(); ++i)
            cv.text(x + 44, y + 22 + 18 * static_cast<ll>(i), py::strip(parts[i]), 12, i == 0 ? "600" : "normal");
        cv.raw("</g>");
    } else {
        cv.rect(x, y, w, h, kElem, kStroke, el.get("dashed", Value::boolean(false)).truthy());
        cv.text(x + 10, y + 20, label, 12, "600");
        if (k == "list") {
            const Value items = el.get("items", Value::array());
            const auto& iv = items.items();
            for (std::size_t i = 0; i < iv.size(); ++i) {
                const ll li = static_cast<ll>(i);
                if (y + 44 + 22 * li > y + h - 8) break;
                cv.rect(x + 10, y + 30 + 22 * li, w - 20, 18, kRegion, kRegion);
                cv.text(x + 16, y + 44 + 22 * li, txt(iv[i]));
            }
        } else if (k == "roll") {
            const ll rows = std::max<ll>(4, floorDiv(h - 40, 16));
            for (ll r = 0; r < rows; ++r)
                cv.raw("<line x1=\"" + S(x + 40) + "\" y1=\"" + S(y + 32 + 16 * r) + "\" x2=\"" + S(x + w - 8) + "\" y2=\"" +
                       S(y + 32 + 16 * r) + "\" stroke=\"" + kRegion + "\"/>");
            cv.rect(x + 8, y + 32, 28, rows * 16 - 8, kRegion, kStroke);
            const ll seed = py::ordSum(el["id"].str());
            const ll count = std::min<ll>(18, floorDiv(w - 60, 50));
            for (ll i = 0; i < count; ++i) {
                const ll nx = x + 48 + i * 50 + floorMod(seed * (i + 3), 17);
                const ll ny = y + 36 + floorMod(seed + i * 7, std::max<ll>(1, rows - 1)) * 16;
                const bool ghost = i % 3 == 2;
                cv.rect(nx, ny, 40, 10, ghost ? kElem : kStroke, kStroke, ghost, 1);
            }
        } else if (k == "timeline") {
            Value def = Value::array();
            for (const char* s : {"Intro", "Verse", "Chorus", "Verse", "Chorus", "Outro"}) def.push(Value::string(s));
            const Value secs = el.get("items", def);
            const auto& sv = secs.items();
            const ll sw = floorDiv(w - 20, std::max<ll>(1, static_cast<ll>(sv.size())));
            for (std::size_t i = 0; i < sv.size(); ++i) {
                const ll li = static_cast<ll>(i);
                cv.rect(x + 10 + li * sw, y + 30, sw - 6, std::max<ll>(24, h - 44), kRegion);
                cv.text(x + 16 + li * sw, y + 48, txt(sv[i]));
            }
        }
        const Value lines = el.get("lines", Value::array());
        const auto& lv = lines.items();
        for (std::size_t i = 0; i < lv.size(); ++i) cv.text(x + 10, y + 40 + 18 * static_cast<ll>(i), txt(lv[i]), 12, "normal", kText2);
    }
}

ll fixedHeight(const std::string& kind, bool* isFixed) {
    *isFixed = true;
    if (kind == "button" || kind == "tabs") return 32;
    if (kind == "text") return 40;
    if (kind == "banner") return 76;
    *isFixed = false;
    return 0;
}

// Stack elements vertically; buttons/tabs/text take fixed heights, panels share the rest.
void layoutRegion(Canvas& cv, const std::vector<Value>& elems, ll x, ll y, ll w, ll h, Boxes& boxes,
                  const std::vector<Value>& asTabs = {}) {
    if (!asTabs.empty()) {
        const ll tw = std::max<ll>(70, floorDiv(w - 8, static_cast<ll>(asTabs.size())));
        for (std::size_t i = 0; i < asTabs.size(); ++i) {
            const Value& el = asTabs[i];
            const ll li = static_cast<ll>(i);
            cv.rect(x + 4 + li * tw, y + 4, tw - 4, 28, i == 0 ? kRegion : kElem);
            const Value tab = el.get("tab", el.get("label", Value::string("")));
            cv.text(x + 12 + li * tw, y + 23, py::cpPrefix(txt(tab), static_cast<std::size_t>(std::max<ll>(4, floorDiv(tw, 8)))));
            boxes[keyOf(el["id"])] = {x + 4 + li * tw, y + 4, tw - 4, 28};
        }
        y += 36;
        h -= 36;
    }
    ll used = 0, nflex = 0;
    for (const auto& e : elems) {
        bool f = false;
        const ll fh = fixedHeight(e["kind"].str(), &f);
        if (f) used += fh;
        else ++nflex;
    }
    used += 8 * (static_cast<ll>(elems.size()) + 1);
    const ll each = std::max<ll>(40, floorDiv(h - used, std::max<ll>(1, nflex)));
    ll cy = y + 8;
    for (const auto& el : elems) {
        bool f = false;
        ll eh = fixedHeight(el["kind"].str(), &f);
        if (!f) eh = each;
        drawElement(cv, el, x + 8, cy, w - 16, eh);
        boxes[keyOf(el["id"])] = {x + 8, cy, w - 16, eh};
        cy += eh + 8;
    }
}

const std::vector<Value>& regionList(const Value& reg, const char* name, const std::vector<Value>& empty) {
    const Value* r = reg.find(name);
    return r ? r->items() : empty;
}

// Responsive rule (FR-006): below 1600 px, bottom panels and collapsible right panels become tabs.
std::vector<Value> collapsedIds(const Value& scr, ll W) {
    std::vector<Value> out;
    if (W >= 1600) return out;
    const Value reg = scr.get("regions", Value::object());
    const std::vector<Value> empty;
    for (const auto& e : regionList(reg, "bottom", empty)) out.push_back(e["id"]);
    for (const auto& e : regionList(reg, "right", empty))
        if (e.get("collapse").truthy()) out.push_back(e["id"]);
    return out;
}

std::string renderSvg(const Value& scr, ll W, ll H) {
    Canvas cv;
    Boxes boxes;
    const bool small = W < 1600;
    cv.rect(0, 0, W, H, kBg, kBg, false, 0);
    header(cv, W, scr, boxes);
    const bool full = py::eq(scr.get("header", Value::string("full")), Value::string("full"));
    const ll top = kHeaderH + (full ? kTabsH : 0);
    const ll bottomY = H - kStatusH;
    const Value reg = scr.get("regions", Value::object());
    const std::vector<Value> empty;
    const auto truthyRegion = [&](const char* n) { return reg.get(n).truthy(); };
    const ll leftW = truthyRegion("left") ? (small ? 200 : 240) : 0;
    const ll rightW = truthyRegion("right") ? (small ? 320 : 400) : 0;
    const Value bottomV = reg.get("bottom", Value::array());
    const auto& bottom = bottomV.items();
    const ll bottomH = !bottom.empty() ? (small ? 36 : 220) : 0;
    const ll midH = bottomY - top - bottomH;
    if (leftW) {
        cv.rect(0, top, leftW, midH, kRegion, kStroke, false, 0);
        layoutRegion(cv, reg["left"].items(), 0, top, leftW, midH, boxes);
    }
    if (rightW) {
        cv.rect(W - rightW, top, rightW, midH, kRegion, kStroke, false, 0);
        const auto& right = reg["right"].items();
        std::vector<Value> tabs, shown;
        for (const auto& e : right) {
            const bool col = e.get("collapse").truthy();
            if (small && col) tabs.push_back(e);
            if (!(small && col)) shown.push_back(e);
        }
        layoutRegion(cv, shown, W - rightW, top, rightW, midH, boxes, tabs);
    }
    const ll cx = leftW, cwid = W - leftW - rightW;
    layoutRegion(cv, regionList(reg, "centre", empty), cx, top, cwid, midH, boxes);
    if (bottomH) {
        cv.rect(0, top + midH, W, bottomH, kRegion, kStroke, false, 0);
        if (small) {
            layoutRegion(cv, {}, 0, top + midH, W, bottomH, boxes, bottom);
        } else {
            const ll bw = floorDiv(W - 8, static_cast<ll>(bottom.size()));
            for (std::size_t i = 0; i < bottom.size(); ++i)
                layoutRegion(cv, {bottom[i]}, static_cast<ll>(i) * bw, top + midH, bw, bottomH, boxes);
        }
    }
    cv.rect(0, bottomY, W, kStatusH, kRegion, kStroke, false, 0);
    cv.text(10, bottomY + 19, kLabel + " " + kDot + " " + py::str(scr["title"]) + " " + kDot + " " + S(W) + "x" + S(H) + " " + kDot +
                                  " MG-311",
            12, "600", kText, "start", " id=\"conceptual-label\"");
    const auto& callouts = scr["callouts"].items();
    const auto boxOf = [&](const Value& target) -> Box {
        const auto it = boxes.find(keyOf(target));
        if (it == boxes.end()) py::raise(ErrorKind::Key, keyOf(target));
        return it->second;
    };
    for (const auto& c : callouts) {
        const auto [bx, by, bw, bh] = boxOf(c["target"]);
        (void)bh;
        const ll cx0 = std::min(bx + bw - 14, bx + 14), cy0 = by + 2;
        cv.raw("<g class=\"callout\" data-n=\"" + py::str(c["n"]) + "\" data-target=\"" + py::str(c["target"]) + "\">");
        cv.raw("<circle cx=\"" + S(cx0) + "\" cy=\"" + S(cy0) + "\" r=\"11\" fill=\"" + kMark + "\" stroke=\"" + kBg +
               "\" stroke-width=\"2\"/>");
        cv.text(cx0, cy0 + 4, py::str(c["n"]), 12, "700", kBg, "middle");
        cv.raw("</g>");
    }
    const ll lw = std::min<ll>(560, static_cast<ll>(static_cast<double>(W) * 0.42));
    std::vector<std::pair<const Value*, std::vector<std::string>>> lines;
    for (const auto& c : callouts) {
        const std::string body = py::str(c["n"]) + ". " + py::str(c["action"]) + " " + kArrow + " " + py::str(c["result"]) + " [" +
                                 py::str(c["capability"]) + "]";
        lines.emplace_back(&c, wrap(body, lw - 24));
    }
    ll lh = 16 + 24;
    for (const auto& l : lines) lh += 18 * static_cast<ll>(l.second.size());
    const auto cover = [&](ll x, ll y) {
        ll tot = 0;
        for (const auto& c : callouts) {
            const auto [bx, by, bw, bh] = boxOf(c["target"]);
            const ll ox = std::max<ll>(0, std::min(x + lw, bx + bw) - std::max(x, bx));
            const ll oy = std::max<ll>(0, std::min(y + lh, by + bh) - std::max(y, by));
            tot += ox * oy;
            if (x - 12 <= bx + 14 && bx + 14 <= x + lw + 12 && y - 12 <= by && by <= y + lh + 12) tot += 10000000;
        }
        return tot;
    };
    const std::vector<std::pair<ll, ll>> cands = {{W - lw - 8, bottomY - lh - 8}, {8, bottomY - lh - 8},
                                                  {W - lw - 8, top + 8},          {8, top + 8},
                                                  {floorDiv(W - lw, 2), bottomY - lh - 8}, {floorDiv(W - lw, 2), top + 8}};
    std::size_t best = 0;
    ll bestCover = cover(cands[0].first, cands[0].second);
    for (std::size_t i = 1; i < cands.size(); ++i) {
        const ll cvv = cover(cands[i].first, cands[i].second);
        if (cvv < bestCover) {
            bestCover = cvv;
            best = i;
        }
    }
    const ll lx = cands[best].first, ly = cands[best].second;
    cv.raw("<g id=\"annotations\">");
    cv.rect(lx, ly, lw, lh, kBg, kMark, false, 2, " fill-opacity=\"0.96\"");
    cv.text(lx + 12, ly + 20, "Annotations (interactions)", 12, "700");
    ll yy = ly + 40;
    for (const auto& [c, ls] : lines) {
        cv.raw("<text class=\"annotation\" data-n=\"" + py::str((*c)["n"]) + "\" data-target=\"" + py::str((*c)["target"]) +
               "\" data-capability=\"" + esc(txt((*c)["capability"])) + "\" x=\"" + S(lx + 12) + "\" y=\"" + S(yy) +
               "\" font-family=\"Segoe UI, sans-serif\" font-size=\"12\" fill=\"" + kText + "\">");
        for (std::size_t i = 0; i < ls.size(); ++i)
            cv.raw("<tspan x=\"" + S(lx + 12) + "\" dy=\"" + (i == 0 ? std::string("0") : std::string("18")) + "\">" + esc(ls[i]) +
                   "</tspan>");
        cv.raw("</text>");
        yy += 18 * static_cast<ll>(ls.size());
    }
    cv.raw("</g>");
    const std::string desc = py::str(scr["title"]) + " at " + S(W) + "x" + S(H) + ": " + py::str(scr.get("summary", Value::string("")));
    std::string collapsed;
    const auto ids = collapsedIds(scr, W);
    for (std::size_t i = 0; i < ids.size(); ++i) collapsed += (i ? "," : "") + ids[i].str();
    std::string out = "<svg xmlns=\"" + kSvgNs + "\" width=\"" + S(W) + "\" height=\"" + S(H) + "\" viewBox=\"0 0 " + S(W) + " " +
                      S(H) + "\" role=\"img\" data-collapsed=\"" + collapsed + "\">\n<title>" + esc(kLabel) + ": " +
                      esc(txt(scr["title"])) + " (" + S(W) + "x" + S(H) + ")</title>\n<desc>" + esc(desc) + "</desc>\n";
    for (std::size_t i = 0; i < cv.parts.size(); ++i) out += (i ? "\n" : "") + cv.parts[i];
    return out + "\n</svg>\n";
}

std::string docSection(const Value& spec) {
    std::vector<std::string> out = {kBegin, "", "| Screen | 1280x720 | 1920x1080 | Callouts |", "|---|---|---|---|"};
    const auto& screens = spec["screens"].items();
    for (const auto& s : screens) {
        const std::string id = py::str(s["id"]);
        out.push_back("| " + py::str(s["title"]) + " | [" + id + "-1280x720.svg](wireframes/" + id + "-1280x720.svg) | [" + id +
                      "-1920x1080.svg](wireframes/" + id + "-1920x1080.svg) | " + S(static_cast<ll>(s["callouts"].size())) + " |");
    }
    for (const auto& s : screens) {
        for (const auto& l : std::vector<std::string>{"", "### " + py::str(s["title"]), "", py::str(s.get("summary", Value::string(""))),
                                                      "", "| # | Action | Result | Capability |", "|---|---|---|---|"})
            out.push_back(l);
        for (const auto& c : s["callouts"].items())
            out.push_back("| " + py::str(c["n"]) + " | " + py::str(c["action"]) + " | " + py::str(c["result"]) + " | `" +
                          py::str(c["capability"]) + "` |");
    }
    out.push_back("");
    out.push_back(kEnd);
    std::string text;
    for (std::size_t i = 0; i < out.size(); ++i) text += (i ? "\n" : "") + out[i];
    return text;
}

struct Paths {
    fs::path spec, dir, doc, cmap;
};
Paths paths(const fs::path& root) {
    const fs::path ux = root / pathFromUtf8(kUxRel);
    return {ux / "wireframes" / "screens.json", ux / "wireframes", ux / "wireframes.md", ux / "capability-map.md"};
}

std::vector<std::pair<std::string, std::string>> rendered(const Value& spec) {
    std::vector<std::pair<std::string, std::string>> out;
    for (const auto& s : spec["screens"].items())
        for (const auto& [W, H] : kSizes) out.emplace_back(py::str(s["id"]) + "-" + S(W) + "x" + S(H) + ".svg", renderSvg(s, W, H));
    return out;
}

[[noreturn]] void osError(const fs::path& p) {
    throw std::runtime_error("[Errno 2] No such file or directory: " + py::reprString(utf8(p)));
}

Value loadSpec(const fs::path& p) {
    const auto text = py::readText(p);
    if (!text) osError(p);
    std::string err;
    auto v = py::loads(*text, &err);
    if (!v) py::raise(ErrorKind::Value, err);
    return *v;
}

int render(const fs::path& root) {
    const Paths ps = paths(root);
    const Value spec = loadSpec(ps.spec);
    for (const auto& [name, svg] : rendered(spec)) py::writeText(ps.dir / pathFromUtf8(name), svg);
    const auto docText = py::readText(ps.doc);
    if (!docText) osError(ps.doc);
    std::string text = *docText;
    const auto b = text.find(kBegin), e = text.find(kEnd);
    if (b != std::string::npos && e != std::string::npos) {
        text = text.substr(0, b) + docSection(spec) + text.substr(e + kEnd.size());
        py::writeText(ps.doc, text);
    }
    std::cout << "rendered " << spec["screens"].size() * kSizes.size() << " SVGs\n";
    return kExitOk;
}

// ux_capability_check.parse_map: objects of the capability rows with the full eight cells.
std::set<std::string> capabilityObjects(const std::string& text) {
    std::set<std::string> caps;
    for (const auto& line : splitLines(text)) {
        const std::string s = py::strip(line);
        if (py::startsWith(s, "| Object |")) continue;
        // ROW: ^\|\s*`([^`]+)`\s*\|
        const auto cps = py::codepoints(s);
        std::size_t i = 0;
        if (cps.empty() || cps[0] != U'|') continue;
        ++i;
        while (i < cps.size() && py::isSpace(cps[i])) ++i;
        if (i >= cps.size() || cps[i] != U'`') continue;
        ++i;
        std::string obj;
        while (i < cps.size() && cps[i] != U'`') py::appendUtf8(obj, cps[i++]);
        if (obj.empty() || i >= cps.size()) continue;
        ++i;
        while (i < cps.size() && py::isSpace(cps[i])) ++i;
        if (i >= cps.size() || cps[i] != U'|') continue;
        std::string inner = s;
        while (!inner.empty() && inner.front() == '|') inner.erase(0, 1);
        while (!inner.empty() && inner.back() == '|') inner.pop_back();
        const auto cells = static_cast<std::size_t>(std::count(inner.begin(), inner.end(), '|')) + 1;
        if (cells != 8) continue;
        caps.insert(obj);
    }
    return caps;
}

bool hasWord(const std::vector<std::string>& v, const std::string& s) { return std::find(v.begin(), v.end(), s) != v.end(); }

std::string reprValues(const std::vector<Value>& v) { return py::str(Value::array(v)); }

std::pair<std::vector<std::string>, ll> check(const fs::path& root) {
    const Paths ps = paths(root);
    const Value spec = loadSpec(ps.spec);
    const auto cmapText = py::readText(ps.cmap);
    if (!cmapText) osError(ps.cmap);
    const auto caps = capabilityObjects(*cmapText);
    std::vector<std::string> errs;
    ll nann = 0;
    const auto freshList = rendered(spec);
    std::map<std::string, std::string> fresh(freshList.begin(), freshList.end());
    std::vector<std::string> ids;
    std::map<std::string, const Value*> byId;
    for (const auto& s : spec["screens"].items()) {
        const Value& id = s["id"];
        if (id.isStr()) {
            ids.push_back(id.str());
            byId[id.str()] = &s;
        }
    }
    for (const auto& sid : kScreens)
        if (!hasWord(ids, sid)) errs.push_back("ERROR missing " + sid + ": no layout specification in screens.json");
    const std::string svg = "{" + kSvgNs + "}";
    for (const auto& sid : kScreens) {
        for (const auto& [W, H] : kSizes) {
            const std::string name = sid + "-" + S(W) + "x" + S(H) + ".svg";
            const fs::path p = ps.dir / pathFromUtf8(name);
            std::error_code ec;
            if (!fs::exists(p, ec)) {
                errs.push_back("ERROR missing " + name);
                continue;
            }
            const auto rawOpt = py::readText(p);
            if (!rawOpt) osError(p);
            const std::string& raw = *rawOpt;
            if (fresh.count(name) && raw != fresh[name])
                errs.push_back("ERROR stale " + name + ": differs from a fresh render of screens.json (run render; never hand-edit)");
            std::string perr;
            const auto rootEl = xml::parse(raw, &perr);
            if (!rootEl) {
                errs.push_back("ERROR size " + name + ": not well-formed XML (" + perr + ")");
                continue;
            }
            const std::string vb = "0 0 " + S(W) + " " + S(H);
            if (rootEl->getOr("width", "\x01") != S(W) || rootEl->getOr("height", "\x01") != S(H) || rootEl->getOr("viewBox", "\x01") != vb)
                errs.push_back("ERROR size " + name + ": width/height/viewBox must be " + S(W) + "x" + S(H) + " and '" + vb + "'");
            const xml::Node* title = nullptr;
            for (const auto& c : rootEl->children)
                if (!title && c.tag == svg + "title") title = &c;
            if (!title || title->text.find(kLabel) == std::string::npos)
                errs.push_back("ERROR label " + name + ": <title> must contain '" + kLabel + "'");
            std::vector<const xml::Node*> texts, gs;
            xml::iter(*rootEl, [&](const xml::Node& n) {
                if (n.tag == svg + "text") texts.push_back(&n);
                if (n.tag == svg + "g") gs.push_back(&n);
            });
            const xml::Node* vis = nullptr;
            for (const auto* t : texts)
                if (!vis && t->getOr("id", "\x01") == "conceptual-label") vis = t;
            if (!vis || xml::allText(*vis).find(kLabel) == std::string::npos)
                errs.push_back("ERROR label " + name + ": visible text#conceptual-label with '" + kLabel + "' missing");
            std::set<std::string> items;
            for (const auto* g : gs)
                if (g->getOr("class", "\x01") == "header-item")
                    if (const auto* it = g->get("data-item")) items.insert(*it);
            bool fullHeader = true;
            if (byId.count(sid)) fullHeader = py::eq(byId[sid]->get("header", Value::string("full")), Value::string("full"));
            for (const auto& it : fullHeader ? kHeaderFull : kHeaderReduced)
                if (!items.count(it)) errs.push_back("ERROR header " + name + ": header item '" + it + "' missing");
            std::vector<const xml::Node*> calls, anns;
            for (const auto* g : gs)
                if (g->getOr("class", "\x01") == "callout") calls.push_back(g);
            for (const auto* t : texts)
                if (t->getOr("class", "\x01") == "annotation") anns.push_back(t);
            const auto nOf = [](const xml::Node* n) -> ll {
                const auto* v = n->get("data-n");
                if (!v) py::raise(ErrorKind::Type, "int() argument must be a string, a bytes-like object or a real number, not 'NoneType'");
                const auto i = py::parseInt(*v);
                if (!i) py::raise(ErrorKind::Value, "invalid literal for int() with base 10: " + py::reprString(*v));
                return *i;
            };
            std::vector<ll> cn, an;
            for (const auto* g : calls) cn.push_back(nOf(g));
            for (const auto* t : anns) an.push_back(nOf(t));
            std::sort(cn.begin(), cn.end());
            std::sort(an.begin(), an.end());
            bool seq = true;
            for (std::size_t i = 0; i < cn.size(); ++i) seq = seq && cn[i] == static_cast<ll>(i) + 1;
            if (cn != an || !seq)
                errs.push_back("ERROR callout " + name + ": callouts " + py::reprIntList(cn) + " and annotations " + py::reprIntList(an) +
                               " must match and be 1..N");
            if (static_cast<ll>(cn.size()) < kMinCallouts)
                errs.push_back("ERROR callout " + name + ": " + S(static_cast<ll>(cn.size())) + " callouts, at least " + S(kMinCallouts) +
                               " required");
            nann += static_cast<ll>(anns.size());
            for (const auto* t : anns) {
                const std::string cap = t->getOr("data-capability", "");
                if (!(py::startsWith(cap, "new:") && py::cpLen(cap) > 4) && !caps.count(cap)) {
                    const auto* n = t->get("data-n");
                    errs.push_back("ERROR capability " + name + ": annotation " + (n ? *n : std::string("None")) + " references '" + cap +
                                   "' (not in capability map, not new:)");
                }
            }
            std::string textAll;
            for (std::size_t i = 0; i < anns.size(); ++i) textAll += (i ? " " : "") + xml::allText(*anns[i]);
            textAll = py::lowerAscii(textAll);
            const auto kw = kKeywords.find(sid);
            if (kw != kKeywords.end())
                for (const auto& k : kw->second)
                    if (textAll.find(k) == std::string::npos)
                        errs.push_back("ERROR keyword " + sid + " " + name + ": annotations must mention '" + k + "'");
            std::vector<Value> got;
            {
                const std::string dc = rootEl->getOr("data-collapsed", "");
                std::size_t start = 0;
                for (;;) {
                    const auto comma = dc.find(',', start);
                    const std::string part = dc.substr(start, comma == std::string::npos ? std::string::npos : comma - start);
                    if (!part.empty()) got.push_back(Value::string(part));
                    if (comma == std::string::npos) break;
                    start = comma + 1;
                }
            }
            const std::vector<Value> want = byId.count(sid) ? collapsedIds(*byId[sid], W) : std::vector<Value>{};
            if (!py::eq(Value::array(got), Value::array(want)))
                errs.push_back("ERROR layout " + name + ": collapsed panels " + reprValues(got) + " differ from the responsive rule " +
                               reprValues(want));
            if (sid == "recovery") {
                bool banner = false;
                for (const auto* g : gs) banner = banner || g->getOr("class", "\x01") == "banner";
                if (!banner)
                    errs.push_back("ERROR keyword recovery " + name + ": banner (what is safe, what is not saved, what to do) missing");
            }
            if (kWorkspaces.count(sid)) {
                std::set<std::string> targets;
                for (const auto* t : anns)
                    if (const auto* v = t->get("data-target")) targets.insert(*v);
                for (const char* tgt : {"hdr-save", "hdr-transport"})
                    if (!targets.count(tgt)) errs.push_back("ERROR keyword " + sid + " " + name + ": no annotation on " + tgt);
                if (textAll.find("ctrl+") == std::string::npos)
                    errs.push_back("ERROR keyword " + sid + " " + name + ": no keyboard route (Ctrl+...) annotated");
            }
            static const std::regex grey("#([0-9A-Fa-f]{2})([0-9A-Fa-f]{2})([0-9A-Fa-f]{2})");
            xml::iter(*rootEl, [&](const xml::Node& el) {
                if (const auto* fsz = el.get("font-size")) {
                    const auto f = py::parseFloat(*fsz);
                    if (!f) py::raise(ErrorKind::Value, "could not convert string to float: " + py::reprString(*fsz));
                    if (*f < kMinFont) errs.push_back("ERROR font " + name + ": font-size " + *fsz + " below " + S(kMinFont));
                }
                for (const char* attr : {"fill", "stroke"}) {
                    const auto* v = el.get(attr);
                    if (v && !v->empty() && (*v)[0] == '#') {
                        std::smatch m;
                        bool neutral = false;
                        if (std::regex_match(*v, m, grey)) {
                            const auto up = [](std::string s) {
                                for (auto& ch : s)
                                    if (ch >= 'a' && ch <= 'z') ch = static_cast<char>(ch - 'a' + 'A');
                                return s;
                            };
                            neutral = up(m[1]) == up(m[2]) && up(m[2]) == up(m[3]);
                        }
                        if (!neutral) errs.push_back("ERROR colour " + name + ": " + attr + " " + *v + " is not a neutral grey");
                    }
                }
            });
        }
    }
    std::vector<std::string> uniq;
    std::set<std::string> seen;
    for (const auto& e : errs)
        if (seen.insert(e).second) uniq.push_back(e);
    errs = uniq;
    const std::string text = py::readText(ps.doc).value_or("");
    const auto b = text.find(kBegin), e = text.find(kEnd);
    if (b == std::string::npos || e == std::string::npos) {
        errs.push_back("ERROR doc wireframes.md: generated section markers missing");
    } else {
        const std::size_t stop = e + kEnd.size();
        const std::string cur = stop > b ? text.substr(b, stop - b) : std::string();
        if (cur != docSection(spec)) {
            errs.push_back("ERROR doc wireframes.md: generated section is stale (run render)");
        } else {
            for (const auto& sid : kScreens)
                for (const auto& [W, H] : kSizes) {
                    const std::string n = sid + "-" + S(W) + "x" + S(H) + ".svg";
                    if (text.find(n) == std::string::npos) errs.push_back("ERROR doc wireframes.md: " + n + " not listed");
                }
        }
    }
    return {errs, nann};
}

int run(const Context& ctx) {
    const std::string op = ctx.args.empty() ? std::string() : ctx.args[0];
    if ((op != "check" && op != "render") || ctx.args.size() != 1) {
        std::cout << "usage: mg_repo_check ux-wireframes {render,check} [--root DIR]\n";
        return kExitError;
    }
    std::vector<std::string> errs;
    ll nann = 0;
    try {
        if (op == "render") return render(ctx.root);
        std::tie(errs, nann) = check(ctx.root);
    } catch (const py::Error& e) {
        if (e.kind == ErrorKind::Key || e.kind == ErrorKind::Value) {
            std::cout << "ERROR cannot read wireframe inputs: " << e.what() << "\n";
            return kExitError;
        }
        std::cerr << "Traceback (most recent call last): " << e.what() << "\n";
        return kExitDefects;
    } catch (const std::runtime_error& e) {
        std::cout << "ERROR cannot read wireframe inputs: " << e.what() << "\n";
        return kExitError;
    }
    for (const auto& e : errs) std::cout << e << "\n";
    std::cout << "wireframes: " << kScreens.size() * kSizes.size() << " SVGs, " << nann << " annotations, " << errs.size()
              << " defects\n";
    return errs.empty() ? kExitOk : kExitDefects;
}

// ---------------------------------------------------------------------------------------------- planted cases
// The 18 cases of tests/scripts/test_ux_wireframes.py on temporary copies of the UX folder.

Outcome runOp(const fs::path& root, const std::string& op) {
    Context c;
    c.root = root;
    c.args = {op};
    return runCaptured(&run, c);
}

void selfTest(Cases& c, const Context& ctx) {
    const fs::path src = ctx.root / pathFromUtf8(kUxRel);
    std::error_code ec;
    if (!fs::is_directory(src, ec)) {
        c.expect("ux-folder-present", false, "no " + std::string(kUxRel) + " below --root");
        return;
    }
    const auto wd = [](const TempTree& t) { return t.root() / pathFromUtf8(kUxRel) / "wireframes"; };
    // sub(): re.subn(pattern, repl, text, count=1) and the pattern must match once.
    const auto sub = [](const fs::path& p, const std::string& pattern, const std::string& repl) {
        const std::string text = py::readText(p).value_or("");
        const std::regex re(pattern);
        if (!std::regex_search(text, re)) throw std::runtime_error("pattern not found: " + pattern);
        py::writeText(p, std::regex_replace(text, re, repl, std::regex_constants::format_first_only));
    };
    // spec(): mutate screens.json, write json.dumps(indent=1) and re-render.
    const auto spec = [&](const TempTree& t, const std::function<void(Value&)>& fn) {
        const fs::path p = wd(t) / "screens.json";
        Value d = *py::loads(py::readText(p).value_or(""));
        fn(d);
        py::writeText(p, py::dumps(d, 1, true));
        runOp(t.root(), "render");
    };
    const auto screen = [](Value& d, const std::string& sid) -> Value& {
        for (auto& s : d["screens"].items())
            if (s["id"].isStr() && s["id"].str() == sid) return s;
        throw std::runtime_error("no screen " + sid);
    };
    const auto fails = [&](const char* name, const std::function<void(TempTree&)>& plant, const std::string& needle) {
        TempTree t("wireframes");
        py::copyTree(src, t.root() / pathFromUtf8(kUxRel));
        try {
            plant(t);
        } catch (const std::exception& e) {
            c.expect(name, false, std::string("planting failed: ") + e.what());
            return;
        }
        const auto o = runOp(t.root(), "check");
        c.expect(name, o.exit == 1 && o.contains(needle), "expected exit 1 and: " + needle);
    };
    {
        TempTree t("wireframes");
        py::copyTree(src, t.root() / pathFromUtf8(kUxRel));
        const auto o = runOp(t.root(), "check");
        c.expect("baseline_passes", o.exit == 0 && o.contains("wireframes: 14 SVGs"), "unmodified copy did not pass");
    }
    const auto svgOf = [&](const TempTree& t) { return wd(t) / "compose-1280x720.svg"; };
    fails("missing_file", [&](TempTree& t) { fs::remove(wd(t) / "history-1920x1080.svg"); }, "ERROR missing history-1920x1080.svg");
    fails("wrong_size", [&](TempTree& t) { sub(svgOf(t), "width=\"1280\"", "width=\"1200\""); }, "ERROR size compose-1280x720.svg");
    fails("viewbox_mismatch", [&](TempTree& t) { sub(svgOf(t), "viewBox=\"0 0 1280 720\"", "viewBox=\"0 0 1280 800\""); },
          "ERROR size compose-1280x720.svg");
    fails("missing_title_label", [&](TempTree& t) { sub(svgOf(t), "<title>Conceptual wireframe", "<title>Wireframe"); },
          "ERROR label compose-1280x720.svg");
    fails("missing_visible_label", [&](TempTree& t) { sub(svgOf(t), "id=\"conceptual-label\"", "id=\"other-label\""); },
          "ERROR label compose-1280x720.svg");
    fails("missing_header_item", [&](TempTree& t) { sub(svgOf(t), "data-item=\"save\"", "data-item=\"unknown\""); },
          "ERROR header compose-1280x720.svg");
    fails("unmatched_callout",
          [&](TempTree& t) { sub(svgOf(t), "<text class=\"annotation\" data-n=\"1\"", "<text class=\"annotation\" data-n=\"99\""); },
          "ERROR callout compose-1280x720.svg");
    fails("unknown_capability",
          [&](TempTree& t) {
              spec(t, [&](Value& d) { screen(d, "edit")["callouts"].at(0).set("capability", Value::string("actionDoesNotExist")); });
          },
          "ERROR capability");
    fails("too_few_callouts",
          [&](TempTree& t) {
              spec(t, [&](Value& d) {
                  Value& s = screen(d, "analyze");
                  auto items = s["callouts"].items();
                  items.resize(std::min<std::size_t>(3, items.size()));
                  s.set("callouts", Value::array(items));
              });
          },
          "ERROR callout analyze-1280x720.svg");
    fails("font_too_small", [&](TempTree& t) { sub(svgOf(t), "font-size=\"12\"", "font-size=\"9\""); }, "ERROR font compose-1280x720.svg");
    fails("coloured_fill", [&](TempTree& t) { sub(svgOf(t), "fill=\"#FFFFFF\"", "fill=\"#FF0000\""); },
          "ERROR colour compose-1280x720.svg");
    fails("stale_render", [&](TempTree& t) { sub(svgOf(t), "</svg>", "<!-- hand edit --></svg>"); }, "ERROR stale compose-1280x720.svg");
    fails("recovery_keyword_missing",
          [&](TempTree& t) {
              spec(t, [&](Value& d) {
                  const std::regex re("nothing is sent", std::regex::icase);
                  for (auto& cl : screen(d, "recovery")["callouts"].items())
                      for (const char* k : {"action", "result"}) cl.set(k, Value::string(std::regex_replace(cl[k].str(), re, "it waits")));
              });
          },
          "ERROR keyword recovery");
    fails("keyboard_route_missing",
          [&](TempTree& t) {
              spec(t, [&](Value& d) {
                  for (auto& cl : screen(d, "arrange")["callouts"].items())
                      for (const char* k : {"action", "result"})
                          cl.set(k, Value::string(py::replaceAll(cl[k].str(), "Ctrl+", "Control ")));
              });
          },
          "ERROR keyword arrange");
    fails("responsive_rule_violated",
          [&](TempTree& t) {
              spec(t, [&](Value& d) {
                  for (auto& e : screen(d, "compose")["regions"]["right"].items()) e.erase("collapse");
              });
              sub(svgOf(t), "data-collapsed=\"[^\"]*\"", "data-collapsed=\"alternatives,session,mgl,generators\"");
          },
          "ERROR layout compose-1280x720.svg");
    fails("recovery_banner_missing", [&](TempTree& t) { sub(wd(t) / "recovery-1920x1080.svg", "<g class=\"banner\"", "<g class=\"box\""); },
          "ERROR keyword recovery recovery-1920x1080.svg");
    fails("doc_not_listing_screen",
          [&](TempTree& t) {
              sub(t.root() / pathFromUtf8(kUxRel) / "wireframes.md", "<!-- wireframes:begin -->", "<!-- wireframes:begun -->");
          },
          "ERROR doc wireframes.md");
    {
        TempTree t("wireframes");
        py::copyTree(src, t.root() / pathFromUtf8(kUxRel));
        py::writeText(wd(t) / "screens.json", "{\"screens\": [");
        c.expect("malformed_spec_exits_2", runOp(t.root(), "check").exit == 2, "malformed screens.json did not exit 2");
    }
}

}  // namespace

MG_REPO_CHECK(ux_wireframes, "ux-wireframes", "MG-311 conceptual wireframes: render and check (labels, callouts, freshness)",
              run, selfTest);

}  // namespace mg::repo_check
