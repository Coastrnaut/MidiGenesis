// MG-1336: backlog.cap_0050.ac01..ac04 for `mg_evidence spend-reconcile`. Plants synthetic lanes (journal, usage,
// tariff, policy, provider totals, manifest), runs the command and compares every report cell with an answer key the
// test computes itself from its own tariff constants and its own fixed-point formula (never the product's). Five planted
// faulty reconcilers (the answer key with one fault) must each be caught by the same comparison, naming the request or
// lane. Planted inputs only: no provider, no network, no key, 0 USD.
// Usage: mg_evidence_spend_reconcile_test ac01|ac02|ac03|ac04 WORK-FOLDER
#include <cstdint>

#ifdef _WIN32
// held_file.h starts a std::thread. The CRT's <process.h>, which <thread> needs, is hidden by tools/ledger/process.h on this
// test's include path (as in tools/evidence/cards.cpp); declare the one function needed.
extern "C" std::uintptr_t __cdecl _beginthreadex(void*, unsigned, unsigned(__stdcall*)(void*), void*, unsigned, unsigned*);
#endif

#include "cli.h"
#include "files.h"

#include "midigenesis/core/json.h"

#include "../../support/held_file.h"

#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

using namespace mgevidence;

namespace {

using I64 = std::int64_t;
using Opt = std::optional<I64>;

int failures = 0;
std::string caseName;

void check(bool good, const std::string& what) {
    if (good) return;
    ++failures;
    std::cout << "FAIL: " << what << "\n";
}

// The test's own tariff (micro-USD per million tokens; batch 1/2; fee per web search).
constexpr I64 kInput = 3000000, kCacheRead = 300000, kWrite5m = 3750000, kWrite1h = 6000000, kOutput = 15000000;
constexpr I64 kSearch = 10000;

I64 tokens(I64 n, I64 ratePerMillion) { return (n * ratePerMillion + 999999) / 1000000; }  // small planted values only
I64 half(I64 v) { return (v + 1) / 2; }

enum class Ledger { Charged, Open, Uncertain, SpendRefused, RateLimited, Reserved, Absent };

struct Usage {
    bool row = true;       // a usage row exists
    bool reported = true;  // false: every usage field is '-'
    I64 input = 0, cacheRead = 0, write5m = 0, write1h = 0, output = 0, searches = 0;
    bool batch = false;
};

struct Req {
    std::string lane, name;
    Ledger ledger = Ledger::Charged;
    Usage usage;
    I64 worst = 50000;
    Opt cost;  // a charged request's booked cost; default: the expected booking under the plant's policy
    bool replayed = false;
};

struct Plant {
    std::vector<Req> reqs;
    std::string cached = "billed_rates", batch = "discounted";
    I64 unit = 1;                              // the provider page's smallest step (unit_micros): 1 or 10000
    std::map<std::string, I64> providerExtra;  // added to the lane's billed sum, rounded to `unit`, in the provider-total file
    std::map<std::string, std::vector<std::string>> manifestOnlyRefused;  // lane -> refused ids only the manifest lists
};

struct Cell {
    std::string state;
    Opt billed, booked, expected, uncached, difference;
    I64 held = 0;
    bool operator==(const Cell&) const = default;
};
struct LaneCell {
    I64 billed = 0, booked = 0, held = 0, dispatched = 0, refused = 0;
    Opt difference;
    bool reconciled = true;
    bool operator==(const LaneCell&) const = default;
};
struct Cells {
    std::map<std::string, Cell> requests;
    std::map<std::string, LaneCell> lanes;
    I64 billed = 0, booked = 0, held = 0;
    bool reconciled = true;
};

enum class Fault { None, Conflate, UnresolvedAsBilled, AbsentAsZero, OmitLane, NotRounded };

// What the request books under the plant's policy (the test's own formula, contracts/spend-reconcile.md "Amounts").
struct Amounts {
    I64 classes = 0, uncachedClasses = 0, fees = 0, billed = 0, expected = 0;
};
Amounts amounts(const Plant& p, const Usage& u) {
    Amounts a;
    a.classes = tokens(u.input, kInput) + tokens(u.cacheRead, kCacheRead) + tokens(u.write5m, kWrite5m) +
                tokens(u.write1h, kWrite1h) + tokens(u.output, kOutput);
    a.uncachedClasses = tokens(u.input, kInput) + tokens(u.cacheRead, kInput) + tokens(u.write5m, kInput) +
                        tokens(u.write1h, kInput) + tokens(u.output, kOutput);
    a.fees = u.searches * kSearch;
    a.billed = (u.batch ? half(a.classes) : a.classes) + a.fees;
    const I64 base = p.cached == "billed_rates" ? a.classes : a.uncachedClasses;
    a.expected = (u.batch && p.batch == "discounted" ? half(base) : base) + a.fees;
    return a;
}

// FR-007: half up to the provider's unit. Written out here, not taken from the product.
I64 roundedTo(I64 unit, I64 v) { return v % unit * 2 >= unit ? v - v % unit + unit : v - v % unit; }

I64 costOf(const Plant& p, const Req& r) { return r.cost ? *r.cost : amounts(p, r.usage).expected; }

// The answer key (fault None) and the five planted faulty reconcilers.
Cells reconcileKey(const Plant& p, Fault fault, const std::string& omitLane = {}) {
    Cells k;
    std::map<std::string, bool> laneBad;
    for (const auto& r : p.reqs) {
        const bool usage = r.usage.row && r.usage.reported;
        const Amounts a = amounts(p, r.usage);
        LaneCell& lane = k.lanes[r.lane];
        laneBad[r.lane];  // every lane has an entry
        Cell c;
        if (usage) c.uncached = a.uncachedClasses + a.fees;
        switch (r.ledger) {
            case Ledger::Charged:
                c.state = "billed";
                c.booked = costOf(p, r);
                if (usage) {
                    c.billed = fault == Fault::Conflate ? *c.booked : a.billed;  // planted: the booking shown as the bill
                    c.expected = a.expected;
                } else {
                    laneBad[r.lane] = true;  // spend.usage_missing
                }
                ++lane.dispatched;
                break;
            case Ledger::Open:
            case Ledger::Uncertain:
                c.state = "unanswered";
                c.booked = r.worst;
                c.held = r.worst;
                c.expected = r.worst;
                if (fault == Fault::UnresolvedAsBilled) {  // planted: the unresolved booking counted as billed
                    c.state = "billed";
                    c.billed = r.worst;
                    c.held = 0;
                }
                if (fault == Fault::AbsentAsZero) c.billed = 0;  // planted: absent usage shown as 0
                ++lane.dispatched;
                break;
            case Ledger::SpendRefused:
            case Ledger::RateLimited:
                c.state = "refused";
                c.booked = 0;
                c.expected = 0;
                if (fault == Fault::AbsentAsZero) c.billed = 0;
                ++lane.refused;
                break;
            case Ledger::Reserved:
                c.state = "released";
                c.booked = 0;
                break;
            case Ledger::Absent:
                c.state = r.replayed ? "replayed" : "not_dispatched";
                c.uncached.reset();
                break;
        }
        if (c.booked && c.expected) c.difference = *c.booked - *c.expected;
        if (c.difference && *c.difference != 0) laneBad[r.lane] = true;
        if (c.billed) lane.billed += *c.billed;
        if (c.state == "billed" || c.state == "unanswered" || c.state == "refused") lane.booked += c.booked.value_or(0);
        lane.held += c.held;
        k.requests[r.name] = c;
    }
    for (const auto& [name, ids] : p.manifestOnlyRefused)
        if (!ids.empty()) laneBad[name] = true;
    for (auto& [name, lane] : k.lanes) {
        // The provider total is the lane's true bill (from the key without faults) plus the planted extra.
        I64 trueBill = 0;
        for (const auto& r : p.reqs)
            if (r.lane == name && r.ledger == Ledger::Charged && r.usage.row && r.usage.reported) trueBill += amounts(p, r.usage).billed;
        const auto extra = p.providerExtra.find(name);
        const I64 provider = roundedTo(p.unit, trueBill) + (extra == p.providerExtra.end() ? 0 : extra->second);
        lane.difference = provider - (fault == Fault::NotRounded ? lane.billed : roundedTo(p.unit, lane.billed));  // planted: not rounded
        lane.reconciled = !laneBad[name] && *lane.difference == 0;
        k.billed += lane.billed;
        k.booked += lane.booked;
        k.held += lane.held;
        k.reconciled = k.reconciled && lane.reconciled;
    }
    if (fault == Fault::OmitLane) k.lanes.erase(omitLane);  // planted: the lane is left out, the grand total still balances
    return k;
}

// The names whose cells differ: request names, "lane:<name>" and "run".
std::set<std::string> differences(const Cells& key, const Cells& got) {
    std::set<std::string> out;
    std::set<std::string> names;
    for (const auto& [n, c] : key.requests) names.insert(n);
    for (const auto& [n, c] : got.requests) names.insert(n);
    for (const auto& n : names) {
        const auto a = key.requests.find(n), b = got.requests.find(n);
        if (a == key.requests.end() || b == got.requests.end() || !(a->second == b->second)) out.insert(n);
    }
    std::set<std::string> lanes;
    for (const auto& [n, c] : key.lanes) lanes.insert(n);
    for (const auto& [n, c] : got.lanes) lanes.insert(n);
    for (const auto& n : lanes) {
        const auto a = key.lanes.find(n), b = got.lanes.find(n);
        if (a == key.lanes.end() || b == got.lanes.end() || !(a->second == b->second)) out.insert("lane:" + n);
    }
    if (key.billed != got.billed || key.booked != got.booked || key.held != got.held || key.reconciled != got.reconciled)
        out.insert("run");
    return out;
}

std::string joined(const std::set<std::string>& s) {
    std::string out;
    for (const auto& x : s) out += (out.empty() ? "" : ", ") + x;
    return out.empty() ? "(none)" : out;
}

Opt optOf(const mg::Json& j) { return j.isNull() ? Opt() : Opt(j.asInt()); }

Cells cellsOf(const mg::Json& report) {
    Cells c;
    for (const auto& r : report["requests"].asArray()) {
        Cell x;
        x.state = r["state"].asString();
        x.billed = optOf(r["billed_micros"]);
        x.booked = optOf(r["booked_micros"]);
        x.expected = optOf(r["expected_booking_micros"]);
        x.uncached = optOf(r["uncached_equivalent_micros"]);
        x.difference = optOf(r["difference_micros"]);
        x.held = r["held_micros"].asInt();
        c.requests[r["request"].asString()] = x;
    }
    for (const auto& l : report["lanes"].asArray()) {
        LaneCell x;
        x.billed = l["billed_micros"].asInt();
        x.booked = l["booked_micros"].asInt();
        x.held = l["held_micros"].asInt();
        x.dispatched = l["dispatched"].asInt();
        x.refused = l["refused"].asInt();
        x.difference = optOf(l["difference_micros"]);
        x.reconciled = l["reconciled"].asBool();
        c.lanes[l["lane"].asString()] = x;
    }
    c.billed = report["totals"]["billed_micros"].asInt();
    c.booked = report["totals"]["booked_micros"].asInt();
    c.held = report["totals"]["held_micros"].asInt();
    c.reconciled = report["reconciled"].asBool();
    return c;
}

// Writes the plant's six input files into `dir`.
void writePlant(const Plant& p, const fs::path& dir) {
    fs::create_directories(dir);
    std::set<std::string> lanes;
    for (const auto& r : p.reqs) lanes.insert(r.lane);
    // Journal (mg.budget_journal/1).
    mg::Json header = mg::Json::object();
    header["schema"] = "mg.budget_journal/1";
    header["kappa"] = "1/1";
    header["global_cap_micros"] = I64{100000000};
    mg::Json pots = mg::Json::object();
    for (const auto& l : lanes) pots[l] = I64{10000000};
    header["pots"] = pots;
    header["created_utc"] = "2026-12-01T00:00:00Z";
    std::string journal = header.dump() + "\n";
    int next = 1;
    const auto line = [&](const std::string& event, const std::string& id, const std::map<std::string, mg::Json>& more) {
        mg::Json j = mg::Json::object();
        j["event"] = event;
        j["id"] = id;
        j["utc"] = "2026-12-01T00:00:00Z";
        for (const auto& [k, v] : more) j[k] = v;
        journal += j.dump() + "\n";
    };
    for (const auto& r : p.reqs) {
        if (r.ledger == Ledger::Absent) continue;
        const std::string id = r.lane + "-" + std::to_string(++next);
        line("reserve", id, {{"pot", r.lane}, {"kind", "request"}, {"request", r.name}, {"amount_micros", r.worst}});
        if (r.ledger == Ledger::Reserved) continue;
        line("dispatch", id, {{"amount_micros", r.worst}});
        if (r.ledger == Ledger::Charged) line("settle", id, {{"outcome", "charged"}, {"cost_micros", costOf(p, r)}});
        if (r.ledger == Ledger::Uncertain) line("settle", id, {{"outcome", "uncertain"}, {"cost_micros", I64{0}}});
        if (r.ledger == Ledger::SpendRefused) line("settle", id, {{"outcome", "spend_refused"}, {"cost_micros", I64{0}}});
        if (r.ledger == Ledger::RateLimited) line("settle", id, {{"outcome", "rate_limited"}, {"cost_micros", I64{0}}});
    }
    writeBytes(dir / "journal.jsonl", journal);
    // Usage (MG-1153 columns).
    std::string usage = "request_id\tlane\tbound_version\te_micro_usd\tinput\tcache_read\tcache_write_5m\tcache_write_1h\toutput\t"
                        "size_tier\tservice_tier\tpriority_tier\tbatch_tier\tfees\n";
    for (const auto& r : p.reqs) {
        if (!r.usage.row) continue;
        const Usage& u = r.usage;
        usage += r.name + "\t" + r.lane + "\tv1\t" + std::to_string(r.worst);
        if (!u.reported) {
            for (int i = 0; i < 10; ++i) usage += "\t-";
        } else {
            for (const I64 n : {u.input, u.cacheRead, u.write5m, u.write1h, u.output}) usage += "\t" + std::to_string(n);
            usage += std::string("\tstandard\tstandard\tnone\t") + (u.batch ? "batch" : "none") + "\t" +
                     (u.searches ? "web_search:" + std::to_string(u.searches) : std::string("none"));
        }
        usage += "\n";
    }
    writeBytes(dir / "usage.tsv", usage);
    // Tariff.
    mg::Json rates = mg::Json::object();
    rates["input"] = kInput;
    rates["cache_read"] = kCacheRead;
    rates["cache_write_5m"] = kWrite5m;
    rates["cache_write_1h"] = kWrite1h;
    rates["output"] = kOutput;
    mg::Json tiers = mg::Json::object();
    tiers["batch_tier"]["none"] = "1/1";
    tiers["batch_tier"]["batch"] = "1/2";
    tiers["size_tier"]["standard"] = "1/1";
    tiers["service_tier"]["standard"] = "1/1";
    tiers["priority_tier"]["none"] = "1/1";
    mg::Json fees = mg::Json::object();
    fees["web_search"] = kSearch;
    mg::Json tariff = mg::Json::object();
    tariff["schema"] = "mg.spend_tariff/1";
    tariff["dated"] = "2026-12-01";
    tariff["rates"] = rates;
    tariff["tiers"] = tiers;
    tariff["fees"] = fees;
    writeBytes(dir / "tariff.json", tariff.dump() + "\n");
    // Policy.
    mg::Json policy = mg::Json::object();
    policy["schema"] = "mg.spend_accounting_policy/1";
    policy["name"] = "synthetic";
    policy["cached"] = p.cached;
    policy["batch"] = p.batch;
    policy["unanswered"] = "worst_case_held";
    writeBytes(dir / "policy.json", policy.dump() + "\n");
    // Provider totals: each lane's true bill plus the planted extra.
    mg::Json totals = mg::Json::object();
    for (const auto& l : lanes) {
        I64 bill = 0;
        for (const auto& r : p.reqs)
            if (r.lane == l && r.ledger == Ledger::Charged && r.usage.row && r.usage.reported) bill += amounts(p, r.usage).billed;
        const auto extra = p.providerExtra.find(l);
        totals[l] = roundedTo(p.unit, bill) + (extra == p.providerExtra.end() ? 0 : extra->second);
    }
    mg::Json provider = mg::Json::object();
    provider["schema"] = "mg.spend_provider_total/1";
    provider["read_utc"] = "2026-12-02T00:00:00Z";
    provider["unit_micros"] = p.unit;
    provider["lanes"] = totals;
    writeBytes(dir / "provider.json", provider.dump() + "\n");
    // Manifest, written from the plant (independent of the journal file).
    mg::Json mlanes = mg::Json::object();
    for (const auto& l : lanes) {
        mg::Json d = mg::Json::array(), f = mg::Json::array(), rp = mg::Json::array();
        for (const auto& r : p.reqs) {
            if (r.lane != l) continue;
            if (r.replayed) rp.push(r.name);
            else if (r.ledger == Ledger::Charged || r.ledger == Ledger::Open || r.ledger == Ledger::Uncertain) d.push(r.name);
            else if (r.ledger == Ledger::SpendRefused || r.ledger == Ledger::RateLimited) f.push(r.name);
        }
        const auto more = p.manifestOnlyRefused.find(l);
        if (more != p.manifestOnlyRefused.end())
            for (const auto& id : more->second) f.push(id);
        mg::Json sets = mg::Json::object();
        sets["dispatched"] = d;
        sets["refused"] = f;
        sets["replayed"] = rp;
        mlanes[l] = sets;
    }
    mg::Json manifest = mg::Json::object();
    manifest["schema"] = "mg.spend_lane_manifest/1";
    manifest["lanes"] = mlanes;
    writeBytes(dir / "manifest.json", manifest.dump() + "\n");
}

struct Run {
    int exit = -1;
    std::string text;
    mg::Json report;
    std::string reportBytes;
};

Run reconcile(const Plant& p, const fs::path& dir) {
    writePlant(p, dir);
    const auto policyBytes = readBytes(dir / "policy.json");
    const std::vector<std::string> words = {"spend-reconcile", "--journal", pathToUtf8(dir / "journal.jsonl"), "--usage",
                                            pathToUtf8(dir / "usage.tsv"), "--tariff", pathToUtf8(dir / "tariff.json"),
                                            "--policy", pathToUtf8(dir / "policy.json"), "--policy-sha256",
                                            sha256(policyBytes ? *policyBytes : std::string()), "--provider-total",
                                            pathToUtf8(dir / "provider.json"), "--manifest", pathToUtf8(dir / "manifest.json"),
                                            "--out", pathToUtf8(dir / "report.json"), "--json"};
    Run run;
    std::string out, err;
    run.exit = runCli(words, out, err);
    run.text = out + err;
    if (const auto bytes = readBytes(dir / "report.json")) {
        run.reportBytes = *bytes;
        if (auto doc = mg::Json::parse(*bytes); doc.ok()) run.report = doc.value();
    }
    return run;
}

// The product report must equal the answer key cell by cell, with exit 0 when the key reconciles and 5 otherwise.
Cells expectKey(const Plant& p, const Run& run, const std::string& label) {
    const Cells key = reconcileKey(p, Fault::None);
    check(run.exit == (key.reconciled ? 0 : 5), label + ": exit " + std::to_string(run.exit) + ": " + run.text);
    check(run.report.isObject(), label + ": no report");
    if (!run.report.isObject()) return key;
    const Cells got = cellsOf(run.report);
    const auto diff = differences(key, got);
    check(diff.empty(), label + ": the report differs from the answer key at " + joined(diff));
    return key;
}

// A planted reconciler must be caught by the answer-key comparison, and the comparison must name `name`.
void expectCaught(const Plant& p, Fault fault, const std::string& name, const std::string& label, const std::string& omit = {}) {
    const auto diff = differences(reconcileKey(p, Fault::None), reconcileKey(p, fault, omit));
    check(diff.count(name) == 1, label + ": planted reconciler not caught at " + name + " (differences: " + joined(diff) + ")");
    if (diff.count(name)) std::cout << "planted " << label << " caught: " << joined(diff) << "\n";
}

bool hasFinding(const Run& run, const std::string& code, const std::string& who) {
    for (const auto& f : run.report["findings"].asArray())
        if (f["code"].asString() == code && (f["request"].asString() == who || f["lane"].asString() == who)) return true;
    return false;
}

Req charged(const std::string& lane, const std::string& name, Usage u) {
    Req r;
    r.lane = lane;
    r.name = name;
    r.usage = u;
    return r;
}
Req other(const std::string& lane, const std::string& name, Ledger l, I64 worst) {
    Req r;
    r.lane = lane;
    r.name = name;
    r.ledger = l;
    r.worst = worst;
    r.usage.reported = false;
    return r;
}

// AC-1: cache-write, cache-read, batch and plain requests under both policies; the conflating reconciler is caught.
void ac01(const fs::path& work) {
    Plant p;
    Usage write;
    write.input = 100, write.write5m = 1000, write.write1h = 500, write.output = 50;
    Usage read;
    read.cacheRead = 4000, read.write5m = 1000, read.output = 300;  // AC1.1: 1,000 cache-write and 4,000 cache-read
    Usage batch;
    batch.input = 2000, batch.output = 1000, batch.batch = true;
    Usage plain;
    plain.input = 1234, plain.output = 56, plain.searches = 2;
    p.reqs = {charged("lane-x", "w1", write), charged("lane-x", "r1", read), charged("lane-x", "bt", batch),
              charged("lane-x", "pl", plain)};
    // AC1.1 by hand: r1 billed 4000*0.3 + 1000*3.75 + 300*15 = 1200 + 3750 + 4500 = 9450; uncached 5000*3 + 4500 = 19500.
    check(amounts(p, read).billed == 9450 && amounts(p, read).uncachedClasses == 19500, "ac01: the answer key's own r1 sums");
    expectKey(p, reconcile(p, work / "billed"), "ac01 billed_rates/discounted");

    Plant u = p;
    u.cached = "uncached";
    u.batch = "undiscounted";  // the ledger books the uncached amounts: reconciled, bills still per tariff
    const Run uncached = reconcile(u, work / "uncached");
    expectKey(u, uncached, "ac01 uncached/undiscounted");
    expectCaught(u, Fault::Conflate, "r1", "conflating (discounted bill against uncached booking)");

    Plant m = p;  // AC1.2: the batch request booked undiscounted under a discounted policy
    m.reqs[2].cost = amounts(m, batch).classes + amounts(m, batch).fees;
    const Run mismatch = reconcile(m, work / "mismatch");
    expectKey(m, mismatch, "ac01 batch booked undiscounted");
    check(hasFinding(mismatch, "spend.policy_mismatch", "bt"), "ac01: the policy mismatch of bt is not named");
}

// AC-2: two billed requests and one unresolved dispatch; a differing provider total; unresolved-as-billed caught.
void ac02(const fs::path& work) {
    Plant p;
    Usage a;
    a.input = 500, a.output = 100;
    Usage b;
    b.cacheRead = 2000, b.write5m = 300, b.output = 40;
    p.reqs = {charged("lane-y", "p1", a), charged("lane-y", "p2", b), other("lane-y", "u1", Ledger::Open, 70000)};
    const Run ok = reconcile(p, work / "reconciled");
    expectKey(p, ok, "ac02 reconciled");
    check(ok.exit == 0, "ac02: the lane does not reconcile when the provider total equals the two bills");
    if (ok.report.isObject()) {
        Cells got = cellsOf(ok.report);
        check(got.requests["u1"].held == 70000 && !got.requests["u1"].billed, "ac02: u1 is not held only at its worst case");
    }
    Plant d = p;
    d.providerExtra["lane-y"] = 123;
    const Run differs = reconcile(d, work / "differs");
    expectKey(d, differs, "ac02 provider differs");
    check(differs.exit == 5 && hasFinding(differs, "spend.provider_difference", "lane-y"), "ac02: the provider difference is not named");
    if (differs.report.isObject()) check(cellsOf(differs.report).lanes["lane-y"].difference == Opt(123), "ac02: signed difference is not 123");
    expectCaught(p, Fault::UnresolvedAsBilled, "u1", "unresolved-as-billed");
    // FR-007: the provider's page shows cents. 34354 is 30000 there, 35000 is 40000 (half up), 34999 is 30000.
    Plant cents;
    cents.unit = 10000;
    const auto bill = [](I64 input, I64 cacheRead) {
        Usage u;
        u.input = input, u.cacheRead = cacheRead;
        return u;
    };
    cents.reqs = {charged("lane-down", "c1", bill(11451, 1)), charged("lane-half", "c2", bill(11666, 4)), charged("lane-under", "c3", bill(11666, 1))};
    const Run shown = reconcile(cents, work / "cents");
    expectKey(cents, shown, "ac02 cents");
    check(shown.exit == 0, "ac02: bills that equal the provider's cents do not reconcile");
    std::map<std::string, std::pair<I64, I64>> seen;  // lane -> bill, rounded bill
    for (const auto& l : shown.report["lanes"].asArray()) seen[l["lane"].asString()] = {l["billed_micros"].asInt(), l["billed_rounded_micros"].asInt()};
    check(seen["lane-down"] == std::pair<I64, I64>{34354, 30000}, "ac02: 34354 is not shown as 30000");
    check(seen["lane-half"] == std::pair<I64, I64>{35000, 40000}, "ac02: 35000 is not shown as 40000");
    check(seen["lane-under"] == std::pair<I64, I64>{34999, 30000}, "ac02: 34999 is not shown as 30000");
    expectCaught(cents, Fault::NotRounded, "lane:lane-down", "not-rounded");
}

// AC-3: unanswered and billed apart, byte-identical reruns, a replay changes no total, absent-as-zero caught.
void ac03(const fs::path& work) {
    Plant p;
    Usage a;
    a.input = 800, a.output = 120;
    Req n1 = other("lane-z", "n1", Ledger::Open, 60000);
    n1.usage.row = false;  // no usage row at all
    p.reqs = {charged("lane-z", "q1", a), n1, other("lane-z", "n2", Ledger::Uncertain, 25000)};
    const Run one = reconcile(p, work / "one");
    const Run two = reconcile(p, work / "two");
    const Cells key = expectKey(p, one, "ac03 first run");
    check(!one.reportBytes.empty() && one.reportBytes == two.reportBytes, "ac03: two runs give different reports");
    check(one.report.isObject() && one.report["requests"].asArray().size() == 3, "ac03: the report does not list 3 requests");
    for (const auto& r : one.report["requests"].asArray())
        if (r["request"].asString() == "n1") check(r["billed_micros"].isNull(), "ac03: the unanswered bill is not absent (null)");
    check(key.billed == amounts(p, a).billed, "ac03: the billed total counts more than the billed request");

    Plant r = p;
    Req rp = other("lane-z", "rp1", Ledger::Absent, 0);
    rp.usage.row = false;
    rp.replayed = true;
    r.reqs.push_back(rp);
    const Run replayed = reconcile(r, work / "replayed");
    expectKey(r, replayed, "ac03 replayed");
    if (replayed.report.isObject() && one.report.isObject()) {
        Cells a1 = cellsOf(one.report), a2 = cellsOf(replayed.report);
        check(a1.billed == a2.billed && a1.booked == a2.booked && a1.held == a2.held, "ac03: a replay changed a run total");
        check(a1.lanes["lane-z"].billed == a2.lanes["lane-z"].billed && a1.lanes["lane-z"].booked == a2.lanes["lane-z"].booked &&
                  a1.lanes["lane-z"].held == a2.lanes["lane-z"].held,
              "ac03: a replay changed a lane total");
    }
    // FR-009: a request listed as replayed that the ledger dispatched is named.
    Plant x = p;
    x.reqs[0].replayed = true;
    const Run dispatched = reconcile(x, work / "replay-dispatched");
    check(dispatched.exit == 5 && hasFinding(dispatched, "spend.replay_dispatched", "q1"), "ac03: a dispatched replay is not named");
    expectCaught(p, Fault::AbsentAsZero, "n1", "absent-as-zero");
}

// AC-4: three lanes, one with a credit refusal; a refused request missing from the ledger; omitted lane caught.
void ac04(const fs::path& work) {
    Plant p;
    Usage a;
    a.input = 400, a.output = 90;
    Usage b;
    b.input = 1500, b.cacheRead = 3000, b.output = 200, b.batch = true;
    p.reqs = {charged("lane-1", "k1", a), charged("lane-1", "k2", b), charged("lane-2", "k3", a),
              other("lane-2", "k4", Ledger::Open, 45000), charged("lane-3", "k5", b),
              other("lane-3", "k6", Ledger::SpendRefused, 30000)};
    const Run ok = reconcile(p, work / "reconciled");
    expectKey(p, ok, "ac04 three lanes");
    check(ok.exit == 0, "ac04: three matching lanes do not reconcile");
    Plant m = p;
    m.manifestOnlyRefused["lane-2"] = {"k9"};  // the lane driver recorded a refusal the ledger lacks
    const Run missing = reconcile(m, work / "refusal-missing");
    expectKey(m, missing, "ac04 refusal missing from the ledger");
    check(missing.exit == 5 && hasFinding(missing, "spend.ledger_missing", "k9"), "ac04: the missing refused request is not named");
    expectCaught(p, Fault::OmitLane, "lane:lane-2", "omitted lane with a balanced grand total", "lane-2");
    const Cells key = reconcileKey(p, Fault::None), omitted = reconcileKey(p, Fault::OmitLane, "lane-2");
    check(key.billed == omitted.billed && key.booked == omitted.booked, "ac04: the planted omitted-lane total does not balance");

    // FR-001: a report that can't be written ends with 3; it is no input, although it can't be read and compared.
    const fs::path folder = work / "out-is-a-folder" / "report.json";
    fs::create_directories(folder);
    const Run onFolder = reconcile(p, folder.parent_path());
    check(onFolder.exit == 3 && onFolder.text.find("evidence.io.write") != std::string::npos, "ac04: --out is a folder: exit " + std::to_string(onFolder.exit) + ": " + onFolder.text);
    check(fs::is_directory(folder) && !fs::exists(folder.parent_path() / ".report.json.tmp"), "ac04: --out is a folder: it is gone, or the hidden file is left");
    if (mg::test::kHoldsBlock) {  // Windows: another program has the older report open and lets nobody read it
        const fs::path older = work / "out-is-locked" / "report.json";
        fs::create_directories(older.parent_path());
        check(writeBytes(older, "an older report"), "ac04: the older report");
        mg::test::HeldFile held(older, mg::test::Shares::Nothing, std::chrono::seconds(60));
        check(held.held(), "ac04: the older report could not be locked");
        const Run onLocked = reconcile(p, older.parent_path());
        held.release();
        check(onLocked.exit == 3 && onLocked.text.find("evidence.io.write") != std::string::npos, "ac04: --out is locked: exit " + std::to_string(onLocked.exit) + ": " + onLocked.text);
        check(readBytes(older) == std::optional<std::string>("an older report"), "ac04: the locked report was changed");
    }
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 3) {
        std::cout << "usage: mg_evidence_spend_reconcile_test ac01|ac02|ac03|ac04 WORK\n";
        return 2;
    }
    caseName = argv[1];
    const fs::path work = pathFromUtf8(argv[2]);
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work, ec);
    if (caseName == "ac01") ac01(work);
    else if (caseName == "ac02") ac02(work);
    else if (caseName == "ac03") ac03(work);
    else if (caseName == "ac04") ac04(work);
    else {
        std::cout << "unknown case " << caseName << "\n";
        return 2;
    }
    if (failures) {
        std::cout << "spend_reconcile_test " << caseName << ": " << failures << " failure(s)\n";
        return 1;
    }
    std::cout << "spend_reconcile_test " << caseName << ": OK\n";
    return 0;
}
