// MG-918 (Round 7 G3): the E02 plan ablations and the E03 parameter edits as text rewrites (header
// midigenesis/mgl/plan_rewrite.h). Each function follows the Python it replaces line for line; the comments name it.
#include "midigenesis/mgl/plan_rewrite.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <regex>

namespace mg::mgl::rewrite {

namespace {

bool isPySpace(unsigned char c) { return c == ' ' || (c >= '\t' && c <= '\r') || (c >= 0x1c && c <= 0x1f); }

std::string strip(const std::string& s) {
    std::size_t a = 0, b = s.size();
    while (a < b && isPySpace(static_cast<unsigned char>(s[a]))) ++a;
    while (b > a && isPySpace(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}

bool startsWith(const std::string& s, const char* p) { return s.rfind(p, 0) == 0; }

std::string join(const std::vector<std::string>& v, const std::string& sep) {
    std::string out;
    for (std::size_t i = 0; i < v.size(); ++i) out += (i ? sep : std::string()) + v[i];
    return out;
}

std::string fixed2(double v) {
    char buf[400];
    auto r = std::to_chars(buf, buf + sizeof buf, v, std::chars_format::fixed, 2);
    return std::string(buf, r.ptr);
}

// e02 clauses(): split at top-level ';', stripped, empty ones dropped.
std::vector<std::string> clauses(const std::string& body) {
    std::vector<std::string> out;
    std::string cur;
    int depth = 0;
    for (char ch : body) {
        depth += (ch == '{') - (ch == '}');
        if (ch == ';' && depth == 0) {
            out.push_back(strip(cur));
            cur.clear();
        } else {
            cur += ch;
        }
    }
    out.push_back(strip(cur));
    std::vector<std::string> kept;
    for (auto& c : out)
        if (!c.empty()) kept.push_back(c);
    return kept;
}

const std::regex& trackRe() {
    static const std::regex r(R"((TRACK\s+\S+\s*)\{(.*)\})");
    return r;
}
const std::regex& sectionRe() {
    static const std::regex r(R"(SECTION\s+(\S+)\s+(\d+)\s+BARS?\b\s*(\{.*\})?)");
    return r;
}

// e02 track(): a TRACK statement with each top-level clause passed through keep (an empty result drops the clause).
template <class Keep>
std::string track(const std::string& stmt, Keep keep) {
    std::smatch m;
    if (!std::regex_match(stmt, m, trackRe())) return stmt;
    std::vector<std::string> kept;
    for (const auto& c : clauses(m[2].str())) {
        std::string k = keep(c);
        if (!k.empty()) kept.push_back(k);
    }
    return m[1].str() + "{ " + join(kept, "; ") + " }";
}

struct Section {
    std::string name, type, body;
    long long bars = 0;
    double energy = 0.5;
};

Result<std::vector<Section>> sections(const std::vector<std::string>& stmts) {
    std::vector<Section> out;
    static const std::regex typeRe(R"(TYPE\s+(\w+))"), energyRe(R"(ENERGY\s+([\d.]+))");
    for (const auto& s : stmts) {
        std::smatch m;
        if (!std::regex_match(s, m, sectionRe())) continue;
        Section x;
        x.name = m[1].str();
        x.body = m[3].matched ? m[3].str() : std::string();
        const std::string digits = m[2].str();
        auto [p, ec] = std::from_chars(digits.data(), digits.data() + digits.size(), x.bars);
        if (ec != std::errc()) return Result<std::vector<Section>>::fail("mgl.ablate.bars", "a SECTION bar count is too large");
        std::smatch t, e;
        x.type = std::regex_search(x.body, t, typeRe) ? t[1].str() : x.name;
        if (std::regex_search(x.body, e, energyRe)) {
            const std::string v = e[1].str();
            auto [q, ec2] = std::from_chars(v.data(), v.data() + v.size(), x.energy);
            if (ec2 != std::errc() || q != v.data() + v.size())
                return Result<std::vector<Section>>::fail("mgl.ablate.energy", "SECTION " + x.name + " has an ENERGY value that is not a number: " + v);
        }
        out.push_back(std::move(x));
    }
    return out;
}

std::vector<std::string> replaceSections(const std::vector<std::string>& stmts, const std::vector<std::string>& added) {
    std::vector<std::string> out;
    bool done = false;
    for (const auto& s : stmts) {
        if (std::regex_match(s, sectionRe())) {
            if (!done) {
                out.insert(out.end(), added.begin(), added.end());
                done = true;
            }
        } else {
            out.push_back(startsWith(s, "TRACK") ? track(s, [](const std::string& c) {
                return startsWith(c, "SECTIONS") || startsWith(c, "IN ") ? std::string() : c;
            })
                                                 : s);
        }
    }
    return out;
}

int countSections(const std::vector<std::string>& stmts) {
    int n = 0;
    for (const auto& s : stmts) n += std::regex_match(s, sectionRe()) ? 1 : 0;
    return n;
}

// e03 set_section_item(): SECTION line with `item v` (an existing item, ramp included, is replaced).
std::string setSectionItem(const std::string& line, const std::string& item, double v) {
    const auto brace = line.find('{');
    if (brace == std::string::npos) return line + " { " + item + " " + formatG(v) + " }";
    const std::string head = line.substr(0, brace);
    std::string body = line.substr(brace + 1);
    const auto close = body.rfind('}');
    if (close != std::string::npos) body = body.substr(0, close);
    std::vector<std::string> items;
    std::size_t start = 0;
    while (true) {
        const auto semi = body.find(';', start);
        const std::string x = strip(body.substr(start, semi == std::string::npos ? std::string::npos : semi - start));
        if (!x.empty() && !startsWith(x, (item + " ").c_str())) items.push_back(x);
        if (semi == std::string::npos) break;
        start = semi + 1;
    }
    items.push_back(item + " " + formatG(v));
    return head + "{ " + join(items, "; ") + " }";
}

// e03 first_item(): TRACK line with `item` as its first top-level item.
std::string firstItem(const std::string& line, const std::string& item) {
    static const std::regex re(R"(^(TRACK \S+ \{)\s*)");
    std::smatch m;
    if (!std::regex_search(line, m, re)) return line;
    return m.prefix().str() + m[1].str() + " " + item + "; " + m.suffix().str();
}

std::string sectionName(const std::string& line) {
    std::smatch m;
    static const std::regex re(R"(^SECTION\s+(\S+))");
    return std::regex_search(line, m, re) ? m[1].str() : std::string();
}

}  // namespace

std::vector<std::string> splitLines(const std::string& text) {
    std::vector<std::string> out;
    std::string cur;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(text[i]);
        std::size_t extra = 0;
        bool brk = false;
        if (c == '\r') {
            brk = true;
            if (i + 1 < text.size() && text[i + 1] == '\n') extra = 1;
        } else if (c == '\n' || c == '\v' || c == '\f' || c == 0x1c || c == 0x1d || c == 0x1e) {
            brk = true;
        } else if (c == 0xC2 && i + 1 < text.size() && static_cast<unsigned char>(text[i + 1]) == 0x85) {
            brk = true;
            extra = 1;
        } else if (c == 0xE2 && i + 2 < text.size() && static_cast<unsigned char>(text[i + 1]) == 0x80 &&
                   (static_cast<unsigned char>(text[i + 2]) == 0xA8 || static_cast<unsigned char>(text[i + 2]) == 0xA9)) {
            brk = true;
            extra = 2;
        }
        if (brk) {
            out.push_back(cur);
            cur.clear();
            i += extra;
        } else {
            cur += static_cast<char>(c);
        }
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

std::vector<std::string> statements(const std::string& text) {
    std::vector<std::string> out;
    std::string cur;
    long long depth = 0;
    for (const auto& raw : splitLines(text)) {
        const std::string line = strip(raw.substr(0, raw.find("//")));
        if (line.empty()) continue;
        cur = cur.empty() ? line : cur + " " + line;
        for (char ch : line) depth += (ch == '{') - (ch == '}');
        if (depth <= 0) {
            out.push_back(cur);
            cur.clear();
            depth = 0;
        }
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

Result<std::vector<PlanSection>> planSections(const std::string& text) {
    auto secs = sections(statements(text));
    if (!secs) return secs.error();
    std::vector<PlanSection> out;
    long long start = 0;
    for (const auto& s : secs.value()) {
        out.push_back(PlanSection{s.name, s.type, s.bars, start, s.energy});
        start += s.bars;
    }
    return out;
}

std::optional<AblateKind> ablateKindFromName(const std::string& n) {
    if (n == "full") return AblateKind::Full;
    if (n == "flat") return AblateKind::Flat;
    if (n == "looped") return AblateKind::Looped;
    if (n == "no-theme") return AblateKind::NoTheme;
    if (n == "no-register") return AblateKind::NoRegister;
    return std::nullopt;
}

const char* ablateKindName(AblateKind k) {
    switch (k) {
        case AblateKind::Full: return "full";
        case AblateKind::Flat: return "flat";
        case AblateKind::Looped: return "looped";
        case AblateKind::NoTheme: return "no-theme";
        case AblateKind::NoRegister: return "no-register";
    }
    return "full";
}

Result<Ablation> ablate(const std::string& text, AblateKind kind) {
    const auto stmts = statements(text);
    std::vector<std::string> out = stmts;
    if (kind == AblateKind::Flat || kind == AblateKind::Looped) {
        auto secs = sections(stmts);
        if (!secs) return secs.error();
        const auto& s = secs.value();
        if (!s.empty()) {
            long long total = 0;
            for (const auto& x : s) total += x.bars;
            if (kind == AblateKind::Flat) {
                double sum = 0.0;
                for (const auto& x : s) sum += static_cast<double>(x.bars) * x.energy;
                if (total == 0) return Result<Ablation>::fail("mgl.ablate.zero_bars", "flat over sections with 0 bars in total");
                out = replaceSections(stmts, {"SECTION FLAT " + std::to_string(total) + " BARS { TYPE VERSE; ENERGY " + fixed2(sum / static_cast<double>(total)) + " }"});
            } else {
                const Section* pick = &s[0];
                for (const auto& x : s)
                    if (x.type == "VERSE") {
                        pick = &x;
                        break;
                    }
                if (pick->bars == 0) return Result<Ablation>::fail("mgl.ablate.zero_bars", "looped picks SECTION " + pick->name + ", which has 0 bars");
                const long long k = std::max(1LL, static_cast<long long>(std::nearbyint(static_cast<double>(total) / static_cast<double>(pick->bars))));
                std::vector<std::string> loops;
                for (long long i = 0; i < k; ++i) {
                    std::string l = "SECTION LOOP_" + std::to_string(i + 1) + " " + std::to_string(pick->bars) + " BARS " + pick->body;
                    while (!l.empty() && isPySpace(static_cast<unsigned char>(l.back()))) l.pop_back();
                    loops.push_back(l);
                }
                out = replaceSections(stmts, loops);
            }
        }
    } else if (kind == AblateKind::NoTheme) {
        static const std::regex inRe(R"(IN\s+(\S+)\s*\{(.*)\})");
        auto keep = [](const std::string& c) -> std::string {
            if (startsWith(c, "THEME")) return {};
            std::smatch m;
            if (std::regex_match(c, m, inRe)) {
                std::vector<std::string> inner;
                for (const auto& x : clauses(m[2].str()))
                    if (!startsWith(x, "THEME")) inner.push_back(x);
                return inner.empty() ? std::string() : "IN " + m[1].str() + " { " + join(inner, "; ") + " }";
            }
            return c;
        };
        out.clear();
        for (const auto& s : stmts)
            if (!startsWith(s, "THEME")) out.push_back(startsWith(s, "TRACK") ? track(s, keep) : s);
    } else if (kind == AblateKind::NoRegister) {
        out.clear();
        for (const auto& s : stmts)
            out.push_back(startsWith(s, "TRACK") ? track(s, [](const std::string& c) { return startsWith(c, "REGISTER") ? std::string() : c; }) : s);
    }
    Ablation a;
    a.ablated = kind == AblateKind::Full || out != stmts;
    a.sectionsBefore = countSections(stmts);
    a.sectionsAfter = countSections(out);
    a.text = join(out, "\n") + "\n";
    return a;
}

std::optional<PlanParam> planParamFromName(const std::string& n) {
    if (n == "density") return PlanParam::Density;
    if (n == "energy") return PlanParam::Energy;
    if (n == "tension") return PlanParam::Tension;
    if (n == "velocity") return PlanParam::Velocity;
    if (n == "swing") return PlanParam::Swing;
    return std::nullopt;
}

const char* planParamName(PlanParam p) {
    switch (p) {
        case PlanParam::Density: return "density";
        case PlanParam::Energy: return "energy";
        case PlanParam::Tension: return "tension";
        case PlanParam::Velocity: return "velocity";
        case PlanParam::Swing: return "swing";
    }
    return "density";
}

std::string formatG(double v) {
    char buf[64];
    auto r = std::to_chars(buf, buf + sizeof buf, v, std::chars_format::general, 6);
    return std::string(buf, r.ptr);
}

PlanSet planSet(const std::string& text, const PlanSetOptions& o) {
    static const std::regex densityRe(R"(DENSITY [0-9.]+)"), velocityRe(R"(PARAM velocity = [0-9.]+;?\s*)");
    PlanSet r;
    std::vector<std::string> out;
    bool drums = false;
    const std::string v = formatG(o.value);
    int lineNo = 0;
    for (std::string ln : splitLines(text)) {
        ++lineNo;
        const std::string before = ln;
        if (startsWith(ln, "SECTION")) {
            if (!o.section || sectionName(ln) == *o.section) {
                if (o.param == PlanParam::Energy || o.param == PlanParam::Tension)
                    ln = setSectionItem(ln, o.param == PlanParam::Energy ? "ENERGY" : "TENSION", o.value);
                if (o.energy) ln = setSectionItem(ln, "ENERGY", *o.energy);
            }
        } else if (startsWith(ln, "TRACK") && o.param == PlanParam::Density && ln.find("ENGINE ") != std::string::npos) {
            ln = std::regex_replace(ln, densityRe, "DENSITY " + v);
            const auto in = ln.find(" IN ");
            if (ln.substr(0, in).find("DENSITY") == std::string::npos) ln = firstItem(ln, "DENSITY " + v);
        } else if (startsWith(ln, "TRACK") && o.param == PlanParam::Velocity && ln.find("ENGINE drums_") != std::string::npos) {
            drums = true;
            ln = firstItem(std::regex_replace(ln, velocityRe, ""), "PARAM velocity = " + v);
        }
        if (ln != before) r.changed.push_back(PlanChange{lineNo, before, ln});
        out.push_back(ln);
    }
    if (o.probe && o.param == PlanParam::Swing) {
        out.push_back("TRACK E03_SWING { ENGINE groove_swing_riff; ROLE LEAD; PARAM swing = " + v + " }");
        r.probeTrack = "E03_SWING";
    }
    if (o.probe && o.param == PlanParam::Velocity && !drums) {
        out.push_back("TRACK E03_DRUMS { ENGINE drums_rock; ROLE DRUMS; PARAM velocity = " + v + " }");
        r.probeTrack = "E03_DRUMS";
    }
    r.text = join(out, "\n") + "\n";
    return r;
}

}  // namespace mg::mgl::rewrite
