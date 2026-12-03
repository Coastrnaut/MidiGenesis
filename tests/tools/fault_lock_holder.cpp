// MG-563 test helper: another program holding a song file's write lock. Usage: fault_lock_holder <db>. Opens the file
// with Qt SQLite, executes BEGIN IMMEDIATE, prints "locked", waits for one line on stdin, rolls back, prints
// "released" and exits 0; any failure exits 2. It never changes the file's content.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>

#include <cstdio>
#include <iostream>
#include <string>

MG_TEST_MAIN_ARGS(fault_lock_holder, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    if (argc != 2) return 2;
    int code = 0;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("holder"));
        db.setDatabaseName(QString::fromLocal8Bit(argv[1]));
        if (!db.open()) return 2;
        QSqlQuery q(db);
        if (!q.exec(QStringLiteral("BEGIN IMMEDIATE"))) {
            std::printf("failed %s\n", q.lastError().text().toUtf8().constData());
            return 2;
        }
        std::printf("locked\n");
        std::fflush(stdout);
        std::string line;
        std::getline(std::cin, line);
        if (!q.exec(QStringLiteral("ROLLBACK"))) code = 2;
        q.finish();
        db.close();
    }
    QSqlDatabase::removeDatabase(QStringLiteral("holder"));
    std::printf("released\n");
    std::fflush(stdout);
    return code;
}
