// MG-323 negative fixture (never compiled): adapter code splicing a value into SQL text instead of binding it.
// scripts/workspace_access_check.py --root tests/fixtures/workspace/access_negative_sql must report it.
void renameBranch(const Impl& impl, const std::string& name) {
    runSql(impl, ("UPDATE branches SET name = '" + name + "'").c_str());
    QSqlQuery q;
    q.exec(QStringLiteral("DELETE FROM events WHERE seq < %1").arg(10));
}
