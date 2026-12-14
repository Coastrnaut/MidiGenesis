// MG-974 (the platform plan HC): test-only port of stored_subset.py; see stored_builder.h.
#include "stored_builder.h"

#include "files.h"

#include <algorithm>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>

namespace stored {

const char* const kCensusFile = "docs/lab/engineering/rounds/round6/results/corpus-census.json";

namespace {

using r6t::at;
using r6t::strOf;

const char* const kSchema = "midigenesis.r6.critique_stored.v1";
const std::size_t kMaxFacts = 12;  // the MG-642 runner's factsFromS4 bound
const char* const kFactStage = "S4";
const char* const kRedactionNote =
    "stored by MG-642 as the model's reply body only (no request id, credential or prompt); this manifest copies no "
    "reply text: the item is referenced by source path, pointer and item_sha256";

struct StageSpec {
    std::string kind, listField, jsonField;  // jsonField "" = None
};
const std::map<std::string, StageSpec> kCritiqueStages = {{"S5a", {"critique", "findings", "text"}},
                                                          {"S5b", {"critic_diff", "changes", ""}}};
const std::map<std::string, std::string> kCiteField = {{"critique", "facts"}, {"critic_diff", "evidence"}};

const std::map<std::string, std::string> kStageReasons = {
    {"S0", "brief to song spec: no critique of a plan against facts"},
    {"S1", "plan (MGL text): not a critique"},
    {"S1.5", "offline plan lint: no LLM text"},
    {"S2", "alternative plan (MGL): not a critique"},
    {"S3", "offline compile: no LLM text"},
    {"S4", "offline guard measurement: it is the fact list of S5a and S5b, not a critique"},
    {"S6", "offline apply-and-rank: no LLM text"},
    {"S7a", "judge verdict: one decisive_fact sentence against a candidate pair summary built at request time; no stored "
            "id'd fact list, so not a critique with the fact list it was given"},
    {"S7b", "judge verdict: one decisive_fact sentence against a candidate pair summary built at request time; no stored "
            "id'd fact list, so not a critique with the fact list it was given"},
    {"S8", "offline export: no LLM text"},
    {"AB", "album bible: not a critique"},
};
const std::map<std::string, std::string> kSourceReasons = {
    {"mg286_run", "MG-286 plan cells and call usage records: plans and counts, no stored critique text"},
    {"mg286_report", "MG-286 comparative report: cell summaries and metrics, no stored critique text"},
    {"wire_tree", "MG-375 call usage records (dispatch/result events without reply text); its result files hold stage "
                  "counters, metrics and a critique_stop code only, no stored critique text"},
    {"client_session", "MG-201 client session: session usage and status only, no stored critique text"},
    {"run_meta", "run metadata or comparison summary: counts and metrics, no stored critique text"},
};

JsonValue obj() { return r6t::J("{}"); }
JsonValue arr() { return r6t::J("[]"); }

// "None" when absent or null, else the string (used where stored_subset.py formats a value into a message).
std::string pyStr(const JsonValue* v) {
    if (v == nullptr || v->kind == JsonValue::Kind::Null) {
        return "None";
    }
    if (v->kind == JsonValue::Kind::String) {
        return v->text;
    }
    return r6t::pyDumps(*v);
}

// True for a present, non-empty (Python-truthy) value.
bool truthy(const JsonValue* v) {
    if (v == nullptr) {
        return false;
    }
    switch (v->kind) {
    case JsonValue::Kind::Null:
        return false;
    case JsonValue::Kind::Bool:
        return v->boolean;
    case JsonValue::Kind::Number:
        return r6t::numOf(v, 0) != 0;
    case JsonValue::Kind::String:
        return !v->text.empty();
    case JsonValue::Kind::Array:
        return !v->items.empty();
    case JsonValue::Kind::Object:
        return !v->members.empty();
    }
    return false;
}

std::string diskSha(const Corpus& c, const std::string& rel) {
    if (rel.empty()) {
        return std::string();
    }
    const fs::path p = c.root / r6t::u8path(rel);
    return r6t::isFile(p) ? mgh::sha256Hex(r6t::readFile(p)) : std::string();
}

// _file_hash: the loader's hash of a record's file (the sha256 of the bytes it handed out).
std::string fileHash(const Corpus& c, const JsonValue& rec) { return diskSha(c, strOf(at(&rec, "file"))); }

std::optional<JsonValue> readJson(const Corpus& c, const std::string& rel) {
    return r6t::parse(r6t::readFile(c.root / r6t::u8path(rel)));
}

std::string shaLf(const fs::path& p) { return mgh::sha256Hex(r6t::lf(r6t::readFile(p))); }

// record id stage:MG-642:<campaign>:<stem>
bool stageParts(const JsonValue& rec, std::string& feature, std::string& campaign, std::string& stem) {
    const std::string id = strOf(at(&rec, "id"));
    const auto a = id.find(':');
    const auto b = a == std::string::npos ? a : id.find(':', a + 1);
    const auto c = b == std::string::npos ? b : id.find(':', b + 1);
    if (c == std::string::npos) {
        return false;
    }
    feature = id.substr(a + 1, b - a - 1);
    campaign = id.substr(b + 1, c - b - 1);
    stem = id.substr(c + 1);
    return true;
}

std::map<std::string, JsonValue> stageTitles(const Corpus& c, const std::string& stageFile) {
    std::map<std::string, JsonValue> out;
    const fs::path run = r6t::u8path(stageFile).parent_path().parent_path();
    const std::string pre = r6t::text(run / "preflight.json");
    if (!r6t::isFile(c.root / r6t::u8path(pre))) {  // corpus.metadata: the metadata files the loader read
        return out;
    }
    const auto doc = readJson(c, pre);
    const JsonValue* stages = doc ? at(&*doc, "stages") : nullptr;
    if (stages != nullptr && stages->kind == JsonValue::Kind::Array) {
        for (const auto& s : stages->items) {
            const JsonValue* t = at(&s, "title");
            out[strOf(at(&s, "key"))] = t ? *t : r6t::null();
        }
    }
    return out;
}

}  // namespace

bool readCorpus(const std::string& studioExe, const fs::path& root, Corpus& out, std::string& error) {
    const r6t::Studio s = r6t::studio(studioExe, {"corpus", "read", "--root", r6t::text(root)});
    out.root = root;
    out.records.clear();
    const JsonValue* recs = at(s.result(), "records");
    if (!s.ok() || recs == nullptr || recs->kind != JsonValue::Kind::Array) {
        error = s.errorCode() + ": " + s.errorMessage();
        return false;
    }
    out.records = recs->items;
    return true;
}

std::string canonical(const JsonValue& v) { return r6t::pyDumps(v, -1, false, true); }

bool resolve(const JsonValue& doc, const std::string& pointer, JsonValue& out) {
    JsonValue cur = doc;
    std::size_t start = 0;
    bool first = true;
    for (;;) {
        const std::size_t hash = pointer.find('#', start);
        const std::string part = pointer.substr(start, hash == std::string::npos ? std::string::npos : hash - start);
        if (!first) {
            if (cur.kind != JsonValue::Kind::String) {
                return false;
            }
            const auto parsed = r6t::parse(cur.text);
            if (!parsed) {
                return false;
            }
            cur = *parsed;
        }
        first = false;
        std::stringstream ss(part);
        std::string tok;
        while (std::getline(ss, tok, '/')) {
            if (tok.empty()) {
                continue;
            }
            tok = r6t::replaceAll(r6t::replaceAll(tok, "~1", "/"), "~0", "~");
            if (cur.kind == JsonValue::Kind::Array) {
                std::size_t idx = 0;
                try {
                    idx = static_cast<std::size_t>(std::stoul(tok));
                } catch (const std::exception&) {
                    return false;
                }
                if (idx >= cur.items.size()) {
                    return false;
                }
                JsonValue next = cur.items[idx];
                cur = next;
            } else if (cur.kind == JsonValue::Kind::Object && cur.members.count(tok)) {
                JsonValue next = cur.members[tok];
                cur = next;
            } else {
                return false;
            }
        }
        if (hash == std::string::npos) {
            break;
        }
        start = hash + 1;
    }
    out = cur;
    return true;
}

JsonValue build(const Corpus& corpus) {
    std::vector<const JsonValue*> stages;
    for (const auto& r : corpus.records) {
        if (r6t::isStr(at(&r, "kind"), "stage")) {
            stages.push_back(&r);
        }
    }
    std::map<std::string, std::map<std::string, const JsonValue*>> byCampaign;
    for (const JsonValue* r : stages) {
        std::string f, campaign, stem;
        stageParts(*r, f, campaign, stem);
        byCampaign[campaign][stem] = r;
    }
    std::vector<JsonValue> items, notSelected;
    std::set<std::string> texts;
    for (const JsonValue* r : stages) {
        std::string feature, campaign, stem;
        stageParts(*r, feature, campaign, stem);
        const std::string key = stem.substr(0, stem.find(".turn"));
        const auto spec = kCritiqueStages.find(stem);
        const bool bindable = r6t::isStr(at(r, "grade"), "bindable");
        if (spec == kCritiqueStages.end() || !bindable) {
            std::string reason = kStageReasons.count(key) ? kStageReasons.at(key) : std::string("not a critique stage");
            if (!bindable) {
                reason = pyStr(at(r, "status")) + " stage (loader reason " + pyStr(at(r, "reason")) + "): no usable text";
            }
            JsonValue ns = obj();
            ns.members["level"] = r6t::str("record");
            ns.members["id"] = *at(r, "id");
            ns.members["reason"] = r6t::str(reason);
            notSelected.push_back(ns);
            continue;
        }
        const StageSpec& sp = spec->second;
        const auto s4it = byCampaign[campaign].find(kFactStage);
        JsonValue facts = arr();
        JsonValue fsrc = r6t::null(), fsha = r6t::null();
        if (s4it != byCampaign[campaign].end()) {
            const JsonValue* s4 = s4it->second;
            fsrc = *at(s4, "file");
            fsha = r6t::str(fileHash(corpus, *s4));
            const auto fdoc = readJson(corpus, strOf(at(s4, "file")));
            const JsonValue* fl = fdoc ? at(&*fdoc, "facts") : nullptr;
            if (fl != nullptr && fl->kind == JsonValue::Kind::Array) {
                for (std::size_t i = 0; i < fl->items.size() && i < kMaxFacts; ++i) {
                    JsonValue f = obj();
                    f.members["id"] = r6t::str("F" + std::to_string(facts.items.size() + 1));
                    f.members["text"] = *at(&fl->items[i], "text");
                    f.members["flagged"] = r6t::boolean(truthy(at(&fl->items[i], "flagged")));
                    facts.items.push_back(f);
                }
            }
        }
        const auto doc = readJson(corpus, strOf(at(r, "file")));
        const std::string base = sp.jsonField.empty() ? std::string() : "/" + sp.jsonField + "#";
        JsonValue entries;
        if (!doc || !resolve(*doc, base + "/" + sp.listField, entries)) {
            throw std::runtime_error(strOf(at(r, "id")) + ": the critique list does not resolve");
        }
        const auto titles = stageTitles(corpus, strOf(at(r, "file")));
        std::set<std::string> factIds;
        for (const auto& f : facts.items) {
            factIds.insert(strOf(at(&f, "id")));
        }
        for (std::size_t i = 0; i < entries.items.size(); ++i) {
            const std::string pointer = base + "/" + sp.listField + "/" + std::to_string(i);
            JsonValue cited = arr();
            const JsonValue* cf = at(&entries.items[i], kCiteField.at(sp.kind));
            if (truthy(cf) && cf->kind == JsonValue::Kind::Array) {
                cited.items = cf->items;
            }
            std::set<std::string> unmatched;
            for (const auto& cv : cited.items) {
                if (!factIds.count(strOf(&cv))) {
                    unmatched.insert(strOf(&cv));
                }
            }
            JsonValue um = arr();
            for (const auto& u : unmatched) {
                um.items.push_back(r6t::str(u));
            }
            JsonValue pointed;
            resolve(*doc, pointer, pointed);
            JsonValue row = obj();
            row.members["record_id"] = *at(r, "id");
            row.members["source"] = *at(r, "source");
            JsonValue it = obj();
            it.members["id"] = r6t::str(feature + ":" + campaign + ":" + stem + ":" + std::to_string(i));
            it.members["census_row"] = row;
            it.members["stage"] = r6t::str(stem);
            it.members["stage_title"] = titles.count(key) ? titles.at(key) : r6t::null();
            it.members["kind"] = r6t::str(sp.kind);
            it.members["index"] = r6t::num(static_cast<long long>(i));
            it.members["source_path"] = *at(r, "file");
            it.members["source_sha256"] = r6t::str(fileHash(corpus, *r));
            it.members["pointer"] = r6t::str(pointer);
            it.members["item_sha256"] = r6t::str(mgh::sha256Hex(stored::canonical(pointed)));
            it.members["facts"] = facts;
            it.members["facts_source_path"] = fsrc;
            it.members["facts_source_sha256"] = fsha;
            it.members["cited_fact_ids"] = cited;
            it.members["unmatched_fact_ids"] = um;
            it.members["label"] = at(r, "label") ? *at(r, "label") : r6t::null();
            it.members["provider"] = at(r, "provider") ? *at(r, "provider") : r6t::null();
            it.members["model"] = at(r, "model") ? *at(r, "model") : r6t::null();
            it.members["redaction_note"] = r6t::str(kRedactionNote);
            items.push_back(it);
            texts.insert(strOf(at(r, "id")));
        }
    }
    const auto census = readJson(corpus, kCensusFile);
    std::set<std::string> selSources;
    for (const auto& i : items) {
        selSources.insert(strOf(at(at(&i, "census_row"), "source")));
    }
    if (const JsonValue* srcs = census ? at(&*census, "sources") : nullptr) {
        for (const auto& [sid, src] : srcs->members) {  // sorted(census["sources"].items())
            if (selSources.count(sid)) {
                continue;
            }
            const std::string kind = strOf(at(&src, "kind"));
            JsonValue ns = obj();
            ns.members["level"] = r6t::str("source");
            ns.members["id"] = r6t::str(sid);
            ns.members["reason"] =
                r6t::str(kSourceReasons.count(kind) ? kSourceReasons.at(kind) : "source kind " + kind + ": no stored critique text");
            notSelected.push_back(ns);
        }
    }
    std::stable_sort(items.begin(), items.end(),
                     [](const JsonValue& a, const JsonValue& b) { return strOf(at(&a, "id")) < strOf(at(&b, "id")); });
    std::stable_sort(notSelected.begin(), notSelected.end(), [](const JsonValue& a, const JsonValue& b) {
        const std::string la = strOf(at(&a, "level")), lb = strOf(at(&b, "level"));
        return la != lb ? la < lb : strOf(at(&a, "id")) < strOf(at(&b, "id"));
    });
    JsonValue m = obj();
    m.members["schema"] = r6t::str(kSchema);
    m.members["feature"] = r6t::str("MG-672");
    m.members["r6_id"] = r6t::str("R6-160");
    m.members["loader_version"] = r6t::str("1");  // corpus.py LOADER_VERSION
    m.members["census_file"] = r6t::str(kCensusFile);
    m.members["census_sha256_lf"] = r6t::str(shaLf(corpus.root / kCensusFile));
    m.members["basis"] = r6t::str(
        "recorded data only, read through the R6-220 corpus loader; 0 USD; no provider call; counts and references, not "
        "judgements");
    m.members["provider_calls"] = r6t::num(0);
    m.members["usd"] = r6t::num(0);
    m.members["n_items"] = r6t::num(static_cast<long long>(items.size()));
    m.members["n_critique_texts"] = r6t::num(static_cast<long long>(texts.size()));
    m.members["small_n_note"] = r6t::str("n = " + std::to_string(items.size()) + " items from " + std::to_string(texts.size()) +
                                         " stored critique texts of one MG-642 campaign; reported as is, never padded or "
                                         "synthesised; E48 describes this arm only");
    m.members["labels_note"] = r6t::str("no hand labels; statements are labelled only at run time by the E48 checker");
    m.members["redaction_note"] = r6t::str(kRedactionNote);
    m.members["selection_rule"] = r6t::J(R"({"critique_stages": {"S5a": "critique", "S5b": "critic_diff"},
        "fact_stage": "S4", "fact_ids": "F1..Fn in S4 order, at most 12"})");
    JsonValue itemsArr = arr();
    itemsArr.items = items;
    JsonValue nsArr = arr();
    nsArr.items = notSelected;
    m.members["items"] = itemsArr;
    m.members["not_selected"] = nsArr;
    return m;
}

std::string dumps(const JsonValue& manifest) { return r6t::pyDumps(manifest, 1, false) + "\n"; }

std::vector<std::string> validate(const JsonValue& manifest, const Corpus& corpus) {
    std::vector<std::string> probs;
    std::map<std::string, const JsonValue*> ids;
    for (const auto& r : corpus.records) {
        ids[strOf(at(&r, "id"))] = &r;
    }
    const auto census = readJson(corpus, kCensusFile);
    const JsonValue* csrc = census ? at(&*census, "sources") : nullptr;
    const auto inCensus = [&](const std::string& sid) { return csrc != nullptr && csrc->members.count(sid) == 1; };
    if (!r6t::isStr(at(&manifest, "census_sha256_lf"), shaLf(corpus.root / kCensusFile))) {
        probs.push_back("census_sha256_lf differs from the committed census");
    }
    const JsonValue* itemsV = at(&manifest, "items");
    const std::vector<JsonValue> items = truthy(itemsV) ? itemsV->items : std::vector<JsonValue>{};
    const JsonValue* nItems = at(&manifest, "n_items");
    if (!(nItems && nItems->kind == JsonValue::Kind::Number && r6t::numOf(nItems) == static_cast<double>(items.size()))) {
        probs.push_back("n_items " + pyStr(nItems) + " != " + std::to_string(items.size()) + " items");
    }
    if (!(r6t::isNum(at(&manifest, "provider_calls"), "0") && r6t::isNum(at(&manifest, "usd"), "0"))) {
        probs.push_back("provider_calls and usd must be 0");
    }
    for (const auto& it : items) {
        const std::string iid = pyStr(at(&it, "id"));
        if (!truthy(at(&it, "facts"))) {
            probs.push_back(iid + ": empty fact list");
        }
        const JsonValue* row = at(&it, "census_row");
        const std::string recId = strOf(at(row, "record_id"));
        const JsonValue* rec = ids.count(recId) && at(row, "record_id") ? ids[recId] : nullptr;
        if (rec == nullptr) {
            probs.push_back(iid + ": record " + pyStr(at(row, "record_id")) + " is not in the R6-220 census (loader records)");
        }
        if (!inCensus(strOf(at(row, "source")))) {
            probs.push_back(iid + ": source " + pyStr(at(row, "source")) + " is not in the R6-220 census");
        }
        if (rec != nullptr && strOf(at(rec, "file")) != strOf(at(&it, "source_path"))) {
            probs.push_back(iid + ": source_path differs from the census record's file");
        }
        const std::string disk = diskSha(corpus, strOf(at(&it, "source_path")));
        const std::string ss = strOf(at(&it, "source_sha256"));
        if (!truthy(at(&it, "source_sha256"))) {
            probs.push_back(iid + ": source_sha256 missing");
        } else if (ss != disk || (rec != nullptr && ss != fileHash(corpus, *rec))) {
            probs.push_back(iid + ": source_sha256 differs from the file on disk");
        }
        const std::string fdisk = diskSha(corpus, strOf(at(&it, "facts_source_path")));
        if (!truthy(at(&it, "facts_source_sha256")) || strOf(at(&it, "facts_source_sha256")) != fdisk || fdisk.empty()) {
            probs.push_back(iid + ": facts_source_sha256 missing or differs");
        }
        if (!truthy(at(&it, "item_sha256"))) {
            probs.push_back(iid + ": item_sha256 missing");
        } else if (!disk.empty()) {
            const auto doc = readJson(corpus, strOf(at(&it, "source_path")));
            JsonValue pointed;
            if (!doc || !resolve(*doc, strOf(at(&it, "pointer")), pointed)) {
                probs.push_back(iid + ": pointer " + pyStr(at(&it, "pointer")) + " does not resolve");
            } else if (mgh::sha256Hex(stored::canonical(pointed)) != strOf(at(&it, "item_sha256"))) {
                probs.push_back(iid + ": item_sha256 differs from the pointed object");
            }
        }
        std::set<std::string> fids;
        if (const JsonValue* fs2 = at(&it, "facts"); truthy(fs2) && fs2->kind == JsonValue::Kind::Array) {
            for (const auto& f : fs2->items) {
                fids.insert(strOf(at(&f, "id")));
            }
        }
        std::set<std::string> diff;
        if (const JsonValue* cf = at(&it, "cited_fact_ids"); truthy(cf) && cf->kind == JsonValue::Kind::Array) {
            for (const auto& cv : cf->items) {
                if (!fids.count(strOf(&cv))) {
                    diff.insert(strOf(&cv));
                }
            }
        }
        std::vector<std::string> um;
        if (const JsonValue* u = at(&it, "unmatched_fact_ids"); truthy(u) && u->kind == JsonValue::Kind::Array) {
            for (const auto& x : u->items) {
                um.push_back(strOf(&x));
            }
        }
        if (std::vector<std::string>(diff.begin(), diff.end()) != um) {
            probs.push_back(iid + ": unmatched_fact_ids does not equal the cited ids absent from the fact list");
        }
    }
    std::set<std::string> selected, selSources;
    for (const auto& i : items) {
        selected.insert(strOf(at(at(&i, "census_row"), "record_id")));
        selSources.insert(strOf(at(at(&i, "census_row"), "source")));
    }
    std::set<std::pair<std::string, std::string>> listed;
    if (const JsonValue* ns = at(&manifest, "not_selected"); truthy(ns) && ns->kind == JsonValue::Kind::Array) {
        for (const auto& n : ns->items) {
            const std::string reason = strOf(at(&n, "reason"));
            if (reason.find_first_not_of(" \t\r\n") != std::string::npos) {
                listed.insert({strOf(at(&n, "level")), strOf(at(&n, "id"))});
            }
        }
    }
    for (const auto& r : corpus.records) {
        if (!r6t::isStr(at(&r, "kind"), "stage")) {
            continue;
        }
        const std::string id = strOf(at(&r, "id"));
        if (!selected.count(id) && !listed.count({"record", id})) {
            probs.push_back("stage record " + id + " neither selected nor listed with a reason");
        }
    }
    if (csrc != nullptr) {
        for (const auto& [sid, v] : csrc->members) {
            if (!selSources.count(sid) && !listed.count({"source", sid})) {
                probs.push_back("census source " + sid + " neither selected nor listed with a reason");
            }
        }
    }
    return probs;
}

bool itemObject(const JsonValue& item, const Corpus& corpus, JsonValue& out, std::string& error) {
    const std::string id = strOf(at(&item, "id"));
    const JsonValue* rec = nullptr;
    for (const auto& r : corpus.records) {
        if (r6t::isStr(at(&r, "id"), strOf(at(at(&item, "census_row"), "record_id")))) {
            rec = &r;
        }
    }
    if (rec == nullptr || strOf(at(rec, "file")) != strOf(at(&item, "source_path"))) {
        error = id + ": not a census record of this corpus";
        return false;
    }
    const std::string raw = r6t::readFile(corpus.root / r6t::u8path(strOf(at(rec, "file"))));
    if (mgh::sha256Hex(raw) != strOf(at(&item, "source_sha256"))) {
        error = id + ": source_sha256 differs";
        return false;
    }
    const auto doc = r6t::parse(raw);
    if (!doc || !resolve(*doc, strOf(at(&item, "pointer")), out)) {
        error = id + ": pointer does not resolve";
        return false;
    }
    if (mgh::sha256Hex(stored::canonical(out)) != strOf(at(&item, "item_sha256"))) {
        error = id + ": item_sha256 differs";
        return false;
    }
    return true;
}

std::vector<std::string> networkUses(const std::vector<fs::path>& sources) {
    static const char* const kHeaders[] = {"winsock", "ws2tcpip", "sys/socket.h", "netinet/", "arpa/inet.h", "netdb.h",
                                           "QtNetwork", "QNetwork", "QTcpSocket", "QUdpSocket", "curl/", "httplib", "wininet.h",
                                           "winhttp.h"};
    std::vector<std::string> out;
    for (const auto& p : sources) {
        std::istringstream in(r6t::readFile(p));
        std::string line;
        while (std::getline(in, line)) {
            const auto b = line.find_first_not_of(" \t");
            if (b == std::string::npos || line.compare(b, 8, "#include") != 0) {
                continue;
            }
            for (const char* h : kHeaders) {
                if (line.find(h, b) != std::string::npos) {
                    out.push_back(r6t::text(p.filename()) + ": " + h);
                }
            }
        }
    }
    std::sort(out.begin(), out.end());
    out.erase(std::unique(out.begin(), out.end()), out.end());
    return out;
}

}  // namespace stored
