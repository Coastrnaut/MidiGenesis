// design-tokens (CTest design.tokens, design.tokens_negative, core.pianoroll_palette_oracle): MG-312 design-token checker
// and contrast report for tools/repo_check/data/design, ported from scripts/design_tokens.py with the same
// rules, order and messages (MG-845); the MG-410 palette oracle (tests/scripts/pianoroll_palette_oracle.py) is
// folded in as the `oracle` operation.
//   mg_repo_check design-tokens check  [--root DIR]   exit 0 ok, 1 defects, 2 unreadable
//   mg_repo_check design-tokens report [--root DIR]   rewrite the generated tables in design-system.md
//   mg_repo_check design-tokens oracle (--dump FILE | --raw FILE --tool-exit RC [--tool-stderr FILE])
// Computes WCAG 2.2 contrast ratios (relative luminance with sRGB threshold 0.04045, weights 0.2126/0.7152/0.0722;
// (L1+0.05)/(L2+0.05)) for every declared pair in every theme, checks the track palettes against the roll canvases and
// for separation under normal vision and Machado et al. (2009) severity-1.0 protan/deutan/tritan simulation (CIELAB D65,
// delta E 1976), and validates typography, spacing, sizes, motion, status tokens, Qt and Windows mappings and the
// original icon files. The oracle recomputes every value of the piano-roll palette dump with this reference
// implementation (independent of src/pianoroll) within 1e-9. Ratios are design targets, not a conformance claim.
#include <array>
#include <cmath>
#include <functional>
#include <iostream>
#include <map>
#include <set>
#include <tuple>

#include "helpers/py_json.h"
#include "helpers/xml_lite.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

using py::ErrorKind;
using py::Value;

const std::array<const char*, 3> kThemes = {"light", "dark", "high-contrast"};
constexpr int kPaletteLen = 12;
constexpr double kPaletteMinContrast = 3.0;
constexpr double kPaletteMinDe = 15.0;
const std::vector<std::pair<std::string, std::string>> kStatus = {
    {"saved", "Saved"},   {"saving", "Saving"},     {"notSaved", "Not saved"}, {"saveFailed", "Save failed"},
    {"offline", "Offline"}, {"draft", "Draft"},     {"accepted", "Accepted"}, {"proposal", "Proposal"},
    {"uncertain", "Uncertain"}, {"locked", "Locked"}};
const std::set<std::string> kQtRoles = {"Window", "WindowText", "Base", "AlternateBase", "ToolTipBase", "ToolTipText",
                                        "PlaceholderText", "Text", "Button", "ButtonText", "BrightText", "Light",
                                        "Midlight", "Dark", "Mid", "Shadow", "Highlight", "HighlightedText", "Link",
                                        "LinkVisited", "Accent"};
const std::set<std::string> kWinColors = {"WindowColor",        "WindowTextColor", "HotlightColor",   "GrayTextColor",
                                          "HighlightTextColor", "HighlightColor",  "ButtonTextColor", "ButtonFaceColor"};
using Mat = std::array<std::array<double, 3>, 3>;
const std::map<std::string, Mat> kCvd = {
    {"protan", Mat{{{0.152286, 1.052583, -0.204868}, {0.114503, 0.786281, 0.099216}, {-0.003882, -0.048116, 1.051998}}}},
    {"deutan", Mat{{{0.367322, 0.860646, -0.227968}, {0.280085, 0.672501, 0.047413}, {-0.011820, 0.042940, 0.968881}}}},
    {"tritan", Mat{{{1.255528, -0.076749, -0.178779}, {-0.078411, 0.930809, 0.147602}, {0.004733, 0.691367, 0.303900}}}},
};
const std::array<const char*, 4> kViews = {"normal", "protan", "deutan", "tritan"};
constexpr const char* kBegin = "<!-- contrast:begin -->";
constexpr const char* kEnd = "<!-- contrast:end -->";
constexpr const char* kSvgNs = "{http://www.w3.org/2000/svg}";
constexpr const char* kDesignRel = "tools/repo_check/data/design";  // design-system.md (generated view)
// MG-1018: tokens.json and icons/ live in the canonical resources tree.
constexpr const char* kResourceRel = "resources/design";
// Generator named in the generated section of design-system.md.
constexpr const char* kGenerator = "mg_repo_check design-tokens report";

double threshold(const std::string& kind, bool hc) {
    if (kind == "text") return hc ? 7.0 : 4.5;
    if (kind == "large-text") return hc ? 4.5 : 3.0;
    return hc ? 4.5 : 3.0;  // ui
}
bool knownKind(const std::string& k) { return k == "text" || k == "large-text" || k == "ui"; }

// HEX.match(str(v)) with ^#[0-9A-Fa-f]{6}$ ($ also matches before one final newline).
bool isHex(const Value& v) {
    std::string s = py::str(v);
    if (!s.empty() && s.back() == '\n') s.pop_back();
    if (s.size() != 7 || s[0] != '#') return false;
    for (std::size_t i = 1; i < 7; ++i)
        if (!std::isxdigit(static_cast<unsigned char>(s[i]))) return false;
    return true;
}

int hexByte(const std::string& h, std::size_t at) {
    const auto cps = py::codepoints(h);
    std::string part;
    for (std::size_t i = at; i < at + 2 && i < cps.size(); ++i) py::appendUtf8(part, cps[i]);
    const std::string t = py::strip(part);
    if (t.empty()) py::raise(ErrorKind::Value, "invalid literal for int() with base 16: " + py::reprString(part));
    int v = 0;
    for (char c : t) {
        if (!std::isxdigit(static_cast<unsigned char>(c)))
            py::raise(ErrorKind::Value, "invalid literal for int() with base 16: " + py::reprString(part));
        v = v * 16 + (std::isdigit(static_cast<unsigned char>(c)) ? c - '0' : (std::tolower(c) - 'a' + 10));
    }
    return v;
}

std::array<int, 3> rgb(const Value& h) {
    const std::string& s = h.str();
    return {hexByte(s, 1), hexByte(s, 3), hexByte(s, 5)};
}

double lin(int c8) {
    const double c = c8 / 255.0;
    return c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
}

double luminance(const Value& h) {
    const auto c = rgb(h);
    const double r = lin(c[0]), g = lin(c[1]), b = lin(c[2]);
    return 0.2126 * r + 0.7152 * g + 0.0722 * b;
}

double contrast(const Value& a, const Value& b) {
    const double la = luminance(a), lb = luminance(b);
    const double hi = std::max(la, lb), lo = std::min(la, lb);
    return (hi + 0.05) / (lo + 0.05);
}

std::array<double, 3> labOf(double r, double g, double b) {
    const double x = 0.4124 * r + 0.3576 * g + 0.1805 * b;
    const double y = 0.2126 * r + 0.7152 * g + 0.0722 * b;
    const double z = 0.0193 * r + 0.1192 * g + 0.9505 * b;
    const auto f = [](double t) { return t > 216.0 / 24389.0 ? std::pow(t, 1.0 / 3.0) : (24389.0 / 27.0 * t + 16.0) / 116.0; };
    const double fx = f(x / 0.95047), fy = f(y / 1.0), fz = f(z / 1.08883);
    return {116 * fy - 16, 500 * (fx - fy), 200 * (fy - fz)};
}

std::array<double, 3> labView(const Value& h, const std::string& view) {
    const auto c = rgb(h);
    std::array<double, 3> v = {lin(c[0]), lin(c[1]), lin(c[2])};
    if (view != "normal") {
        const Mat& m = kCvd.at(view);
        std::array<double, 3> o{};
        for (int i = 0; i < 3; ++i) {
            double s = 0;
            for (int j = 0; j < 3; ++j) s += m[i][j] * v[j];
            o[i] = std::min(1.0, std::max(0.0, s));
        }
        v = o;
    }
    return labOf(v[0], v[1], v[2]);
}

double deltaE(const std::array<double, 3>& a, const std::array<double, 3>& b) {
    double s = 0;
    for (int k = 0; k < 3; ++k) s += std::pow(a[k] - b[k], 2.0);
    return std::pow(s, 0.5);
}

struct Paths {
    fs::path tokens, doc, icons;
};
Paths paths(const fs::path& root) {
    const fs::path d = root / pathFromUtf8(kDesignRel);
    const fs::path r = root / pathFromUtf8(kResourceRel);
    return {r / "tokens.json", d / "design-system.md", r / "icons"};
}

[[maybe_unused]] const Value& colors(const Value& tok, const std::string& theme) { return tok["themes"][theme]["colors"]; }

struct Row {
    std::string theme, fg, bg, kind;
    double ratio, th;
};

// Declared pairs plus status colours as text on window and base.
std::vector<Value> allPairs(const Value& tok) {
    std::vector<Value> pairs;
    const Value declared = tok.get("pairs", Value::array());
    for (const auto& p : declared.items()) pairs.push_back(p);
    const Value status = tok.get("status", Value::object());
    for (std::size_t i = 0; i < status.keys().size(); ++i) {
        const Value& s = status.values()[i];
        for (const char* bg : {"window", "base"}) {
            Value p = Value::object();
            p.set("fg", s.get("color", Value::string("")));
            p.set("bg", Value::string(bg));
            p.set("kind", Value::string("text"));
            p.set("use", Value::string("status " + status.keys()[i]));
            pairs.push_back(p);
        }
    }
    return pairs;
}

bool inKeys(const Value& dict, const Value& key) { return key.isStr() && dict.contains(key.str()); }

std::pair<std::vector<std::string>, std::vector<Row>> evaluate(const Value& tok) {
    std::vector<std::string> errs;
    std::vector<Row> rows;
    const Value themes = tok.get("themes", Value::object());
    for (const char* t : kThemes) {
        if (!themes.contains(t) || !themes[t].get("colors").isObj()) errs.push_back(std::string("ERROR theme ") + t + ": missing");
    }
    if (!errs.empty()) return {errs, rows};
    std::map<std::string, std::set<std::string>> names;
    for (const char* t : kThemes) {
        const auto& ks = themes[t]["colors"].keys();
        names[t] = std::set<std::string>(ks.begin(), ks.end());
    }
    const auto& ref = names["light"];
    for (const char* t : kThemes) {
        std::set<std::string> sym;
        for (const auto& n : ref)
            if (!names[t].count(n)) sym.insert(n);
        for (const auto& n : names[t])
            if (!ref.count(n)) sym.insert(n);
        for (const auto& n : sym) errs.push_back(std::string("ERROR theme ") + t + ": token '" + n + "' not defined in every theme");
        const Value& cs = themes[t]["colors"];
        for (std::size_t i = 0; i < cs.keys().size(); ++i)
            if (!isHex(cs.values()[i]))
                errs.push_back(std::string("ERROR schema ") + t + "." + cs.keys()[i] + ": '" + py::str(cs.values()[i]) +
                               "' is not #RRGGBB");
    }
    if (!errs.empty()) return {errs, rows};
    const Value& light = themes["light"]["colors"];
    for (const auto& p : allPairs(tok)) {
        const Value fg = p.get("fg"), bg = p.get("bg"), kind = p.get("kind");
        const std::string fgs = py::str(fg), bgs = py::str(bg), kinds = py::str(kind);
        if (!inKeys(light, fg) || !inKeys(light, bg)) {
            errs.push_back("ERROR schema pair " + fgs + "/" + bgs + ": unknown token");
            continue;
        }
        if (kind.isStr() && kind.str() == "exempt") {
            if (py::lowerAscii(fg.str()).find("disabled") == std::string::npos)
                errs.push_back("ERROR schema pair " + fgs + "/" + bgs + ": only disabled tokens may be exempt");
            for (const char* t : kThemes)
                rows.push_back({t, fgs, bgs, "exempt", contrast(themes[t]["colors"][fgs], themes[t]["colors"][bgs]), 0.0});
            continue;
        }
        if (!(kind.isStr() && knownKind(kind.str()))) {
            errs.push_back("ERROR schema pair " + fgs + "/" + bgs + ": kind '" + kinds + "' not in text, large-text, ui, exempt");
            continue;
        }
        for (const char* t : kThemes) {
            const double th = threshold(kinds, std::string(t) == "high-contrast");
            const double r = contrast(themes[t]["colors"][fgs], themes[t]["colors"][bgs]);
            rows.push_back({t, fgs, bgs, kinds, r, th});
            if (r < th)
                errs.push_back(std::string("ERROR contrast ") + t + " " + fgs + "/" + bgs + ": " + py::fixed(r, 3) + " < " +
                               py::floatRepr(th) + " (" + kinds + ")");
        }
    }
    for (const char* bg : {"window", "base"}) {
        bool found = false;
        const Value declared = tok.get("pairs", Value::array());
        for (const auto& p : declared.items()) {
            const Value f = p.get("fg"), b = p.get("bg"), k = p.get("kind");
            if (f.isStr() && f.str() == "focus" && b.isStr() && b.str() == bg && k.isStr() && k.str() == "ui") found = true;
        }
        if (!found) errs.push_back(std::string("ERROR contrast focus/") + bg + ": focus ring pair (ui) must be declared");
    }
    return {errs, rows};
}

struct Worst {
    double d;
    std::string view;
    int i, j;
};

std::pair<std::vector<std::string>, std::map<std::string, Worst>> checkPalette(const Value& tok) {
    std::vector<std::string> errs;
    std::map<std::string, Worst> stats;
    const Value tp = tok.get("trackPalette", Value::object());
    const Value& themes = tok["themes"];
    const Value canv = tp.get("canvas", Value::array());
    bool bad = !canv.truthy();
    if (!bad)
        for (const auto& c : canv.items())
            if (!inKeys(themes["light"]["colors"], c)) bad = true;
    if (bad) {
        errs.push_back("ERROR palette canvas: canvas tokens missing or unknown");
        return {errs, stats};
    }
    if (tp.get("patterns", Value::array()).size() != 4) errs.push_back("ERROR palette patterns: exactly 4 patterns required");
    for (const char* name : {"light", "dark"}) {
        const Value pal = tp.get(name, Value::array());
        if (pal.size() != kPaletteLen)
            errs.push_back(std::string("ERROR palette ") + name + ": " + std::to_string(pal.size()) + " colours, " +
                           std::to_string(kPaletteLen) + " required");
        std::vector<Value> badList;
        for (const auto& c : pal.items())
            if (!isHex(c)) badList.push_back(c);
        if (!badList.empty()) {
            errs.push_back(std::string("ERROR palette ") + name + ": malformed colours " + py::str(Value::array(badList)));
            continue;
        }
        std::vector<std::string> uses;
        const Value hc = tp.get("highContrast");
        for (const char* t : kThemes)
            if ((hc.isStr() && hc.str() == name && std::string(t) == "high-contrast") || std::string(t) == name) uses.push_back(t);
        const auto& pv = pal.items();
        for (const auto& t : uses)
            for (std::size_t i = 0; i < pv.size(); ++i)
                for (const auto& cv : canv.items()) {
                    const double r = contrast(pv[i], themes[t]["colors"][cv.str()]);
                    if (r < kPaletteMinContrast)
                        errs.push_back(std::string("ERROR palette ") + name + "[" + std::to_string(i) + "] " + py::str(pv[i]) +
                                       " on " + t + "." + cv.str() + ": " + py::fixed(r, 3) + " < " +
                                       py::floatRepr(kPaletteMinContrast));
                }
        std::optional<Worst> worst;
        for (const char* view : kViews) {
            std::vector<std::array<double, 3>> labs;
            for (const auto& c : pv) labs.push_back(labView(c, view));
            for (std::size_t i = 0; i < pv.size(); ++i)
                for (std::size_t j = i + 1; j < pv.size(); ++j) {
                    const double d = deltaE(labs[i], labs[j]);
                    if (!worst || d < worst->d) worst = Worst{d, view, static_cast<int>(i), static_cast<int>(j)};
                    if (d < kPaletteMinDe)
                        errs.push_back(std::string("ERROR cvd ") + name + " " + view + ": colours " + std::to_string(i) +
                                       " and " + std::to_string(j) + " differ by dE " + py::fixed(d, 1) + " < " +
                                       py::floatRepr(kPaletteMinDe));
                }
        }
        if (worst) stats[name] = *worst;
    }
    return {errs, stats};
}

// FR-005/FR-013: colour and pattern depend only on the stable track ID, never on list position.
std::tuple<std::string, Value, std::string> trackStyle(const Value& tok, long long id, const std::string& theme) {
    const Value& tp = tok["trackPalette"];
    const Value& pal = theme == "high-contrast" ? tp[tp["highContrast"].str()] : tp[theme];
    const long long n = static_cast<long long>(pal.size());
    const long long np = static_cast<long long>(tp["patterns"].size());
    return {pal.at(id % n).str(), tp["patterns"].at((id / n) % np), std::to_string(id)};
}

std::vector<std::string> checkIcon(const fs::path& p) {
    std::vector<std::string> errs;
    const std::string name = utf8(p.filename());
    const auto text = py::readText(p);
    std::string err;
    std::optional<xml::Node> root;
    if (!text) err = "[Errno 2] No such file or directory: " + py::reprString(utf8(p));
    else root = xml::parse(*text, &err);
    if (!root) return {"ERROR icon " + name + ": unreadable (" + err + ")"};
    if (root->getOr("viewBox", "\x01") != "0 0 16 16") errs.push_back("ERROR icon " + name + ": viewBox must be '0 0 16 16'");
    bool title = false;
    for (const auto& c : root->children)
        if (c.tag == std::string(kSvgNs) + "title") title = true;
    if (!title) errs.push_back("ERROR icon " + name + ": <title> missing");
    xml::iter(*root, [&](const xml::Node& el) {
        const std::string tag = py::replaceAll(el.tag, kSvgNs, "");
        static const std::set<std::string> banned = {"image", "text", "foreignObject", "use", "font", "style", "script"};
        if (banned.count(tag)) errs.push_back("ERROR icon " + name + ": element <" + tag + "> not allowed (original paths only)");
        for (const auto& [k, v] : el.attrs) {
            if (py::endsWith(k, "href")) errs.push_back("ERROR icon " + name + ": external reference '" + v + "'");
            if ((k == "fill" || k == "stroke") && v != "currentColor" && v != "none")
                errs.push_back("ERROR icon " + name + ": " + k + "='" + v + "' (only currentColor or none)");
        }
    });
    return errs;
}

bool numLess(const Value& a, const Value& b) { return py::less(a, b); }
Value I(long long v) { return Value::integer(v); }

std::vector<std::string> checkRest(const Value& tok, const fs::path& iconDir) {
    std::vector<std::string> errs;
    const Value ramp = tok.get("typography", Value::object()).get("ramp", Value::object());
    for (std::size_t i = 0; i < ramp.keys().size(); ++i) {
        const std::string& n = ramp.keys()[i];
        const Value& s = ramp.values()[i];
        if (numLess(s.get("size", I(0)), I(12))) errs.push_back("ERROR type " + n + ": size " + py::str(s.get("size")) + " below 12 px");
        const Value w = s.get("weight");
        if (!(py::eq(w, I(400)) || py::eq(w, I(600)))) errs.push_back("ERROR type " + n + ": weight must be 400 or 600");
        if (numLess(s.get("line", I(0)), s.get("size", I(0)))) errs.push_back("ERROR type " + n + ": line height below size");
        // FR-003: no italics (the status labels themselves are fixed in sentence case below).
        if (s.get("italic").truthy() || py::eq(s.get("style"), Value::string("italic"))) errs.push_back("ERROR type " + n + ": italics are not used");
    }
    const Value spacing = tok.get("spacing", Value::object());
    for (std::size_t i = 0; i < spacing.keys().size(); ++i) {
        const Value& v = spacing.values()[i];
        const bool isInt = v.isInt() || v.isBool();
        if (!isInt || v.integer() % 4 != 0)
            errs.push_back("ERROR spacing " + spacing.keys()[i] + ": " + py::str(v) + " is not a multiple of 4");
    }
    const Value sz = tok.get("sizes", Value::object());
    if (numLess(sz.get("controlMin", I(0)), I(24))) errs.push_back("ERROR size controlMin: " + py::str(sz.get("controlMin")) + " below 24 px");
    if (numLess(sz.get("control", I(0)), sz.get("controlMin", I(0)))) errs.push_back("ERROR size control: below controlMin");
    const Value motion = tok.get("motion", Value::object());
    for (std::size_t i = 0; i < motion.keys().size(); ++i)
        if (!py::eq(motion.values()[i].get("reducedMs"), I(0)))
            errs.push_back("ERROR motion " + motion.keys()[i] + ": reducedMs must be 0");
    const Value icons = tok.get("icons", Value::object());
    for (std::size_t i = 0; i < icons.keys().size(); ++i) {
        const std::string& n = icons.keys()[i];
        const Value& ic = icons.values()[i];
        const Value file = ic.get("file", Value::string(""));
        const fs::path p = iconDir / pathFromUtf8(file.str());
        if (!ic.get("meaning").truthy()) errs.push_back("ERROR icon " + n + ": meaning missing");
        std::error_code ec;
        if (!fs::is_regular_file(p, ec)) {
            errs.push_back("ERROR icon " + n + ": file " + py::str(ic.get("file")) + " missing");
        } else {
            for (auto& e : checkIcon(p)) errs.push_back(e);
        }
    }
    const Value st = tok.get("status", Value::object());
    for (const auto& [sid, label] : kStatus) {
        const Value s = st.get(sid);
        if (!s.truthy()) {
            errs.push_back("ERROR status " + sid + ": missing");
            continue;
        }
        const Value l = s.get("label");
        if (!(l.isStr() && l.str() == label))
            errs.push_back("ERROR status " + sid + ": label '" + py::str(l) + "' must be '" + label + "' (MG-310 glossary)");
        if (!inKeys(icons, s.get("icon")))
            errs.push_back("ERROR status " + sid + ": icon '" + py::str(s.get("icon")) + "' not in icon inventory");
    }
    const Value& light = tok["themes"]["light"]["colors"];
    const Value qt = tok.get("qt", Value::object());
    for (std::size_t i = 0; i < qt.keys().size(); ++i) {
        const std::string& role = qt.keys()[i];
        if (!kQtRoles.count(role)) errs.push_back("ERROR qt " + role + ": not a QPalette colour role");
        if (!inKeys(light, qt.values()[i])) errs.push_back("ERROR qt " + role + ": token '" + py::str(qt.values()[i]) + "' unknown");
    }
    const Value win = tok.get("windowsHighContrast", Value::object());
    std::set<std::string> ref(light.keys().begin(), light.keys().end());
    for (const auto& n : ref) {
        const Value* m = win.find(n);
        if (!m) errs.push_back("ERROR qt windowsHighContrast " + n + ": no Windows system colour mapping");
        else if (!(m->isStr() && kWinColors.count(m->str())))
            errs.push_back("ERROR qt windowsHighContrast " + n + ": '" + py::str(*m) + "' is not a contrast-theme system colour");
    }
    return errs;
}

std::string reportText(const Value& tok, const std::vector<Row>& rows, const std::map<std::string, Worst>& stats) {
    std::vector<std::string> out = {kBegin, "", std::string("Generated by `") + kGenerator + "`; do not edit by hand.", "",
                                    "| Theme | Foreground | Background | Kind | Ratio | Required |", "|---|---|---|---|---|---|"};
    for (const auto& r : rows)
        out.push_back("| " + r.theme + " | " + r.fg + " | " + r.bg + " | " + r.kind + " | " + py::fixed(r.ratio, 2) + ":1 | " +
                      (r.kind == "exempt" ? std::string("exempt") : py::floatRepr(r.th) + ":1") + " |");
    for (const char* l : {"", "| Palette | Index | Colour | Lowest canvas contrast |", "|---|---|---|---|"}) out.push_back(l);
    const Value& tp = tok["trackPalette"];
    const Value& themes = tok["themes"];
    for (const char* name : {"light", "dark"}) {
        std::vector<std::string> uses;
        const Value hc = tp.get("highContrast");
        for (const char* t : kThemes)
            if (std::string(t) == name || (std::string(t) == "high-contrast" && hc.isStr() && hc.str() == name)) uses.push_back(t);
        const auto& pal = tp[name].items();
        for (std::size_t i = 0; i < pal.size(); ++i) {
            std::optional<double> low;
            for (const auto& t : uses)
                for (const auto& cv : tp["canvas"].items()) {
                    const double r = contrast(pal[i], themes[t]["colors"][cv.str()]);
                    if (!low || r < *low) low = r;
                }
            if (!low) py::raise(ErrorKind::Value, "min() arg is an empty sequence");
            out.push_back(std::string("| ") + name + " | " + std::to_string(i) + " | " + py::str(pal[i]) + " | " +
                          py::fixed(*low, 2) + ":1 |");
        }
    }
    out.push_back("");
    for (const auto& [name, w] : stats)
        out.push_back("- " + name + " palette: smallest colour difference dE " + py::fixed(w.d, 1) + " (" + w.view +
                      " view, colours " + std::to_string(w.i) + " and " + std::to_string(w.j) + "); required " +
                      py::floatRepr(kPaletteMinDe) + ".");
    out.push_back("");
    out.push_back(kEnd);
    std::string text;
    for (std::size_t i = 0; i < out.size(); ++i) text += (i ? "\n" : "") + out[i];
    return text;
}

struct RunResult {
    std::vector<std::string> errs;
    std::size_t n = 0;
    double mn = 0.0, mde = 0.0;
};

RunResult runTokens(const fs::path& root, bool write) {
    const Paths ps = paths(root);
    const auto raw = py::readText(ps.tokens);
    if (!raw) throw std::runtime_error("[Errno 2] No such file or directory: " + py::reprString(utf8(ps.tokens)));
    std::string jerr;
    const auto tokOpt = py::loads(*raw, &jerr);
    if (!tokOpt) py::raise(ErrorKind::Value, jerr);
    const Value& tok = *tokOpt;
    RunResult res;
    auto [errs, rows] = evaluate(tok);
    for (const auto& e : errs)
        if (py::startsWith(e, "ERROR theme")) {
            res.errs = errs;
            return res;
        }
    auto [perrs, stats] = checkPalette(tok);
    for (auto& e : perrs) errs.push_back(e);
    for (auto& e : checkRest(tok, ps.icons)) errs.push_back(e);
    const auto docText = py::readText(ps.doc);
    if (!docText) throw std::runtime_error("[Errno 2] No such file or directory: " + py::reprString(utf8(ps.doc)));
    const std::string& text = *docText;
    const std::string gen = perrs.empty() || !stats.empty() ? reportText(tok, rows, stats) : std::string();
    const auto b = text.find(kBegin), e = text.find(kEnd);
    if (b == std::string::npos || e == std::string::npos) {
        errs.push_back("ERROR stale design-system.md: generated section markers missing");
    } else {
        const std::size_t stop = e + std::string(kEnd).size();
        const std::string cur = stop > b ? text.substr(b, stop - b) : std::string();
        if (write) {
            py::writeText(ps.doc, py::replaceAll(text, cur, gen));
        } else if (cur != gen) {
            errs.push_back("ERROR stale design-system.md: contrast table differs from the tokens (run report)");
        }
    }
    std::optional<double> mn;
    for (const auto& r : rows)
        if (r.kind != "exempt") {
            ++res.n;
            if (!mn || r.ratio < *mn) mn = r.ratio;
        }
    res.mn = mn.value_or(0.0);
    std::optional<double> mde;
    for (const auto& [k, w] : stats)
        if (!mde || w.d < *mde) mde = w.d;
    res.mde = mde.value_or(0.0);
    res.errs = errs;
    return res;
}

// ---------------------------------------------------------------------------------------------- oracle
constexpr double kTol = 1e-9;

int runOracle(const Context& ctx) {
    std::string dumpFile, rawFile, stderrFile, toolExit = "0";
    for (std::size_t i = 1; i + 1 < ctx.args.size(); i += 2) {
        const auto& k = ctx.args[i];
        if (k == "--dump") dumpFile = ctx.args[i + 1];
        else if (k == "--raw") rawFile = ctx.args[i + 1];
        else if (k == "--tool-exit") toolExit = ctx.args[i + 1];
        else if (k == "--tool-stderr") stderrFile = ctx.args[i + 1];
        else if (k == "--elapsed-s") {
        } else {
            std::cout << "usage: design-tokens oracle (--dump FILE | --raw FILE --tool-exit RC [--tool-stderr FILE])\n";
            return kExitError;
        }
    }
    if (dumpFile.empty()) dumpFile = rawFile;
    if (dumpFile.empty()) {
        std::cout << "usage: design-tokens oracle (--dump FILE | --raw FILE --tool-exit RC [--tool-stderr FILE])\n";
        return kExitError;
    }
    if (toolExit != "0") {
        std::string err;
        if (!stderrFile.empty()) err = py::strip(py::readText(pathFromUtf8(stderrFile)).value_or(""));
        std::cout << "ERROR dump exit " << toolExit << ": " << err << "\n";
        return kExitDefects;
    }
    const auto tokText = py::readText(paths(ctx.root).tokens);
    std::string jerr;
    const auto tokOpt = tokText ? py::loads(*tokText, &jerr) : std::nullopt;
    if (!tokOpt) {
        std::cout << "Traceback (most recent call last): cannot read tokens.json " << jerr << "\n";
        return kExitDefects;
    }
    const auto dumpText = py::readText(pathFromUtf8(dumpFile));
    const auto dumpOpt = dumpText ? py::loads(*dumpText, &jerr) : std::nullopt;
    if (!dumpOpt) {
        std::cout << "Traceback (most recent call last): json.decoder.JSONDecodeError: " << jerr << "\n";
        return kExitDefects;
    }
    const Value& tok = *tokOpt;
    const Value& dump = *dumpOpt;
    long long compared = 0;
    std::vector<std::string> errors;
    try {
        const auto num = [&](const std::string& what, const Value& got, double want) {
            ++compared;
            if (std::fabs(got.num() - want) > kTol) errors.push_back(what + ": " + py::repr(got) + " != " + py::floatRepr(want));
        };
        const auto same = [&](const std::string& what, const Value& got, const Value& want) {
            ++compared;
            if (!py::eq(got, want)) errors.push_back(what + ": " + py::repr(got) + " != " + py::repr(want));
        };
        const auto upper = [](const std::string& s) {
            std::string o = s;
            for (auto& c : o)
                if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
            return o;
        };
        const Value& tp = tok["trackPalette"];
        for (const char* theme : kThemes) {
            const Value& d = dump["themes"][theme];
            const Value& pal = std::string(theme) == "high-contrast" ? tp[tp["highContrast"].str()] : tp[theme];
            const Value& cols = tok["themes"][theme]["colors"];
            std::vector<Value> canv;
            for (const auto& c : tp["canvas"].items()) canv.push_back(cols[c.str()]);
            Value wantColors = Value::array(), wantCanvas = Value::array();
            for (const auto& c : pal.items()) wantColors.push(Value::string(upper(c.str())));
            for (const auto& c : canv) wantCanvas.push(Value::string(upper(c.str())));
            same(std::string(theme) + " colours", d["colors"], wantColors);
            same(std::string(theme) + " canvas", d["canvas"], wantCanvas);
            const auto& pv = pal.items();
            for (std::size_t i = 0; i < pv.size(); ++i)
                for (std::size_t k = 0; k < canv.size(); ++k)
                    num(std::string(theme) + " contrast[" + std::to_string(i) + "][" + std::to_string(k) + "]",
                        d["contrast"].at(static_cast<long long>(i)).at(static_cast<long long>(k)), contrast(pv[i], canv[k]));
            for (const char* v : kViews) {
                std::vector<std::array<double, 3>> labs;
                for (const auto& c : pv) labs.push_back(labView(c, v));
                for (std::size_t i = 0; i < labs.size(); ++i)
                    for (int k = 0; k < 3; ++k)
                        num(std::string(theme) + " lab " + v + "[" + std::to_string(i) + "][" + std::to_string(k) + "]",
                            d["lab"][v].at(static_cast<long long>(i)).at(k), labs[i][k]);
                std::optional<std::tuple<double, int, int>> best;
                for (std::size_t i = 0; i < labs.size(); ++i)
                    for (std::size_t j = i + 1; j < labs.size(); ++j) {
                        const double de = deltaE(labs[i], labs[j]);
                        if (!best || de < std::get<0>(*best)) best = std::make_tuple(de, static_cast<int>(i), static_cast<int>(j));
                    }
                if (!best) py::raise(ErrorKind::Type, "'NoneType' object is not subscriptable");
                const Value& got = d["minDeltaE"][v];
                num(std::string(theme) + " minDeltaE " + v, got.at(0), std::get<0>(*best));
                same(std::string(theme) + " worst pair " + v, Value::array({got.at(1), got.at(2)}),
                     Value::array({Value::integer(std::get<1>(*best)), Value::integer(std::get<2>(*best))}));
            }
            const auto& styles = d["styles"].items();
            for (std::size_t tid = 0; tid < styles.size(); ++tid) {
                const auto& s = styles[tid].items();
                if (s.size() != 3) py::raise(ErrorKind::Value, "not enough values to unpack (expected 3)");
                const auto [color, pattern, label] = trackStyle(tok, static_cast<long long>(tid), theme);
                same(std::string(theme) + " style " + std::to_string(tid), Value::array({s[0], s[1], s[2]}),
                     Value::array({Value::string(upper(color)), pattern, Value::string(label)}));
            }
        }
    } catch (const py::Error& e) {
        std::cout << "Traceback (most recent call last): " << e.what() << "\n";
        return kExitDefects;
    }
    for (std::size_t i = 0; i < errors.size() && i < 20; ++i) std::cout << "ERROR " << errors[i] << "\n";
    std::cout << "palette oracle: " << compared << " values compared, " << errors.size() << " mismatches\n";
    return errors.empty() ? kExitOk : kExitDefects;
}

// ---------------------------------------------------------------------------------------------- entry
int run(const Context& ctx) {
    const std::string op = ctx.args.empty() ? std::string() : ctx.args[0];
    if (op == "oracle") return runOracle(ctx);
    if ((op != "check" && op != "report") || ctx.args.size() != 1) {
        std::cout << "usage: mg_repo_check design-tokens {check,report|oracle ...} [--root DIR]\n";
        return kExitError;
    }
    RunResult res;
    try {
        res = runTokens(ctx.root, op == "report");
    } catch (const std::exception& e) {
        std::cout << "ERROR cannot read design tokens: " << e.what() << "\n";
        return kExitError;
    }
    if (op == "report") {
        std::vector<std::string> kept;
        for (const auto& e : res.errs)
            if (!py::startsWith(e, "ERROR stale")) kept.push_back(e);
        res.errs = kept;
    }
    for (const auto& e : res.errs) std::cout << e << "\n";
    std::cout << "design tokens: 3 themes, " << res.n << " pairs checked, min ratio " << py::fixed(res.mn, 2)
              << ", palette min dE " << py::fixed(res.mde, 1) << ", " << res.errs.size() << " defects\n";
    return res.errs.empty() ? kExitOk : kExitDefects;
}

// ---------------------------------------------------------------------------------------------- planted cases
// The 23 cases of tests/scripts/test_design_tokens.py (temporary copies of the design folder), plus oracle cases.

Outcome runOp(const fs::path& root, std::vector<std::string> args) {
    Context c;
    c.root = root;
    c.args = std::move(args);
    return runCaptured(&run, c);
}

std::string swapFirst(std::string s, std::string_view from, std::string_view to) {
    const auto pos = s.find(from);
    if (pos != std::string::npos) s.replace(pos, from.size(), to);
    return s;
}

// Builds a palette dump from this reference implementation (the shape pianoroll_palette_check --dump prints).
Value referenceDump(const Value& tok) {
    Value out = Value::object();
    Value themes = Value::object();
    const Value& tp = tok["trackPalette"];
    for (const char* theme : kThemes) {
        Value d = Value::object();
        const Value& pal = std::string(theme) == "high-contrast" ? tp[tp["highContrast"].str()] : tp[theme];
        const Value& cols = tok["themes"][theme]["colors"];
        Value cs = Value::array(), cv = Value::array(), con = Value::array(), lab = Value::object(), mde = Value::object(),
              styles = Value::array();
        const auto up = [](std::string s) {
            for (auto& c : s)
                if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
            return s;
        };
        for (const auto& c : pal.items()) cs.push(Value::string(up(c.str())));
        for (const auto& c : tp["canvas"].items()) cv.push(Value::string(up(cols[c.str()].str())));
        for (const auto& c : pal.items()) {
            Value row = Value::array();
            for (const auto& k : tp["canvas"].items()) row.push(Value::real(contrast(c, cols[k.str()])));
            con.push(row);
        }
        for (const char* v : kViews) {
            Value rows = Value::array();
            std::vector<std::array<double, 3>> labs;
            for (const auto& c : pal.items()) labs.push_back(labView(c, v));
            for (const auto& l : labs) rows.push(Value::array({Value::real(l[0]), Value::real(l[1]), Value::real(l[2])}));
            lab.set(v, rows);
            double best = 1e300;
            int bi = 0, bj = 0;
            for (std::size_t i = 0; i < labs.size(); ++i)
                for (std::size_t j = i + 1; j < labs.size(); ++j) {
                    const double de = deltaE(labs[i], labs[j]);
                    if (de < best) {
                        best = de;
                        bi = static_cast<int>(i);
                        bj = static_cast<int>(j);
                    }
                }
            mde.set(v, Value::array({Value::real(best), Value::integer(bi), Value::integer(bj)}));
        }
        for (long long tid = 0; tid < 30; ++tid) {
            const auto [color, pattern, label] = trackStyle(tok, tid, theme);
            styles.push(Value::array({Value::string(up(color)), pattern, Value::string(label)}));
        }
        d.set("colors", cs);
        d.set("canvas", cv);
        d.set("contrast", con);
        d.set("lab", lab);
        d.set("minDeltaE", mde);
        d.set("styles", styles);
        themes.set(theme, d);
    }
    out.set("themes", themes);
    return out;
}

void selfTest(Cases& c, const Context& ctx) {
    const fs::path src = ctx.root / pathFromUtf8(kDesignRel);
    const fs::path res = ctx.root / pathFromUtf8(kResourceRel);
    std::error_code ec;
    if (!fs::is_directory(src, ec) || !fs::is_directory(res, ec)) {
        c.expect("design-folder-present", false, "no " + std::string(kDesignRel) + " or " + kResourceRel + " below --root");
        return;
    }
    const auto realTok = py::loads(py::readText(res / "tokens.json").value_or(""));
    if (!realTok) {
        c.expect("tokens-readable", false, "tokens.json is not readable");
        return;
    }
    const auto fresh = [&](TempTree& t) {
        py::copyTree(src, t.root() / pathFromUtf8(kDesignRel));
        py::copyTree(res, t.root() / pathFromUtf8(kResourceRel));
    };
    const auto tokPath = [](const TempTree& t) { return t.root() / pathFromUtf8(kResourceRel) / "tokens.json"; };
    const auto iconPath = [](const TempTree& t, const char* name) {
        return t.root() / pathFromUtf8(kResourceRel) / "icons" / name;
    };
    // mutate(): rewrite tokens.json as json.dumps(d, indent=2) and refresh the generated table (report=True).
    const auto mutate = [&](TempTree& t, const std::function<void(Value&)>& fn, bool report) {
        Value d = *py::loads(py::readText(tokPath(t)).value_or(""));
        fn(d);
        py::writeText(tokPath(t), py::dumps(d, 2, true));
        if (report) runOp(t.root(), {"report"});
    };
    const auto fails = [&](const char* name, const std::function<void(TempTree&)>& plant, const std::string& needle) {
        TempTree t("tokens");
        fresh(t);
        try {
            plant(t);
        } catch (const std::exception& e) {
            c.expect(name, false, std::string("planting failed: ") + e.what());
            return;
        }
        const auto o = runOp(t.root(), {"check"});
        c.expect(name, o.exit == 1 && o.contains(needle), "expected exit 1 and: " + needle);
    };
    const auto col = [](Value& d, const char* theme) -> Value& { return d["themes"][theme]["colors"]; };
    {
        TempTree t("tokens");
        fresh(t);
        const auto o = runOp(t.root(), {"check"});
        c.expect("baseline_passes", o.exit == 0 && o.contains("design tokens: 3 themes"), "unmodified copy did not pass");
    }
    try {
        const Value& tok = *realTok;
        const std::vector<long long> ids = {7, 3, 19, 42, 0, 12};
        bool stable = true;
        for (auto id : ids) {
            const auto a = trackStyle(tok, id, "light");
            for (auto it = ids.rbegin(); it != ids.rend(); ++it)
                if (*it == id) {
                    const auto b = trackStyle(tok, *it, "light");
                    stable = stable && std::get<0>(a) == std::get<0>(b) && py::eq(std::get<1>(a), std::get<1>(b)) &&
                             std::get<2>(a) == std::get<2>(b);
                }
        }
        const auto s12 = trackStyle(tok, 12, "dark"), s0 = trackStyle(tok, 0, "dark"), s5 = trackStyle(tok, 5, "high-contrast");
        const bool ok = stable && std::get<0>(s12) == std::get<0>(s0) && !py::eq(std::get<1>(s12), std::get<1>(s0)) &&
                        std::get<0>(s5) == tok["trackPalette"]["dark"].at(5).str();
        c.expect("track_style_is_id_stable", ok, "track style depends on more than the stable track id");
    } catch (const std::exception& e) {
        c.expect("track_style_is_id_stable", false, e.what());
    }
    struct Case {
        const char* name;
        std::function<void(Value&)> fn;
        const char* needle;
    };
    const std::vector<Case> jsonCases = {
        {"low_contrast_text", [&](Value& d) { col(d, "light").set("textSecondary", Value::string("#B0B0B8")); },
         "ERROR contrast light textSecondary/window"},
        {"low_contrast_ui", [&](Value& d) { col(d, "dark").set("border", Value::string("#3A3B40")); },
         "ERROR contrast dark border/window"},
        {"high_contrast_text_needs_seven", [&](Value& d) { col(d, "high-contrast").set("link", Value::string("#3D7BD9")); },
         "ERROR contrast high-contrast link/window"},
        {"missing_token_in_one_theme", [&](Value& d) { col(d, "dark").erase("statusDraft"); }, "ERROR theme dark"},
        {"pair_unknown_token",
         [&](Value& d) {
             Value p = Value::object();
             p.set("fg", Value::string("nope"));
             p.set("bg", Value::string("window"));
             p.set("kind", Value::string("text"));
             p.set("use", Value::string("x"));
             d["pairs"].push(p);
         },
         "ERROR schema pair nope/window"},
        {"palette_low_contrast", [&](Value& d) { d["trackPalette"]["light"].at(3) = Value::string("#E8E8F0"); },
         "ERROR palette light[3]"},
        {"palette_cvd_collision",
         [&](Value& d) {
             Value& p = d["trackPalette"]["dark"];
             p.at(5) = p.at(4);
         },
         "ERROR cvd dark"},
        {"palette_length", [&](Value& d) { d["trackPalette"]["light"].items().pop_back(); }, "ERROR palette light: 11 colours"},
        {"status_without_icon", [&](Value& d) { d["status"]["saved"].set("icon", Value::string("missing-icon")); },
         "ERROR status saved"},
        {"status_label_not_glossary", [&](Value& d) { d["status"]["saved"].set("label", Value::string("Synced")); },
         "ERROR status saved"},
        {"font_too_small", [&](Value& d) { d["typography"]["ramp"]["caption"].set("size", Value::integer(10)); },
         "ERROR type caption"},
        {"font_italic", [&](Value& d) { d["typography"]["ramp"]["caption"].set("italic", Value::boolean(true)); },
         "ERROR type caption: italics"},
        {"status_label_title_case", [&](Value& d) { d["status"]["notSaved"].set("label", Value::string("Not Saved")); },
         "ERROR status notSaved"},
        {"spacing_grid", [&](Value& d) { d["spacing"].set("sm", Value::integer(6)); }, "ERROR spacing sm"},
        {"control_min", [&](Value& d) { d["sizes"].set("controlMin", Value::integer(20)); }, "ERROR size controlMin"},
        {"motion_reduced", [&](Value& d) { d["motion"]["panel"].set("reducedMs", Value::integer(120)); }, "ERROR motion panel"},
        {"unknown_qt_role", [&](Value& d) { d["qt"].set("Fancy", Value::string("text")); }, "ERROR qt Fancy"},
        {"missing_windows_mapping", [&](Value& d) { d["windowsHighContrast"].erase("link"); },
         "ERROR qt windowsHighContrast link"},
        {"focus_pair_required",
         [&](Value& d) {
             Value kept = Value::array();
             for (const auto& p : d["pairs"].items())
                 if (!(p["fg"].isStr() && p["fg"].str() == "focus")) kept.push(p);
             d.set("pairs", kept);
         },
         "ERROR contrast focus"},
    };
    for (const auto& jc : jsonCases) fails(jc.name, [&](TempTree& t) { mutate(t, jc.fn, true); }, jc.needle);
    fails("stale_table", [&](TempTree& t) { mutate(t, [&](Value& d) { col(d, "light").set("text", Value::string("#111114")); }, false); },
          "ERROR stale design-system.md");
    const auto editIcon = [&](TempTree& t, const char* name, std::string_view from, std::string_view to) {
        const fs::path p = iconPath(t, name);
        py::writeText(p, swapFirst(py::readText(p).value_or(""), from, to));
    };
    fails("icon_raster", [&](TempTree& t) { editIcon(t, "play.svg", "</svg>", "<image width=\"1\" height=\"1\"/></svg>"); },
          "ERROR icon play.svg");
    fails("icon_external_href",
          [&](TempTree& t) { editIcon(t, "stop.svg", "</svg>", "<use href=\"https://example.invalid/a.svg#x\"/></svg>"); },
          "ERROR icon stop.svg");
    fails("icon_fixed_colour", [&](TempTree& t) { editIcon(t, "lock.svg", "stroke=\"currentColor\"", "stroke=\"#FF0000\""); },
          "ERROR icon lock.svg");
    fails("icon_missing_file", [&](TempTree& t) { fs::remove(iconPath(t, "loop.svg")); }, "ERROR icon loop");
    {
        TempTree t("tokens");
        fresh(t);
        py::writeText(tokPath(t), "{\"themes\": ");
        c.expect("malformed_tokens_exits_2", runOp(t.root(), {"check"}).exit == 2, "malformed tokens.json did not exit 2");
    }
    // ---- oracle (MG-410): the reference dump matches; one perturbed value, one wrong style and a failed dump are caught.
    try {
        const Value dump = referenceDump(*realTok);
        const auto oracleOn = [&](const Value& d, std::vector<std::string> extra) {
            TempTree t("oracle");
            fresh(t);
            const fs::path f = t.root() / "dump.json";
            py::writeText(f, py::dumps(d));
            std::vector<std::string> args = {"oracle", "--dump", utf8(f)};
            for (auto& e : extra) args.push_back(e);
            if (!extra.empty() && extra[0] == "--tool-stderr") py::writeText(pathFromUtf8(extra[1]), "boom\n");
            return runOp(t.root(), args);
        };
        const auto clean = oracleOn(dump, {});
        c.expect("oracle_reference_dump_matches", clean.exit == 0 && clean.contains(" values compared, 0 mismatches"),
                 "reference dump did not match");
        Value bad = dump;
        Value& v = bad["themes"]["dark"]["contrast"].at(2).at(0);
        v = Value::real(v.real() + 1e-6);
        const auto o1 = oracleOn(bad, {});
        c.expect("oracle_perturbed_contrast", o1.exit == 1 && o1.contains("ERROR dark contrast[2][0]:") && o1.contains(", 1 mismatches"),
                 "perturbed contrast not reported");
        Value badStyle = dump;
        badStyle["themes"]["light"]["styles"].at(13).at(0) = Value::string("#000000");
        const auto o2 = oracleOn(badStyle, {});
        c.expect("oracle_wrong_style", o2.exit == 1 && o2.contains("ERROR light style 13: ['#000000'"), "wrong style not reported");
        TempTree errT("oracle_err");
        const std::string errFile = utf8(errT.root() / "stderr.txt");
        const auto o3 = oracleOn(dump, {"--tool-stderr", errFile, "--tool-exit", "3"});
        c.expect("oracle_dump_exit", o3.exit == 1 && o3.contains("ERROR dump exit 3: boom"), "failed dump not reported");
    } catch (const std::exception& e) {
        c.expect("oracle_cases", false, e.what());
    }
}

}  // namespace

MG_REPO_CHECK(design_tokens, "design-tokens", "MG-312 design tokens: contrast, palette CVD, icons, mappings; MG-410 oracle",
              run, selfTest);

}  // namespace mg::repo_check
