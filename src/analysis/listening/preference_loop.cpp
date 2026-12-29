// Owner preference loop (MG-632). See include/midigenesis/analysis/preference_loop.h.
// Package planning: Euler orientation of the non-repeated pairs gives every variant side-A and side-B counts that differ
// by at most 1 (a repeated pair and its side-swapped repeat add one A and one B to each of its variants) (a virtual vertex joins the odd-degree vertices; orienting edges along an Euler circuit balances in- and
// out-degree, and dropping the virtual edges changes each real vertex by at most 1). Repeats are chosen from a seeded
// permutation and shown with sides swapped. The order is a seeded shuffle re-drawn until no two adjacent trials share a
// pair and every repeat is at least kMinRepeatGap after its original; a constructive fallback is tried before refusing.
// Pure C++20 with std::filesystem for package writing; no Qt, no network.
#include "midigenesis/analysis/preference_loop.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <numeric>
#include <set>
#include <system_error>

#include "midigenesis/core/output_files.h"
#include "midigenesis/core/paths.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/random.h"

namespace mg::pref {

namespace fs = std::filesystem;

namespace {

Error fail(std::string code, std::string message) { return Error{std::move(code), std::move(message)}; }

bool validId(const std::string& id) {
    if (id.empty() || id.size() > kMaxIdLength) return false;
    for (unsigned char c : id)
        if (!(std::isalnum(c) || c == '.' || c == '_' || c == ':' || c == '@' || c == '-')) return false;
    return true;
}

std::string pairKey(const std::string& a, const std::string& b) { return a < b ? a + "\x1f" + b : b + "\x1f" + a; }

std::string hex16(std::uint64_t v) {
    char buf[17];
    std::snprintf(buf, sizeof buf, "%016llx", static_cast<unsigned long long>(v));
    return buf;
}

std::string fmt3(double v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.3f", v);
    return buf;
}

std::string lowerExt(const std::string& clip) {
    std::string e = fs::path(clip).extension().string();
    for (auto& c : e) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (e.size() > 16) e.clear();
    for (char c : e)
        if (!(std::isalnum(static_cast<unsigned char>(c)) || c == '.')) return {};
    return e;
}

// Orients every edge (index into `edges`) so that |out - in| <= 1 per vertex. Hierholzer on the graph plus a virtual
// vertex `n` joined to every odd-degree vertex. Returns, per edge, true when it is oriented first -> second.
std::vector<bool> eulerOrientation(std::size_t n, const std::vector<std::pair<std::size_t, std::size_t>>& edges, RandomStream& rng) {
    std::vector<std::pair<std::size_t, std::size_t>> all = edges;
    std::vector<int> degree(n, 0);
    for (const auto& e : edges) {
        ++degree[e.first];
        ++degree[e.second];
    }
    for (std::size_t v = 0; v < n; ++v)
        if (degree[v] % 2 != 0) all.push_back({v, n});
    std::vector<std::vector<std::size_t>> adj(n + 1);
    for (std::size_t i = 0; i < all.size(); ++i) {
        adj[all[i].first].push_back(i);
        adj[all[i].second].push_back(i);
    }
    for (auto& list : adj)  // seeded adjacency order: reproducible, varies with the seed
        for (std::size_t i = list.size(); i > 1; --i) std::swap(list[i - 1], list[static_cast<std::size_t>(rng.below(i))]);
    std::vector<bool> used(all.size(), false), forward(all.size(), true);
    std::vector<std::size_t> next(n + 1, 0);
    for (std::size_t start = 0; start <= n; ++start) {
        // Iterative Hierholzer: orient each edge in the direction it is first traversed.
        std::vector<std::size_t> stack{start};
        while (!stack.empty()) {
            const std::size_t v = stack.back();
            while (next[v] < adj[v].size() && used[adj[v][next[v]]]) ++next[v];
            if (next[v] == adj[v].size()) {
                stack.pop_back();
                continue;
            }
            const std::size_t e = adj[v][next[v]];
            used[e] = true;
            forward[e] = all[e].first == v;
            stack.push_back(all[e].first == v ? all[e].second : all[e].first);
        }
    }
    forward.resize(edges.size());
    return forward;
}

bool orderOk(const std::vector<LoopTrial>& t, const std::vector<std::size_t>& order, const std::vector<std::size_t>& originalOf,
             std::vector<std::size_t>& pos) {
    for (std::size_t i = 0; i < order.size(); ++i) pos[order[i]] = i;
    for (std::size_t i = 1; i < order.size(); ++i)
        if (pairKey(t[order[i]].a, t[order[i]].b) == pairKey(t[order[i - 1]].a, t[order[i - 1]].b)) return false;
    for (std::size_t k = 0; k < t.size(); ++k)
        if (originalOf[k] != k && (pos[k] < pos[originalOf[k]] || pos[k] - pos[originalOf[k]] < static_cast<std::size_t>(kMinRepeatGap)))
            return false;
    return true;
}

void shuffle(std::vector<std::size_t>& v, RandomStream& rng) {
    for (std::size_t i = v.size(); i > 1; --i) std::swap(v[i - 1], v[static_cast<std::size_t>(rng.below(i))]);
}

void finish(LoopPackage& p) {
    p.sideA.clear();
    p.sideB.clear();
    for (const auto& v : p.variants) {
        p.sideA[v.id] = 0;
        p.sideB[v.id] = 0;
    }
    for (const auto& t : p.trials) {
        ++p.sideA[t.a];
        ++p.sideB[t.b];
    }
    p.maxSideImbalance = 0;
    for (const auto& v : p.variants) p.maxSideImbalance = std::max(p.maxSideImbalance, std::abs(p.sideA[v.id] - p.sideB[v.id]));
    p.minRepeatGap = 0;
    for (const auto& t : p.trials)
        if (t.repeatOf != 0) p.minRepeatGap = p.minRepeatGap == 0 ? t.trial - t.repeatOf : std::min(p.minRepeatGap, t.trial - t.repeatOf);
}

std::string canonicalContent(const LoopPackage& p) {
    std::string s = std::to_string(p.seed) + "\n";
    for (const auto& v : p.variants) s += v.id + "\n";
    for (const auto& t : p.trials) s += std::to_string(t.trial) + "," + t.a + "," + t.b + "," + std::to_string(t.repeatOf) + "\n";
    return s;
}

std::string trimCell(std::string s) {
    auto ws = [](unsigned char c) { return c == ' ' || c == '\t' || c == '\r'; };
    while (!s.empty() && ws(static_cast<unsigned char>(s.back()))) s.pop_back();
    std::size_t i = 0;
    while (i < s.size() && ws(static_cast<unsigned char>(s[i]))) ++i;
    s = s.substr(i);
    if (s.size() >= 2 && s.front() == '"' && s.back() == '"') s = s.substr(1, s.size() - 2);
    return s;
}

std::vector<std::string> splitCsv(const std::string& line) {
    std::vector<std::string> out;
    std::string cur;
    bool quoted = false;
    for (char c : line) {
        if (c == '"') quoted = !quoted;
        if (c == ',' && !quoted) {
            out.push_back(trimCell(cur));
            cur.clear();
        } else {
            cur += c;
        }
    }
    out.push_back(trimCell(cur));
    return out;
}

std::string lower(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

std::string pathKey(const fs::path& p) {
    std::string s = lower(p.generic_string());
    while (s.size() > 1 && s.back() == '/') s.pop_back();
    return s;
}

}  // namespace

std::string LoopPackage::clipName(int trial, char side) const {
    char buf[32];
    std::snprintf(buf, sizeof buf, "trial%03d_%c", trial, side);
    std::string ext;
    const LoopTrial* t = (trial >= 1 && static_cast<std::size_t>(trial) <= trials.size()) ? &trials[static_cast<std::size_t>(trial - 1)] : nullptr;
    if (t) {
        const std::string& vid = side == 'A' ? t->a : t->b;
        for (const auto& v : variants)
            if (v.id == vid) ext = lowerExt(v.clip);
    }
    return buf + ext;
}

Result<LoopPackage> planListeningPackage(const LoopDesign& d) {
    const std::size_t n = d.variants.size();
    if (n < 2 || n > kMaxLoopVariants) return fail("pref.loop.variants", "a listening package needs 2 to 32 variants");
    std::map<std::string, std::size_t> index;
    for (std::size_t i = 0; i < n; ++i) {
        const auto& v = d.variants[i];
        if (!validId(v.id)) return fail("pref.loop.variants", "variant ids are 1..128 characters of letters, digits and . _ : @ -");
        if (v.clip.empty()) return fail("pref.loop.variants", "variant " + v.id + " has no clip");
        if (!index.emplace(v.id, i).second) return fail("pref.loop.variants", "variant " + v.id + " is listed twice");
    }
    std::vector<std::pair<std::size_t, std::size_t>> edges;
    if (d.pairs.empty()) {
        for (std::size_t i = 0; i < n; ++i)
            for (std::size_t k = i + 1; k < n; ++k) edges.push_back({i, k});
    } else {
        std::set<std::string> seen;
        for (const auto& [a, b] : d.pairs) {
            auto ia = index.find(a), ib = index.find(b);
            if (ia == index.end() || ib == index.end()) return fail("pref.loop.pairs", "a pair names an unknown variant");
            if (a == b) return fail("pref.loop.pairs", "a variant cannot be paired with itself");
            if (!seen.insert(pairKey(a, b)).second) return fail("pref.loop.pairs", "the pair " + a + " / " + b + " is listed twice");
            edges.push_back({ia->second, ib->second});
        }
    }
    if (d.repeats > edges.size()) return fail("pref.loop.repeats", "there cannot be more repeated pairs than pairs");
    if (edges.size() + d.repeats > kMaxLoopTrials)
        return fail(edges.size() > kMaxLoopTrials ? "pref.loop.pairs" : "pref.loop.repeats", "a package holds at most 200 trials; list fewer pairs");

    RandomStream rng(d.seed);
    // Repeated pairs are chosen first: an original and its side-swapped repeat add one A and one B to each of its two
    // variants, so only the other pairs need the Euler orientation for |A - B| <= 1.
    std::vector<bool> repeated(edges.size(), false);
    std::vector<std::size_t> repeatEdges;
    {
        std::vector<std::size_t> perm(edges.size());
        std::iota(perm.begin(), perm.end(), std::size_t{0});
        shuffle(perm, rng);
        for (std::size_t r = 0; r < d.repeats; ++r) {
            repeated[perm[r]] = true;
            repeatEdges.push_back(perm[r]);
        }
    }
    std::vector<std::pair<std::size_t, std::size_t>> rest;
    std::vector<std::size_t> restIndex;
    for (std::size_t i = 0; i < edges.size(); ++i)
        if (!repeated[i]) {
            rest.push_back(edges[i]);
            restIndex.push_back(i);
        }
    const auto restForward = eulerOrientation(n, rest, rng);
    std::vector<bool> forward(edges.size(), true);
    for (std::size_t k = 0; k < rest.size(); ++k) forward[restIndex[k]] = restForward[k];
    for (std::size_t e : repeatEdges) forward[e] = rng.below(2) == 0;
    std::vector<LoopTrial> trials;
    for (std::size_t i = 0; i < edges.size(); ++i) {
        const auto& v1 = d.variants[edges[i].first].id;
        const auto& v2 = d.variants[edges[i].second].id;
        trials.push_back(LoopTrial{0, forward[i] ? v1 : v2, forward[i] ? v2 : v1, 0});
    }
    std::vector<std::size_t> originalOf(trials.size());
    std::iota(originalOf.begin(), originalOf.end(), std::size_t{0});
    for (std::size_t e : repeatEdges) {
        const LoopTrial o = trials[e];
        trials.push_back(LoopTrial{0, o.b, o.a, 0});
        originalOf.push_back(e);
    }
    std::vector<std::size_t> order(trials.size()), pos(trials.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    bool ok = false;
    for (int attempt = 0; attempt < 2000 && !ok; ++attempt) {
        shuffle(order, rng);
        ok = orderOk(trials, order, originalOf, pos);
    }
    if (!ok) {
        // Constructive fallback: originals first, repeats after, each part re-drawn for adjacency.
        std::vector<std::size_t> orig(edges.size()), rep;
        std::iota(orig.begin(), orig.end(), std::size_t{0});
        for (std::size_t k = edges.size(); k < trials.size(); ++k) rep.push_back(k);
        for (int attempt = 0; attempt < 2000 && !ok; ++attempt) {
            shuffle(orig, rng);
            shuffle(rep, rng);
            order = orig;
            order.insert(order.end(), rep.begin(), rep.end());
            ok = orderOk(trials, order, originalOf, pos);
        }
    }
    if (!ok) return fail("pref.loop.repeats", "the repeated pairs cannot be spaced at least 2 trials apart without repeating a pair back to back; use fewer repeats or more pairs");
    LoopPackage p;
    p.seed = d.seed;
    p.variants = d.variants;
    for (std::size_t i = 0; i < order.size(); ++i) {
        LoopTrial t = trials[order[i]];
        t.trial = static_cast<int>(i + 1);
        if (originalOf[order[i]] != order[i]) t.repeatOf = static_cast<int>(pos[originalOf[order[i]]] + 1);
        p.trials.push_back(std::move(t));
    }
    finish(p);
    p.id = "lp-" + hex16(fnv1a64(canonicalContent(p)));
    return p;
}

Json loopKeyJson(const LoopPackage& p) {
    Json j = Json::object();
    j["schema"] = Json(kLoopKeySchema);
    j["id"] = Json(p.id);
    j["seed"] = Json(static_cast<std::int64_t>(p.seed));
    j["note"] = Json("answer key: keep outside the listening folder");
    Json vs = Json::array();
    for (const auto& v : p.variants) {
        Json o = Json::object();
        o["id"] = Json(v.id);
        o["clip"] = Json(v.clip);
        vs.push(std::move(o));
    }
    j["variants"] = std::move(vs);
    Json ts = Json::array();
    for (const auto& t : p.trials) {
        Json o = Json::object();
        o["trial"] = Json(t.trial);
        o["a"] = Json(t.a);
        o["b"] = Json(t.b);
        o["repeatOf"] = Json(t.repeatOf);
        ts.push(std::move(o));
    }
    j["trials"] = std::move(ts);
    return j;
}

Result<LoopPackage> parseLoopKey(std::string_view text) {
    auto bad = [](const std::string& m) { return fail("pref.loop.key", "answer key: " + m); };
    if (text.size() > kMaxLoopTextBytes) return bad("larger than 16 MiB");
    auto j = Json::parse(text);
    if (!j.ok() || !j.value().isObject()) return bad("not a JSON object");
    const Json& k = j.value();
    if (k["schema"].asString() != kLoopKeySchema) return bad("schema is not mg.listening.key/1");
    LoopPackage p;
    p.id = k["id"].asString();
    if (p.id.size() != 19 || p.id.rfind("lp-", 0) != 0 || p.id.find_first_not_of("0123456789abcdef", 3) != std::string::npos)
        return bad("id must be lp- and 16 hex digits");
    if (!k["seed"].isInt() || k["seed"].asInt() < 0) return bad("seed must be a non-negative integer");
    p.seed = static_cast<std::uint64_t>(k["seed"].asInt());
    if (!k["variants"].isArray() || !k["trials"].isArray()) return bad("variants and trials must be arrays");
    std::set<std::string> ids;
    for (const auto& v : k["variants"].asArray()) {
        if (!v.isObject() || !validId(v["id"].asString()) || v["clip"].asString().empty()) return bad("every variant needs a valid id and a clip");
        if (!ids.insert(v["id"].asString()).second) return bad("variant listed twice");
        p.variants.push_back({v["id"].asString(), v["clip"].asString()});
    }
    if (p.variants.size() < 2 || p.variants.size() > kMaxLoopVariants) return bad("2 to 32 variants");
    const auto& ts = k["trials"].asArray();
    if (ts.empty() || ts.size() > kMaxLoopTrials) return bad("1 to 200 trials");
    for (std::size_t i = 0; i < ts.size(); ++i) {
        const auto& t = ts[i];
        if (!t.isObject() || t["trial"].asInt(-1) != static_cast<std::int64_t>(i + 1)) return bad("trials must be numbered 1..N in order");
        LoopTrial lt{static_cast<int>(i + 1), t["a"].asString(), t["b"].asString(), static_cast<int>(t["repeatOf"].asInt(-1))};
        if (!ids.count(lt.a) || !ids.count(lt.b) || lt.a == lt.b) return bad("trial " + std::to_string(i + 1) + " names an unknown or the same variant");
        if (lt.repeatOf < 0 || lt.repeatOf >= lt.trial) return bad("trial " + std::to_string(i + 1) + " has an invalid repeatOf");
        if (lt.repeatOf > 0) {
            const auto& o = p.trials[static_cast<std::size_t>(lt.repeatOf - 1)];
            if (o.repeatOf != 0 || pairKey(o.a, o.b) != pairKey(lt.a, lt.b)) return bad("trial " + std::to_string(i + 1) + " does not repeat its original pair");
        }
        p.trials.push_back(std::move(lt));
    }
    finish(p);
    return p;
}

std::string blankSheetCsv(const LoopPackage& p) {
    std::string s = std::string(kLoopSheetMagic) + "\n";
    s += "package," + p.id + "\n";
    s += "provenance,\n";
    s += "# Write A, B or = (or same) in the choice column for each trial; leave blank to skip.\n";
    s += "# Set provenance to owner-run if you filled this sheet yourself (synthetic-test is for generated fixtures).\n";
    s += "trial,clip_a,clip_b,choice\n";
    for (const auto& t : p.trials) s += std::to_string(t.trial) + "," + p.clipName(t.trial, 'A') + "," + p.clipName(t.trial, 'B') + ",\n";
    return s;
}

bool pathInsideFolder(const std::string& path, const std::string& dir) {
    std::error_code ec;
    fs::path a = fs::weakly_canonical(fs::absolute(fs::path(path), ec), ec);
    if (ec) a = fs::absolute(fs::path(path)).lexically_normal();
    std::error_code ec2;
    fs::path b = fs::weakly_canonical(fs::absolute(fs::path(dir), ec2), ec2);
    if (ec2) b = fs::absolute(fs::path(dir)).lexically_normal();
    // Element-wise, case-insensitive (Windows paths are case-insensitive).
    auto ai = a.begin();
    for (auto bi = b.begin(); bi != b.end(); ++bi) {
        if (bi->empty()) continue;  // trailing separator
        if (ai == a.end()) return false;
        if (pathKey(*ai) != pathKey(*bi)) return false;
        ++ai;
    }
    return true;
}

Status writeListeningPackage(const LoopPackage& p, const std::string& listeningDir, const std::string& keyPath) {
    if (listeningDir.empty() || keyPath.empty()) return fail("pref.loop.io", "the listening folder and the key path are required");
    if (pathInsideFolder(keyPath, listeningDir))
        return fail("pref.loop.key_inside", "the answer key must be written outside the listening folder");
    const fs::path dir(listeningDir);
    std::error_code ec;
    if (fs::exists(dir / kLoopSheetName, ec)) return fail("pref.loop.exists", "the listening folder already holds a sheet; choose a new folder");
    if (fs::exists(fs::path(keyPath), ec)) return fail("pref.loop.exists", "the key file already exists; choose a new key path");
    std::map<std::string, std::uintmax_t> sizes;
    for (const auto& v : p.variants) {
        const fs::path src(v.clip);
        if (!fs::is_regular_file(src, ec)) return fail("pref.loop.clip", "clip of " + v.id + " is missing or not a regular file");
        const auto size = fs::file_size(src, ec);
        if (ec || size == 0 || size > kMaxLoopClipBytes) return fail("pref.loop.clip", "clip of " + v.id + " must hold 1 byte to 512 MiB");
        sizes[v.id] = size;
    }
    std::vector<NamedFile> made, read;  // MG-4755: a clip that lies in the listening folder under the name of a trial clip
    for (const auto& t : p.trials)
        for (char side : {'A', 'B'}) made.push_back({"a trial clip", pathToUtf8(dir / p.clipName(t.trial, side))});
    for (const auto& v : p.variants) read.push_back({"the clip of " + v.id, pathToUtf8(fs::path(v.clip))});
    if (const auto clash = outputClash(made, read); !clash.empty()) return fail("pref.loop.same_file", clash);
    fs::create_directories(dir, ec);
    if (ec) return fail("pref.loop.io", "cannot create the listening folder: " + ec.message());
    for (const auto& t : p.trials) {
        for (char side : {'A', 'B'}) {
            const std::string& id = side == 'A' ? t.a : t.b;
            const LoopVariant* v = nullptr;
            for (const auto& x : p.variants)
                if (x.id == id) v = &x;
            if (!v) return fail("pref.loop.clip", "trial names an unknown variant");
            const fs::path dst = dir / p.clipName(t.trial, side);
            fs::copy_file(fs::path(v->clip), dst, fs::copy_options::overwrite_existing, ec);
            if (ec) return fail("pref.loop.io", "cannot copy a clip: " + ec.message());
            if (fs::file_size(dst, ec) != sizes[id] || ec) return fail("pref.loop.clip", "a copied clip differs in size from its source");
        }
    }
    const fs::path key(keyPath);
    if (key.has_parent_path()) fs::create_directories(key.parent_path(), ec);
    if (auto s = writeTextAtomic(keyPath, loopKeyJson(p).dump(1), false); !s.ok()) return fail("pref.loop.io", s.error().message);
    if (auto s = writeTextAtomic((dir / kLoopSheetName).string(), blankSheetCsv(p), false); !s.ok()) return fail("pref.loop.io", s.error().message);
    return okStatus();
}

std::size_t ListeningSheet::rated() const {
    return static_cast<std::size_t>(std::count_if(choices.begin(), choices.end(), [](SheetChoice c) { return c != SheetChoice::None; }));
}

Result<ListeningSheet> parseListeningSheet(const LoopPackage& p, std::string_view csv) {
    auto bad = [](const std::string& m) { return fail("pref.loop.sheet", "listening sheet: " + m); };
    if (csv.size() > kMaxLoopTextBytes) return bad("larger than 16 MiB");
    std::string text(csv);
    if (text.rfind("\xEF\xBB\xBF", 0) == 0) text = text.substr(3);
    std::vector<std::string> lines;
    {
        std::string cur;
        for (char c : text) {
            if (c == '\n') {
                lines.push_back(cur);
                cur.clear();
            } else if (c != '\r') {
                cur += c;
            }
        }
        if (!cur.empty()) lines.push_back(cur);
    }
    ListeningSheet s;
    s.choices.assign(p.trials.size(), SheetChoice::None);
    std::vector<bool> seen(p.trials.size(), false);
    bool magic = false, header = false, havePackage = false, haveProvenance = false;
    for (std::size_t ln = 0; ln < lines.size(); ++ln) {
        const std::string& raw = lines[ln];
        const std::string t = trimCell(raw);
        if (!magic) {
            if (t.empty()) continue;
            if (t != kLoopSheetMagic) return bad("the first line must be \"" + std::string(kLoopSheetMagic) + "\"");
            magic = true;
            continue;
        }
        if (t.empty() || t[0] == '#') continue;
        auto cells = splitCsv(raw);
        while (cells.size() > 1 && cells.back().empty()) cells.pop_back();
        const std::string first = lower(cells[0]);
        if (!header) {
            if (first == "package") {
                s.packageId = cells.size() > 1 ? cells[1] : "";
                havePackage = true;
            } else if (first == "provenance") {
                s.provenance = cells.size() > 1 ? lower(cells[1]) : "";
                haveProvenance = true;
            } else if (first == "trial") {
                header = true;
            } else {
                return bad("unexpected line " + std::to_string(ln + 1));
            }
            continue;
        }
        if (cells.empty() || first.empty() || first.find_first_not_of("0123456789") != std::string::npos || first.size() > 4)
            return bad("line " + std::to_string(ln + 1) + " does not start with a trial number");
        const std::size_t trial = static_cast<std::size_t>(std::stoul(first));
        if (trial < 1 || trial > p.trials.size()) return bad("trial " + first + " is not in this package");
        if (seen[trial - 1]) return bad("trial " + first + " appears twice");
        seen[trial - 1] = true;
        const std::string c = cells.size() > 3 ? lower(cells[3]) : "";
        if (c.empty()) s.choices[trial - 1] = SheetChoice::None;
        else if (c == "a") s.choices[trial - 1] = SheetChoice::A;
        else if (c == "b") s.choices[trial - 1] = SheetChoice::B;
        else if (c == "=" || c == "same") s.choices[trial - 1] = SheetChoice::Same;
        else return bad("trial " + first + ": choice must be A, B, = or same (or blank), not \"" + cells[3] + "\"");
    }
    if (!magic) return bad("the first line must be \"" + std::string(kLoopSheetMagic) + "\"");
    if (!havePackage || !haveProvenance || !header) return bad("package, provenance and the trial header are required");
    if (s.packageId != p.id) return bad("it belongs to package " + s.packageId + ", not " + p.id);
    for (std::size_t i = 0; i < seen.size(); ++i)
        if (!seen[i]) return bad("trial " + std::to_string(i + 1) + " is missing");
    if (s.rated() > 0 && s.provenance != kProvenanceOwnerRun && s.provenance != kProvenanceSyntheticTest)
        return fail("pref.loop.provenance", "set provenance to owner-run (you filled the sheet) or synthetic-test (a generated fixture)");
    if (s.provenance != "" && s.provenance != kProvenanceOwnerRun && s.provenance != kProvenanceSyntheticTest)
        return fail("pref.loop.provenance", "provenance must be owner-run or synthetic-test");
    return s;
}

std::string syntheticSheetCsv(const LoopPackage& p, const std::map<std::string, double>& trueStrengths, std::uint64_t seed) {
    std::string s = blankSheetCsv(p);
    const std::string blankProv = "provenance,\n";
    s.replace(s.find(blankProv), blankProv.size(), std::string("provenance,") + kProvenanceSyntheticTest + "\n");
    RandomStream rng(seed);
    auto strength = [&](const std::string& id) {
        auto it = trueStrengths.find(id);
        return it == trueStrengths.end() ? 0.0 : it->second;
    };
    std::string out;
    std::size_t start = 0;
    while (start < s.size()) {
        std::size_t end = s.find('\n', start);
        std::string line = s.substr(start, end - start);
        start = end + 1;
        if (!line.empty() && std::isdigit(static_cast<unsigned char>(line[0]))) {
            const std::size_t trial = static_cast<std::size_t>(std::stoul(line.substr(0, line.find(','))));
            const auto& t = p.trials[trial - 1];
            const double pa = 1.0 / (1.0 + std::exp(strength(t.b) - strength(t.a)));
            line += rng.uniform() < pa ? "A" : "B";
        }
        out += line + "\n";
    }
    return out;
}

std::vector<Comparison> sheetComparisons(const LoopPackage& p, const ListeningSheet& sheet) {
    std::vector<Comparison> out;
    const Provenance prov = sheet.provenance == kProvenanceOwnerRun ? Provenance::User : Provenance::Synthetic;
    for (std::size_t i = 0; i < p.trials.size() && i < sheet.choices.size(); ++i) {
        const auto c = sheet.choices[i];
        if (c == SheetChoice::None) continue;
        out.push_back(Comparison{p.trials[i].a, p.trials[i].b, c == SheetChoice::A ? 1 : (c == SheetChoice::B ? -1 : 0), "", prov});
    }
    return out;
}

Result<LoopResult> rankListeningSheet(const LoopPackage& p, const ListeningSheet& sheet, const FitOptions& options) {
    if (sheet.packageId != p.id) return fail("pref.loop.sheet", "the sheet belongs to package " + sheet.packageId + ", not " + p.id);
    if (sheet.choices.size() != p.trials.size()) return fail("pref.loop.sheet", "the sheet has a different number of trials than the key");
    LoopResult r;
    r.packageId = p.id;
    r.trials = p.trials.size();
    r.rated = sheet.rated();
    r.provenance = r.rated > 0 ? sheet.provenance : "";
    r.ownerListening = r.rated > 0 && sheet.provenance == kProvenanceOwnerRun;
    r.synthetic = r.rated > 0 && sheet.provenance == kProvenanceSyntheticTest;
    auto winner = [&](std::size_t i) -> std::string {
        const auto c = sheet.choices[i];
        return c == SheetChoice::A ? p.trials[i].a : (c == SheetChoice::B ? p.trials[i].b : std::string("="));
    };
    for (std::size_t i = 0; i < p.trials.size(); ++i) {
        const auto c = sheet.choices[i];
        if (c == SheetChoice::A || c == SheetChoice::B) {
            ++r.decisive;
            if (c == SheetChoice::A) ++r.sideAChosen;
        }
        if (p.trials[i].repeatOf == 0) continue;
        ++r.repeats;
        const std::size_t o = static_cast<std::size_t>(p.trials[i].repeatOf - 1);
        if (c == SheetChoice::None || sheet.choices[o] == SheetChoice::None) continue;
        ++r.repeatsRated;
        if (winner(i) == winner(o)) ++r.consistent;
    }
    if (r.repeatsRated > 0) r.consistencyRate = static_cast<double>(r.consistent) / static_cast<double>(r.repeatsRated);
    if (r.decisive > 0) r.sideARate = static_cast<double>(r.sideAChosen) / static_cast<double>(r.decisive);
    auto fit = fitBradleyTerry(sheetComparisons(p, sheet), options);
    if (!fit.ok()) return fit.error();
    r.fit = std::move(fit).take();
    // Compared variants by strength (fit order: strength desc, then id), then the others in package order.
    double z = 0.0;
    for (const auto& s : r.fit.ranking) z += std::exp(s.strength);
    std::set<std::string> placed;
    for (const auto& s : r.fit.ranking) {
        VariantWeight w;
        w.id = s.id;
        w.compared = true;
        w.strength = s.strength;
        w.standardError = s.standardError;
        w.comparisons = s.comparisons;
        w.preferredOverAverage = 1.0 / (1.0 + std::exp(-s.strength));
        w.weight = std::exp(s.strength) / z;
        placed.insert(s.id);
        r.ranking.push_back(std::move(w));
    }
    for (const auto& v : p.variants)
        if (!placed.count(v.id)) r.ranking.push_back(VariantWeight{0, v.id, false, std::nullopt, std::nullopt, 0, std::nullopt, std::nullopt});
    for (std::size_t i = 0; i < r.ranking.size(); ++i) r.ranking[i].position = i + 1;
    return r;
}

Json loopResultJson(const LoopResult& r) {
    auto opt = [](const std::optional<double>& v) { return v ? Json(*v) : Json(nullptr); };
    Json j = Json::object();
    j["schema"] = Json(kLoopRankSchema);
    j["package"] = Json(r.packageId);
    j["provenance"] = Json(r.provenance);
    j["ownerListening"] = Json(r.ownerListening);
    j["synthetic"] = Json(r.synthetic);
    j["trials"] = Json(static_cast<std::int64_t>(r.trials));
    j["rated"] = Json(static_cast<std::int64_t>(r.rated));
    j["repeats"] = Json(static_cast<std::int64_t>(r.repeats));
    j["repeatsRated"] = Json(static_cast<std::int64_t>(r.repeatsRated));
    j["consistent"] = Json(static_cast<std::int64_t>(r.consistent));
    j["consistencyRate"] = opt(r.consistencyRate);
    j["decisive"] = Json(static_cast<std::int64_t>(r.decisive));
    j["sideAChosen"] = Json(static_cast<std::int64_t>(r.sideAChosen));
    j["sideARate"] = opt(r.sideARate);
    j["dataLabel"] = Json(r.fit.dataLabel);
    j["sufficiency"] = Json(r.fit.sufficiency);
    j["connected"] = Json(r.fit.connected);
    Json reasons = Json::array();
    for (const auto& s : r.fit.reasons) reasons.push(Json(s));
    j["reasons"] = std::move(reasons);
    Json rows = Json::array();
    for (const auto& w : r.ranking) {
        Json o = Json::object();
        o["position"] = Json(static_cast<std::int64_t>(w.position));
        o["id"] = Json(w.id);
        o["compared"] = Json(w.compared);
        o["strength"] = opt(w.strength);
        o["standardError"] = opt(w.standardError);
        o["comparisons"] = Json(w.comparisons);
        o["preferredOverAverage"] = opt(w.preferredOverAverage);
        o["weight"] = opt(w.weight);
        rows.push(std::move(o));
    }
    j["ranking"] = std::move(rows);
    j["note"] = Json(r.synthetic ? kLoopSyntheticNote : "your stated preference among these variants, not a quality measure");
    return j;
}

std::string loopResultText(const LoopResult& r) {
    auto opt = [](const std::optional<double>& v) { return v ? fmt3(*v) : std::string("unknown"); };
    std::string s = "package " + r.packageId + " provenance=" + (r.provenance.empty() ? "none" : r.provenance) +
                    " owner_listening=" + (r.ownerListening ? "yes" : "no") + " rated=" + std::to_string(r.rated) + "/" + std::to_string(r.trials) + "\n";
    s += "data: " + r.fit.dataLabel + "; estimate " + r.fit.sufficiency;
    for (const auto& why : r.fit.reasons) s += "; " + why;
    s += "\n";
    s += "consistency: " + opt(r.consistencyRate) + " (" + std::to_string(r.consistent) + " of " + std::to_string(r.repeatsRated) + " repeated pairs)\n";
    s += "side_a_share: " + opt(r.sideARate) + " (" + std::to_string(r.sideAChosen) + " of " + std::to_string(r.decisive) + " decisive choices)\n";
    for (const auto& w : r.ranking)
        s += std::to_string(w.position) + ". " + w.id + " weight=" + opt(w.weight) + " preferred_over_average=" + opt(w.preferredOverAverage) +
             " strength=" + opt(w.strength) + " comparisons=" + std::to_string(w.comparisons) + "\n";
    if (r.synthetic) s += std::string("note: ") + kLoopSyntheticNote + "\n";
    else if (r.ownerListening) s += "note: your own recorded choices among these variants, not a quality measure\n";
    return s;
}

}  // namespace mg::pref
