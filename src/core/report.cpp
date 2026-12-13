// Берём готовый код из другого файла.
#include "report.h"
// Берём готовый код из другого файла.
#include "utils.h"
// Берём готовый код из другого файла.
#include "workspace.h"

// Берём готовый код из другого файла.
#include <cstdio>
// Берём готовый код из другого файла.
#include <sstream>

// Собираем этот код в одну группу.
namespace pt::report {
// Собираем этот код в одну группу.
namespace {

// Запоминаем значение «gEnglish».
bool gEnglish = false;

// Запоминаем значение «bi».
QString bi(const char* ru, const char* en) {
// Возвращаем результат тому, кто вызвал функцию.
    return gEnglish ? QString::fromUtf8(en) : QString::fromUtf8(ru);
// На этом блок заканчивается.
}

// Запоминаем значение «jsonEscape».
std::string jsonEscape(const std::string& s) {
// Запоминаем значение «out».
    std::string out;
// Функция for: выполняет свою часть работы.
    for (unsigned char c : s) {
// Функция switch: выполняет свою часть работы.
        switch (c) {
// Один из возможных вариантов.
        case '"': out += "\\\""; break;
// Один из возможных вариантов.
        case '\\': out += "\\\\"; break;
// Один из возможных вариантов.
        case '\n': out += "\\n"; break;
// Один из возможных вариантов.
        case '\r': out += "\\r"; break;
// Один из возможных вариантов.
        case '\t': out += "\\t"; break;
// Если не подошёл ни один вариант.
        default:
// Функция if: выполняет свою часть работы.
            if (c < 32) { char b[8]; std::snprintf(b, sizeof(b), "\\u%04x", c); out += b; }
// Делаем следующую маленькую часть работы.
            else out += static_cast<char>(c);
// На этом блок заканчивается.
        }
// На этом блок заканчивается.
    }
// Возвращаем результат тому, кто вызвал функцию.
    return out;
// На этом блок заканчивается.
}

// Запоминаем значение «color».
const char* color(Severity s) {
// Функция switch: выполняет свою часть работы.
    switch (s) {
// Один из возможных вариантов.
    case Severity::Critical: return "#E05A5A";
// Один из возможных вариантов.
    case Severity::High: return "#D9744F";
// Один из возможных вариантов.
    case Severity::Medium: return "#D9B24C";
// Один из возможных вариантов.
    case Severity::Low: return "#6FB98F";
// Если не подошёл ни один вариант.
    default: return "#8FA2A2";
// На этом блок заканчивается.
    }
// На этом блок заканчивается.
}

// Запоминаем значение «severityLabel».
QString severityLabel(Severity s) {
// Функция if: выполняет свою часть работы.
    if (!gEnglish) return QString::fromUtf8(severityName(s));
// Функция switch: выполняет свою часть работы.
    switch (s) {
// Один из возможных вариантов.
    case Severity::Critical: return QStringLiteral("Critical");
// Один из возможных вариантов.
    case Severity::High:     return QStringLiteral("High");
// Один из возможных вариантов.
    case Severity::Medium:   return QStringLiteral("Medium");
// Один из возможных вариантов.
    case Severity::Low:      return QStringLiteral("Low");
// Один из возможных вариантов.
    case Severity::Info:     return QStringLiteral("Info");
// На этом блок заканчивается.
    }
// Возвращаем результат тому, кто вызвал функцию.
    return QStringLiteral("Info");
// На этом блок заканчивается.
}

// Запоминаем значение «riskLabel».
QString riskLabel(int score) {
// Функция if: выполняет свою часть работы.
    if (!gEnglish) return QString::fromUtf8(riskLevel(score));
// Функция if: выполняет свою часть работы.
    if (score >= 75) return QStringLiteral("critical");
// Функция if: выполняет свою часть работы.
    if (score >= 40) return QStringLiteral("high");
// Функция if: выполняет свою часть работы.
    if (score >= 15) return QStringLiteral("medium");
// Функция if: выполняет свою часть работы.
    if (score > 0)   return QStringLiteral("low");
// Возвращаем результат тому, кто вызвал функцию.
    return QStringLiteral("no data");
// На этом блок заканчивается.
}

// Запоминаем значение «headWord».
std::string headWord(const char* ru, const char* en) { return bi(ru, en).toStdString(); }

// Запоминаем значение «appendWorkspaceText».
void appendWorkspaceText(std::ostringstream& o, const pt::workspace::Workspace* ws) {
// Функция if: выполняет свою часть работы.
    if (!ws) return;
// Делаем следующую маленькую часть работы.
    o << "\n" << headWord("РАБОЧЕЕ ПРОСТРАНСТВО", "WORKSPACE") << "\n"
// Делаем следующую маленькую часть работы.
      << "-------------------------\n"
// Запоминаем значение «headWord».
      << headWord("Название", "Name") << ": " << ws->name.toStdString() << "\n"
// Запоминаем значение «headWord».
      << headWord("Разрешение", "Authorization") << ": " << ws->authorization.toStdString() << "\n"
// Запоминаем значение «headWord».
      << headWord("Область", "Scope") << ": " << ws->scope.toStdString() << "\n"
// Запоминаем значение «headWord».
      << headWord("Заметки", "Notes") << ": " << ws->notes.toStdString() << "\n";
// Функция if: выполняет свою часть работы.
    if (!ws->evidence.isEmpty()) {
// Делаем следующую маленькую часть работы.
        o << headWord("Доказательства", "Evidence") << ":\n";
// Функция for: выполняет свою часть работы.
        for (const auto& e : ws->evidence)
// Делаем следующую маленькую часть работы.
            o << "  [" << e.findingId.toStdString() << "] " << e.host.toStdString()
// Делаем следующую маленькую часть работы.
              << " (" << e.kind.toStdString() << "): " << e.data.toStdString() << "\n";
// На этом блок заканчивается.
    }
// На этом блок заканчивается.
}

// Запоминаем значение «appendWorkspaceHtml».
void appendWorkspaceHtml(std::ostringstream& o, const pt::workspace::Workspace* ws) {
// Функция if: выполняет свою часть работы.
    if (!ws) return;
// Делаем следующую маленькую часть работы.
    o << "<h2>" << escapeHtml(headWord("Рабочее пространство", "Workspace")) << "</h2>";
// Делаем следующую маленькую часть работы.
    o << "<table>";
// Приготавливаем «row» для работы ниже.
    auto row = [&o](const std::string& k, const QString& v) {
// Делаем следующую маленькую часть работы.
        o << "<tr><th>" << escapeHtml(k) << "</th><td>" << escapeHtml(v.toStdString()) << "</td></tr>";
// На этом описание заканчивается.
    };
// Функция row: выполняет свою часть работы.
    row(headWord("Название", "Name"), ws->name);
// Функция row: выполняет свою часть работы.
    row(headWord("Разрешение", "Authorization"), ws->authorization);
// Функция row: выполняет свою часть работы.
    row(headWord("Область", "Scope"), ws->scope);
// Запоминаем значение «notes».
    QString notes = ws->notes;
// Делаем следующую маленькую часть работы.
    notes.replace('\n', ' ');
// Функция row: выполняет свою часть работы.
    row(headWord("Заметки", "Notes"), notes);
// Делаем следующую маленькую часть работы.
    o << "</table>";
// Функция if: выполняет свою часть работы.
    if (!ws->evidence.isEmpty()) {
// Делаем следующую маленькую часть работы.
        o << "<h3>" << escapeHtml(headWord("Доказательства", "Evidence")) << "</h3><table>"
// Делаем следующую маленькую часть работы.
          << "<tr><th>" << escapeHtml(headWord("Finding", "Finding")) << "</th><th>"
// Запоминаем значение «escapeHtml».
          << escapeHtml(headWord("Хост", "Host")) << "</th><th>"
// Запоминаем значение «escapeHtml».
          << escapeHtml(headWord("Тип", "Type")) << "</th><th>"
// Запоминаем значение «escapeHtml».
          << escapeHtml(headWord("Данные", "Data")) << "</th></tr>";
// Функция for: выполняет свою часть работы.
        for (const auto& e : ws->evidence)
// Делаем следующую маленькую часть работы.
            o << "<tr><td>" << escapeHtml(e.findingId.toStdString()) << "</td><td>"
// Запоминаем значение «escapeHtml».
              << escapeHtml(e.host.toStdString()) << "</td><td>"
// Запоминаем значение «escapeHtml».
              << escapeHtml(e.kind.toStdString()) << "</td><td>"
// Запоминаем значение «escapeHtml».
              << escapeHtml(e.data.toStdString()) << "</td></tr>";
// Делаем следующую маленькую часть работы.
        o << "</table>";
// На этом блок заканчивается.
    }
// На этом блок заканчивается.
}

// Запоминаем значение «appendWorkspaceJson».
void appendWorkspaceJson(std::ostringstream& o, const pt::workspace::Workspace* ws) {
// Функция if: выполняет свою часть работы.
    if (!ws) return;
// Делаем следующую маленькую часть работы.
    o << ",\"workspace\":{"
// Делаем следующую маленькую часть работы.
      << "\"name\":\"" << jsonEscape(ws->name.toStdString()) << "\","
// Делаем следующую маленькую часть работы.
      << "\"authorization\":\"" << jsonEscape(ws->authorization.toStdString()) << "\","
// Делаем следующую маленькую часть работы.
      << "\"scope\":\"" << jsonEscape(ws->scope.toStdString()) << "\","
// Делаем следующую маленькую часть работы.
      << "\"notes\":\"" << jsonEscape(ws->notes.toStdString()) << "\","
// Делаем следующую маленькую часть работы.
      << "\"updated_at\":\"" << jsonEscape(ws->updatedAt.toStdString()) << "\","
// Делаем следующую маленькую часть работы.
      << "\"evidence\":[";
// Функция for: выполняет свою часть работы.
    for (int i = 0; i < ws->evidence.size(); ++i) {
// Функция if: выполняет свою часть работы.
        if (i) o << ",";
// Запоминаем значение «e».
        const auto& e = ws->evidence[i];
// Делаем следующую маленькую часть работы.
        o << "{\"finding_id\":\"" << jsonEscape(e.findingId.toStdString())
// Делаем следующую маленькую часть работы.
          << "\",\"host\":\"" << jsonEscape(e.host.toStdString())
// Делаем следующую маленькую часть работы.
          << "\",\"kind\":\"" << jsonEscape(e.kind.toStdString())
// Делаем следующую маленькую часть работы.
          << "\",\"data\":\"" << jsonEscape(e.data.toStdString()) << "\"}";
// На этом блок заканчивается.
    }
// Делаем следующую маленькую часть работы.
    o << "]}";
// На этом блок заканчивается.
}

// На этом группа заканчивается.
} // namespace

// Запоминаем значение «setLanguage».
void setLanguage(const QString& code) { gEnglish = code.compare(QStringLiteral("en"), Qt::CaseInsensitive) == 0; }
// Запоминаем значение «language».
QString language() { return gEnglish ? QStringLiteral("en") : QStringLiteral("ru"); }

// Запоминаем значение «makeText».
std::string makeText(const ScanResult& r, const pt::workspace::Workspace* ws) {
// Запоминаем значение «o».
    std::ostringstream o;
// Делаем следующую маленькую часть работы.
    o << headWord("Отчёт OrcaAudit", "OrcaAudit report") << "\n";
// Делаем следующую маленькую часть работы.
    o << "==============================\n\n";
// Делаем следующую маленькую часть работы.
    o << headWord("Хостов", "Hosts") << ": " << r.hosts.size() << ", "
// Запоминаем значение «headWord».
      << headWord("открытых портов", "open ports") << ": ";
// Запоминаем значение «open».
    size_t open = 0;
// Функция for: выполняет свою часть работы.
    for (const auto& p : r.ports) if (p.state == PortState::Open) ++open;
// Делаем следующую маленькую часть работы.
    o << open << ", " << headWord("находок", "findings") << ": " << r.findings.size() << "\n";
// Делаем следующую маленькую часть работы.
    o << headWord("Уровень риска", "Risk level") << ": " << riskScore(r) << "/100 ("
// Запоминаем значение «riskLabel».
      << riskLabel(riskScore(r)).toStdString() << "), "
// Запоминаем значение «headWord».
      << headWord("сырой балл", "raw score") << ": " << riskRawScore(r) << "\n\n";
// Делаем следующую маленькую часть работы.
    o << headWord("ХОСТЫ", "HOSTS") << "\n-----\n";
// Функция for: выполняет свою часть работы.
    for (const auto& h : r.hosts)
// Делаем следующую маленькую часть работы.
        o << h.host << "  " << (h.alive ? "alive" : "down") << "  TTL=" << h.ttl << "  " << h.os << "\n";
// Делаем следующую маленькую часть работы.
    o << "\n" << headWord("ПОРТЫ", "PORTS") << "\n-----\n";
// Функция for: выполняет свою часть работы.
    for (const auto& p : r.ports)
// Делаем следующую маленькую часть работы.
        o << p.host << ":" << p.port << "/" << p.protocol << "  " << stateName(p.state)
// Делаем следующую маленькую часть работы.
          << "  " << p.service << (p.version.empty() ? "" : " " + p.version) << "\n";
// Делаем следующую маленькую часть работы.
    o << "\n" << headWord("НАХОДКИ", "FINDINGS") << "\n-------\n";
// Функция for: выполняет свою часть работы.
    for (const auto& f : r.findings) {
// Делаем следующую маленькую часть работы.
        o << "[" << severityLabel(f.severity).toStdString() << "] " << f.id << " — " << f.title << "\n";
// Делаем следующую маленькую часть работы.
        o << "  " << headWord("хост", "host") << ": " << f.host << "\n  "
// Запоминаем значение «headWord».
          << headWord("доказательство", "evidence") << ": " << f.evidence << "\n  "
// Запоминаем значение «headWord».
          << headWord("рекомендация", "recommendation") << ": " << f.recommendation << "\n\n";
// На этом блок заканчивается.
    }
// Функция appendWorkspaceText: выполняет свою часть работы.
    appendWorkspaceText(o, ws);
// Возвращаем результат тому, кто вызвал функцию.
    return o.str();
// На этом блок заканчивается.
}

// Запоминаем значение «makeHtml».
std::string makeHtml(const ScanResult& r, const pt::workspace::Workspace* ws) {
// Запоминаем значение «o».
    std::ostringstream o;
// Делаем следующую маленькую часть работы.
    o << "<!doctype html><html lang=\"" << language().toStdString() << "\"><head><meta charset=\"utf-8\">"
// Делаем следующую маленькую часть работы.
      << "<title>" << escapeHtml(headWord("Отчёт OrcaAudit", "OrcaAudit report")) << "</title><style>"
// Делаем следующую маленькую часть работы.
      << "body{background:#10161B;color:#E4ECEA;font:14px Segoe UI,sans-serif;margin:32px}"
// Делаем следующую маленькую часть работы.
      << "h1{color:#D9744F}h2{color:#D9744F;border-bottom:1px solid #2A3A42;padding-bottom:6px}"
// Делаем следующую маленькую часть работы.
      << "table{border-collapse:collapse;width:100%;margin-bottom:24px}"
// Делаем следующую маленькую часть работы.
      << "td,th{border:1px solid #2A3A42;padding:6px 10px;text-align:left}"
// Делаем следующую маленькую часть работы.
      << "th{background:#18232A}.open{color:#6FB98F}.closed{color:#8FA2A2}"
// Делаем следующую маленькую часть работы.
      << ".warn{color:#D9B24C}.bad{color:#E05A5A}.card{background:#18232A;border-left:4px solid #D9744F;padding:10px 14px;margin:8px 0}"
// Делаем следующую маленькую часть работы.
      << "</style></head><body><h1>" << escapeHtml(headWord("Отчёт OrcaAudit", "OrcaAudit report")) << "</h1>";
// Делаем следующую маленькую часть работы.
    o << "<p>" << headWord("Хостов", "Hosts") << ": " << r.hosts.size() << " · "
// Запоминаем значение «headWord».
      << headWord("Портов", "Ports") << ": " << r.ports.size() << " · "
// Запоминаем значение «headWord».
      << headWord("Находок", "Findings") << ": " << r.findings.size() << " · <b>"
// Запоминаем значение «headWord».
      << headWord("Риск", "Risk") << ": " << riskScore(r) << "/100 ("
// Запоминаем значение «escapeHtml».
      << escapeHtml(riskLabel(riskScore(r)).toStdString()) << "), "
// Запоминаем значение «headWord».
      << headWord("сырой балл", "raw score") << ": " << riskRawScore(r) << "</b></p>";
// Делаем следующую маленькую часть работы.
    o << "<h2>" << escapeHtml(headWord("Хосты", "Hosts")) << "</h2><table><tr><th>"
// Запоминаем значение «escapeHtml».
      << escapeHtml(headWord("Хост", "Host")) << "</th><th>"
// Запоминаем значение «escapeHtml».
      << escapeHtml(headWord("Статус", "Status")) << "</th><th>TTL</th><th>OS</th></tr>";
// Функция for: выполняет свою часть работы.
    for (const auto& h : r.hosts)
// Делаем следующую маленькую часть работы.
        o << "<tr><td>" << escapeHtml(h.host) << "</td><td>" << (h.alive ? "alive" : "down")
// Делаем следующую маленькую часть работы.
          << "</td><td>" << h.ttl << "</td><td>" << escapeHtml(h.os) << "</td></tr>";
// Делаем следующую маленькую часть работы.
    o << "</table><h2>" << escapeHtml(headWord("Порты", "Ports")) << "</h2><table><tr><th>"
// Запоминаем значение «escapeHtml».
      << escapeHtml(headWord("Хост", "Host")) << "</th><th>"
// Запоминаем значение «escapeHtml».
      << escapeHtml(headWord("Порт", "Port")) << "</th><th>"
// Запоминаем значение «escapeHtml».
      << escapeHtml(headWord("Состояние", "State")) << "</th><th>"
// Запоминаем значение «escapeHtml».
      << escapeHtml(headWord("Сервис", "Service")) << "</th><th>"
// Запоминаем значение «escapeHtml».
      << escapeHtml(headWord("Версия", "Version")) << "</th></tr>";
// Функция for: выполняет свою часть работы.
    for (const auto& p : r.ports) {
// Запоминаем значение «cls».
        const char* cls = p.state == PortState::Open ? "open" :
// Делаем следующую маленькую часть работы.
                          p.state == PortState::OpenFiltered ? "warn" : "closed";
// Делаем следующую маленькую часть работы.
        o << "<tr><td>" << escapeHtml(p.host) << "</td><td>" << p.port << "/" << p.protocol
// Делаем следующую маленькую часть работы.
          << "</td><td class=\"" << cls << "\">" << stateName(p.state) << "</td><td>"
// Запоминаем значение «escapeHtml».
          << escapeHtml(p.service) << "</td><td>" << escapeHtml(p.version) << "</td></tr>";
// На этом блок заканчивается.
    }
// Делаем следующую маленькую часть работы.
    o << "</table><h2>" << escapeHtml(headWord("Находки", "Findings")) << "</h2>";
// Функция for: выполняет свою часть работы.
    for (const auto& f : r.findings) {
// Делаем следующую маленькую часть работы.
        o << "<div class=\"card\" style=\"border-left-color:" << color(f.severity) << "\">"
// Делаем следующую маленькую часть работы.
          << "<b style=\"color:" << color(f.severity) << "\">["
// Запоминаем значение «escapeHtml».
          << escapeHtml(severityLabel(f.severity).toStdString()) << "]</b> "
// Запоминаем значение «escapeHtml».
          << escapeHtml(f.title) << " <small>" << escapeHtml(f.id) << "</small><br>"
// Запоминаем значение «escapeHtml».
          << escapeHtml(headWord("Хост", "Host")) << ": " << escapeHtml(f.host) << "<br>"
// Запоминаем значение «escapeHtml».
          << escapeHtml(headWord("Доказательство", "Evidence")) << ": <pre>"
// Запоминаем значение «escapeHtml».
          << escapeHtml(f.evidence) << "</pre>"
// Запоминаем значение «escapeHtml».
          << escapeHtml(headWord("Рекомендация", "Recommendation")) << ": "
// Запоминаем значение «escapeHtml».
          << escapeHtml(f.recommendation) << "</div>";
// На этом блок заканчивается.
    }
// Функция appendWorkspaceHtml: выполняет свою часть работы.
    appendWorkspaceHtml(o, ws);
// Делаем следующую маленькую часть работы.
    o << "</body></html>";
// Возвращаем результат тому, кто вызвал функцию.
    return o.str();
// На этом блок заканчивается.
}

// Запоминаем значение «makeJson».
std::string makeJson(const ScanResult& r, const pt::workspace::Workspace* ws) {
// Запоминаем значение «o».
    std::ostringstream o;
// Делаем следующую маленькую часть работы.
    o << "{\"version\":\"1\",\"scan\":{\"id\":\"" << jsonEscape(r.id)
// Делаем следующую маленькую часть работы.
      << "\",\"started_at\":\"" << jsonEscape(r.startedAt)
// Делаем следующую маленькую часть работы.
      << "\",\"finished_at\":\"" << jsonEscape(r.finishedAt) << "\"},"
// Делаем следующую маленькую часть работы.
      << "\"language\":\"" << language().toStdString() << "\","
// Делаем следующую маленькую часть работы.
      << "\"risk\":{\"score\":" << riskScore(r) << ",\"raw\":" << riskRawScore(r) << ",\"level\":\""
// Запоминаем значение «jsonEscape».
      << jsonEscape(riskLabel(riskScore(r)).toStdString()) << "\"},\"hosts\":[";
// Функция for: выполняет свою часть работы.
    for (size_t i = 0; i < r.hosts.size(); ++i) {
// Функция if: выполняет свою часть работы.
        if (i) o << ",";
// Запоминаем значение «h».
        const auto& h = r.hosts[i];
// Делаем следующую маленькую часть работы.
        o << "{\"host\":\"" << jsonEscape(h.host) << "\",\"alive\":" << (h.alive ? "true" : "false")
// Делаем следующую маленькую часть работы.
          << ",\"ttl\":" << h.ttl << ",\"os\":\"" << jsonEscape(h.os) << "\"}";
// На этом блок заканчивается.
    }
// Делаем следующую маленькую часть работы.
    o << "],\"ports\":[";
// Функция for: выполняет свою часть работы.
    for (size_t i = 0; i < r.ports.size(); ++i) {
// Функция if: выполняет свою часть работы.
        if (i) o << ",";
// Запоминаем значение «p».
        const auto& p = r.ports[i];
// Делаем следующую маленькую часть работы.
        o << "{\"host\":\"" << jsonEscape(p.host) << "\",\"port\":" << p.port
// Делаем следующую маленькую часть работы.
          << ",\"proto\":\"" << p.protocol << "\",\"state\":\"" << stateName(p.state)
// Делаем следующую маленькую часть работы.
          << "\",\"service\":\"" << jsonEscape(p.service) << "\",\"version\":\"" << jsonEscape(p.version)
// Делаем следующую маленькую часть работы.
          << "\",\"banner\":\"" << jsonEscape(p.banner) << "\"}";
// На этом блок заканчивается.
    }
// Делаем следующую маленькую часть работы.
    o << "],\"findings\":[";
// Функция for: выполняет свою часть работы.
    for (size_t i = 0; i < r.findings.size(); ++i) {
// Функция if: выполняет свою часть работы.
        if (i) o << ",";
// Запоминаем значение «f».
        const auto& f = r.findings[i];
// Делаем следующую маленькую часть работы.
        o << "{\"severity\":\"" << severityCode(f.severity) << "\",\"severity_label\":\""
// Запоминаем значение «jsonEscape».
          << jsonEscape(severityLabel(f.severity).toStdString()) << "\",\"id\":\"" << jsonEscape(f.id)
// Делаем следующую маленькую часть работы.
          << "\",\"title\":\"" << jsonEscape(f.title) << "\",\"host\":\"" << jsonEscape(f.host)
// Делаем следующую маленькую часть работы.
          << "\",\"evidence\":\"" << jsonEscape(f.evidence) << "\",\"recommendation\":\""
// Запоминаем значение «jsonEscape».
          << jsonEscape(f.recommendation) << "\"}";
// На этом блок заканчивается.
    }
// Делаем следующую маленькую часть работы.
    o << "]";
// Функция appendWorkspaceJson: выполняет свою часть работы.
    appendWorkspaceJson(o, ws);
// Делаем следующую маленькую часть работы.
    o << "}";
// Возвращаем результат тому, кто вызвал функцию.
    return o.str();
// На этом блок заканчивается.
}

// На этом группа заканчивается.
} // namespace pt::report