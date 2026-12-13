// Подключаем объявления встроенных проверок.
#include "builtinplugins.h"

// Подключаем алгоритмы сортировки и поиска.
#include <algorithm>
// Подключаем работу с символами.
#include <cctype>
// Подключаем работу со строками.
#include <string>

// Начинаем скрытое пространство имён.
namespace pt::builtin {
namespace {

// Проверяем, открыт ли порт.
bool isOpen(const pt::PortResult& port) { return port.state == pt::PortState::Open; }

// Берём адрес первого хоста с открытым портом.
std::string hostOf(const pt::ScanResult& scan) {
    for (const auto& port : scan.ports) {
        if (isOpen(port)) return port.host;
    }
    if (!scan.hosts.empty()) return scan.hosts.front().host;
    return "unknown";
}

// Проверяем, открыт ли нужный порт по TCP.
bool tcpOpen(const pt::ScanResult& scan, uint16_t port) {
    return std::any_of(scan.ports.begin(), scan.ports.end(), [port](const pt::PortResult& p) {
        return isOpen(p) && p.port == port && p.protocol == "tcp";
    });
}

// Проверяем, открыт ли нужный порт по UDP.
bool udpOpen(const pt::ScanResult& scan, uint16_t port) {
    return std::any_of(scan.ports.begin(), scan.ports.end(), [port](const pt::PortResult& p) {
        return isOpen(p) && p.port == port && p.protocol == "udp";
    });
}

// Ищем подстроку в баннерах сервисов без учёта регистра.
bool bannerHas(const pt::ScanResult& scan, const std::string& needle) {
    return std::any_of(scan.ports.begin(), scan.ports.end(), [&needle](const pt::PortResult& p) {
        std::string banner;
        banner.reserve(p.banner.size());
        for (unsigned char ch : p.banner) banner.push_back(static_cast<char>(std::tolower(ch)));
        return banner.find(needle) != std::string::npos;
    });
}

// Собираем находку с одинаковым набором полей.
pt::Finding make(pt::Severity severity, const char* id, const char* title,
                 const std::string& host, const std::string& evidence,
                 const std::string& recommendation) {
    pt::Finding f;
    f.severity = severity;
    f.id = id;
    f.title = title;
    f.host = host;
    f.evidence = evidence;
    f.recommendation = recommendation;
    return f;
}

// На этом группа заканчивается.
} // namespace

// Создаём все встроенные проверки.
QVector<pt::plugins::Loaded> all() {
    // Владелец живёт до завершения программы, поэтому QPointer в Loaded остаётся валидным.
    static QObject* owner = new QObject();
    QVector<pt::plugins::Loaded> out;

    // Регистрируем одну проверку.
    auto add = [&](const QString& id, const QString& title, BuiltinPlugin::CheckFn fn) {
        auto* plugin = new BuiltinPlugin(id, title, std::move(fn), owner);
        pt::plugins::Loaded item;
        item.path = QStringLiteral("builtin:") + id;
        item.object = plugin;
        item.iface = plugin;
        out.push_back(item);
    };

    // 1. Открытые привилегированные порты.
    add(QStringLiteral("BUILTIN-PRIVPORTS"),
        QStringLiteral("Встроенное: привилегированные порты"),
        [](const pt::ScanResult& scan) -> std::vector<pt::Finding> {
            std::vector<int> ports;
            for (const auto& p : scan.ports) {
                if (isOpen(p) && p.protocol == "tcp" && p.port < 1024) ports.push_back(p.port);
            }
            if (ports.empty()) return {};
            std::sort(ports.begin(), ports.end());
            ports.erase(std::unique(ports.begin(), ports.end()), ports.end());
            std::string evidence = "Открыты порты: ";
            for (size_t i = 0; i < ports.size(); ++i) {
                if (i) evidence += ", ";
                evidence += std::to_string(ports[i]);
            }
            return { make(pt::Severity::Medium, "BUILTIN-PRIVPORTS",
                          "Открытые привилегированные порты", hostOf(scan), evidence,
                          "Оставьте только необходимые сервисы и ограничьте доступ фаерволом") };
        });

    // 2. Web без TLS.
    add(QStringLiteral("BUILTIN-WEB-NO-TLS"),
        QStringLiteral("Встроенное: Web без HTTPS"),
        [](const pt::ScanResult& scan) -> std::vector<pt::Finding> {
            if (!tcpOpen(scan, 80) || tcpOpen(scan, 443)) return {};
            return { make(pt::Severity::Low, "BUILTIN-WEB-NO-TLS",
                          "Web-сервис доступен только по HTTP", hostOf(scan),
                          "Открыт порт 80/tcp, порт 443/tcp закрыт",
                          "Включите HTTPS и перенаправляйте HTTP-запросы на защищённый порт") };
        });

    // 3. Открытые хранилища без пароля.
    add(QStringLiteral("BUILTIN-OPEN-STORAGE"),
        QStringLiteral("Встроенное: открытые хранилища"),
        [](const pt::ScanResult& scan) -> std::vector<pt::Finding> {
            std::string evidence;
            if (tcpOpen(scan, 6379)) evidence = "Открыт Redis (6379/tcp)";
            if (tcpOpen(scan, 11211)) {
                if (!evidence.empty()) evidence += "; ";
                evidence += "Открыт Memcached (11211/tcp)";
            }
            if (evidence.empty()) return {};
            return { make(pt::Severity::High, "BUILTIN-OPEN-STORAGE",
                          "Хранилище данных доступно без аутентификации", hostOf(scan), evidence,
                          "Включите аутентификацию и ограничьте доступ хранилища локальной сетью") };
        });

    // 4. Устареющие версии сервисов по баннерам.
    add(QStringLiteral("BUILTIN-LEGACY-BANNER"),
        QStringLiteral("Встроенное: устаревшие версии"),
        [](const pt::ScanResult& scan) -> std::vector<pt::Finding> {
            const char* markers[] = { "openssh_5", "openssh_6", "vsftpd 2.3.4",
                                      "apache/2.2", "mysql 5.5", "sslv3", "tlsv1.0" };
            for (const char* marker : markers) {
                if (!bannerHas(scan, marker)) continue;
                std::string evidence = "В баннере сервиса обнаружено: ";
                evidence += marker;
                return { make(pt::Severity::High, "BUILTIN-LEGACY-BANNER",
                              "Обнаружена устаревшая версия сервиса", hostOf(scan), evidence,
                              "Обновите сервис до актуальной версии и закройте уязвимые протоколы") };
            }
            return {};
        });

    // 5. Доступный SNMP.
    add(QStringLiteral("BUILTIN-SNMP"),
        QStringLiteral("Встроенное: открытый SNMP"),
        [](const pt::ScanResult& scan) -> std::vector<pt::Finding> {
            if (!udpOpen(scan, 161)) return {};
            return { make(pt::Severity::Medium, "BUILTIN-SNMP",
                          "Доступен SNMP (UDP 161)", hostOf(scan),
                          "Порт 161/udp открыт",
                          "Отключите SNMP или ограничьте доступ по IP и включите SNMPv3") };
        });

    // 6. Много открытых портов.
    add(QStringLiteral("BUILTIN-MANY-PORTS"),
        QStringLiteral("Встроенное: большая поверхность атаки"),
        [](const pt::ScanResult& scan) -> std::vector<pt::Finding> {
            size_t count = 0;
            for (const auto& p : scan.ports) if (isOpen(p)) ++count;
            if (count < 20) return {};
            return { make(pt::Severity::Low, "BUILTIN-MANY-PORTS",
                          "Большое число открытых портов", hostOf(scan),
                          "Открытых портов: " + std::to_string(count),
                          "Проверьте каждый сервис и закройте неиспользуемые порты") };
        });

    return out;
}

// На этом группа заканчивается.
} // namespace pt::builtin
