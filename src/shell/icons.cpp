#include "midigenesis/shell/icons.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cmath>
#include <map>
#include <numbers>
#include <optional>

#include "midigenesis/core/json.h"
#include "midigenesis/pianoroll/palette.h"

namespace mg::shell {

namespace detail {
struct EmbeddedIcon {
    const char* file;
    const unsigned char* data;
    std::size_t size;
};
extern const EmbeddedIcon kEmbeddedIcons[];
extern const std::size_t kEmbeddedIconCount;
}  // namespace detail

namespace {

Error iconError(const char* code, std::string msg) { return Error{code, std::move(msg)}; }

// ---- tiny XML-ish tokenizer for the subset: <name attr="v" .../> elements, text and <title> ignored ----
struct Element {
    std::string name;
    std::map<std::string, std::string, std::less<>> attrs;
};

std::optional<std::vector<Element>> elements(std::string_view s) {
    std::vector<Element> out;
    std::size_t i = 0;
    while ((i = s.find('<', i)) != std::string_view::npos) {
        ++i;
        if (i < s.size() && (s[i] == '/' || s[i] == '?' || s[i] == '!')) {
            i = s.find('>', i);
            if (i == std::string_view::npos) return std::nullopt;
            continue;
        }
        Element e;
        while (i < s.size() && (std::isalnum(static_cast<unsigned char>(s[i])) || s[i] == '-')) e.name += s[i++];
        if (e.name.empty()) return std::nullopt;
        for (;;) {
            while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i]))) ++i;
            if (i >= s.size()) return std::nullopt;
            if (s[i] == '>' || s[i] == '/') break;
            std::string key;
            while (i < s.size() && s[i] != '=' && !std::isspace(static_cast<unsigned char>(s[i]))) key += s[i++];
            if (i >= s.size() || s[i] != '=' || i + 1 >= s.size() || s[i + 1] != '"') return std::nullopt;
            i += 2;
            const std::size_t end = s.find('"', i);
            if (end == std::string_view::npos) return std::nullopt;
            e.attrs[key] = std::string(s.substr(i, end - i));
            i = end + 1;
        }
        i = s.find('>', i);
        if (i == std::string_view::npos) return std::nullopt;
        out.push_back(std::move(e));
    }
    return out;
}

std::optional<double> num(std::string_view s) {
    double v = 0;
    const auto r = std::from_chars(s.data(), s.data() + s.size(), v);
    if (r.ec != std::errc() || r.ptr != s.data() + s.size()) return std::nullopt;
    return v;
}

std::optional<double> attrNum(const Element& e, std::string_view k, std::optional<double> fallback = std::nullopt) {
    const auto it = e.attrs.find(k);
    if (it == e.attrs.end()) return fallback;
    return num(it->second);
}

// Arc flattening (W3C SVG 1.1 implementation notes F.6.5, endpoint to centre parameterisation).
void appendArc(std::vector<IconPoint>& pts, IconPoint p0, double rx, double ry, double phiDeg, bool large, bool sweep, IconPoint p1) {
    if (rx == 0 || ry == 0) {
        pts.push_back(p1);
        return;
    }
    rx = std::abs(rx);
    ry = std::abs(ry);
    const double phi = phiDeg * std::numbers::pi / 180.0;
    const double c = std::cos(phi), s = std::sin(phi);
    const double dx = (p0.x - p1.x) / 2, dy = (p0.y - p1.y) / 2;
    const double x1 = c * dx + s * dy, y1 = -s * dx + c * dy;
    const double lambda = (x1 * x1) / (rx * rx) + (y1 * y1) / (ry * ry);
    if (lambda > 1) {
        rx *= std::sqrt(lambda);
        ry *= std::sqrt(lambda);
    }
    double num2 = rx * rx * ry * ry - rx * rx * y1 * y1 - ry * ry * x1 * x1;
    const double den = rx * rx * y1 * y1 + ry * ry * x1 * x1;
    double coef = den == 0 ? 0 : std::sqrt(std::max(0.0, num2 / den));
    if (large == sweep) coef = -coef;
    const double cx1 = coef * (rx * y1 / ry), cy1 = coef * -(ry * x1 / rx);
    const double cx = c * cx1 - s * cy1 + (p0.x + p1.x) / 2, cy = s * cx1 + c * cy1 + (p0.y + p1.y) / 2;
    auto angle = [](double ux, double uy, double vx, double vy) {
        const double a = std::atan2(ux * vy - uy * vx, ux * vx + uy * vy);
        return a;
    };
    const double t1 = angle(1, 0, (x1 - cx1) / rx, (y1 - cy1) / ry);
    double dt = angle((x1 - cx1) / rx, (y1 - cy1) / ry, (-x1 - cx1) / rx, (-y1 - cy1) / ry);
    if (!sweep && dt > 0) dt -= 2 * std::numbers::pi;
    if (sweep && dt < 0) dt += 2 * std::numbers::pi;
    const int steps = std::max(4, static_cast<int>(std::ceil(std::abs(dt) / (std::numbers::pi / 16))));
    for (int k = 1; k <= steps; ++k) {
        const double t = t1 + dt * k / steps;
        const double ex = rx * std::cos(t), ey = ry * std::sin(t);
        pts.push_back({c * ex - s * ey + cx, s * ex + c * ey + cy});
    }
    pts.back() = p1;  // exact end point
}

void appendCircle(std::vector<IconPoint>& pts, double cx, double cy, double r, double fromRad, double toRad, int steps) {
    for (int k = 0; k <= steps; ++k) {
        const double t = fromRad + (toRad - fromRad) * k / steps;
        pts.push_back({cx + r * std::cos(t), cy + r * std::sin(t)});
    }
}

Result<std::vector<IconShape>> parsePath(std::string_view d, const IconShape& style) {
    std::vector<IconShape> out;
    IconShape cur = style;
    IconPoint pos{}, start{};
    std::size_t i = 0;
    auto skip = [&] {
        while (i < d.size() && (std::isspace(static_cast<unsigned char>(d[i])) || d[i] == ',')) ++i;
    };
    auto number = [&]() -> std::optional<double> {
        skip();
        const std::size_t b = i;
        while (i < d.size() && (std::isdigit(static_cast<unsigned char>(d[i])) || d[i] == '.' || d[i] == '-' || d[i] == '+' ||
                                d[i] == 'e' || d[i] == 'E'))
            ++i;
        if (b == i) return std::nullopt;
        return num(d.substr(b, i - b));
    };
    auto flush = [&] {
        if (cur.points.size() >= 2) out.push_back(cur);
        cur = style;
    };
    char cmd = 0;
    for (;;) {
        skip();
        if (i >= d.size()) break;
        if (std::isalpha(static_cast<unsigned char>(d[i]))) cmd = d[i++];
        else if (cmd == 0) return iconError("shell.icon.unsupported", "path data must start with a command");
        switch (cmd) {
            case 'M': {
                auto x = number(), y = number();
                if (!x || !y) return iconError("shell.icon.unsupported", "bad M arguments");
                flush();
                pos = start = {*x, *y};
                cur.points.push_back(pos);
                cmd = 'L';  // further pairs are line-tos
                break;
            }
            case 'L': {
                auto x = number(), y = number();
                if (!x || !y) return iconError("shell.icon.unsupported", "bad L arguments");
                pos = {*x, *y};
                cur.points.push_back(pos);
                break;
            }
            case 'H': {
                auto x = number();
                if (!x) return iconError("shell.icon.unsupported", "bad H argument");
                pos.x = *x;
                cur.points.push_back(pos);
                break;
            }
            case 'V': {
                auto y = number();
                if (!y) return iconError("shell.icon.unsupported", "bad V argument");
                pos.y = *y;
                cur.points.push_back(pos);
                break;
            }
            case 'A': {
                auto rx = number(), ry = number(), rot = number(), la = number(), sw = number(), x = number(), y = number();
                if (!rx || !ry || !rot || !la || !sw || !x || !y || (*la != 0 && *la != 1) || (*sw != 0 && *sw != 1))
                    return iconError("shell.icon.unsupported", "bad A arguments");
                const IconPoint to{*x, *y};
                appendArc(cur.points, pos, *rx, *ry, *rot, *la == 1, *sw == 1, to);
                pos = to;
                break;
            }
            case 'Z':
                cur.closed = true;
                pos = start;
                flush();
                cur.points.push_back(pos);  // a following command continues from the start point
                cmd = 0;
                break;
            default:
                return iconError("shell.icon.unsupported", std::string("path command '") + cmd + "' is outside the subset");
        }
    }
    flush();
    return out;
}

}  // namespace

Result<std::vector<IconShape>> parseIconSvg(std::string_view svg) {
    const auto els = elements(svg);
    if (!els || els->empty() || els->front().name != "svg") return iconError("shell.icon.malformed", "not an svg document");
    const Element& root = els->front();
    if (root.attrs.count("viewBox") == 0 || root.attrs.at("viewBox") != "0 0 16 16")
        return iconError("shell.icon.malformed", "icons use the 16x16 grid (viewBox 0 0 16 16)");
    std::vector<IconShape> out;
    for (std::size_t k = 1; k < els->size(); ++k) {
        const Element& e = (*els)[k];
        if (e.name == "title") continue;
        IconShape style;
        for (const auto& [key, v] : e.attrs) {
            if (key == "fill" || key == "stroke") {
                if (v != "none" && v != "currentColor") return iconError("shell.icon.unsupported", key + "=" + v + " (only none or currentColor)");
            } else if (key == "stroke-width") {
                if (!num(v)) return iconError("shell.icon.unsupported", "stroke-width");
            } else if (key == "stroke-dasharray") {
                std::size_t p = 0;
                std::string_view sv = v;
                while (p < sv.size()) {
                    const std::size_t q = std::min(sv.find(' ', p), sv.size());
                    auto n = num(sv.substr(p, q - p));
                    if (!n || *n < 0) return iconError("shell.icon.unsupported", "stroke-dasharray");
                    style.dash.push_back(*n);
                    p = q + 1;
                }
            } else if (key != "stroke-linecap" && key != "stroke-linejoin" && key != "d" && key != "x" && key != "y" &&
                       key != "width" && key != "height" && key != "rx" && key != "cx" && key != "cy" && key != "r") {
                return iconError("shell.icon.unsupported", "attribute " + key);
            }
        }
        const auto fill = e.attrs.find("fill");
        const auto stroke = e.attrs.find("stroke");
        style.filled = fill != e.attrs.end() && fill->second == "currentColor";
        style.stroked = stroke == e.attrs.end() || stroke->second == "currentColor";
        style.strokeWidth = attrNum(e, "stroke-width", 1.0).value_or(1.0);
        if (e.name == "path") {
            const auto d = e.attrs.find("d");
            if (d == e.attrs.end()) return iconError("shell.icon.unsupported", "path without d");
            auto shapes = parsePath(d->second, style);
            if (!shapes) return shapes.error();
            for (auto& sh : shapes.value()) out.push_back(std::move(sh));
        } else if (e.name == "rect") {
            const auto x = attrNum(e, "x", 0.0), y = attrNum(e, "y", 0.0), w = attrNum(e, "width"), h = attrNum(e, "height"),
                       rx = attrNum(e, "rx", 0.0);
            if (!x || !y || !w || !h || !rx || *w <= 0 || *h <= 0 || *rx < 0) return iconError("shell.icon.unsupported", "rect geometry");
            IconShape sh = style;
            sh.closed = true;
            const double r = std::min({*rx, *w / 2, *h / 2});
            const double pi = std::numbers::pi;
            if (r == 0) {
                sh.points = {{*x, *y}, {*x + *w, *y}, {*x + *w, *y + *h}, {*x, *y + *h}};
            } else {
                appendCircle(sh.points, *x + *w - r, *y + r, r, -pi / 2, 0, 4);
                appendCircle(sh.points, *x + *w - r, *y + *h - r, r, 0, pi / 2, 4);
                appendCircle(sh.points, *x + r, *y + *h - r, r, pi / 2, pi, 4);
                appendCircle(sh.points, *x + r, *y + r, r, pi, 3 * pi / 2, 4);
            }
            out.push_back(std::move(sh));
        } else if (e.name == "circle") {
            const auto cx = attrNum(e, "cx"), cy = attrNum(e, "cy"), r = attrNum(e, "r");
            if (!cx || !cy || !r || *r <= 0) return iconError("shell.icon.unsupported", "circle geometry");
            IconShape sh = style;
            sh.closed = true;
            appendCircle(sh.points, *cx, *cy, *r, 0, 2 * std::numbers::pi, 32);
            sh.points.pop_back();
            out.push_back(std::move(sh));
        } else {
            return iconError("shell.icon.unsupported", "element <" + e.name + ">");
        }
    }
    if (out.empty()) return iconError("shell.icon.empty", "no drawable shape");
    return out;
}

std::string_view embeddedIconFile(std::string_view file) {
    for (std::size_t i = 0; i < detail::kEmbeddedIconCount; ++i)
        if (file == detail::kEmbeddedIcons[i].file)
            return {reinterpret_cast<const char*>(detail::kEmbeddedIcons[i].data), detail::kEmbeddedIcons[i].size};
    return {};
}

const std::vector<IconSpec>& builtinIcons() {
    static const std::vector<IconSpec> icons = [] {
        std::vector<IconSpec> out;
        const auto tokens = Json::parse(roll::TrackPalette::embeddedTokens());
        if (!tokens) return out;
        const Json& section = tokens.value()["icons"];
        if (!section.isObject()) return out;
        for (const auto& [id, entry] : section.asObject()) {
            IconSpec spec;
            spec.id = id;
            spec.file = entry["file"].asString();
            spec.meaning = entry["meaning"].asString();
            auto shapes = parseIconSvg(embeddedIconFile(spec.file));
            if (shapes.ok()) spec.shapes = shapes.value();
            out.push_back(std::move(spec));
        }
        return out;
    }();
    return icons;
}

const IconSpec* findIcon(std::string_view id) {
    for (const auto& i : builtinIcons())
        if (i.id == id) return &i;
    return nullptr;
}

const std::vector<IconUse>& shellIconUses() {
    // Studio 2.0 transport buttons (object names); the header save state uses saveStateIcon().
    static const std::vector<IconUse> k{{"transportPlay", "play"}, {"transportStop", "stop"}, {"transportLoop", "loop"}};
    return k;
}

std::string_view saveStateIcon(std::string_view id) {
    if (id == "saved" || id == "saved_to_file") return "saved";
    if (id == "saving") return "saving";
    if (id == "not_saved") return "not-saved";
    if (id == "save_failed") return "save-failed";
    if (id == "read_only") return "lock";
    return {};
}

std::vector<bool> iconMask(const IconSpec& icon) {
    // Points on the outlines and the stroke centre lines sampled densely, marked on a 32x32 grid (0.5 unit cells).
    std::vector<bool> m(32 * 32, false);
    auto mark = [&](double x, double y) {
        const int cx = std::clamp(static_cast<int>(x * 2), 0, 31), cy = std::clamp(static_cast<int>(y * 2), 0, 31);
        m[static_cast<std::size_t>(cy * 32 + cx)] = true;
    };
    for (const auto& sh : icon.shapes) {
        const std::size_t n = sh.points.size();
        for (std::size_t k = 0; k + 1 < n + (sh.closed ? 1 : 0); ++k) {
            const IconPoint a = sh.points[k], b = sh.points[(k + 1) % n];
            for (int t = 0; t <= 16; ++t) mark(a.x + (b.x - a.x) * t / 16.0, a.y + (b.y - a.y) * t / 16.0);
        }
        if (sh.filled) {
            double minX = 16, minY = 16, maxX = 0, maxY = 0;
            for (const auto& p : sh.points) {
                minX = std::min(minX, p.x), minY = std::min(minY, p.y), maxX = std::max(maxX, p.x), maxY = std::max(maxY, p.y);
            }
            for (double y = minY; y <= maxY; y += 0.5)
                for (double x = minX; x <= maxX; x += 0.5) mark(x, y);
        }
    }
    return m;
}

}  // namespace mg::shell
