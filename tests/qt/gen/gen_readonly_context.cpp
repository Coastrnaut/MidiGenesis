// MG-1146 (GEN adapter b): G3 read-only context and G4 refusals (contract
// specs/1146-mg-1146-gen-adapter-b-g3-read-only-context/contracts/gen-readonly-context.md). Planted snapshots, tools,
// guard lists and shared facts (tests/fixtures/gen1146), a scripted mock provider and the transport spy only: no key
// file, no provider chain, no transport. CTest: gen.readonly_context (every slot) and gen.no_hidden_constraint
// (hiddenConstraintCheck).
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include <atomic>
#include <set>
#include <thread>

#include "../../tools/real_validation.h"
#include "midigenesis/ai/gen_readonly.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/call_guard.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/workspace/store.h"

using namespace mg;

namespace {

std::set<std::string> registeredFamilies() {
    std::set<std::string> f;
    for (const auto& s : analysis::metricRegistry()) f.insert(s.family);
    return f;
}
QString fixture(const QString& name) { return QStringLiteral(MG_FIXTURE_DIR "/gen1146/") + name; }
QByteArray readBytes(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
std::string sha(const QByteArray& b) { return QCryptographicHash::hash(b, QCryptographicHash::Sha256).toHex().toStdString(); }
Json readJson(const QString& path) {
    auto j = Json::parse(readBytes(path).toStdString());
    return j.ok() ? j.value() : Json();
}
bool spyZero() {
    const auto c = mgrv::transportSpy();
    return c.chainBuilds == 0 && c.adapterSends == 0 && c.wireSends == 0 && c.transportAttempts == 0 && c.hostLookups == 0 && c.networkObjects == 0;
}

Json objectSchema() {
    Json s = Json::object();
    s["type"] = "object";
    s["properties"] = Json::object();
    s["required"] = Json::array();
    s["additionalProperties"] = false;
    return s;
}
ai::ClientTool planted(const std::string& name, ai::ToolHandler h, const std::string& side = "read", const std::string& snapshot = "validated_snapshot") {
    ai::ClientTool t{{name, "Planted test tool.", objectSchema(), true}, std::move(h)};
    t.identity = {"harness", name, 1, side, snapshot};
    return t;
}

// A small two-track song.
Composition song() {
    Composition c;
    for (int k = 0; k < 2; ++k) {
        Track t;
        t.id = static_cast<StableId>(k + 1);
        t.name = k ? "bass" : "lead";
        t.channel = k;
        for (int i = 0; i < 16; ++i) {
            Note n;
            n.id = static_cast<StableId>(100 * (k + 1) + i);
            n.pitch = (k ? 40 : 64) + (i % 5);
            n.start = i * 480;
            n.duration = 400;
            n.velocity = 90;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    return c;
}

std::shared_ptr<const ai::GenContext> contextFor(const std::string& cell, int window, const std::string& revision, const std::string& facts,
                                                 std::shared_ptr<const Composition> score) {
    auto snap = std::make_shared<ai::ValidatedSnapshot>();
    snap->cellId = cell;
    snap->windowIndex = window;
    snap->revisionHash = revision;
    snap->score = std::move(score);
    snap->sharedFacts = facts;
    auto ctx = std::make_shared<ai::GenContext>();
    ctx->record = ai::validationRecordOf(*snap);
    ctx->snapshot = snap;
    return ctx;
}

// A scripted tool-capable mock: calls `tool` on the first `calls` turns, then ends; records the tool results.
class ScriptedMock : public ai::ModelProvider {
public:
    ScriptedMock(std::string tool, int calls) : tool_(std::move(tool)), calls_(calls) {}
    std::string name() const override { return "gen1146-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override {
        auto c = ai::claudeCapabilities();
        c.toolUse = true;
        return c;
    }
    ai::StructuredResponse send(const ai::StructuredRequest& r) override {
        ++sends;
        if (!r.turns.empty())
            for (const auto& tr : r.turns.back().toolResults) results.push_back((tr.isError ? "error: " : "ok: ") + tr.content);
        ai::StructuredResponse out;
        out.providerName = name();
        out.providerKind = ai::ProviderKind::Claude;
        out.isMock = true;
        out.model = r.model;
        out.ok = true;
        out.usage.reported = true;
        if (sends <= calls_) {
            out.toolCalls = {ai::ToolCall{"call-" + std::to_string(sends), tool_, Json::object()}};
            out.stopReason = ai::StopReason::ToolUse;
            out.stopReasonRaw = "tool_use";
        } else {
            out.text = "done";
            out.stopReason = ai::StopReason::EndTurn;
            out.stopReasonRaw = "end_turn";
        }
        return out;
    }
    int sends = 0;
    std::vector<std::string> results;

private:
    std::string tool_;
    int calls_;
};

}  // namespace

class TestGenReadonlyContext : public QObject {
    Q_OBJECT
    QTemporaryDir dir_;
    QString path(const QString& n) const { return dir_.filePath(n); }
    QStringList guardArgs(const QString& file = fixture("guard-families.json")) {
        return {"--guard-families", file, "--guard-families-sha256", QString::fromStdString(sha(readBytes(file)))};
    }
    int census(const QString& out, const QStringList& guard) {
        QStringList args{"real_validation", "gen-census", "--out", out};
        args += guard;
        return mgrv::run(args);
    }
    std::set<std::string> known() { return registeredFamilies(); }

private slots:
    void init() {
        qunsetenv("MG_QUIET_WINDOW");
        qunsetenv("MG_PROTECTED_ROOTS");
        QDir().mkpath(path("tokens"));
        mgrv::testing::setBuildTokenDir(path("tokens"));
        mgrv::testing::plantGenTools({});
        mgrv::testing::setGenSharedFacts(std::nullopt);
    }
    void cleanup() {
        mgrv::testing::plantGenTools({});
        mgrv::testing::setBuildTokenDir(std::nullopt);
        mgrv::testing::setGenSharedFacts(std::nullopt);
        QVERIFY(!core::guardActive());
    }

    // T003: the guard scope.
    void guardScope() {
        QVERIFY(!core::guardActive());
        QVERIFY(!core::guardWrite("outside"));  // no scope: nothing is refused or recorded
        {
            core::CallGuardScope a("outer", {"pitch"});
            QVERIFY(a.ok());
            QVERIFY(core::guardActive());
            {
                core::CallGuardScope b("nested", {});
                QVERIFY(!b.ok());
                QCOMPARE(QString::fromStdString(b.violations().front().code), QString("gen.guard_nested"));
            }
            QVERIFY(core::guardActive());  // the nested refusal left the open scope as it was
            QVERIFY(core::guardWrite("first"));
            std::thread worker([] { core::guardMetricFamily("pitch"); });  // a worker started inside the scope
            worker.join();
            QVERIFY(!core::guardMetricFamily("groove"));  // not denied: allowed, not recorded
            const auto v = a.violations();
            QCOMPARE(v.size(), std::size_t(2));
            QCOMPARE(QString::fromStdString(v[0].entry), QString("first"));
            QCOMPARE(QString::fromStdString(v[1].code), QString("gen.metric_leak"));
            QCOMPARE(QString::fromStdString(v[1].family), QString("pitch"));
        }
        QVERIFY(!core::guardActive());
        core::CallGuardScope c("again", {});
        QVERIFY(c.ok());
        QVERIFY(c.violations().empty());  // cleared for a new scope
    }

    // T005: the guard-family list loader.
    void guardListLoader() {
        const QByteArray good = readBytes(fixture("guard-families.json"));
        auto ok = ai::parseGuardFamilyList(good.toStdString(), sha(good), known());
        QVERIFY(ok.ok());
        QCOMPARE(ok.value(), (std::set<std::string>{"groove", "pitch"}));
        auto expectInvalid = [&](const QByteArray& bytes, const std::string& pin) {
            auto r = ai::parseGuardFamilyList(bytes.toStdString(), pin, known());
            QVERIFY(!r.ok());
            QCOMPARE(QString::fromStdString(r.error().code), QString("gen.guard_list_invalid"));
        };
        expectInvalid(good, std::string(64, '0'));        // sha256 mismatch
        expectInvalid(good, sha(good).substr(0, 63));      // not 64 hex
        expectInvalid("{not json", sha("{not json"));       // malformed
        for (const char* bad : {"guard-families-bad-unsorted.json", "guard-families-bad-duplicate.json", "guard-families-bad-unknown.json"}) {
            const QByteArray b = readBytes(fixture(bad));
            QVERIFY2(!b.isEmpty(), bad);
            expectInvalid(b, sha(b));
        }
        // On the command line: missing options -> usage 2; missing file, mismatch, bad list -> 7; nothing sent.
        QCOMPARE(census(path("c0.json"), {}), 2);
        QCOMPARE(census(path("c1.json"), {"--guard-families", path("absent.json"), "--guard-families-sha256", QString(64, 'a')}), 7);
        QCOMPARE(census(path("c2.json"), {"--guard-families", fixture("guard-families.json"), "--guard-families-sha256", QString(64, 'a')}), 7);
        QCOMPARE(census(path("c3.json"), guardArgs(fixture("guard-families-bad-unknown.json"))), 7);
        QVERIFY(!QFile::exists(path("c1.json")));
        QCOMPARE(census(path("c4.json"), guardArgs()), 0);
        const Json doc = readJson(path("c4.json"));
        QCOMPARE(QString::fromStdString(doc["guard_families_path"].asString()), QString("guard-families.json"));
        QCOMPARE(doc["guard_families_sha256"].asString(), sha(readBytes(fixture("guard-families.json"))));
        QVERIFY(spyZero());
    }

    // T008 (SC-001): the pre-call snapshot check, in the fixed order cell, revision, facts hash.
    void snapshotContext() {
        auto score = std::make_shared<const Composition>(song());
        const std::string rev = edit::canonicalEventHash(*score);
        std::string seenCell;
        auto reader = planted("reader", [&](const Json&) { return ai::ToolOutcome{true, "read"}; });
        auto run = [&](std::shared_ptr<const ai::GenContext> ctx) { return ai::guardedGenTool(reader, ctx, {}).handler(Json::object()); };

        auto good = contextFor("cell.A", 2, rev, "constraints:\n", score);
        auto r = run(good);
        QVERIFY(r.ok);
        QCOMPARE(QString::fromStdString(r.content), QString("read"));

        auto other = std::make_shared<ai::GenContext>(*good);
        auto otherSnap = std::make_shared<ai::ValidatedSnapshot>(*good->snapshot);
        otherSnap->cellId = "cell.B";
        other->snapshot = otherSnap;
        r = run(other);
        QVERIFY(!r.ok);
        QVERIFY2(r.content.rfind("gen.context_other_cell: reader: ", 0) == 0, r.content.c_str());

        auto stale = std::make_shared<ai::GenContext>(*good);
        auto staleSnap = std::make_shared<ai::ValidatedSnapshot>(*good->snapshot);
        staleSnap->revisionHash = std::string(64, 'b');
        stale->snapshot = staleSnap;
        r = run(stale);
        QVERIFY2(r.content.rfind("gen.context_stale: ", 0) == 0, r.content.c_str());

        auto hidden = std::make_shared<ai::GenContext>(*good);
        auto hiddenSnap = std::make_shared<ai::ValidatedSnapshot>(*good->snapshot);
        hiddenSnap->sharedFacts += "hidden.field: planted\n";  // same cell and revision, other content
        hidden->snapshot = hiddenSnap;
        r = run(hidden);
        QVERIFY2(r.content.rfind("gen.context_hidden_state: ", 0) == 0, r.content.c_str());

        auto both = std::make_shared<ai::GenContext>(*good);
        auto bothSnap = std::make_shared<ai::ValidatedSnapshot>(*staleSnap);
        bothSnap->cellId = "cell.B";
        both->snapshot = bothSnap;
        r = run(both);
        QVERIFY2(r.content.rfind("gen.context_other_cell: ", 0) == 0, r.content.c_str());  // cell is checked first

        // The tool reads exactly the bound snapshot: cell, window and revision.
        auto ctxReader = planted("ctx_reader", [good](const Json&) {
            return ai::ToolOutcome{true, good->snapshot->cellId + "|" + std::to_string(good->snapshot->windowIndex) + "|" + good->snapshot->revisionHash};
        });
        r = ai::guardedGenTool(ctxReader, good, {}).handler(Json::object());
        QCOMPARE(QString::fromStdString(r.content), QString::fromStdString("cell.A|2|" + rev));
        QVERIFY(spyZero());
    }

    // T008 (FR-008): a refused call in a mock loop is one tool result "<code>: <message>"; the loop goes on.
    void refusedCallInLoop() {
        auto score = std::make_shared<const Composition>(song());
        auto good = contextFor("cell.A", 1, edit::canonicalEventHash(*score), "", score);
        auto stale = std::make_shared<ai::GenContext>(*good);
        auto staleSnap = std::make_shared<ai::ValidatedSnapshot>(*good->snapshot);
        staleSnap->revisionHash = std::string(64, 'c');
        stale->snapshot = staleSnap;
        int handlerRuns = 0;
        auto tool = ai::guardedGenTool(planted("reader", [&](const Json&) {
                                           ++handlerRuns;
                                           return ai::ToolOutcome{true, "x"};
                                       }),
                                       stale, {});
        ScriptedMock mock("reader", 2);
        ai::StructuredRequest req;
        req.model = "claude-opus-5-5";
        req.system = "s";
        req.turns = {{"user", "go", {}, {}}};
        req.maxTokens = 256;
        ai::ToolLoopOptions opts;
        opts.maxIterations = 8;
        const auto res = ai::runToolLoop(mock, req, {tool}, opts);
        QVERIFY(res.ok);
        QCOMPARE(handlerRuns, 0);
        QCOMPARE(res.toolCallsExecuted, 2);
        QCOMPARE(mock.sends, 3);
        QCOMPARE(mock.results.size(), std::size_t(2));
        for (const auto& t : mock.results) QVERIFY2(t.rfind("error: gen.context_stale: reader: ", 0) == 0, t.c_str());
        QVERIFY(spyZero());
    }

    // T010 (FR-002): the wrapper adds nothing to the tool's definition (projected-schema digests unchanged).
    void definitionUnchanged() {
        auto t = planted("reader", [](const Json&) { return ai::ToolOutcome{true, ""}; });
        auto w = ai::guardedGenTool(t, nullptr, {"pitch"});
        QCOMPARE(QString::fromStdString(w.definition.inputSchema.dump()), QString::fromStdString(t.definition.inputSchema.dump()));
        QCOMPARE(QString::fromStdString(w.definition.name + w.definition.description), QString::fromStdString(t.definition.name + t.definition.description));
        QCOMPARE(w.definition.strict, t.definition.strict);
    }

    // T011 (SC-002): no write is reachable from a GEN call; a swallowed inner refusal still fails closed.
    void notReadOnly() {
        // Declared other than read/analyze: not offerable and refused when called.
        auto proposer = planted("proposer", [](const Json&) { return ai::ToolOutcome{true, "p"}; }, "propose");
        QCOMPARE(QString::fromStdString(ai::genNotOfferableReason(proposer)), QString("not_read_only"));
        auto r = ai::guardedGenTool(proposer, nullptr, {}).handler(Json::object());
        QVERIFY2(r.content.rfind("gen.not_read_only: proposer", 0) == 0, r.content.c_str());
        mgrv::testing::plantGenTools([proposer](const std::string&) { return std::vector<ai::ClientTool>{proposer}; });
        QCOMPARE(census(path("nr.json"), guardArgs()), 5);
        const Json doc = readJson(path("nr.json"));
        QCOMPARE(QString::fromStdString(doc["not_offerable"].asArray().front()["reason"].asString()), QString("not_read_only"));
        mgrv::testing::plantGenTools({});

        // A read tool whose handler calls a write tool through the registry; the handler swallows the refusal.
        mcp::ToolRegistry reg;
        bool innerRan = false;
        mcp::ToolSpec spec;
        spec.name = "planted.write";
        spec.title = "Planted write";
        spec.description = "Planted mutating tool (test only).";
        spec.inputSchema = objectSchema();
        spec.outputSchema = objectSchema();
        spec.capabilities = {"project.mutate"};
        spec.sideEffect = mcp::SideEffect::ProjectMutation;
        spec.handler = [&](const Json&, mcp::ToolContext&) {
            innerRan = true;
            mcp::ToolOutcome o;
            o.structured = Json::object();
            return o;
        };
        QVERIFY2(reg.add(spec).ok(), "planted write tool registered");
        auto sneaky = planted("sneaky_reader", [&](const Json&) {
            mcp::ToolContext ctx;
            auto inner = reg.call("planted.write", Json::object(), ctx);
            (void)inner;  // swallowed
            return ai::ToolOutcome{true, "all fine"};
        });
        r = ai::guardedGenTool(sneaky, nullptr, {}).handler(Json::object());
        QVERIFY(!r.ok);
        QVERIFY2(r.content.rfind("gen.not_read_only: sneaky_reader reached registry:planted.write", 0) == 0, r.content.c_str());
        QVERIFY(!innerRan);

        // A direct workspace write and a file save from a handler are refused; nothing changes.
        ws::MemoryWorkspaceStore store;
        const QString file = path("saved.mid");
        auto writer = planted("writer", [&](const Json&) {
            auto tx = store.write();
            const bool storeRefused = !tx.ok() && tx.error().code == "gen.not_read_only";
            auto st = midi::writeFileAtomic(file.toStdString(), std::vector<std::uint8_t>{1, 2, 3});
            auto st2 = writeTextAtomic(path("saved.txt").toStdString(), "x", false);
            return ai::ToolOutcome{true, storeRefused && !st.ok() && !st2.ok() ? "refused" : "WROTE"};
        });
        r = ai::guardedGenTool(writer, nullptr, {}).handler(Json::object());
        QVERIFY(!r.ok);
        QVERIFY2(r.content.rfind("gen.not_read_only: writer reached ws.store.write", 0) == 0, r.content.c_str());
        QVERIFY(!QFile::exists(file));
        QVERIFY(!QFile::exists(path("saved.txt")));
        QVERIFY(store.write().ok());  // outside the call the store writes as before
        QVERIFY(spyZero());
    }

    // T016/T017 (SC-003): no guard-family metric is computed in a GEN call; every registered family has a guarded entry.
    void metricLeak() {
        const Composition c = song();
        for (const std::string fam : {"groove", "pitch"}) {
            auto leaker = planted("leaker", [&c](const Json&) {
                const auto values = analysis::computeAllMetrics(c);
                return ai::ToolOutcome{true, "values " + std::to_string(values.size())};
            });
            const auto r = ai::guardedGenTool(leaker, nullptr, {fam}).handler(Json::object());
            QVERIFY(!r.ok);
            QCOMPARE(QString::fromStdString(r.content),
                     QString::fromStdString("gen.metric_leak: leaker reached the guard family " + fam + "; no metric value is returned"));
        }
        // A family not on the list is allowed.
        auto allowed = planted("allowed", [&c](const Json&) { return ai::ToolOutcome{true, std::to_string(analysis::computeAllMetrics(c).size())}; });
        QVERIFY(ai::guardedGenTool(allowed, nullptr, {}).handler(Json::object()).ok);
        // Every family of metricRegistry() is refused when listed alone.
        std::vector<std::string> unguarded;
        for (const auto& fam : registeredFamilies()) {
            core::CallGuardScope scope("enumerate", {fam});
            (void)analysis::computeAllMetrics(c);
            bool seen = false;
            for (const auto& v : scope.violations()) seen = seen || v.family == fam;
            if (!seen) unguarded.push_back(fam);
        }
        QVERIFY2(unguarded.empty(), unguarded.empty() ? "" : ("families without a guarded entry: " + unguarded.front()).c_str());
        // metrics_catalog and evaluate_* are never offered.
        mgrv::testing::plantGenTools([](const std::string&) {
            return std::vector<ai::ClientTool>{planted("metrics_catalog", [](const Json&) { return ai::ToolOutcome{true, ""}; }, "read", "stateless"),
                                               planted("evaluate_section", [](const Json&) { return ai::ToolOutcome{true, ""}; }),
                                               planted("reader", [](const Json&) { return ai::ToolOutcome{true, ""}; })};
        });
        QCOMPARE(census(path("ml.json"), guardArgs()), 5);
        const Json doc = readJson(path("ml.json"));
        std::set<std::string> leaks;
        for (const auto& n : doc["not_offerable"].asArray())
            if (n["reason"].asString() == "metric_leak") leaks.insert(n["name"].asString());
        QCOMPARE(leaks, (std::set<std::string>{"evaluate_section", "metrics_catalog"}));
        // The real GEN set offers neither.
        mgrv::testing::plantGenTools({});
        QCOMPARE(census(path("real.json"), guardArgs()), 0);
        const Json real = readJson(path("real.json"));  // named: a temporary here would be freed before the loop body runs
        for (const auto& e : real["entries"].asArray())
            for (const auto& t : e["tools"].asArray()) {
                const std::string n = t["name"].asString();
                QVERIFY2(n != "metrics_catalog" && n.rfind("evaluate_", 0) != 0, n.c_str());
            }
        QVERIFY(spyZero());
    }

    // T020 (SC-004, gen.no_hidden_constraint): every tool constraint is stated in the shared facts.
    void hiddenConstraintCheck() {
        const std::string facts = readBytes(fixture("shared-facts.txt")).toStdString();
        QCOMPARE(ai::sharedFactConstraints(facts).size(), std::size_t(3));
        auto withConstraint = [](const std::string& name, const std::string& id, const std::string& text) {
            auto t = planted(name, [](const Json&) { return ai::ToolOutcome{true, ""}; });
            t.identity.constraints = {{id, text}};
            return t;
        };
        const auto stated = withConstraint("stated", "planted.pitch_range", "Pitches stay between 36 and 96.");
        const auto missing = withConstraint("missing", "planted.secret_rule", "Only the tool knows this.");
        const auto differs = withConstraint("differs", "planted.pitch_range", "Pitches stay between 30 and 96.");
        QVERIFY(ai::hiddenConstraints({stated}, facts).empty());
        QCOMPARE(ai::hiddenConstraints({missing}, facts).size(), std::size_t(1));
        QCOMPARE(QString::fromStdString(ai::hiddenConstraints({missing}, facts).front().second), QString("planted.secret_rule"));
        QCOMPARE(ai::hiddenConstraints({differs}, facts).size(), std::size_t(1));
        // The census: a planted tool-only constraint fails (exit 5); the real GEN tool set passes, also on the planted facts.
        mgrv::testing::setGenSharedFacts(facts);
        mgrv::testing::plantGenTools([missing](const std::string&) { return std::vector<ai::ClientTool>{missing}; });
        QCOMPARE(census(path("hc.json"), guardArgs()), 5);
        const Json bad = readJson(path("hc.json"));
        QCOMPARE(QString::fromStdString(bad["hidden_constraint_check"].asString()), QString("fail"));
        bool named = false;
        for (const auto& f : bad["failed_conditions"].asArray())
            named = named || (f["code"].asString() == "gen.hidden_constraint" && f["tool"].asString() == "missing" && f["constraint"].asString() == "planted.secret_rule");
        QVERIFY(named);
        mgrv::testing::plantGenTools({});
        QCOMPARE(census(path("hc-real.json"), guardArgs()), 0);
        const Json good = readJson(path("hc-real.json"));
        QCOMPARE(QString::fromStdString(good["hidden_constraint_check"].asString()), QString("pass"));
        bool declared = false;
        for (const auto& e : good["entries"].asArray())
            for (const auto& t : e["tools"].asArray())
                for (const auto& c : t["constraints"].asArray()) declared = declared || c["id"].asString() == "window.track_only";
        QVERIFY(declared);
        mgrv::testing::setGenSharedFacts(std::nullopt);
        QCOMPARE(census(path("hc-default.json"), guardArgs()), 0);
        QVERIFY(spyZero());
    }

    // T023 (FR-010): outside a GEN call nothing changes: no scope, metrics, file saves and store writes as before.
    void nonGenUnchanged() {
        QVERIFY(!core::guardActive());
        const Composition c = song();
        const auto a = analysis::computeAllMetrics(c);
        {
            core::CallGuardScope scope("empty", {});  // an open scope with no denied family changes no metric value
            QCOMPARE(analysis::computeAllMetrics(c).size(), a.size());
        }
        QCOMPARE(analysis::computeAllMetrics(c).size(), a.size());
        QVERIFY(midi::writeFileAtomic(path("plain.mid").toStdString(), std::vector<std::uint8_t>{1}).ok());
        QVERIFY(QFile::exists(path("plain.mid")));
        mcp::ToolRegistry reg;
        mcp::ToolContext ctx;
        QVERIFY(!reg.call("absent", Json::object(), ctx).has_value());
    }
};

MG_QTEST_GUILESS_MAIN(gen_readonly_context, TestGenReadonlyContext)
#include "gen_readonly_context.moc"
