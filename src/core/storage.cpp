// Берём готовый код из другого файла.
#include "storage.h"

// Берём готовый код из другого файла.
#include <QSqlError>
// Берём готовый код из другого файла.
#include <QSqlQuery>
// Берём готовый код из другого файла.
#include <QVariant>

// Собираем этот код в одну группу.
namespace pt::storage {
// Собираем этот код в одну группу.
namespace {

// Запоминаем значение «lastError».
QString lastError(const QSqlQuery& q) { return q.lastError().text(); }

// Запоминаем значение «execSchema».
bool execSchema(QSqlDatabase& db, QString* error) {
// Делаем следующую маленькую часть работы.
    static const char* ddl[] = {
// Делаем следующую маленькую часть работы.
        "CREATE TABLE IF NOT EXISTS scans ("
// Делаем следующую маленькую часть работы.
        "id TEXT PRIMARY KEY, started_at TEXT, finished_at TEXT, "
// Делаем следующую маленькую часть работы.
        "hosts INTEGER NOT NULL DEFAULT 0, ports INTEGER NOT NULL DEFAULT 0, "
// Делаем следующую маленькую часть работы.
        "findings INTEGER NOT NULL DEFAULT 0, risk INTEGER NOT NULL DEFAULT 0)",
// Делаем следующую маленькую часть работы.
        "CREATE TABLE IF NOT EXISTS scan_hosts ("
// Делаем следующую маленькую часть работы.
        "id INTEGER PRIMARY KEY AUTOINCREMENT, scan_id TEXT NOT NULL, "
// Делаем следующую маленькую часть работы.
        "host TEXT NOT NULL, alive INTEGER, ttl INTEGER, os TEXT, "
// Делаем следующую маленькую часть работы.
        "UNIQUE(scan_id, host), FOREIGN KEY(scan_id) REFERENCES scans(id) ON DELETE CASCADE)",
// Делаем следующую маленькую часть работы.
        "CREATE TABLE IF NOT EXISTS scan_ports ("
// Делаем следующую маленькую часть работы.
        "id INTEGER PRIMARY KEY AUTOINCREMENT, scan_id TEXT NOT NULL, "
// Делаем следующую маленькую часть работы.
        "host TEXT NOT NULL, port INTEGER NOT NULL, protocol TEXT NOT NULL, "
// Делаем следующую маленькую часть работы.
        "state INTEGER NOT NULL, service TEXT, version TEXT, banner TEXT, "
// Делаем следующую маленькую часть работы.
        "UNIQUE(scan_id, host, port, protocol), FOREIGN KEY(scan_id) REFERENCES scans(id) ON DELETE CASCADE)",
// Делаем следующую маленькую часть работы.
        "CREATE TABLE IF NOT EXISTS scan_findings ("
// Делаем следующую маленькую часть работы.
        "id INTEGER PRIMARY KEY AUTOINCREMENT, scan_id TEXT NOT NULL, "
// Делаем следующую маленькую часть работы.
        "host TEXT NOT NULL, finding_id TEXT NOT NULL, severity INTEGER NOT NULL, "
// Делаем следующую маленькую часть работы.
        "title TEXT, evidence TEXT, recommendation TEXT, "
// Делаем следующую маленькую часть работы.
        "UNIQUE(scan_id, host, finding_id), FOREIGN KEY(scan_id) REFERENCES scans(id) ON DELETE CASCADE)",
// Делаем следующую маленькую часть работы.
        "CREATE INDEX IF NOT EXISTS idx_hosts_scan ON scan_hosts(scan_id)",
// Делаем следующую маленькую часть работы.
        "CREATE INDEX IF NOT EXISTS idx_ports_scan ON scan_ports(scan_id)",
// Делаем следующую маленькую часть работы.
        "CREATE INDEX IF NOT EXISTS idx_findings_scan ON scan_findings(scan_id)"
// На этом описание заканчивается.
    };
// Функция for: выполняет свою часть работы.
    for (const char* sql : ddl) {
// Запоминаем значение «q».
        QSqlQuery q(db);
// Функция if: выполняет свою часть работы.
        if (!q.exec(sql)) {
// Функция if: выполняет свою часть работы.
            if (error) *error = lastError(q);
// Возвращаем результат тому, кто вызвал функцию.
            return false;
// На этом блок заканчивается.
        }
// На этом блок заканчивается.
    }
// Возвращаем результат тому, кто вызвал функцию.
    return true;
// На этом блок заканчивается.
}

// На этом группа заканчивается.
} // namespace

// Вызываем Storage::Storage — делаем нужное действие.
Storage::Storage(const QString& dbPath)
// Запоминаем значение «dbPath_».
    : dbPath_(dbPath),
// Функция connectionName_: выполняет свою часть работы.
      connectionName_(QStringLiteral("orcaaudit_%1").arg(reinterpret_cast<quintptr>(this), 0, 16)) {}

// Делаем следующую маленькую часть работы.
Storage::~Storage() {
// Запоминаем значение «name».
    const QString name = connectionName_;
// Делаем следующую маленькую часть работы.
    db_ = QSqlDatabase();
// Вызываем QSqlDatabase::removeDatabase — делаем нужное действие.
    QSqlDatabase::removeDatabase(name);
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
bool Storage::open(QString* error) {
// Функция if: выполняет свою часть работы.
    if (db_.isValid() && db_.isOpen()) return true;
// Делаем следующую маленькую часть работы.
    db_ = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connectionName_);
// Делаем следующую маленькую часть работы.
    db_.setDatabaseName(dbPath_);
// Функция if: выполняет свою часть работы.
    if (!db_.open()) {
// Функция if: выполняет свою часть работы.
        if (error) *error = db_.lastError().text();
// Возвращаем результат тому, кто вызвал функцию.
        return false;
// На этом блок заканчивается.
    }
// Запоминаем значение «pragma».
    QSqlQuery pragma(db_);
// Делаем следующую маленькую часть работы.
    pragma.exec(QStringLiteral("PRAGMA foreign_keys = ON"));
// Делаем следующую маленькую часть работы.
    pragma.exec(QStringLiteral("PRAGMA journal_mode = WAL"));
// Возвращаем результат тому, кто вызвал функцию.
    return execSchema(db_, error);
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
bool Storage::saveScan(const ScanResult& r, QString* error) {
// Функция if: выполняет свою часть работы.
    if (!open(error)) return false;
// Функция if: выполняет свою часть работы.
    if (r.id.empty()) {
// Функция if: выполняет свою часть работы.
        if (error) *error = QStringLiteral("у скана нет ID");
// Возвращаем результат тому, кто вызвал функцию.
        return false;
// На этом блок заканчивается.
    }
// Запоминаем значение «db».
    QSqlDatabase db = db_;
// Функция if: выполняет свою часть работы.
    if (!db.transaction()) {
// Функция if: выполняет свою часть работы.
        if (error) *error = db.lastError().text();
// Возвращаем результат тому, кто вызвал функцию.
        return false;
// На этом блок заканчивается.
    }
// Приготавливаем «fail» для работы ниже.
    auto fail = [&](const QSqlQuery& q) {
// Функция if: выполняет свою часть работы.
        if (error) *error = lastError(q);
// Делаем следующую маленькую часть работы.
        db.rollback();
// Возвращаем результат тому, кто вызвал функцию.
        return false;
// На этом описание заканчивается.
    };

// Запоминаем значение «openPorts».
    int openPorts = 0;
// Функция for: выполняет свою часть работы.
    for (const auto& p : r.ports) if (p.state == PortState::Open) ++openPorts;

// Запоминаем значение «q».
    QSqlQuery q(db);
// Делаем следующую маленькую часть работы.
    q.prepare(QStringLiteral(
// Делаем следующую маленькую часть работы.
        "INSERT OR REPLACE INTO scans(id, started_at, finished_at, hosts, ports, findings, risk) "
// Делаем следующую маленькую часть работы.
        "VALUES(?, ?, ?, ?, ?, ?, ?)"));
// Делаем следующую маленькую часть работы.
    q.addBindValue(QString::fromStdString(r.id));
// Делаем следующую маленькую часть работы.
    q.addBindValue(QString::fromStdString(r.startedAt));
// Делаем следующую маленькую часть работы.
    q.addBindValue(QString::fromStdString(r.finishedAt));
// Делаем следующую маленькую часть работы.
    q.addBindValue(static_cast<int>(r.hosts.size()));
// Делаем следующую маленькую часть работы.
    q.addBindValue(openPorts);
// Делаем следующую маленькую часть работы.
    q.addBindValue(static_cast<int>(r.findings.size()));
// Делаем следующую маленькую часть работы.
    q.addBindValue(riskScore(r));
// Функция if: выполняет свою часть работы.
    if (!q.exec()) return fail(q);

// Делаем следующую маленькую часть работы.
    q.prepare(QStringLiteral(
// Делаем следующую маленькую часть работы.
        "INSERT OR IGNORE INTO scan_hosts(scan_id, host, alive, ttl, os) VALUES(?, ?, ?, ?, ?)"));
// Функция for: выполняет свою часть работы.
    for (const auto& h : r.hosts) {
// Делаем следующую маленькую часть работы.
        q.addBindValue(QString::fromStdString(r.id));
// Делаем следующую маленькую часть работы.
        q.addBindValue(QString::fromStdString(h.host));
// Делаем следующую маленькую часть работы.
        q.addBindValue(h.alive ? 1 : 0);
// Делаем следующую маленькую часть работы.
        q.addBindValue(h.ttl);
// Делаем следующую маленькую часть работы.
        q.addBindValue(QString::fromStdString(h.os));
// Функция if: выполняет свою часть работы.
        if (!q.exec()) return fail(q);
// На этом блок заканчивается.
    }

// Делаем следующую маленькую часть работы.
    q.prepare(QStringLiteral(
// Делаем следующую маленькую часть работы.
        "INSERT OR IGNORE INTO scan_ports(scan_id, host, port, protocol, state, service, version, banner) "
// Делаем следующую маленькую часть работы.
        "VALUES(?, ?, ?, ?, ?, ?, ?, ?)"));
// Функция for: выполняет свою часть работы.
    for (const auto& p : r.ports) {
// Делаем следующую маленькую часть работы.
        q.addBindValue(QString::fromStdString(r.id));
// Делаем следующую маленькую часть работы.
        q.addBindValue(QString::fromStdString(p.host));
// Делаем следующую маленькую часть работы.
        q.addBindValue(static_cast<int>(p.port));
// Делаем следующую маленькую часть работы.
        q.addBindValue(QString::fromStdString(p.protocol));
// Делаем следующую маленькую часть работы.
        q.addBindValue(static_cast<int>(p.state));
// Делаем следующую маленькую часть работы.
        q.addBindValue(QString::fromStdString(p.service));
// Делаем следующую маленькую часть работы.
        q.addBindValue(QString::fromStdString(p.version));
// Делаем следующую маленькую часть работы.
        q.addBindValue(QString::fromStdString(p.banner));
// Функция if: выполняет свою часть работы.
        if (!q.exec()) return fail(q);
// На этом блок заканчивается.
    }

// Делаем следующую маленькую часть работы.
    q.prepare(QStringLiteral(
// Делаем следующую маленькую часть работы.
        "INSERT OR IGNORE INTO scan_findings(scan_id, host, finding_id, severity, title, evidence, recommendation) "
// Делаем следующую маленькую часть работы.
        "VALUES(?, ?, ?, ?, ?, ?, ?)"));
// Функция for: выполняет свою часть работы.
    for (const auto& f : r.findings) {
// Делаем следующую маленькую часть работы.
        q.addBindValue(QString::fromStdString(r.id));
// Делаем следующую маленькую часть работы.
        q.addBindValue(QString::fromStdString(f.host));
// Делаем следующую маленькую часть работы.
        q.addBindValue(QString::fromStdString(f.id));
// Делаем следующую маленькую часть работы.
        q.addBindValue(static_cast<int>(f.severity));
// Делаем следующую маленькую часть работы.
        q.addBindValue(QString::fromStdString(f.title));
// Делаем следующую маленькую часть работы.
        q.addBindValue(QString::fromStdString(f.evidence));
// Делаем следующую маленькую часть работы.
        q.addBindValue(QString::fromStdString(f.recommendation));
// Функция if: выполняет свою часть работы.
        if (!q.exec()) return fail(q);
// На этом блок заканчивается.
    }
// Возвращаем результат тому, кто вызвал функцию.
    return db.commit();
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
bool Storage::loadScan(const QString& id, ScanResult* out, QString* error) {
// Функция if: выполняет свою часть работы.
    if (!out) return false;
// Функция if: выполняет свою часть работы.
    if (!open(error)) return false;
// Делаем следующую маленькую часть работы.
    out->id = id.toStdString();

// Запоминаем значение «q».
    QSqlQuery q(db_);
// Делаем следующую маленькую часть работы.
    q.prepare(QStringLiteral("SELECT started_at, finished_at FROM scans WHERE id = ?"));
// Делаем следующую маленькую часть работы.
    q.addBindValue(id);
// Функция if: выполняет свою часть работы.
    if (!q.exec() || !q.next()) {
// Функция if: выполняет свою часть работы.
        if (error) *error = QStringLiteral("скан не найден");
// Возвращаем результат тому, кто вызвал функцию.
        return false;
// На этом блок заканчивается.
    }
// Делаем следующую маленькую часть работы.
    out->startedAt = q.value(0).toString().toStdString();
// Делаем следующую маленькую часть работы.
    out->finishedAt = q.value(1).toString().toStdString();

// Делаем следующую маленькую часть работы.
    q.prepare(QStringLiteral("SELECT host, alive, ttl, os FROM scan_hosts WHERE scan_id = ? ORDER BY id"));
// Делаем следующую маленькую часть работы.
    q.addBindValue(id);
// Функция if: выполняет свою часть работы.
    if (!q.exec()) { if (error) *error = lastError(q); return false; }
// Функция while: выполняет свою часть работы.
    while (q.next()) {
// Запоминаем значение «h».
        HostResult h;
// Делаем следующую маленькую часть работы.
        h.host = q.value(0).toString().toStdString();
// Делаем следующую маленькую часть работы.
        h.alive = q.value(1).toInt() != 0;
// Делаем следующую маленькую часть работы.
        h.ttl = q.value(2).toInt();
// Делаем следующую маленькую часть работы.
        h.os = q.value(3).toString().toStdString();
// Делаем следующую маленькую часть работы.
        out->hosts.push_back(h);
// На этом блок заканчивается.
    }

// Делаем следующую маленькую часть работы.
    q.prepare(QStringLiteral(
// Делаем следующую маленькую часть работы.
        "SELECT host, port, protocol, state, service, version, banner FROM scan_ports WHERE scan_id = ? ORDER BY id"));
// Делаем следующую маленькую часть работы.
    q.addBindValue(id);
// Функция if: выполняет свою часть работы.
    if (!q.exec()) { if (error) *error = lastError(q); return false; }
// Функция while: выполняет свою часть работы.
    while (q.next()) {
// Запоминаем значение «p».
        PortResult p;
// Делаем следующую маленькую часть работы.
        p.host = q.value(0).toString().toStdString();
// Делаем следующую маленькую часть работы.
        p.port = static_cast<uint16_t>(q.value(1).toInt());
// Делаем следующую маленькую часть работы.
        p.protocol = q.value(2).toString().toStdString();
// Делаем следующую маленькую часть работы.
        p.state = static_cast<PortState>(q.value(3).toInt());
// Делаем следующую маленькую часть работы.
        p.service = q.value(4).toString().toStdString();
// Делаем следующую маленькую часть работы.
        p.version = q.value(5).toString().toStdString();
// Делаем следующую маленькую часть работы.
        p.banner = q.value(6).toString().toStdString();
// Делаем следующую маленькую часть работы.
        out->ports.push_back(p);
// На этом блок заканчивается.
    }

// Делаем следующую маленькую часть работы.
    q.prepare(QStringLiteral(
// Делаем следующую маленькую часть работы.
        "SELECT host, finding_id, severity, title, evidence, recommendation FROM scan_findings "
// Делаем следующую маленькую часть работы.
        "WHERE scan_id = ? ORDER BY id"));
// Делаем следующую маленькую часть работы.
    q.addBindValue(id);
// Функция if: выполняет свою часть работы.
    if (!q.exec()) { if (error) *error = lastError(q); return false; }
// Функция while: выполняет свою часть работы.
    while (q.next()) {
// Запоминаем значение «f».
        Finding f;
// Делаем следующую маленькую часть работы.
        f.host = q.value(0).toString().toStdString();
// Делаем следующую маленькую часть работы.
        f.id = q.value(1).toString().toStdString();
// Делаем следующую маленькую часть работы.
        f.severity = static_cast<Severity>(q.value(2).toInt());
// Делаем следующую маленькую часть работы.
        f.title = q.value(3).toString().toStdString();
// Делаем следующую маленькую часть работы.
        f.evidence = q.value(4).toString().toStdString();
// Делаем следующую маленькую часть работы.
        f.recommendation = q.value(5).toString().toStdString();
// Делаем следующую маленькую часть работы.
        out->findings.push_back(f);
// На этом блок заканчивается.
    }
// Возвращаем результат тому, кто вызвал функцию.
    return true;
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
std::vector<ScanRow> Storage::listScans(int limit, int offset) {
// Запоминаем значение «rows».
    std::vector<ScanRow> rows;
// Функция if: выполняет свою часть работы.
    if (!open(nullptr)) return rows;
// Запоминаем значение «q».
    QSqlQuery q(db_);
// Делаем следующую маленькую часть работы.
    q.prepare(QStringLiteral(
// Делаем следующую маленькую часть работы.
        "SELECT id, started_at, finished_at, hosts, ports, findings, risk FROM scans "
// Делаем следующую маленькую часть работы.
        "ORDER BY started_at DESC LIMIT ? OFFSET ?"));
// Делаем следующую маленькую часть работы.
    q.addBindValue(qMax(1, limit));
// Делаем следующую маленькую часть работы.
    q.addBindValue(qMax(0, offset));
// Функция if: выполняет свою часть работы.
    if (!q.exec()) return rows;
// Функция while: выполняет свою часть работы.
    while (q.next()) {
// Запоминаем значение «row».
        ScanRow row;
// Делаем следующую маленькую часть работы.
        row.id = q.value(0).toString();
// Делаем следующую маленькую часть работы.
        row.startedAt = q.value(1).toString();
// Делаем следующую маленькую часть работы.
        row.finishedAt = q.value(2).toString();
// Делаем следующую маленькую часть работы.
        row.hosts = q.value(3).toInt();
// Делаем следующую маленькую часть работы.
        row.ports = q.value(4).toInt();
// Делаем следующую маленькую часть работы.
        row.findings = q.value(5).toInt();
// Делаем следующую маленькую часть работы.
        row.risk = q.value(6).toInt();
// Делаем следующую маленькую часть работы.
        rows.push_back(row);
// На этом блок заканчивается.
    }
// Возвращаем результат тому, кто вызвал функцию.
    return rows;
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
bool Storage::deleteScan(const QString& id) {
// Функция if: выполняет свою часть работы.
    if (!open(nullptr)) return false;
// Запоминаем значение «q».
    QSqlQuery q(db_);
// Делаем следующую маленькую часть работы.
    q.prepare(QStringLiteral("DELETE FROM scans WHERE id = ?"));
// Делаем следующую маленькую часть работы.
    q.addBindValue(id);
// Возвращаем результат тому, кто вызвал функцию.
    return q.exec();
// На этом блок заканчивается.
}

// На этом группа заканчивается.
} // namespace pt::storage