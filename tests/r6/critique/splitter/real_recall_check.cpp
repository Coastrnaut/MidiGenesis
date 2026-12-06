// MG-723 (R6-158) core.r6_critique_splitter_real_recall: the splitter's recall on the real stored critiques of the
// MG-672 subset (tests/r6/critique/stored/manifest.json). Each item is read from its recorded source (source and item
// sha256 verified; a failure names the item), its pointed finding or change is split, and every cited fact id (never a
// hand label) is a reference: it is matched when a split statement names the fact's metric (registry id or alias) or
// states the fact's value within the value's written precision. The report (items, references, matched, recall with n,
// no-reference count, per-item rows; no reply text) goes to <out dir>/real-text-recall.json; only `--write` updates
// the committed tests/r6/critique/splitter/real-text-recall.json. With the recorded sources absent the check prints
// its named skip and the OK line and writes nothing. Offline, 0 USD.
// Usage: r6_critique_splitter_real_recall_check <repo root> <out dir> [--write]
#include "mg_test_main.h"

#include <charconv>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <set>
#include <string>
#include <vector>

#include "critique_set.h"
#include "midigenesis/orchestration/critique_check.h"

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        ++failures;
        std::printf("FAIL %s\n", what.c_str());
    }
}

// JSON pointer; '#' parses the string reached so far as JSON and continues (as stored_subset.py resolve()).
bool resolvePointer(const mg::Json& doc, const std::string& pointer, mg::Json& out) {
    mg::Json cur = doc;
    std::size_t start = 0;
    while (true) {
        const std::size_t hash = pointer.find('#', start);
        const std::string part = pointer.substr(start, hash == std::string::npos ? std::string::npos : hash - start);
        std::size_t p = 0;
        while (p < part.size()) {
            if (part[p] != '/') return false;
            const std::size_t q = part.find('/', p + 1);
            const std::string key = part.substr(p + 1, q == std::string::npos ? std::string::npos : q - p - 1);
            if (cur.isArray()) {
                const auto idx = static_cast<std::size_t>(std::stoul(key));
                if (idx >= cur.asArray().size()) return false;
                mg::Json next = cur.asArray()[idx];
                cur = next;
            } else if (cur.isObject() && cur.contains(key)) {
                mg::Json next = cur[key];
                cur = next;
            } else {
                return false;
            }
            p = q == std::string::npos ? part.size() : q;
        }
        if (hash == std::string::npos) break;
        if (!cur.isString()) return false;
        auto parsed = mg::Json::parse(cur.asString());
        if (!parsed.ok()) return false;
        cur = parsed.value();
        start = hash + 1;
    }
    out = cur;
    return true;
}

// Python's float repr (shortest round trip; scientific when the exponent is below -4 or at least 16).
std::string pyFloat(double d) {
    if (std::isnan(d)) return "NaN";
    if (std::isinf(d)) return d < 0 ? "-Infinity" : "Infinity";
    char buf[64];
    const auto r = std::to_chars(buf, buf + sizeof buf, d, std::chars_format::scientific);
    std::string s(buf, r.ptr);
    std::string sign;
    if (!s.empty() && s[0] == '-') {
        sign = "-";
        s.erase(0, 1);
    }
    const auto e = s.find('e');
    const int exp = std::stoi(s.substr(e + 1));
    std::string digits;
    for (char c : s.substr(0, e))
        if (c != '.') digits += c;
    while (digits.size() > 1 && digits.back() == '0') digits.pop_back();
    if (exp < -4 || exp >= 16) {
        std::string m = digits.substr(0, 1) + (digits.size() > 1 ? "." + digits.substr(1) : "");
        char eb[8];
        std::snprintf(eb, sizeof eb, "e%c%02d", exp < 0 ? '-' : '+', exp < 0 ? -exp : exp);
        return sign + m + eb;
    }
    if (exp < 0) return sign + "0." + std::string(static_cast<std::size_t>(-exp - 1), '0') + digits;
    const auto intLen = static_cast<std::size_t>(exp) + 1;
    if (digits.size() <= intLen) return sign + digits + std::string(intLen - digits.size(), '0') + ".0";
    return sign + digits.substr(0, intLen) + "." + digits.substr(intLen);
}

// json.dumps(obj, sort_keys=True, separators=(",", ":"), ensure_ascii=False), as stored_subset.py canonical().
void pyCanonical(const mg::Json& v, std::string& out) {
    switch (v.type()) {
    case mg::Json::Type::Null: out += "null"; break;
    case mg::Json::Type::Bool: out += v.asBool() ? "true" : "false"; break;
    case mg::Json::Type::Int: out += std::to_string(v.asInt()); break;
    case mg::Json::Type::Double: out += pyFloat(v.asDouble()); break;
    case mg::Json::Type::String: {
        out += '"';
        for (unsigned char c : v.asString()) {
            switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            default:
                if (c < 0x20) {
                    char u[8];
                    std::snprintf(u, sizeof u, "\\u%04x", c);
                    out += u;
                } else {
                    out += static_cast<char>(c);
                }
            }
        }
        out += '"';
        break;
    }
    case mg::Json::Type::Array: {
        out += '[';
        bool first = true;
        for (const auto& x : v.asArray()) {
            if (!first) out += ',';
            first = false;
            pyCanonical(x, out);
        }
        out += ']';
        break;
    }
    case mg::Json::Type::Object: {
        out += '{';
        bool first = true;
        for (const auto& [k, x] : v.asObject()) {
            if (!first) out += ',';
            first = false;
            pyCanonical(mg::Json(k), out);
            out += ':';
            pyCanonical(x, out);
        }
        out += '}';
        break;
    }
    }
}

std::string pyCanonical(const mg::Json& v) {
    std::string out;
    pyCanonical(v, out);
    return out;
}

// Every string leaf of the pointed object, in canonical (sorted key) order, one per line.
void collectText(const mg::Json& v, std::string& out) {
    if (v.isString()) {
        out += v.asString() + "\n";
    } else if (v.isArray()) {
        for (const auto& x : v.asArray()) collectText(x, out);
    } else if (v.isObject()) {
        for (const auto& [k, x] : v.asObject()) collectText(x, out);
    }
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_critique_splitter_real_recall_check, int argc, char** argv) {
    namespace fs = std::filesystem;
    using namespace mg::critique_test;
    if (argc < 3) {
        std::printf("usage: r6_critique_splitter_real_recall_check <repo root> <out dir> [--write]\n");
        return 2;
    }
    const fs::path root = argv[1];
    const fs::path outDir = argv[2];
    const bool write = argc > 3 && std::string(argv[3]) == "--write";
    const auto raw = readBytes(root / "tests/r6/critique/stored/manifest.json");
    if (!raw) {
        std::printf("FAIL tests/r6/critique/stored/manifest.json missing\n");
        return 1;
    }
    auto parsedManifest = mg::Json::parse(*raw);
    if (!parsedManifest.ok()) {
        std::printf("FAIL tests/r6/critique/stored/manifest.json does not parse\n");
        return 1;
    }
    const mg::Json manifest = parsedManifest.value();
    const auto& items = manifest["items"].asArray();

    // Known answers of Python's json.dumps(sort_keys=True, separators=(",", ":"), ensure_ascii=False).
    {
        const auto kat = mg::Json::parse(
            R"({"b":1.0,"a":[1,0.5,1e-05,0.0001,2.5e-07,1e16,1234567890123456.0,123456789.125,")" "\\u00e9" R"(\n\"\u0001",null,true]})");
        const std::string want = std::string(R"({"a":[1,0.5,1e-05,0.0001,2.5e-07,1e+16,1234567890123456.0,123456789.125,")") +
                                 "\xc3\xa9" + R"(\n\"\u0001",null,true],"b":1.0})";
        check(kat.ok() && pyCanonical(kat.value()) == want,
              "canonical item form differs from Python: " + (kat.ok() ? pyCanonical(kat.value()) : std::string("parse")));
    }

    std::set<std::string> missing;
    for (const auto& it : items)
        if (!fs::exists(root / it["source_path"].asString())) missing.insert(it["source_path"].asString());
    if (!missing.empty() && failures == 0) {
        std::string names;
        for (const auto& m : missing) names += (names.empty() ? "" : ", ") + m;
        std::printf("skip: recorded critique sources not available (%s)\n", names.c_str());
        std::printf("r6_critique_splitter_real_recall_check: OK\n");
        return 0;
    }

    int references = 0, matched = 0, noReference = 0;
    mg::Json rows = mg::Json::array();
    std::set<std::pair<std::string, std::string>> sources;
    for (const auto& it : items) {
        const std::string id = it["id"].asString();
        const auto bytes = readBytes(root / it["source_path"].asString());
        check(bytes && mg::sha256Hex(*bytes) == it["source_sha256"].asString(), id + ": source_sha256 differs");
        if (!bytes) continue;
        auto doc = mg::Json::parse(*bytes);
        mg::Json obj;
        check(doc.ok() && resolvePointer(doc.value(), it["pointer"].asString(), obj),
              id + ": pointer " + it["pointer"].asString() + " does not resolve");
        if (!doc.ok()) continue;
        check(mg::sha256Hex(pyCanonical(obj)) == it["item_sha256"].asString(), id + ": item_sha256 differs");
        sources.insert({it["source_path"].asString(), it["label"].asString()});
        std::string text;
        collectText(obj, text);
        const auto statements = mg::orch::splitCritique(text);
        std::set<std::string> unmatchedIds;
        for (const auto& u : it["unmatched_fact_ids"].asArray()) unmatchedIds.insert(u.asString());
        mg::Json cited = mg::Json::array(), hit = mg::Json::array();
        for (const auto& c : it["cited_fact_ids"].asArray()) {
            const std::string fid = c.asString();
            if (unmatchedIds.count(fid)) continue;
            std::string factText;
            for (const auto& f : it["facts"].asArray())
                if (f["id"].asString() == fid) factText = f["text"].asString();
            if (factText.empty()) continue;
            cited.push(fid);
            ++references;
            // The fact's metric and value, read with the same splitter from the fact text.
            const auto fact = mg::orch::splitCritique(factText);
            bool ok = false;
            for (const auto& st : statements) {
                for (const auto& f : fact) {
                    if (!f.metric.empty() && st.metric == f.metric) ok = true;
                    if (f.number && f.precision && st.number && std::fabs(*st.number - *f.number) <= *f.precision + 1e-9)
                        ok = true;
                }
            }
            if (ok) {
                ++matched;
                hit.push(fid);
            }
        }
        if (cited.size() == 0) ++noReference;
        mg::Json row = mg::Json::object();
        row["item"] = id;
        row["label"] = it["label"].asString();
        row["item_sha256"] = it["item_sha256"].asString();
        row["cited_fact_ids"] = cited;
        row["matched_fact_ids"] = hit;
        row["statements"] = static_cast<std::int64_t>(statements.size());
        rows.push(row);
    }
    mg::Json report = mg::Json::object();
    report["schema"] = "mg.critique.splitter_real_recall/1";
    report["feature"] = "MG-723";
    report["items"] = static_cast<std::int64_t>(items.size());
    report["references"] = references;
    report["matched"] = matched;
    report["recall"] = references ? mg::Json(static_cast<double>(matched) / references) : mg::Json();
    report["no_reference"] = noReference;
    report["small_n_note"] = manifest["small_n_note"].asString();
    mg::Json src = mg::Json::array();
    for (const auto& [path, label] : sources) {
        mg::Json s = mg::Json::object();
        s["path"] = path;
        s["label"] = label;
        src.push(s);
    }
    report["sources"] = src;
    report["rows"] = rows;
    const std::string text = report.dump(1) + "\n";
    fs::create_directories(outDir);
    std::ofstream(outDir / "real-text-recall.json", std::ios::binary) << text;
    if (write) std::ofstream(root / "tests/r6/critique/splitter/real-text-recall.json", std::ios::binary) << text;
    std::printf("items %zu, references %d, matched %d, no reference %d\n", items.size(), references, matched, noReference);
    if (failures) {
        std::printf("r6_critique_splitter_real_recall_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_critique_splitter_real_recall_check: OK\n");
    return 0;
}
