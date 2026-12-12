// MG-1110: `mg_evidence audit measure | overlap | fingerprint` (contract: specs/1110-mg-1110-brief-overlap-audit-tool/
// contracts/cli.md). Order of checks: usage, the rules file by sha256, the key (location, then form), then inputs;
// nothing is written before every check passes. The report holds counts and exact fractions only (no brief text, no
// ids, no token strings); the custodian log holds keyed hashes only and is written only with a key.
#include "audit.h"

#include "canonjson.h"
#include "cli.h"
#include "commands.h"
#include "files.h"

#include <algorithm>
#include <map>
#include <memory>
#include <optional>

namespace mgevidence {
namespace audit {

namespace {

std::string toolVersion() { return std::string(kToolVersion) + " " + kAuditVersion; }

[[noreturn]] void badBriefs(const std::string& why) {
    throw EvidenceError(kExitValidation, "evidence.validation.briefs", why);
}

Rules rulesFrom(const Args& a) {
    const auto file = a.value("rules"), sha = a.value("rules-sha256");
    if (!file || !sha) throw EvidenceError(kExitUsage, "evidence.usage.argument", "--rules and --rules-sha256 are required");
    return loadRules(pathFromUtf8(*file), *sha);
}

const std::set<std::string> kClasses = {"brief", "pilot", "rc1_tuning", "rc1_holdout", "rc1_paper", "rc1_experiment", "prompt_kit"};

struct Item {
    std::string id, cls, sha256;
    std::int64_t slot = -1;
    bool brief = false;
    TextFeatures a1, a10, both;
    MelodyFeatures mel;
};

std::int64_t barTicks(const std::string& metre) {
    const auto slash = metre.find('/');
    if (slash == std::string::npos) badBriefs("metre must be N/D");
    const std::string n = metre.substr(0, slash), d = metre.substr(slash + 1);
    auto digits = [](const std::string& x) { return !x.empty() && x.size() <= 3 && std::all_of(x.begin(), x.end(), [](char c) { return c >= '0' && c <= '9'; }); };
    if (!digits(n) || !digits(d)) badBriefs("metre must be N/D");
    const std::int64_t num = std::stoll(n), den = std::stoll(d);
    if (num <= 0 || (den != 1 && den != 2 && den != 4 && den != 8 && den != 16 && den != 32)) badBriefs("metre " + metre + " is not supported");
    return num * 4 * kPpq / den;
}

TextFeatures textOf(const mg::Json& v, const std::string& field, const Rules& rules) {
    if (v.isNull()) return TextFeatures{};
    if (!v.isString()) badBriefs(field + " must be a string");
    std::string norm;
    if (!normaliseText(v.asString(), norm)) badBriefs(field + " is not valid UTF-8");
    return textFeatures(norm, rules);
}

std::vector<Item> loadBriefs(const std::string& file, const Rules& rules) {
    const auto bytes = readBytes(pathFromUtf8(file));
    if (!bytes) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read the brief set " + file);
    std::string why;
    const auto doc = parseJson(*bytes, &why);
    if (!doc) badBriefs("brief set: " + why);
    if ((*doc)["schema"].asString() != "mg.audit.briefs/1") badBriefs("schema must be mg.audit.briefs/1");
    if (!(*doc)["items"].isArray()) badBriefs("items must be a list");
    std::vector<Item> items;
    std::set<std::string> ids;
    std::set<std::int64_t> slots;
    for (const auto& it : (*doc)["items"].asArray()) {
        if (!it.isObject()) badBriefs("each item is an object");
        for (const auto& [k, v] : it.asObject()) {
            (void)v;
            static const std::set<std::string> allowed = {"id", "class", "slot", "a1", "a10", "metre", "themes"};
            if (!allowed.count(k)) badBriefs("unknown item field " + k);
        }
        Item item;
        item.id = it["id"].asString();
        if (!it["id"].isString() || item.id.empty() || !ids.insert(item.id).second) badBriefs("item ids must be unique non-empty strings");
        item.cls = it["class"].asString();
        if (!kClasses.count(item.cls)) badBriefs("item " + item.id + ": unknown class");
        item.brief = item.cls == "brief";
        if (item.brief) {
            if (!it["slot"].isInt() || it["slot"].asInt() < 0) badBriefs("brief " + item.id + ": slot must be a non-negative integer");
            item.slot = it["slot"].asInt();
            if (!slots.insert(item.slot).second) badBriefs("two briefs share slot " + std::to_string(item.slot));
        } else if (!it["slot"].isNull()) {
            badBriefs("source " + item.id + ": a source item has no slot");
        }
        item.sha256 = sha256(dumps(it, Form::Compact));
        item.a1 = textOf(it["a1"], "a1", rules);
        item.a10 = textOf(it["a10"], "a10", rules);
        if (item.a1.present && item.a10.present) {
            std::string both;
            normaliseText(it["a1"].asString() + " " + it["a10"].asString(), both);
            item.both = textFeatures(both, rules);
        }
        const std::string metre = it["metre"].isNull() ? "4/4" : it["metre"].asString();
        const std::int64_t bridge = barTicks(metre);
        Melody mel;
        if (!it["themes"].isNull()) {
            if (!it["themes"].isArray()) badBriefs("themes must be a list");
            for (const auto& theme : it["themes"].asArray()) {
                if (!theme.isArray()) badBriefs("each theme is a list of events");
                std::vector<Note> notes;
                std::vector<int> pitches;
                std::int64_t cursor = 0;
                for (const auto& ev : theme.asArray()) {
                    if (ev.contains("r")) {
                        if (!ev["r"].isInt() || ev["r"].asInt() <= 0 || ev.size() != 1) badBriefs("a rest is {\"r\": ticks > 0}");
                        cursor += ev["r"].asInt();
                        continue;
                    }
                    if (!ev["p"].isInt() || !ev["d"].isInt() || ev.size() != 2 || ev["p"].asInt() < 0 || ev["p"].asInt() > 127 || ev["d"].asInt() <= 0)
                        badBriefs("a note is {\"p\": 0..127, \"d\": ticks > 0}");
                    notes.push_back(Note{static_cast<int>(ev["p"].asInt()), cursor, ev["d"].asInt()});
                    pitches.push_back(static_cast<int>(ev["p"].asInt()));
                    cursor += ev["d"].asInt();
                }
                for (auto& c : splitChains(notes, bridge)) mel.chains.push_back(std::move(c));
                mel.themePitches.push_back(std::move(pitches));
            }
        }
        item.mel = melodyFeatures(mel, rules);
        items.push_back(std::move(item));
    }
    return items;
}

const Item& findItem(const std::vector<Item>& items, const std::string& id) {
    for (const auto& i : items)
        if (i.id == id) return i;
    throw EvidenceError(kExitUsage, "evidence.usage.argument", "no item with id " + id + " in the brief set");
}

struct Flag {
    std::string code, tier, value;
    std::set<std::string> shared;  // M2 canonical strings (log only)
};

struct PairOut {
    mg::JsonObject text;  // field -> measures
    std::optional<bool> t4;
    MelodyPair mel;
    std::vector<Flag> flags;
    std::map<std::string, Frac> fracs;          // maxima keys, text
    std::map<std::string, std::int64_t> counts;  // maxima keys, melody
};

PairOut measurePair(const Item& a, const Item& b, const Rules& r) {
    PairOut out;
    const std::pair<const char*, std::pair<const TextFeatures*, const TextFeatures*>> fields[] = {
        {"a1", {&a.a1, &b.a1}}, {"a10", {&a.a10, &b.a10}}, {"a1a10", {&a.both, &b.both}}};
    for (const auto& [name, pr] : fields) {
        const TextPair t = measureText(*pr.first, *pr.second);
        std::string upper(name);
        std::transform(upper.begin(), upper.end(), upper.begin(), [](char c) { return static_cast<char>(c >= 'a' && c <= 'z' ? c - 32 : c); });
        mg::JsonObject o;
        o["t1"] = t.t1.str();
        o["t2"] = t.t2.str();
        o["t3_t1"] = t.t3t1.str();
        o["t3_t2"] = t.t3t2.str();
        o["t5"] = r.t5Enabled ? t.t5.str() : std::string("n/a");
        mg::JsonArray words{mg::Json(t.wordsA), mg::Json(t.wordsB)};
        o["words"] = mg::Json(std::move(words));
        out.text[name] = mg::Json(std::move(o));
        const std::string sfx = std::string("_") + name;
        out.fracs["t1" + sfx] = t.t1;
        out.fracs["t2" + sfx] = t.t2;
        out.fracs["t3" + sfx] = fracGreater(t.t3t2, t.t3t1) ? t.t3t2 : t.t3t1;
        if (r.t5Enabled) out.fracs["t5" + sfx] = t.t5;
        if (t.t1.atLeast(r.lineP, r.lineQ)) out.flags.push_back({"T1-" + upper, "hard", t.t1.str(), {}});
        if (t.t2.atLeast(r.lineP, r.lineQ)) out.flags.push_back({"T2-" + upper, "hard", t.t2.str(), {}});
        if (t.t3t1.atLeast(r.lineP, r.lineQ) || t.t3t2.atLeast(r.lineP, r.lineQ)) {
            const bool hard = t.wordsA >= r.t3HardMinWords && t.wordsB >= r.t3HardMinWords;
            out.flags.push_back({"T3-" + upper, hard ? "hard" : "review", out.fracs["t3" + sfx].str(), {}});
        }
        if (r.t5Enabled && t.t5.atLeast(r.t5P, r.t5Q)) out.flags.push_back({"T5-" + upper, "review", t.t5.str(), {}});
    }
    if (a.both.present && b.both.present) {
        out.t4 = a.both.normalised == b.both.normalised;
        if (*out.t4) out.flags.push_back({"T4", "hard", "1", {}});
    }
    if (a.mel.present && b.mel.present) {
        out.mel = measureMelody(a.mel, b.mel);
        const std::pair<const char*, std::int64_t> m[] = {
            {"M2a-8", out.mel.m2a8}, {"M2a-7", out.mel.m2a7}, {"M2b-10", out.mel.m2b10}, {"M2c-12", out.mel.m2c12}};
        for (const auto& [code, n] : m) {
            out.counts[code] = n;
            if (n > 0) out.flags.push_back({code, std::string(code) == "M2a-8" ? "hard" : "review", std::to_string(n), out.mel.shared[code]});
        }
    }
    return out;
}

mg::Json flagsJson(const std::vector<Flag>& flags) {
    mg::JsonArray arr;
    for (const auto& f : flags) {
        mg::JsonObject o;
        o["code"] = f.code;
        o["tier"] = f.tier;
        o["value"] = f.value;
        arr.emplace_back(std::move(o));
    }
    return mg::Json(std::move(arr));
}

Command measureCommand() {
    Command c;
    c.name = "audit measure";
    c.summary = "MG-1110: the overlap measures of one pair of a brief set (values only, never text)";
    c.schema = "mg.audit.measure/1";
    c.usage = "--rules FILE --rules-sha256 HEX --briefs FILE --a ID --b ID";
    c.valueOptions = {"rules", "rules-sha256", "briefs", "a", "b"};
    c.run = [](const Args& a) {
        const Rules rules = rulesFrom(a);
        if (!a.value("briefs") || !a.value("a") || !a.value("b"))
            throw EvidenceError(kExitUsage, "evidence.usage.argument", "--briefs, --a and --b are required");
        const auto items = loadBriefs(*a.value("briefs"), rules);
        const Item& x = findItem(items, *a.value("a"));
        const Item& y = findItem(items, *a.value("b"));
        if (x.id == y.id) throw EvidenceError(kExitUsage, "evidence.usage.argument", "an item is never compared with itself");
        PairOut p = measurePair(x, y, rules);
        mg::JsonObject r;
        r["schema"] = "mg.audit.measure/1";
        r["rules_sha256"] = rules.sha256;
        r["tool_version"] = toolVersion();
        r["text"] = mg::Json(p.text);
        r["t4"] = p.t4 ? mg::Json(*p.t4) : mg::Json(std::string("n/a"));
        mg::JsonObject mel;
        if (x.mel.present && y.mel.present) {
            mel["m2a_8"] = p.mel.m2a8;
            mel["m2a_7"] = p.mel.m2a7;
            mel["m2b_10"] = p.mel.m2b10;
            mel["m2c_12"] = p.mel.m2c12;
        } else {
            for (const char* k : {"m2a_8", "m2a_7", "m2b_10", "m2c_12"}) mel[k] = "n/a";
        }
        mg::JsonArray rl{mg::Json(x.mel.readList), mg::Json(y.mel.readList)};
        mel["read_list"] = mg::Json(std::move(rl));
        r["melody"] = mg::Json(std::move(mel));
        r["flags"] = flagsJson(p.flags);
        return Outcome::ok(mg::Json(std::move(r)));
    };
    return c;
}

// ---- corpus folders ----
struct Corpus {
    std::string id, m2aSha;
    std::int64_t melodies = 0;
    std::set<std::string> fps;
    std::map<std::string, std::set<std::string>> itemsByFp;
};

[[noreturn]] void badCorpus(const std::string& why) { throw EvidenceError(kExitValidation, "evidence.validation.corpus", why); }

Corpus loadCorpus(const std::string& dir, const Rules& rules) {
    const fs::path d = pathFromUtf8(dir);
    const auto man = readBytes(d / "manifest.json"), m2a = readBytes(d / "m2a.txt"), map = readBytes(d / "map.tsv");
    if (!man || !m2a || !map) throw EvidenceError(kExitIo, "evidence.io.read", "corpus folder " + dir + " needs manifest.json, m2a.txt and map.tsv");
    std::string why;
    const auto m = parseJson(*man, &why);
    if (!m || (*m)["schema"].asString() != "mg.audit.fingerprints/1") badCorpus("corpus manifest: not mg.audit.fingerprints/1");
    if ((*m)["rules_sha256"].asString() != rules.sha256) badCorpus("corpus " + (*m)["corpus"].asString() + " was fingerprinted under other rules");
    if ((*m)["m2a_sha256"].asString() != sha256(*m2a) || (*m)["map_sha256"].asString() != sha256(*map)) badCorpus("corpus files do not match their manifest");
    Corpus c;
    c.id = (*m)["corpus"].asString();
    c.m2aSha = sha256(*m2a);
    c.melodies = (*m)["melodies"].asInt();
    std::size_t i = 0;
    while (i < m2a->size()) {
        std::size_t j = m2a->find('\n', i);
        if (j == std::string::npos) j = m2a->size();
        if (j > i) c.fps.insert(m2a->substr(i, j - i));
        i = j + 1;
    }
    i = map->find('\n');
    i = i == std::string::npos ? map->size() : i + 1;  // header
    while (i < map->size()) {
        std::size_t j = map->find('\n', i);
        if (j == std::string::npos) j = map->size();
        const std::string line = map->substr(i, j - i);
        const auto t1 = line.find('\t'), t2 = line.rfind('\t');
        if (t1 != std::string::npos && t2 != t1) c.itemsByFp[line.substr(0, t1)].insert(line.substr(t2 + 1));
        i = j + 1;
    }
    return c;
}

Command overlapCommand() {
    Command c;
    c.name = "audit overlap";
    c.summary = "MG-1110: audit a brief set against itself, its sources and corpus fingerprints; counts-only report";
    c.schema = "mg.audit.report/1";
    c.usage = "--rules FILE --rules-sha256 HEX --briefs FILE --out REPORT [--corpus DIR]... [--key-file FILE] [--log FILE]";
    c.valueOptions = {"rules", "rules-sha256", "briefs", "out", "key-file", "log"};
    c.listOptions = {"corpus"};
    c.run = [](const Args& a) {
        const Rules rules = rulesFrom(a);
        const bool wantsKey = a.value("log") || a.lists.count("corpus");
        if (wantsKey && !a.value("key-file"))
            throw EvidenceError(kExitUsage, "evidence.usage.argument", "--log and --corpus need --key-file (keyed hashes)");
        if (!a.value("briefs") || !a.value("out")) throw EvidenceError(kExitUsage, "evidence.usage.argument", "--briefs and --out are required");
        std::unique_ptr<Key> key;
        if (const auto kf = a.value("key-file")) {
            key = std::make_unique<Key>();
            readKey(pathFromUtf8(*kf), *key);
            hmacSelfTest();
        }
        const auto items = loadBriefs(*a.value("briefs"), rules);
        std::vector<Corpus> corpora;
        if (a.lists.count("corpus"))
            for (const auto& d : a.lists.at("corpus")) corpora.push_back(loadCorpus(d, rules));

        std::map<std::string, std::int64_t> pairs;
        std::map<std::string, std::map<std::string, std::int64_t>> flagCounts, flagsByClass;
        std::map<std::string, std::map<std::string, Frac>> maxFrac;
        std::map<std::string, std::map<std::string, std::int64_t>> maxCount;
        std::int64_t readList = 0, audited = 0, hard = 0, review = 0;
        std::string log;
        std::int64_t flagId = 0;
        auto record = [&](const Item& acting, const std::string& cls, const Flag& f, const std::string& matchHmac) {
            ++flagCounts[f.code][f.tier];
            ++flagsByClass[cls][f.code];
            (f.tier == "hard" ? hard : review) += 1;
            if (!key || !a.value("log")) return;
            mg::JsonObject o;
            o["flag_id"] = ++flagId;
            o["rules_sha256"] = rules.sha256;
            o["tool_version"] = toolVersion();
            o["code"] = f.code;
            o["value"] = f.value;
            o["slot"] = acting.slot;
            o["brief_sha256_before"] = acting.sha256;
            o["match_class"] = cls;
            o["match_hmac"] = matchHmac;
            if (f.code.rfind("M2", 0) == 0) {
                mg::JsonArray fp;
                std::set<std::string> keyed;
                for (const auto& s : f.shared) keyed.insert(hmacHex(*key, s));
                for (const auto& h : keyed) fp.emplace_back(h);
                o["fingerprint_hmac"] = mg::Json(std::move(fp));
            }
            o["disposition"] = "";
            o["reason"] = "";
            o["brief_sha256_after"] = "";
            o["date"] = "";
            log += dumps(mg::Json(std::move(o)), Form::Compact) + "\n";
        };
        auto keep = [&](const std::string& cls, const PairOut& p) {
            for (const auto& [k, f] : p.fracs) {
                auto& slot = maxFrac[k][cls];
                if (slot.na || fracGreater(f, slot)) slot = f;
            }
            for (const auto& [k, n] : p.counts) maxCount[k][cls] = std::max(maxCount[k][cls], n);
        };
        for (std::size_t i = 0; i < items.size(); ++i) {
            if (!items[i].brief) continue;
            ++audited;
            readList += items[i].mel.readList;
            for (std::size_t j = 0; j < items.size(); ++j) {
                if (i == j) continue;
                const Item& o = items[j];
                if (o.brief && j < i) continue;  // each brief pair once
                const std::string cls = o.cls;
                ++pairs[cls];
                PairOut p = measurePair(items[i], o, rules);
                keep(cls, p);
                const Item& acting = (o.brief && o.slot > items[i].slot) ? o : items[i];
                const Item& matched = &acting == &o ? items[i] : o;
                for (const auto& f : p.flags) record(acting, cls, f, key ? hmacHex(*key, matched.sha256) : "");
            }
            for (const auto& corp : corpora) {
                const std::string cls = "corpus:" + corp.id;
                ++pairs[cls];
                std::set<std::string> shared, hits;
                std::set<std::string> matchItems;
                for (const auto& s : items[i].mel.corpusLive) {
                    const std::string fp = hmacHex(*key, s);
                    if (corp.fps.count(fp)) {
                        shared.insert(s);
                        hits.insert(fp);
                        for (const auto& it : corp.itemsByFp.at(fp)) matchItems.insert(it);
                    }
                }
                const auto n = static_cast<std::int64_t>(hits.size());
                maxCount["M2-corpus"][cls] = std::max(maxCount["M2-corpus"][cls], n);
                if (n > 0) {
                    std::string match;
                    for (const auto& m : matchItems) match += (match.empty() ? "" : ",") + m;
                    record(items[i], cls, Flag{"M2-corpus", "review", std::to_string(n), shared}, match);
                }
            }
        }
        mg::JsonObject report;
        report["schema"] = "mg.audit.report/1";
        report["tool_version"] = toolVersion();
        report["rules_sha256"] = rules.sha256;
        report["rules_doc_sha256"] = rules.docSha256;
        report["rules_version"] = rules.version;
        report["briefs_audited"] = audited;
        report["sources"] = static_cast<std::int64_t>(std::count_if(items.begin(), items.end(), [](const Item& x) { return !x.brief; }));
        mg::JsonObject jp;
        for (const auto& [k, n] : pairs) jp[k] = n;
        report["pairs"] = mg::Json(std::move(jp));
        mg::JsonObject jf;
        for (const auto& [code, tiers] : flagCounts) {
            mg::JsonObject t;
            for (const auto& [tier, n] : tiers) t[tier] = n;
            jf[code] = mg::Json(std::move(t));
        }
        report["flags"] = mg::Json(std::move(jf));
        mg::JsonObject jc;
        for (const auto& [cls, codes] : flagsByClass) {
            mg::JsonObject t;
            for (const auto& [code, n] : codes) t[code] = n;
            jc[cls] = mg::Json(std::move(t));
        }
        report["flags_by_source"] = mg::Json(std::move(jc));
        mg::JsonObject jm;
        for (const auto& [k, per] : maxFrac) {
            mg::JsonObject t;
            for (const auto& [cls, f] : per) t[cls] = f.str();
            jm[k] = mg::Json(std::move(t));
        }
        for (const auto& [k, per] : maxCount) {
            mg::JsonObject t;
            for (const auto& [cls, n] : per) t[cls] = n;
            jm[k] = mg::Json(std::move(t));
        }
        report["maxima"] = mg::Json(std::move(jm));
        report["read_list"] = readList;
        mg::JsonObject jcorp;
        for (const auto& corp : corpora) {
            mg::JsonObject t;
            t["melodies"] = corp.melodies;
            t["m2a_sha256"] = corp.m2aSha;
            jcorp[corp.id] = mg::Json(std::move(t));
        }
        report["corpora"] = mg::Json(std::move(jcorp));
        report["flags_total"] = hard + review;
        report["note"] = "counts only; the overlap screen is not a proof of originality; the custodian's read and A15 stay the first controls";
        const std::string text = dumps(mg::Json(std::move(report)), Form::Pretty);
        if (!atomicWrite(pathFromUtf8(*a.value("out")), text)) throw EvidenceError(kExitIo, "evidence.io.write", "cannot write the report");
        if (key && a.value("log") && !atomicWrite(pathFromUtf8(*a.value("log")), log))
            throw EvidenceError(kExitIo, "evidence.io.write", "cannot write the flag log");
        mg::JsonObject r;
        r["report_sha256"] = sha256(text);
        r["flags_total"] = hard + review;
        r["hard"] = hard;
        r["review"] = review;
        return Outcome::ok(mg::Json(std::move(r)));
    };
    return c;
}

Command fingerprintCommand() {
    Command c;
    c.name = "audit fingerprint";
    c.summary = "MG-1110: keyed M2a fingerprints of corpus melodies (MusicXML, MIDI or note list); hashes and counts only";
    c.schema = "mg.audit.fingerprints/1";
    c.usage = "--rules FILE --rules-sha256 HEX --key-file FILE --corpus-id ID --out DIR --input FILE... [--format notes|musicxml|midi]";
    c.valueOptions = {"rules", "rules-sha256", "key-file", "corpus-id", "out", "format"};
    c.listOptions = {"input"};
    c.run = [](const Args& a) {
        const Rules rules = rulesFrom(a);
        if (!a.value("key-file") || !a.value("corpus-id") || !a.value("out") || !a.lists.count("input"))
            throw EvidenceError(kExitUsage, "evidence.usage.argument", "--key-file, --corpus-id, --out and --input are required");
        const std::string id = *a.value("corpus-id");
        if (id.empty() || id.size() > 40 || !std::all_of(id.begin(), id.end(), [](char ch) { return (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '-'; }))
            throw EvidenceError(kExitUsage, "evidence.usage.argument", "--corpus-id is 1-40 characters a-z, 0-9, -");
        const std::string format = a.value("format").value_or("");
        if (!format.empty() && format != "notes" && format != "musicxml" && format != "midi")
            throw EvidenceError(kExitUsage, "evidence.usage.argument", "--format is notes, musicxml or midi");
        Key key;
        readKey(pathFromUtf8(*a.value("key-file")), key);
        hmacSelfTest();
        const fs::path out = pathFromUtf8(*a.value("out"));
        std::error_code ec;
        if (fs::exists(out, ec) && (!fs::is_directory(out, ec) || !fs::is_empty(out, ec)))
            throw EvidenceError(kExitRefused, "evidence.refused.out_not_empty", "the output folder exists and is not empty");
        std::set<std::string> fps, mapLines;
        std::int64_t melodies = 0, under6 = 0, windows = 0, exempt = 0;
        for (const auto& in : a.lists.at("input")) {
            const fs::path p = pathFromUtf8(in);
            std::string ext = pathToUtf8(p.extension());
            std::transform(ext.begin(), ext.end(), ext.begin(), [](char ch) { return static_cast<char>(ch >= 'A' && ch <= 'Z' ? ch + 32 : ch); });
            std::string f = format;
            if (f.empty()) {
                if (ext == ".txt") f = "notes";
                else if (ext == ".xml" || ext == ".musicxml") f = "musicxml";
                else if (ext == ".mid" || ext == ".midi") f = "midi";
            }
            if (ext == ".mxl") throw EvidenceError(kExitValidation, "evidence.validation.input_format", "compressed MusicXML (.mxl) is not read; extract it first");
            if (f.empty()) throw EvidenceError(kExitValidation, "evidence.validation.input_format", "input format not known from the extension; give --format");
            const auto bytes = readBytes(p);
            if (!bytes) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read an input file");
            const std::vector<Note> notes = f == "notes" ? readNoteListText(*bytes) : f == "musicxml" ? readMusicXml(*bytes) : readMidiSkyline(*bytes);
            ++melodies;
            Melody mel;
            mel.chains = splitChains(notes, rules.corpusBridgeTicks);
            const bool short6 = std::none_of(mel.chains.begin(), mel.chains.end(), [](const Chain& ch) { return ch.size() >= 6; });
            if (short6) ++under6;
            const MelodyFeatures mf = melodyFeatures(mel, rules);
            windows += mf.windows;
            exempt += mf.exemptWindows;
            const std::string item = hmacHex(key, noteListString(notes)), source = sha256(*bytes);
            for (const auto& s : mf.corpusLive) {
                const std::string fp = hmacHex(key, s);
                fps.insert(fp);
                mapLines.insert(fp + "\t" + source + "\t" + item);
            }
        }
        std::string m2a, map = "fingerprint_hmac\tsource_file_sha256\titem_hmac\n";
        for (const auto& fp : fps) m2a += fp + "\n";
        for (const auto& l : mapLines) map += l + "\n";
        mg::JsonObject man;
        man["schema"] = "mg.audit.fingerprints/1";
        man["corpus"] = id;
        man["inputs"] = static_cast<std::int64_t>(a.lists.at("input").size());
        man["melodies"] = melodies;
        man["melodies_under_6"] = under6;
        man["windows"] = windows;
        man["exempt_windows"] = exempt;
        man["fingerprints"] = static_cast<std::int64_t>(fps.size());
        man["run_notes"] = static_cast<std::int64_t>(rules.corpusRunNotes);
        man["rest_bridge_ticks"] = rules.corpusBridgeTicks;
        man["m2a_sha256"] = sha256(m2a);
        man["map_sha256"] = sha256(map);
        man["rules_sha256"] = rules.sha256;
        man["tool_version"] = toolVersion();
        const mg::Json manifest(std::move(man));
        fs::create_directories(out, ec);
        if (!atomicWrite(out / "m2a.txt", m2a) || !atomicWrite(out / "map.tsv", map) ||
            !atomicWrite(out / "manifest.json", dumps(manifest, Form::Pretty)))
            throw EvidenceError(kExitIo, "evidence.io.write", "cannot write the fingerprint folder");
        return Outcome::ok(manifest);
    };
    return c;
}

}  // namespace

}  // namespace audit

std::vector<Command> auditCommands() {
    return {audit::measureCommand(), audit::overlapCommand(), audit::fingerprintCommand()};
}

}  // namespace mgevidence
