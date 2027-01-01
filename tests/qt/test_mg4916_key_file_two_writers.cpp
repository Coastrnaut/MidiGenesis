// MG-4916: two windows that add an account to the key file at once keep both. Copies of this program are the other windows.
// Scratch folders and made-up keys only; the keys are never printed.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QFile>
#include <QProcess>
#include <QTemporaryDir>
#include <QtTest>
#include <atomic>
#include <chrono>
#include <memory>
#include <thread>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/record_append.h"
#include "midigenesis/qt/keyfile.h"

using namespace mg::qt;

namespace {
const QString kKey = "sk-ant-api03-FAKEFAKEFAKE-aaaaaaaaaaaaaaaaaaaa-QA11";

QByteArray bytes(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
void write(const QString& path, const QByteArray& text) {
    QFile f(path);
    if (f.open(QIODevice::WriteOnly)) f.write(text);
}
}  // namespace

class TestMg4916KeyFileTwoWriters : public QObject {
    Q_OBJECT
private slots:
    // The other window; in a normal run there is no folder in the environment and it does nothing.
    void otherWindow() {
        const QString dir = qEnvironmentVariable("MG4916_DIR"), who = qEnvironmentVariable("MG4916_WHO");
        if (dir.isEmpty()) return;
        write(dir + "/ready-" + who, "1");
        QElapsedTimer t;
        t.start();
        while (!QFile::exists(dir + "/go")) {
            QVERIFY(t.elapsed() < 60000);
            QThread::msleep(1);
        }
        // each account its own key: a key that repeats another is skipped (keyfile.duplicate_key)
        QVERIFY(saveKeyFileAccount(dir + "/accounts.keys.txt", who + "@example.com", kKey.chopped(1) + who).ok());
    }

    void everyAccountIsKept() {
        if (qEnvironmentVariableIsSet("MG4916_DIR")) return;
        const QStringList names{"a", "b", "c", "d", "e", "f"};
        int good = 0;
        for (int round = 0; round < 10; ++round) {
            QTemporaryDir d;
            std::vector<std::unique_ptr<QProcess>> windows;
            for (const QString& who : names) {
                auto p = std::make_unique<QProcess>();
                auto env = QProcessEnvironment::systemEnvironment();
                env.insert("MG4916_DIR", d.path());
                env.insert("MG4916_WHO", who);
                p->setProcessEnvironment(env);
                p->start(QCoreApplication::applicationFilePath(), {"test_mg4916_key_file_two_writers", "otherWindow"});
                windows.push_back(std::move(p));
            }
            for (const QString& who : names) QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(d.filePath("ready-" + who)), 60000);
            write(d.filePath("go"), "1");
            bool ended = true;
            for (auto& p : windows) ended = p->waitForFinished(60000) && p->exitStatus() == QProcess::NormalExit && p->exitCode() == 0 && ended;
            const auto parsed = loadKeyFile(d.filePath("accounts.keys.txt"));
            if (ended && parsed.ok() && parsed.value().accounts.size() == 6 && parsed.value().issues.empty()) ++good;
        }
        qInfo("6 accounts kept in %d of 10 races", good);
        QCOMPARE(good, 10);
    }

    void aHeldFileIsLeftAsItIs() {
        if (qEnvironmentVariableIsSet("MG4916_DIR")) return;
        QTemporaryDir d;
        const QString path = d.filePath("accounts.keys.txt");
        QVERIFY(saveKeyFileAccount(path, "a@example.com", kKey).ok());
        const QByteArray before = bytes(path);
        std::atomic<int> state{0};
        std::atomic<bool> done{false};
        std::thread other([&] {  // a thread of its own is another program for this lock
            mg::platform::NamedProcessLock lock(mg::recordLockName(mg::pathFromUtf8(path.toStdString())));
            state = lock.acquire(true) ? 1 : 2;
            while (!done) std::this_thread::sleep_for(std::chrono::milliseconds(2));
        });
        while (state == 0) QThread::msleep(1);
        QElapsedTimer t;
        t.start();
        const auto r = saveKeyFileAccount(path, "b@example.com", kKey);
        const qint64 took = t.elapsed();
        done = true;
        other.join();
        QCOMPARE(int(state), 1);
        QVERIFY(!r.ok());
        QCOMPARE(r.error().code, std::string("keyfile.busy"));
        QVERIFY(!QString::fromStdString(r.error().message).contains("FAKE"));
        QVERIFY(took < 8000);
        QVERIFY(bytes(path) == before);
        QVERIFY(saveKeyFileAccount(path, "b@example.com", kKey).ok());  // free again
    }
};

MG_QTEST_GUILESS_MAIN(test_mg4916_key_file_two_writers, TestMg4916KeyFileTwoWriters)
#include "test_mg4916_key_file_two_writers.moc"
