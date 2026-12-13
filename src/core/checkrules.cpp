// Берём готовый код из другого файла.
#include "checkrules.h"

// Берём готовый код из другого файла.
#include <QFile>
// Берём готовый код из другого файла.
#include <QJsonArray>
// Берём готовый код из другого файла.
#include <QJsonDocument>
// Берём готовый код из другого файла.
#include <QJsonObject>
// Берём готовый код из другого файла.
#include <QJsonParseError>
// Берём готовый код из другого файла.
#include <QRegularExpression>
// Берём готовый код из другого файла.
#include <QStringList>

// Берём готовый код из другого файла.
#include <algorithm>
// Берём готовый код из другого файла.
#include <set>

// Берём готовый код из другого файла.
#include "utils.h"

// Собираем этот код в одну группу.
namespace pt::checkrules {
// Собираем этот код в одну группу.
namespace {

// Допустимые строковые значения severity (совпадают с severityCode()).
bool isSeverity(const QString& s) {
// Запоминаем значение «v».
    const QString v = s.trimmed().toLower();
// Возвращаем результат тому, кто вызвал функцию.
    return v == QLatin1String("info") || v == QLatin1String("low") ||
// Делаем следующую маленькую часть работы.
           v == QLatin1String("medium") || v == QLatin1String("high") ||
// Делаем следующую маленькую часть работы.
           v == QLatin1String("critical");
// На этом блок заканчивается.
}

// Запоминаем значение «severityOf».
pt::Severity severityOf(const QString& s) {
// Запоминаем значение «v».
    const QString v = s.trimmed().toLower();
// Функция if: выполняет свою часть работы.
    if (v == QLatin1String("critical")) return pt::Severity::Critical;
// Функция if: выполняет свою часть работы.
    if (v == QLatin1String("high"))     return pt::Severity::High;
// Функция if: выполняет свою часть работы.
    if (v == QLatin1String("medium"))   return pt::Severity::Medium;
// Функция if: выполняет свою часть работы.
    if (v == QLatin1String("low"))      return pt::Severity::Low;
// Возвращаем результат тому, кто вызвал функцию.
    return pt::Severity::Info;
// На этом блок заканчивается.
}

// Разбор спецификации портов вида "21" или "80,8080".
std::vector<uint16_t> parseRulePorts(const QString& spec) {
// Запоминаем значение «out».
    std::vector<uint16_t> out;
// Функция for: выполняет свою часть работы.
    for (const QString& part : spec.split(',')) {
// Запоминаем значение «ok».
        bool ok = false;
// Запоминаем значение «v».
        const int v = part.trimmed().toInt(&ok);
// Функция if: выполняет свою часть работы.
        if (ok && v > 0 && v <= 65535) out.push_back(static_cast<uint16_t>(v));
// На этом блок заканчивается.
    }
// Возвращаем результат тому, кто вызвал функцию.
    return out;
// На этом блок заканчивается.
}

// Запоминаем значение «ruleToObject».
QJsonObject ruleToObject(const Rule& r) {
// Запоминаем значение «o».
    QJsonObject o;
// Делаем следующую маленькую часть работы.
    o.insert(QStringLiteral("id"), r.id);
// Делаем следующую маленькую часть работы.
    o.insert(QStringLiteral("title"), r.title);
// Делаем следующую маленькую часть работы.
    o.insert(QStringLiteral("severity"), r.severity);
// Делаем следующую маленькую часть работы.
    o.insert(QStringLiteral("port"), r.port);
// Делаем следующую маленькую часть работы.
    o.insert(QStringLiteral("banner_regex"), r.bannerRegex);
// Делаем следующую маленькую часть работы.
    o.insert(QStringLiteral("recommendation"), r.recommendation);
// Делаем следующую маленькую часть работы.
    o.insert(QStringLiteral("evidence"), r.evidence);
// Делаем следующую маленькую часть работы.
    o.insert(QStringLiteral("active"), r.active);
// Возвращаем результат тому, кто вызвал функцию.
    return o;
// На этом блок заканчивается.
}

// Запоминаем значение «ruleFromObject».
Rule ruleFromObject(const QJsonObject& o) {
// Запоминаем значение «r».
    Rule r;
// Делаем следующую маленькую часть работы.
    r.id = o.value(QStringLiteral("id")).toString();
// Делаем следующую маленькую часть работы.
    r.title = o.value(QStringLiteral("title")).toString();
    // Приводим к нижнему регистру, чтобы "High" и "high" означали одно и то же.
    r.severity = o.value(QStringLiteral("severity")).toString().trimmed().toLower();
// Делаем следующую маленькую часть работы.
    r.port = o.value(QStringLiteral("port")).toString();
    // Поддерживаем оба написания ключа: старое camelCase и новое snake_case.
    r.bannerRegex = o.value(QStringLiteral("banner_regex")).toString();
// Функция if: выполняет свою часть работы.
    if (r.bannerRegex.isEmpty())
// Делаем следующую маленькую часть работы.
        r.bannerRegex = o.value(QStringLiteral("bannerRegex")).toString();
// Делаем следующую маленькую часть работы.
    r.recommendation = o.value(QStringLiteral("recommendation")).toString();
// Делаем следующую маленькую часть работы.
    r.evidence = o.value(QStringLiteral("evidence")).toString();
// Делаем следующую маленькую часть работы.
    r.active = o.value(QStringLiteral("active")).toBool(true);
// Возвращаем результат тому, кто вызвал функцию.
    return r;
// На этом блок заканчивается.
}

// Правило, подготовленное к применению: регекс и порты компилируются один раз.
struct PreparedRule {
// Запоминаем значение «severity».
    pt::Severity severity = pt::Severity::Info;
// Запоминаем значение «id».
    std::string id;
// Запоминаем значение «title».
    std::string title;
// Запоминаем значение «recommendation».
    std::string recommendation;
// Запоминаем значение «evidence».
    std::string evidence;   // пусто => использовать баннер
// Запоминаем значение «ports».
    std::vector<uint16_t> ports;
// Запоминаем значение «regex».
    QRegularExpression regex;
// Запоминаем значение «useRegex».
    bool useRegex = false;
// Запоминаем значение «usePortFilter».
    bool usePortFilter = false;  // непустая спецификация портов (даже если не разобрана)
// На этом описание заканчивается.
};

// На этом группа заканчивается.
} // namespace

// Запоминаем значение «builtin».
Rules builtin() {
// Запоминаем значение «rules».
    Rules rules;
// Делаем следующую маленькую часть работы.
    rules.reserve(8);

// Запоминаем значение «r».
    Rule r;
// Делаем следующую маленькую часть работы.
    r.id = QStringLiteral("VSFTPD-234");
// Делаем следующую маленькую часть работы.
    r.title = QStringLiteral("Обнаружен vsftpd 2.3.4 (известный бэкдор)");
// Делаем следующую маленькую часть работы.
    r.severity = QStringLiteral("critical");
// Делаем следующую маленькую часть работы.
    r.port = QStringLiteral("21");
// Делаем следующую маленькую часть работы.
    r.bannerRegex = QStringLiteral("vsftpd 2\\.3\\.4");
// Делаем следующую маленькую часть работы.
    r.recommendation = QStringLiteral("Немедленно обновить FTP-сервер");
// Делаем следующую маленькую часть работы.
    rules.push_back(r);

// Делаем следующую маленькую часть работы.
    r = Rule();
// Делаем следующую маленькую часть работы.
    r.id = QStringLiteral("SSH-OLD");
// Делаем следующую маленькую часть работы.
    r.title = QStringLiteral("Устаревшая версия OpenSSH");
// Делаем следующую маленькую часть работы.
    r.severity = QStringLiteral("high");
// Делаем следующую маленькую часть работы.
    r.port = QStringLiteral("22");
// Делаем следующую маленькую часть работы.
    r.bannerRegex = QStringLiteral("openssh_[34]\\.");
// Делаем следующую маленькую часть работы.
    r.recommendation = QStringLiteral("Обновить OpenSSH до актуальной версии");
// Делаем следующую маленькую часть работы.
    rules.push_back(r);

// Делаем следующую маленькую часть работы.
    r = Rule();
// Делаем следующую маленькую часть работы.
    r.id = QStringLiteral("WEB-OLD");
// Делаем следующую маленькую часть работы.
    r.title = QStringLiteral("Устаревший веб-сервер");
// Делаем следующую маленькую часть работы.
    r.severity = QStringLiteral("high");
// Делаем следующую маленькую часть работы.
    r.port = QStringLiteral("80,8080,8443");
// Делаем следующую маленькую часть работы.
    r.bannerRegex = QStringLiteral("apache/1\\.|iis/6\\.0");
// Делаем следующую маленькую часть работы.
    r.recommendation = QStringLiteral("Обновить веб-сервер и отключить ненужные модули");
// Делаем следующую маленькую часть работы.
    rules.push_back(r);

// Делаем следующую маленькую часть работы.
    r = Rule();
// Делаем следующую маленькую часть работы.
    r.id = QStringLiteral("INFO-LEAK");
// Делаем следующую маленькую часть работы.
    r.title = QStringLiteral("Раскрывается технология через X-Powered-By");
// Делаем следующую маленькую часть работы.
    r.severity = QStringLiteral("low");
// Делаем следующую маленькую часть работы.
    r.port = QStringLiteral("80,8080,8443");
// Делаем следующую маленькую часть работы.
    r.bannerRegex = QStringLiteral("x-powered-by");
// Делаем следующую маленькую часть работы.
    r.recommendation = QStringLiteral("Скрыть заголовок X-Powered-By");
// Делаем следующую маленькую часть работы.
    rules.push_back(r);

// Делаем следующую маленькую часть работы.
    r = Rule();
// Делаем следующую маленькую часть работы.
    r.id = QStringLiteral("INFO-LEAK-SRV");
// Делаем следующую маленькую часть работы.
    r.title = QStringLiteral("Раскрывается версия веб-сервера");
// Делаем следующую маленькую часть работы.
    r.severity = QStringLiteral("low");
// Делаем следующую маленькую часть работы.
    r.port = QStringLiteral("80,8080,8443");
// Делаем следующую маленькую часть работы.
    r.bannerRegex = QStringLiteral("server:");
// Делаем следующую маленькую часть работы.
    r.recommendation = QStringLiteral("Убрать или заменить заголовок Server");
// Делаем следующую маленькую часть работы.
    rules.push_back(r);

// Делаем следующую маленькую часть работы.
    r = Rule();
// Делаем следующую маленькую часть работы.
    r.id = QStringLiteral("MYSQL-BANNER");
// Делаем следующую маленькую часть работы.
    r.title = QStringLiteral("Раскрыта версия MySQL");
// Делаем следующую маленькую часть работы.
    r.severity = QStringLiteral("low");
// Делаем следующую маленькую часть работы.
    r.port = QStringLiteral("3306");
// Делаем следующую маленькую часть работы.
    r.bannerRegex = QStringLiteral("mysql");
// Делаем следующую маленькую часть работы.
    r.recommendation = QStringLiteral("Скрыть версию в конфигурации сервера");
// Делаем следующую маленькую часть работы.
    rules.push_back(r);

// Делаем следующую маленькую часть работы.
    r = Rule();
// Делаем следующую маленькую часть работы.
    r.id = QStringLiteral("SMB-V1");
// Делаем следующую маленькую часть работы.
    r.title = QStringLiteral("Доступен SMB: возможно включён SMBv1");
// Делаем следующую маленькую часть работы.
    r.severity = QStringLiteral("medium");
// Делаем следующую маленькую часть работы.
    r.port = QStringLiteral("445");
// Делаем следующую маленькую часть работы.
    r.bannerRegex = QStringLiteral("smb");
// Делаем следующую маленькую часть работы.
    r.recommendation = QStringLiteral("Отключить SMBv1, проверить подпись SMB и ограничить доступ по ACL");
// Делаем следующую маленькую часть работы.
    rules.push_back(r);

// Делаем следующую маленькую часть работы.
    r = Rule();
// Делаем следующую маленькую часть работы.
    r.id = QStringLiteral("REDIS-BANNER");
// Делаем следующую маленькую часть работы.
    r.title = QStringLiteral("Раскрыта версия Redis в баннере");
// Делаем следующую маленькую часть работы.
    r.severity = QStringLiteral("low");
// Делаем следующую маленькую часть работы.
    r.port = QStringLiteral("6379");
// Делаем следующую маленькую часть работы.
    r.bannerRegex = QStringLiteral("redis");
// Делаем следующую маленькую часть работы.
    r.recommendation = QStringLiteral("Скрыть версию и включить requirepass");
// Делаем следующую маленькую часть работы.
    rules.push_back(r);

// Возвращаем результат тому, кто вызвал функцию.
    return rules;
// На этом блок заканчивается.
}

// Запоминаем значение «load».
bool load(const QString& path, Rules* out, QString* error) {
// Функция if: выполняет свою часть работы.
    if (!out) {
// Функция if: выполняет свою часть работы.
        if (error) *error = QStringLiteral("Не задан контейнер для правил");
// Возвращаем результат тому, кто вызвал функцию.
        return false;
// На этом блок заканчивается.
    }
// Запоминаем значение «f».
    QFile f(path);
// Функция if: выполняет свою часть работы.
    if (!f.open(QIODevice::ReadOnly)) {
// Функция if: выполняет свою часть работы.
        if (error) *error = QStringLiteral("Не удалось открыть файл правил '%1': %2")
// Делаем следующую маленькую часть работы.
                                .arg(path).arg(f.errorString());
// Возвращаем результат тому, кто вызвал функцию.
        return false;
// На этом блок заканчивается.
    }
// Запоминаем значение «data».
    const QByteArray data = f.readAll();
// Делаем следующую маленькую часть работы.
    f.close();
// Возвращаем результат тому, кто вызвал функцию.
    return fromJson(data, out, error);
// На этом блок заканчивается.
}

// Запоминаем значение «save».
bool save(const QString& path, const Rules& rules, QString* error) {
// Функция if: выполняет свою часть работы.
    if (path.isEmpty()) {
// Функция if: выполняет свою часть работы.
        if (error) *error = QStringLiteral("Путь к файлу правил пуст");
// Возвращаем результат тому, кто вызвал функцию.
        return false;
// На этом блок заканчивается.
    }
// Запоминаем значение «f».
    QFile f(path);
// Функция if: выполняет свою часть работы.
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
// Функция if: выполняет свою часть работы.
        if (error) *error = QStringLiteral("Не удалось открыть файл правил для записи '%1': %2")
// Делаем следующую маленькую часть работы.
                                .arg(path).arg(f.errorString());
// Возвращаем результат тому, кто вызвал функцию.
        return false;
// На этом блок заканчивается.
    }
// Запоминаем значение «data».
    const QByteArray data = toJson(rules).toUtf8();
// Запоминаем значение «written».
    const qint64 written = f.write(data);
// Делаем следующую маленькую часть работы.
    f.close();
// Функция if: выполняет свою часть работы.
    if (written != data.size()) {
// Функция if: выполняет свою часть работы.
        if (error) *error = QStringLiteral("Не удалось записать файл правил '%1'").arg(path);
// Возвращаем результат тому, кто вызвал функцию.
        return false;
// На этом блок заканчивается.
    }
// Возвращаем результат тому, кто вызвал функцию.
    return true;
// На этом блок заканчивается.
}

// Запоминаем значение «validate».
bool validate(const Rules& rules, QString* error) {
// Функция for: выполняет свою часть работы.
    for (int i = 0; i < rules.size(); ++i) {
// Запоминаем значение «r».
        const Rule& r = rules.at(i);
// Запоминаем значение «prefix».
        const QString prefix = QStringLiteral("Правило #%1").arg(i + 1);
// Функция if: выполняет свою часть работы.
        if (r.id.trimmed().isEmpty()) {
// Функция if: выполняет свою часть работы.
            if (error) *error = prefix + QStringLiteral(": не задан id");
// Возвращаем результат тому, кто вызвал функцию.
            return false;
// На этом блок заканчивается.
        }
// Функция if: выполняет свою часть работы.
        if (r.title.trimmed().isEmpty()) {
// Функция if: выполняет свою часть работы.
            if (error) *error = prefix + QStringLiteral(": не задано title");
// Возвращаем результат тому, кто вызвал функцию.
            return false;
// На этом блок заканчивается.
        }
// Функция if: выполняет свою часть работы.
        if (r.severity.trimmed().isEmpty()) {
// Функция if: выполняет свою часть работы.
            if (error) *error = prefix + QStringLiteral(": не задан severity");
// Возвращаем результат тому, кто вызвал функцию.
            return false;
// На этом блок заканчивается.
        }
// Функция if: выполняет свою часть работы.
        if (!isSeverity(r.severity)) {
// Функция if: выполняет свою часть работы.
            if (error) *error = prefix + QStringLiteral(": недопустимый severity '%1' "
// Делаем следующую маленькую часть работы.
                                                        "(ожидается info, low, medium, high или critical)")
// Делаем следующую маленькую часть работы.
                                    .arg(r.severity);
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

// Запоминаем значение «evaluate».
std::vector<pt::Finding> evaluate(const pt::ScanResult& scan, const Rules& rules,
// Делаем следующую маленькую часть работы.
                                  bool safeMode, std::function<bool()> cancelled) {
    // Пассивные проверки живут в checks.cpp: здесь в безопасном режиме нет ни одной правила.
    if (safeMode) return {};
// Функция if: выполняет свою часть работы.
    if (cancelled && cancelled()) return {};

// Запоминаем значение «prepared».
    std::vector<PreparedRule> prepared;
// Делаем следующую маленькую часть работы.
    prepared.reserve(rules.size());
// Функция for: выполняет свою часть работы.
    for (const Rule& r : rules) {
// Функция if: выполняет свою часть работы.
        if (!r.active) continue;
// Запоминаем значение «p».
        PreparedRule p;
// Делаем следующую маленькую часть работы.
        p.severity = severityOf(r.severity);
// Делаем следующую маленькую часть работы.
        p.id = r.id.toStdString();
// Делаем следующую маленькую часть работы.
        p.title = r.title.toStdString();
// Делаем следующую маленькую часть работы.
        p.recommendation = r.recommendation.toStdString();
// Делаем следующую маленькую часть работы.
        p.evidence = r.evidence.toStdString();
// Функция if: выполняет свою часть работы.
        if (!r.port.trimmed().isEmpty()) {
// Делаем следующую маленькую часть работы.
            p.usePortFilter = true;
// Делаем следующую маленькую часть работы.
            p.ports = parseRulePorts(r.port);
// На этом блок заканчивается.
        }
// Делаем следующую маленькую часть работы.
        p.useRegex = !r.bannerRegex.isEmpty();
// Функция if: выполняет свою часть работы.
        if (p.useRegex)
// Делаем следующую маленькую часть работы.
            p.regex = QRegularExpression(r.bannerRegex, QRegularExpression::CaseInsensitiveOption);
// Делаем следующую маленькую часть работы.
        prepared.push_back(std::move(p));
// На этом блок заканчивается.
    }

// Запоминаем значение «out».
    std::vector<pt::Finding> out;
    // Одна находка на пару (хост, id правила): несколько открытых портов не дублируют её.
    std::set<std::pair<std::string, std::string>> seen;

// Функция for: выполняет свою часть работы.
    for (const pt::PortResult& port : scan.ports) {
// Функция if: выполняет свою часть работы.
        if (cancelled && cancelled()) break;
// Функция if: выполняет свою часть работы.
        if (port.state != pt::PortState::Open) continue;
// Запоминаем значение «proto».
        const std::string proto = pt::toLower(port.protocol);
// Функция if: выполняет свою часть работы.
        if (!proto.empty() && proto != "tcp") continue;

// Запоминаем значение «banner».
        const QString banner = QString::fromStdString(pt::toLower(port.banner));
// Функция for: выполняет свою часть работы.
        for (const PreparedRule& p : prepared) {
// Функция if: выполняет свою часть работы.
            if (cancelled && cancelled()) break;
// Функция if: выполняет свою часть работы.
            if (p.usePortFilter &&
// Вызываем std::find — делаем нужное действие.
                std::find(p.ports.begin(), p.ports.end(), port.port) == p.ports.end())
// Переходим к следующему элементу.
                continue;
// Функция if: выполняет свою часть работы.
            if (p.useRegex && !p.regex.match(banner).hasMatch()) continue;

// Запоминаем значение «id».
            const std::string id = p.id;
// Функция if: выполняет свою часть работы.
            if (!seen.insert(std::make_pair(port.host, id)).second) continue;

// Запоминаем значение «f».
            pt::Finding f;
// Делаем следующую маленькую часть работы.
            f.severity = p.severity;
// Делаем следующую маленькую часть работы.
            f.id = id;
// Делаем следующую маленькую часть работы.
            f.title = p.title;
// Делаем следующую маленькую часть работы.
            f.host = port.host;
            // Если статических доказательств нет, показываем сам баннер (обрезаем до 300).
            const std::string evidence = p.evidence.empty() ? port.banner : p.evidence;
// Делаем следующую маленькую часть работы.
            f.evidence = evidence.substr(0, 300);
// Делаем следующую маленькую часть работы.
            f.recommendation = p.recommendation;
// Делаем следующую маленькую часть работы.
            out.push_back(std::move(f));
// На этом блок заканчивается.
        }
// На этом блок заканчивается.
    }

    // Стабильная сортировка: внутри одного уровня сохраняем порядок обхода.
    std::stable_sort(out.begin(), out.end(), [](const pt::Finding& a, const pt::Finding& b) {
// Возвращаем результат тому, кто вызвал функцию.
        return static_cast<int>(a.severity) > static_cast<int>(b.severity);
// На этом запись заканчивается.
    });
// Возвращаем результат тому, кто вызвал функцию.
    return out;
// На этом блок заканчивается.
}

// Запоминаем значение «toJson».
QString toJson(const Rules& rules) {
// Запоминаем значение «arr».
    QJsonArray arr;
// Функция for: выполняет свою часть работы.
    for (const Rule& r : rules) arr.append(ruleToObject(r));

// Запоминаем значение «root».
    QJsonObject root;
// Делаем следующую маленькую часть работы.
    root.insert(QStringLiteral("version"), QStringLiteral("1"));
// Делаем следующую маленькую часть работы.
    root.insert(QStringLiteral("rules"), arr);
// Возвращаем результат тому, кто вызвал функцию.
    return QString::fromUtf8(QJsonDocument(root).toJson(QJsonDocument::Indented));
// На этом блок заканчивается.
}

// Запоминаем значение «fromJson».
bool fromJson(const QByteArray& json, Rules* out, QString* error) {
// Функция if: выполняет свою часть работы.
    if (!out) {
// Функция if: выполняет свою часть работы.
        if (error) *error = QStringLiteral("Не задан контейнер для правил");
// Возвращаем результат тому, кто вызвал функцию.
        return false;
// На этом блок заканчивается.
    }
// Запоминаем значение «pe».
    QJsonParseError pe;
// Запоминаем значение «doc».
    const QJsonDocument doc = QJsonDocument::fromJson(json, &pe);
// Функция if: выполняет свою часть работы.
    if (pe.error != QJsonParseError::NoError) {
// Функция if: выполняет свою часть работы.
        if (error) *error = QStringLiteral("Ошибка разбора JSON: %1").arg(pe.errorString());
// Возвращаем результат тому, кто вызвал функцию.
        return false;
// На этом блок заканчивается.
    }
// Функция if: выполняет свою часть работы.
    if (!doc.isObject()) {
// Функция if: выполняет свою часть работы.
        if (error) *error = QStringLiteral("Корневой элемент JSON должен быть объектом");
// Возвращаем результат тому, кто вызвал функцию.
        return false;
// На этом блок заканчивается.
    }
// Запоминаем значение «rv».
    const QJsonValue rv = doc.object().value(QStringLiteral("rules"));
// Функция if: выполняет свою часть работы.
    if (!rv.isArray()) {
// Функция if: выполняет свою часть работы.
        if (error) *error = QStringLiteral("Поле 'rules' отсутствует или не является массивом");
// Возвращаем результат тому, кто вызвал функцию.
        return false;
// На этом блок заканчивается.
    }

// Запоминаем значение «arr».
    const QJsonArray arr = rv.toArray();
// Запоминаем значение «rules».
    Rules rules;
// Делаем следующую маленькую часть работы.
    rules.reserve(arr.size());
// Функция for: выполняет свою часть работы.
    for (int i = 0; i < arr.size(); ++i) {
// Функция if: выполняет свою часть работы.
        if (!arr.at(i).isObject()) {
// Функция if: выполняет свою часть работы.
            if (error) *error = QStringLiteral("Правило #%1 должно быть объектом").arg(i + 1);
// Возвращаем результат тому, кто вызвал функцию.
            return false;
// На этом блок заканчивается.
        }
// Делаем следующую маленькую часть работы.
        rules.push_back(ruleFromObject(arr.at(i).toObject()));
// На этом блок заканчивается.
    }
// Делаем следующую маленькую часть работы.
    *out = rules;
// Возвращаем результат тому, кто вызвал функцию.
    return true;
// На этом блок заканчивается.
}

// На этом группа заканчивается.
} // namespace pt::checkrules