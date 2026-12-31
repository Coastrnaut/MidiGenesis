#pragma once
// A composer session whose changes wait for the person, for the tests of a decision that a stop interrupts (MG-2900, MG-2901). The
// provider is an in-process stand-in that counts its requests; nothing uses a network.
#include <QDir>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QtTest>

#include <atomic>
#include <chrono>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "composer_session.h"
#include "document.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/session_record.h"
#include "midigenesis/workspace_qt/project_lock.h"

namespace waiting_changes {
using namespace mg;
using namespace mg::gui;

inline const char* kPlan =
    "MGL 1\nCOMPOSITION \"Restore\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\nTRACK DRUMS { ENGINE drums_rock; ROLE drums; CHANNEL 10 }\n";

class Counting final : public ai::ModelProvider {
public:
    std::string name() const override { return "counting-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::localCompatibleCapabilities(false); }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        const int n = ++requests;
        const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(60);
        while (allowed.load() < n && std::chrono::steady_clock::now() < until) std::this_thread::sleep_for(std::chrono::milliseconds(2));
        ai::StructuredResponse r;
        r.ok = true;
        r.isMock = true;
        r.providerName = name();
        r.text = R"({"commentary":"Scripted answer."})";
        r.stopReason = ai::StopReason::EndTurn;
        r.stopReasonRaw = "end_turn";
        return r;
    }
    std::atomic<int> requests{0}, allowed{1 << 30};  // a request after the allowed ones waits, at most a minute
};

// Until the window has the result too: isRunning() turns false on the run's thread, before the end is told here and the text is set.
inline void waitIdle(ComposerSessionService& s) {
    QTRY_VERIFY_WITH_TIMEOUT(!s.isRunning() && !s.endNotToldYet(), 60000);
    QCoreApplication::processEvents();
}

inline std::vector<int> waiting(const ComposerSessionService& s) {
    std::vector<int> out;
    const auto rows = s.proposalRows();
    for (std::size_t i = 0; i < rows.size(); ++i)
        if (rows[i].approvable) out.push_back(static_cast<int>(i));
    return out;
}

// The stored version of a row, from the session state in the song.
struct Version {
    std::string id, hash, status;
};
inline Version versionOf(StudioDocument& doc, const std::string& proposal) {
    const auto text = doc.draft(QString::fromUtf8(ws::kSessionDraftKey));
    if (!text) return {};
    auto r = ws::parseSessionRecord(text->toStdString());
    if (!r.ok()) return {};
    for (const auto& p : r->proposals)
        if (p.id == proposal && p.candidateRevision) return {p.candidateRevision->str(), p.candidateHash, p.status};
    return {};
}

inline std::string promotion(StudioDocument& doc, const Version& v) {
    auto staged = ws::stagePromotion(*doc.workspaceService(), "main", v.id, v.hash);
    return staged.ok() ? std::string() : staged.error().code;
}

// Runs a session until changes wait for approval (the plan, when it waits, is approved).
inline void run(ComposerSessionService& svc, const std::shared_ptr<Counting>& model) {
    svc.setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    ComposerSessionService::StartParams p;
    p.useProvider = true;
    p.useTools = false;
    p.providerCalls = 32;
    QVERIFY2(svc.startFromPlanText(QString::fromUtf8(kPlan), p, model), qPrintable(svc.statusText()));
    waitIdle(svc);
    if (svc.coordinator()->status() == orch::SessionStatus::AwaitingApproval) {
        QVERIFY(!waiting(svc).empty());
        QVERIFY(svc.approveRow(waiting(svc).front()));
        waitIdle(svc);
    }
    QVERIFY(svc.persist().ok());
    QVERIFY2(waiting(svc).size() >= 2, "the session staged fewer than two changes");
}

// Another program's connection to the song file.
class SongFile {
public:
    explicit SongFile(const QString& song) {
        db_ = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("waiting_changes"));
        db_.setDatabaseName(QDir(song).filePath(QString::fromLatin1(ws::kDatabaseFileName)));
        open_ = db_.open();
    }
    ~SongFile() {  // an open lock ends with the connection
        db_.close();
        db_ = QSqlDatabase();
        QSqlDatabase::removeDatabase(QStringLiteral("waiting_changes"));
    }
    bool run(const char* sql) { return open_ && QSqlQuery(db_).exec(QString::fromLatin1(sql)); }
    int count(const char* table) {
        QSqlQuery q(db_);
        return open_ && q.exec(QStringLiteral("SELECT COUNT(*) FROM %1").arg(QString::fromLatin1(table))) && q.next() ? q.value(0).toInt() : -1;
    }

private:
    QSqlDatabase db_;
    bool open_ = false;
};
}  // namespace waiting_changes
