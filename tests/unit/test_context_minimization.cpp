// MG-488 context minimization: a provider request carries only the selected music (tracks x bars), its locks as
// constraints, the musician's constraints and, only when opted in, summaries of the rest; private tracks and regions,
// metadata, the title and track names (unless shared) never appear; raw audio and file content are detected so the
// privacy layer can refuse them. Qt-free contract; the fixture is synthetic, not copied music.
#include "mg_test_main.h"
#include <QtTest>
#include <string>

#include "midigenesis/ai/context_scope.h"
#include "midigenesis/ai/privacy.h"

using namespace mg;
using namespace mg::ai;

namespace {

constexpr Tick kBar = 1920;  // 4/4 at 480 PPQ

// Drums (id 10), bass (id 20, locked notes in bar 12), lead (id 30, named), 32 bars, 4 sections, chords every bar.
Composition fixture() {
    Composition c;
    c.title = "Unreleased Title Marker";
    c.metadata["author"] = "Metadata Author Marker";
    c.metadata["source"] = "D:/Projects/metadata-path-marker.mgproj";
    c.sections = {{"intro", "intro", 0, 8, 0.3, 0.2, false},
                  {"verse", "verse", 8, 8, 0.5, 0.4, true},
                  {"chorus", "chorus", 16, 8, 0.8, 0.6, false},
                  {"outro", "outro", 24, 8, 0.4, 0.3, false}};
    for (int bar = 0; bar < 32; ++bar) {
        ChordEvent ch;
        ch.start = bar * kBar;
        ch.duration = kBar;
        ch.symbol = bar % 2 ? "G" : "C";
        ch.roman = bar % 2 ? "V" : "I";
        ch.locked = bar == 9;
        c.chords.push_back(ch);
    }
    auto track = [&](StableId id, std::string name, TrackRole role, int pitch, StableId firstNote) {
        Track t;
        t.id = id;
        t.name = std::move(name);
        t.role = role;
        for (int bar = 0; bar < 32; ++bar) {
            Note n;
            n.id = firstNote + static_cast<StableId>(bar);
            n.start = bar * kBar;
            n.duration = 480;
            n.pitch = pitch + (bar % 5);
            n.velocity = 80;
            n.locked = id == 20 && bar == 11;
            t.notes.push_back(n);
        }
        return t;
    };
    c.tracks.push_back(track(10, "Kit Marker", TrackRole::Drums, 36, 1000));
    c.tracks.push_back(track(20, "Bass Name Marker", TrackRole::Bass, 40, 2000));
    c.tracks.push_back(track(30, "Lead Name Marker", TrackRole::Lead, 72, 3000));
    c.tracks[2].locked = true;
    return c;
}

const Json& at(const Json& j, std::size_t i) { return j.asArray().at(i); }

ContextScope bassBars9to16() {
    ContextScope s;
    s.tracks = {20};
    s.startBar = 8;  // bars are 0-based: bars 9..16 in musician counting
    s.bars = 8;
    s.constraints = {"keep the groove sparse"};
    return s;
}

}  // namespace

class ContextMinimizationTest : public QObject {
    Q_OBJECT
private slots:
    void onlySelectionShared() {
        const auto r = buildScopedContext(fixture(), bassBars9to16(), PrivacyPolicy{});
        QVERIFY2(r.ok(), r.ok() ? "" : r.error().message.c_str());
        const auto& ctx = r.value();
        QCOMPARE(ctx.sharedTracks, 1);
        QCOMPARE(ctx.sharedNotes, 8);
        const auto& tracks = ctx.context["tracks"];
        QCOMPARE(tracks.size(), std::size_t(1));
        QCOMPARE(QString::fromStdString(at(tracks, 0)["role"].asString()), QString("bass"));
        QCOMPARE(QString::fromStdString(at(tracks, 0)["ref"].asString()), QString("bass 1"));
        for (const auto& n : at(tracks, 0)["notes"].asArray()) {
            const auto bar = at(n, 0).asInt();
            QVERIFY(bar >= 8 && bar < 16);
        }
        // Chords and sections overlapping the selection only.
        for (const auto& ch : ctx.context["chords"].asArray()) QVERIFY(ch["bar"].asInt() >= 8 && ch["bar"].asInt() < 16);
        QCOMPARE(ctx.context["chords"].size(), std::size_t(8));
        QCOMPARE(ctx.context["sections"].size(), std::size_t(1));
        QCOMPARE(QString::fromStdString(at(ctx.context["sections"], 0)["label"].asString()), QString("verse"));
        // No drums or lead notes, no summary of the rest without the opt-in.
        QVERIFY(ctx.text.find("drums") == std::string::npos);
        QVERIFY(ctx.text.find("\"song\"") == std::string::npos);
        QVERIFY(!ctx.wider);
        QVERIFY(ctx.text.find("keep the groove sparse") != std::string::npos);
    }

    void locksAreConstraints() {
        const auto ctx = buildScopedContext(fixture(), bassBars9to16(), PrivacyPolicy{}).value();
        QCOMPARE(ctx.lockedNotes, 1);
        const auto& cons = ctx.context["constraints"];
        QCOMPARE(cons["lockedNotes"].asInt(), 1);
        QCOMPARE(cons["lockedChords"].asInt(), 1);
        QCOMPARE(QString::fromStdString(at(cons["lockedSections"], 0).asString()), QString("verse"));
        QCOMPARE(QString::fromStdString(at(cons["lockedTracks"], 0).asString()), QString("lead 1"));  // reference only
        bool sawLocked = false;
        for (const auto& n : at(ctx.context["tracks"], 0)["notes"].asArray()) sawLocked = sawLocked || at(n, 5).asBool();
        QVERIFY(sawLocked);
        QVERIFY(ctx.text.find("Lead Name Marker") == std::string::npos);
    }

    void privateRegionsNeverShared() {
        auto s = bassBars9to16();
        s.tracks = {20, 30};
        s.privateTracks = {30};                      // selected and private: never shared
        s.privateRegions = {PrivateRegion{20, 9, 3}};  // bass bars 9..11 (0-based)
        for (bool wider : {false, true}) {
            s.widerContext = wider;
            const auto ctx = buildScopedContext(fixture(), s, PrivacyPolicy{}).value();
            QCOMPARE(ctx.withheldPrivateTracks, 1);
            QCOMPARE(ctx.withheldPrivateNotes, 3);
            QCOMPARE(ctx.sharedNotes, 5);
            QCOMPARE(ctx.context["withheld"]["privateTracks"].asInt(), 1);
            for (const auto& t : ctx.context["tracks"].asArray()) QVERIFY(t["role"].asString() != "lead");
            for (const auto& n : at(ctx.context["tracks"], 0)["notes"].asArray()) QVERIFY(at(n, 0).asInt() < 9 || at(n, 0).asInt() > 11);
            if (wider)
                for (const auto& o : ctx.context["song"]["otherTracks"].asArray()) QVERIFY(o["role"].asString() != "lead");
            // Private material is withheld even when it is locked (the lead is locked).
            QVERIFY(ctx.text.find("\"lead") == std::string::npos);
        }
        // A whole-song private region (track 0 = all tracks) withholds everything in its bars.
        auto all = bassBars9to16();
        all.privateRegions = {PrivateRegion{0, 8, 0}};
        const auto none = buildScopedContext(fixture(), all, PrivacyPolicy{}).value();
        QCOMPARE(none.sharedNotes, 0);
        QCOMPARE(none.withheldPrivateNotes, 8);
    }

    void metadataTitleAndNamesNeverByDefault() {
        auto s = bassBars9to16();
        s.widerContext = true;
        const auto ctx = buildScopedContext(fixture(), s, PrivacyPolicy{}).value();
        for (const char* marker : {"Metadata Author Marker", "metadata-path-marker", "Unreleased Title Marker", "Kit Marker", "Bass Name Marker",
                                   "Lead Name Marker", "author", "source"})
            QVERIFY2(ctx.text.find(marker) == std::string::npos, marker);
        PrivacyPolicy share;
        share.shareTitle = true;
        share.shareTrackNames = true;
        const auto shared = buildScopedContext(fixture(), s, share).value();
        QVERIFY(shared.text.find("Unreleased Title Marker") != std::string::npos);
        QVERIFY(shared.text.find("Bass Name Marker") != std::string::npos);
        QVERIFY(shared.text.find("Metadata Author Marker") == std::string::npos);  // metadata never, whatever the toggles
    }

    void widerContextOnlySummaries() {
        auto s = bassBars9to16();
        s.widerContext = true;
        const auto ctx = buildScopedContext(fixture(), s, PrivacyPolicy{}).value();
        QVERIFY(ctx.wider);
        QCOMPARE(ctx.context["song"]["sections"].size(), std::size_t(4));
        QCOMPARE(ctx.context["song"]["otherTracks"].size(), std::size_t(2));
        for (const auto& o : ctx.context["song"]["otherTracks"].asArray()) {
            QVERIFY(o.contains("notes") && o["notes"].isNumber());  // a count, never note data
            QVERIFY(o.contains("low") && o.contains("high"));
        }
        QCOMPARE(ctx.sharedNotes, 8);  // still only the selection's notes
    }

    void deterministicBoundedAndValidated() {
        const auto a = buildScopedContext(fixture(), bassBars9to16(), PrivacyPolicy{}).value();
        const auto b = buildScopedContext(fixture(), bassBars9to16(), PrivacyPolicy{}).value();
        QCOMPARE(a.text, b.text);
        auto capped = bassBars9to16();
        capped.maxNotes = 3;
        const auto c = buildScopedContext(fixture(), capped, PrivacyPolicy{}).value();
        QVERIFY(c.truncated);
        QCOMPARE(c.sharedNotes, 3);
        ContextScope empty;
        QCOMPARE(QString::fromStdString(buildScopedContext(fixture(), empty, PrivacyPolicy{}).error().code), QString("context.empty_selection"));
        auto unknown = bassBars9to16();
        unknown.tracks = {99};
        QCOMPARE(QString::fromStdString(buildScopedContext(fixture(), unknown, PrivacyPolicy{}).error().code), QString("context.unknown_track"));
        auto bad = bassBars9to16();
        bad.startBar = -1;
        QCOMPARE(QString::fromStdString(buildScopedContext(fixture(), bad, PrivacyPolicy{}).error().code), QString("context.bad_range"));
        auto limits = bassBars9to16();
        limits.maxNotes = 0;
        QCOMPARE(QString::fromStdString(buildScopedContext(fixture(), limits, PrivacyPolicy{}).error().code), QString("context.bad_limits"));
        auto paths = bassBars9to16();
        paths.constraints = {"see D:\\Projects\\secret-folder\\notes.txt"};
        QVERIFY(buildScopedContext(fixture(), paths, PrivacyPolicy{}).value().text.find("secret-folder") == std::string::npos);
        // Convergence T012: constraint texts are capped at 400 characters (reported) and at most 16 are accepted.
        auto longText = bassBars9to16();
        std::string words;
        for (int i = 0; i < 100; ++i) words += "groove ";  // 700 characters of ordinary words
        longText.constraints = {words};
        const auto longResult = buildScopedContext(fixture(), longText, PrivacyPolicy{});
        QVERIFY2(longResult.ok(), longResult.ok() ? "" : longResult.error().message.c_str());
        const auto& capped400 = longResult.value();
        const auto& userConstraints = capped400.context["constraints"]["user"];
        QVERIFY(userConstraints.isArray());
        QCOMPARE(userConstraints.size(), std::size_t(1));
        QCOMPARE(at(userConstraints, 0).asString().size(), std::size_t(400));
        QVERIFY(capped400.report.truncated);
        auto tooMany = bassBars9to16();
        tooMany.constraints.assign(17, "keep it simple");
        QCOMPARE(QString::fromStdString(buildScopedContext(fixture(), tooMany, PrivacyPolicy{}).error().code), QString("context.bad_limits"));
        auto beyond = bassBars9to16();
        beyond.startBar = 30;
        beyond.bars = 50;  // clipped to the song length
        QCOMPARE(buildScopedContext(fixture(), beyond, PrivacyPolicy{}).value().sharedNotes, 2);
    }

    // Convergence T014: redaction never throws on long unbroken runs (std::regex error_complexity at about 600
    // characters, found while testing the constraint cap) and never lets unchecked text through.
    void redactionSurvivesLongRuns() {
        for (std::size_t n : {100, 400, 600, 1000, 5000, 50000}) {
            RedactionReport rep;
            std::string out;
            try {
                out = redactText(std::string(n, 'x') + " mail someone" + std::string("@") + "example.com", PrivacyPolicy{}, &rep);
            } catch (const std::exception& e) {
                QFAIL(e.what());
            }
            QVERIFY(out.find("example.com") == std::string::npos);
            QVERIFY(out.find("[email]") != std::string::npos);
            if (n > 256 && out.find("[long token]") == std::string::npos) QCOMPARE(out.size(), n + std::string(" mail [email]").size());
        }
        PrivacyPolicy p;
        p.maxTurnChars = 100000;
        StructuredRequest req;
        req.turns = {{"user", std::string(3000, 'y') + ".z", {}, {}}};
        const auto clean = sanitizeRequest(req, p);
        QVERIFY(!clean.turns.front().text.empty());
    }

    void rawMediaDetected() {
        auto req = [](const std::string& text) {
            StructuredRequest r;
            r.turns = {{"user", text, {}, {}}};
            return r;
        };
        QCOMPARE(QString::fromStdString(rawMediaViolation(req(std::string(300, 'A'))).value_or("")), QString("base64"));
        QCOMPARE(QString::fromStdString(rawMediaViolation(req("here: data:audio/wav;base64,UklGRg==")).value_or("")), QString("data_uri"));
        QCOMPARE(QString::fromStdString(rawMediaViolation(req("open file:///D:/song.wav")).value_or("")), QString("file_uri"));
        QCOMPARE(QString::fromStdString(rawMediaViolation(req(std::string("RIFF\x24\x08\x00\x00WAVEfmt ", 16))).value_or("")), QString("signature"));
        QCOMPARE(QString::fromStdString(rawMediaViolation(req("MThd chunk follows")).value_or("")), QString("signature"));
        QCOMPARE(QString::fromStdString(rawMediaViolation(req(std::string("ab\0cd", 5))).value_or("")), QString("binary"));
        StructuredRequest viaTool;
        viaTool.turns = {{"user", "x", {}, {ToolResult{"t1", "ID3\x04 tagged mp3", false}}}};
        QCOMPARE(QString::fromStdString(rawMediaViolation(viaTool).value_or("")), QString("signature"));
        // Ordinary musical prompts pass.
        QVERIFY(!rawMediaViolation(req("Write a bridge in 4/4 with C/G and V/V, 120 BPM, bars 9-16, keep the bass sparse.")));
        QVERIFY(!rawMediaViolation(req(buildScopedContext(fixture(), bassBars9to16(), PrivacyPolicy{}).value().text)));
        QVERIFY(!rawMediaViolation(req(std::string(64, 'f') + " is a sha256 digest")));
    }

    void privacyLayerRefusesRawMedia() {
        StructuredResponse ok;
        ok.ok = true;
        ok.text = "fine";
        ScriptedModelProvider inner("mock", localCompatibleCapabilities(false), {ok});
        PrivacyFilteredProvider filtered(inner, PrivacyPolicy{});
        StructuredRequest bad;
        bad.turns = {{"user", "listen: data:audio/mp3;base64,SUQzBAAAAAAAI1RTU0UAAAAPAAADTGF2ZjU4", {}, {}}};
        bad.maxTokens = 8;
        const auto r = filtered.send(bad);
        QCOMPARE(QString::fromStdString(r.failure.code), QString("privacy.raw_media"));
        QCOMPARE(int(r.failure.kind), int(FailureKind::PolicyRefused));
        QCOMPARE(inner.calls(), 0);
        StructuredRequest good;
        good.turns = {{"user", "a calm intro", {}, {}}};
        good.maxTokens = 8;
        QVERIFY(filtered.send(good).ok);
        QCOMPARE(inner.calls(), 1);
        PrivacyPolicy allow;
        allow.allowRawMedia = true;  // explicit opt-in only
        PrivacyFilteredProvider permissive(inner, allow);
        QVERIFY(permissive.send(bad).ok);
    }
};

MG_QTEST_GUILESS_MAIN(test_context_minimization, ContextMinimizationTest)
#include "test_context_minimization.moc"
