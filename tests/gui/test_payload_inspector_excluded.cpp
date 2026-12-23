// MG-3941: the payload inspector lists the bars left out of the request (offscreen). Rows and text equal the core
// MG-2531 listing for the same song, scope and sharing choices; nothing left out is said in words; a listing that cannot
// be made or does not match the request's context disables Send; without a source the dialog is unchanged. The payload
// renderer is a local stand-in: no server, no socket, no key, nothing sent.
#include "mg_test_main.h"
#include <QCheckBox>
#include <QElapsedTimer>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QtTest>

#include "midigenesis/ai/context_scope.h"
#include "midigenesis/ai/excluded_bars.h"
#include "payload_inspector.h"

using namespace mg;
using namespace mg::gui;
using Input = PayloadInspectorDialog::ExcludedBarsInput;

namespace {

constexpr Tick kBar = 1920;  // 4/4 at 480 ppq

Composition song(int bars) {
    Composition c;
    c.title = "Excluded";
    for (auto [name, role] : {std::pair<const char*, TrackRole>{"Lead Synth", TrackRole::Lead}, {"Pads", TrackRole::Pad}, {"Kit", TrackRole::Drums}}) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        t.role = role;
        for (int b = 0; b < bars; ++b) {
            Note n;
            n.id = c.allocateId();
            n.start = b * kBar;
            n.duration = kBar / 2;
            n.pitch = 60 + b % 7;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    return c;
}

ai::ContextScope allTracks(const Composition& c, int startBar, int bars) {
    ai::ContextScope s;
    for (const auto& t : c.tracks) s.tracks.push_back(t.id);
    s.startBar = startBar;
    s.bars = bars;
    return s;
}

ai::PrivacyPolicy policy(bool shareTitle, bool shareTrackNames) {
    ai::PrivacyPolicy p;
    p.shareTitle = shareTitle;
    p.shareTrackNames = shareTrackNames;
    return p;
}

// The host side: the core listing and context for the dialog's current sharing choices.
PayloadInspectorDialog::ExcludedBarsSource source(Composition c, ai::ContextScope scope, int* calls = nullptr, bool* lastNames = nullptr) {
    return [c, scope, calls, lastNames](bool title, bool names) {
        if (calls) ++*calls;
        if (lastNames) *lastNames = names;
        const auto p = policy(title, names);
        Input in;
        in.listing = ai::excludedBars(c, scope, p);
        if (auto ctx = ai::buildScopedContext(c, scope, p); ctx.ok()) in.context = ctx.value().context;
        in.songBars = ai::contextSongBars(c);
        return in;
    };
}

qt::PayloadPreview stubPreview(bool, bool) {
    qt::PayloadPreview p;
    p.destination = "this computer (127.0.0.1:1234)";
    p.provider = "local";
    p.model = "test-model";
    p.decision.allowed = true;
    p.body = R"({"model":"test-model","messages":[]})";
    p.bodySha256 = qt::payloadDigest(p.body);
    return p;
}

QPushButton* sendButton(PayloadInspectorDialog& d) { return d.findChild<QPushButton*>("payloadSend"); }

}  // namespace

class TestPayloadInspectorExcluded : public QObject {
    Q_OBJECT
private slots:
    // US1: three scopes, rows and text equal the core listing; the payload text is untouched.
    void rowsMatchTheCore() {
        const Composition c = song(12);
        std::vector<ai::ContextScope> scopes;
        scopes.push_back(allTracks(c, 4, 4));  // bars 5-8 selected
        auto withPrivateTrack = allTracks(c, 4, 4);
        withPrivateTrack.privateTracks = {c.tracks[0].id};
        scopes.push_back(withPrivateTrack);
        auto withRegions = allTracks(c, 0, 0);
        withRegions.privateRegions = {{c.tracks[1].id, 2, 2}, {c.tracks[1].id, 4, 1}, {c.tracks[2].id, 9, 0}};
        scopes.push_back(withRegions);
        for (const auto& scope : scopes) {
            const auto core = ai::excludedBars(c, scope, policy(false, false));
            QVERIFY(core.ok());
            PayloadInspectorDialog plain;
            plain.setRenderer(stubPreview);
            PayloadInspectorDialog d;
            d.setRenderer(stubPreview);
            d.setExcludedBarsSource(source(c, scope));
            QVERIFY(d.excludedBarsShown());
            QStringList expected;
            for (const auto& r : core.value().rows) expected << PayloadInspectorDialog::excludedBarRowText(r);
            QCOMPARE(d.excludedBarRows(), expected);
            QCOMPARE(d.excludedBarsText(), QString::fromStdString(core.value().text));
            QVERIFY(!core.value().rows.empty());
            QCOMPARE(d.previewText(), plain.previewText());
            QVERIFY(sendButton(d)->isEnabled());
            QCOMPARE(d.findChild<QListWidget*>("payloadExcludedBars")->accessibleName(), QString("Bars left out of this request"));
        }
        // The wording of each reason.
        PayloadInspectorDialog d;
        d.setRenderer(stubPreview);
        d.setExcludedBarsSource(source(c, scopes[0]));
        QCOMPARE(d.excludedBarRows(), QStringList({"bars 1-4: outside the selection", "bars 9-12: outside the selection"}));
        const auto refs = ai::contextTrackRefs(c, policy(false, false));
        const QString lead = QString::fromStdString(refs.at(c.tracks[0].id));
        QCOMPARE(PayloadInspectorDialog::excludedBarRowText({"private_track", refs.at(c.tracks[0].id), 5, 8}), lead + ", bars 5-8: private track");
        QCOMPARE(PayloadInspectorDialog::excludedBarRowText({"private_region", refs.at(c.tracks[0].id), 6, 6}), lead + ", bar 6: private region");
    }

    // FR-005: each sharing toggle reads the listing again with the new choice.
    void sharingToggleReReads() {
        const Composition c = song(12);
        int calls = 0;
        bool names = false;
        PayloadInspectorDialog d;
        d.setRenderer(stubPreview);
        d.setExcludedBarsSource(source(c, allTracks(c, 4, 4), &calls, &names));
        const int before = calls;
        QVERIFY(before >= 1);
        d.findChild<QCheckBox*>("payloadShareTrackNames")->setChecked(true);
        QCOMPARE(calls, before + 1);
        QVERIFY(names);
    }

    // US2: nothing left out is said in words.
    void nothingLeftOut() {
        const Composition c = song(12);
        PayloadInspectorDialog d;
        d.setRenderer(stubPreview);
        d.setExcludedBarsSource(source(c, allTracks(c, 0, 0)));
        QVERIFY(d.excludedBarRows().isEmpty());
        QCOMPARE(d.excludedBarsText(), QString("No bars are left out of this request. The notes of every bar of the selected tracks in bars 1-12 are sent."));
        QVERIFY(sendButton(d)->isEnabled());
    }

    // US3: a mismatch, a missing context and a failing listing each disable Send with their message.
    void mismatchAndFailureDisableSend() {
        const Composition c = song(12);
        const auto scope = allTracks(c, 4, 4);
        const auto refs = ai::contextTrackRefs(c, policy(false, false));
        struct Case {
            PayloadInspectorDialog::ExcludedBarsSource src;
            QString text;
        };
        std::vector<Case> cases;
        cases.push_back({[&](bool t, bool n) {  // a sent bar listed as private
                             Input in = source(c, scope)(t, n);
                             auto l = in.listing.value();
                             l.rows.push_back({"private_region", refs.at(c.tracks[0].id), 6, 6});
                             in.listing = l;
                             return in;
                         },
                         "The list of bars left out does not match this request (excluded.sent_bar): nothing can be sent from this preview."});
        cases.push_back({[&](bool t, bool n) {  // no context to check against
                             Input in = source(c, scope)(t, n);
                             in.context = Json();
                             return in;
                         },
                         "The list of bars left out does not match this request (excluded.row): nothing can be sent from this preview."});
        ai::ContextScope empty;
        const auto err = ai::excludedBars(c, empty, {});
        QVERIFY(!err.ok());
        cases.push_back({source(c, empty), "The bars left out could not be listed: " + QString::fromStdString(err.error().message)});
        for (const auto& k : cases) {
            PayloadInspectorDialog d;
            d.setRenderer(stubPreview);
            d.setExcludedBarsSource(k.src);
            QCOMPARE(d.excludedBarsText(), k.text);
            QVERIFY(d.excludedBarRows().isEmpty());
            QVERIFY(!sendButton(d)->isEnabled());
            QCOMPARE(sendButton(d)->toolTip(), k.text);
            d.chooseSend();
            QVERIFY(!d.sendChosen());
        }
    }

    // FR-008, FR-009, FR-010, SC-004..006: no source changes nothing; 40 rows; no names; the body is untouched.
    void withoutSourceAndFortyRows() {
        PayloadInspectorDialog plain;
        plain.setRenderer(stubPreview);
        QVERIFY(!plain.excludedBarsShown());
        QVERIFY(!plain.findChild<QLabel*>("payloadExcludedTitle")->isVisibleTo(&plain));
        QVERIFY(plain.excludedBarRows().isEmpty() && plain.excludedBarsText().isEmpty());
        QVERIFY(sendButton(plain)->isEnabled());
        QVERIFY(sendButton(plain)->toolTip().isEmpty());

        const Composition c = song(100);
        auto scope = allTracks(c, 0, 0);
        for (int k = 0; k < 40; ++k) scope.privateRegions.push_back({c.tracks[0].id, 2 * k, 1});
        PayloadInspectorDialog d;
        d.setRenderer(stubPreview);
        QElapsedTimer t;
        t.start();
        d.setExcludedBarsSource(source(c, scope));
        const qint64 ms = t.elapsed();
        QCOMPARE(static_cast<int>(d.excludedBarRows().size()), 40);
        QVERIFY2(ms < 100, qPrintable(QString("section ready in %1 ms").arg(ms)));
        QCOMPARE(d.preview().body, plain.preview().body);
        for (const QString& row : d.excludedBarRows()) QVERIFY(!row.contains("Lead Synth"));
        QVERIFY(!d.excludedBarsText().contains("Lead Synth"));
    }
};

MG_QTEST_MAIN(test_payload_inspector_excluded, TestPayloadInspectorExcluded)
#include "test_payload_inspector_excluded.moc"
