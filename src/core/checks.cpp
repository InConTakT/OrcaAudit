// Подключаем описание проверок.
#include "checks.h"

// Подключаем правила проверок.
#include "checkrules.h"

// Подключаем работу с сокетами.
#include "net.h"

// Подключаем проверку сертификатов.
#include "tls.h"

// Подключаем разные помощники.
#include "utils.h"

// Подключаем строку Qt.
#include <QString>

// Подключаем алгоритмы.
#include <algorithm>

// Подключаем строку standard.
#include <string>

// Подключаем список без повторов.
#include <unordered_set>

// Подключаем список.
#include <vector>

// Объявляем пространство имён проверок.
namespace pt::checks {

// Объявляем внутреннее пространство имён.
namespace {

// Добавляем новую находку в общий список.
void add(std::vector<Finding>& out, Severity sev, const std::string& id, const std::string& title,
// Делаем следующую маленькую часть работы.
         const std::string& host, const std::string& evidence, const std::string& rec) {
    // Готовим одну находку.
    Finding f;
    // Записываем уровень, номер, заголовок и хост.
    f.severity = sev; f.id = id; f.title = title; f.host = host;
    // Записываем доказательство и совет.
    f.evidence = evidence.substr(0, 300); f.recommendation = rec;
    // Добавляем находку в список.
    out.push_back(std::move(f));
// На этом блок заканчивается.
}

// Проверяем, пускает ли FTP анонимных пользователей.
bool ftpAnonymous(const std::string& host, uint16_t port, std::string& evidence) {
    // Готовим сокет.
    socket_t s{};
// Для Windows нужно особое значение сокета.
// Проверяем, какие настройки включены.
#ifdef _WIN32
    // Помечаем сокет как пустой.
    s = INVALID_SOCKET;
// Проверяем, какие настройки включены.
#endif
    // Подключаемся, если не вышло — возвращаем нет.
    if (!net::connectSocket(host, port, 1200, s)) return false;
    // Ограничиваем время ожидания ответа.
    net::setRecvTimeout(s, 1000);
    // Готовим место для ответа.
    std::vector<char> buf(2048);
    // Храним приветствие сервера.
    std::string welcome;
    // Читаем первое приветствие.
    int n = recv(s, buf.data(), static_cast<int>(buf.size()) - 1, 0);
    // Сохраняем приветствие, если что-то пришло.
    if (n > 0) welcome.assign(buf.data(), static_cast<size_t>(n));
    // Отправляем имя анонимного пользователя.
    send(s, "USER anonymous\r\n", 16, 0);
    // Читаем ответ сервера.
    n = recv(s, buf.data(), static_cast<int>(buf.size()) - 1, 0);
    // Добавляем ответ к приветствию.
    if (n > 0) welcome += std::string(buf.data(), static_cast<size_t>(n));
    // Отправляем пароль.
    send(s, "PASS anonymous@example.com\r\n", 28, 0);
    // Читаем ответ на пароль.
    n = recv(s, buf.data(), static_cast<int>(buf.size()) - 1, 0);
    // Добавляем ответ к приветствию.
    if (n > 0) welcome += std::string(buf.data(), static_cast<size_t>(n));
    // Закрываем соединение.
    net::closeSocket(s);
    // Записываем доказательство.
    evidence = welcome.substr(0, 300);
// Возвращаем результат тому, кто вызвал функцию.
    return contains(welcome, "230");
// На этом блок заканчивается.
}

// Проверяем, можно ли войти в Redis без пароля.
bool redisNoAuth(const std::string& host, uint16_t port, std::string& evidence) {
    // Готовим сокет.
    socket_t s{};
// Для Windows нужно особое значение сокета.
// Проверяем, какие настройки включены.
#ifdef _WIN32
    // Помечаем сокет как пустой.
    s = INVALID_SOCKET;
// Проверяем, какие настройки включены.
#endif
    // Подключаемся, если не вышло — возвращаем нет.
    if (!net::connectSocket(host, port, 1200, s)) return false;
    // Ограничиваем время ожидания ответа.
    net::setRecvTimeout(s, 1000);
    // Просим сервер рассказать о себе.
    send(s, "INFO server\r\n", 13, 0);
    // Готовим место для ответа.
    std::vector<char> buf(4096);
    // Читаем ответ.
    int n = recv(s, buf.data(), static_cast<int>(buf.size()) - 1, 0);
    // Закрываем соединение.
    net::closeSocket(s);
    // Если ответа нет, возвращаем нет.
    if (n <= 0) return false;
    // Ставим знак конца строки.
    buf[static_cast<size_t>(n)] = '\0';
    // Записываем доказательство.
    evidence = std::string(buf.data(), static_cast<size_t>(n)).substr(0, 300);
// Возвращаем результат тому, кто вызвал функцию.
    return contains(evidence, "redis_version");
// На этом блок заканчивается.
}

// Проверяем, отдаёт ли Memcached статистику без пароля.
bool memcachedStats(const std::string& host, uint16_t port, std::string& evidence) {
    // Готовим сокет.
    socket_t s{};
// Для Windows нужно особое значение сокета.
// Проверяем, какие настройки включены.
#ifdef _WIN32
    // Помечаем сокет как пустой.
    s = INVALID_SOCKET;
// Проверяем, какие настройки включены.
#endif
    // Подключаемся, если не вышло — возвращаем нет.
    if (!net::connectSocket(host, port, 1200, s)) return false;
    // Ограничиваем время ожидания ответа.
    net::setRecvTimeout(s, 1000);
    // Просим статистику.
    send(s, "stats\r\n", 7, 0);
    // Готовим место для ответа.
    std::vector<char> buf(4096);
    // Читаем ответ.
    int n = recv(s, buf.data(), static_cast<int>(buf.size()) - 1, 0);
    // Закрываем соединение.
    net::closeSocket(s);
    // Если ответа нет, возвращаем нет.
    if (n <= 0) return false;
    // Ставим знак конца строки.
    buf[static_cast<size_t>(n)] = '\0';
    // Записываем доказательство.
    evidence = std::string(buf.data(), static_cast<size_t>(n)).substr(0, 300);
// Возвращаем результат тому, кто вызвал функцию.
    return contains(evidence, "STAT pid");
// На этом блок заканчивается.
}

// --- Пассивные (read-only) HTTP-проверки ---------------------------------

// Ищем значение нужного заголовка в ответе.
std::string lowerHeaderValue(const std::string& response, const char* name) {
    // Ищем конец заголовков.
    const size_t end = response.find("\r\n\r\n");
    // Если заголовков нет, возвращаем пусто.
    if (end == std::string::npos) return {};
    // Переводим заголовки в нижний регистр.
    const std::string head = toLower(response.substr(0, end));
    // Готовим имя заголовка с двоеточием.
    const std::string key = std::string(toLower(name)) + ":";
    // Проходим по строкам заголовков.
    for (const auto& line : split(head, '\n')) {
        // Пропускаем строки с другим именем.
        if (line.rfind(key, 0) != 0) continue;
        // Пропускаем пробелы после имени.
        size_t start = key.size();
        // Движемся дальше, пока идут пробелы.
        while (start < line.size() && (line[start] == ' ' || line[start] == '\t')) ++start;
        // Забираем само значение.
        std::string value = line.substr(start);
        // Проверяем, есть ли лишние символы в конце.
        while (!value.empty() && (value.back() == '\r' || value.back() == ' ' || value.back() == '\t'))
            // Убираем последний символ.
            value.pop_back();
// Возвращаем результат тому, кто вызвал функцию.
        return value;
// На этом блок заканчивается.
    }
    // Ничего не нашли, возвращаем пусто.
    return {};
// На этом блок заканчивается.
}

// Проверяем, есть ли такой заголовок в ответе.
bool hasHeader(const std::string& response, const char* name) {
// Возвращаем результат тому, кто вызвал функцию.
    return !lowerHeaderValue(response, name).empty();
// На этом блок заканчивается.
}

// Отправляем простой запрос и читаем ответ.
std::string httpProbe(const std::string& host, uint16_t port, const CancelFn& cancelled) {
    // Готовим сокет.
    socket_t s{};
// Для Windows нужно особое значение сокета.
// Проверяем, какие настройки включены.
#ifdef _WIN32
    // Помечаем сокет как пустой.
    s = INVALID_SOCKET;
// Проверяем, какие настройки включены.
#endif
    // Подключаемся, если не вышло — возвращаем пусто.
    if (!net::connectSocket(host, port, 1200, s)) return {};
    // Ограничиваем время ожидания ответа.
    net::setRecvTimeout(s, 1000);
    // Готовим текст запроса.
    const std::string request = "GET / HTTP/1.0\r\nHost: " + host +
    // Продолжаем запрос.
                                "\r\nUser-Agent: OrcaAudit\r\nConnection: close\r\n\r\n";
    // Отправляем запрос.
    send(s, request.c_str(), static_cast<int>(request.size()), 0);
    // Храним ответ.
    std::string out;
    // Готовим место для порции данных.
    char buf[2048];
    // Читаем ответ по частям.
    for (int i = 0; i < 8; ++i) {
        // Проверяем, не попросили ли остановиться.
        if (cancelled && cancelled()) break;
        // Читаем очередную порцию.
        const int n = recv(s, buf, sizeof(buf) - 1, 0);
        // Если данных нет, выходим.
        if (n <= 0) break;
        // Добавляем прочитанное к ответу.
        out.append(buf, static_cast<size_t>(n));
        // Данных достаточно, выходим.
        if (out.size() >= 16384) break;
// На этом блок заканчивается.
    }
    // Закрываем соединение.
    net::closeSocket(s);
// Возвращаем результат тому, кто вызвал функцию.
    return out;
// На этом блок заканчивается.
}

// Проверяем флаги у куки в ответе.
void cookieChecks(const std::string& response, const std::string& host, std::vector<Finding>& out) {
    // Ищем конец заголовков.
    const size_t end = response.find("\r\n\r\n");
    // Если заголовков нет, уходим.
    if (end == std::string::npos) return;
    // Переводим заголовки в нижний регистр.
    const std::string head = toLower(response.substr(0, end));
    // Помечаем, каких флагов не хватает.
    bool noHttpOnly = false, noSecure = false, noSameSite = false;
    // Проходим по строкам заголовков.
    for (const auto& line : split(head, '\n')) {
        // Нас интересуют только куки.
        if (line.rfind("set-cookie:", 0) != 0) continue;
        // Проверяем флаг HttpOnly.
        if (line.find("httponly") == std::string::npos) noHttpOnly = true;
        // Проверяем флаг Secure.
        if (line.find("secure") == std::string::npos) noSecure = true;
        // Проверяем флаг SameSite.
        if (line.find("samesite") == std::string::npos) noSameSite = true;
// На этом блок заканчивается.
    }
    // Если нет HttpOnly, записываем проблему.
    if (noHttpOnly)
// Записываем проблему с HttpOnly.
        add(out, Severity::Medium, "WEB-COOKIE-HTTPONLY", "Cookie без флага HttpOnly", host,
// Делаем следующую маленькую часть работы.
            "Set-Cookie без HttpOnly", "Добавить HttpOnly ко всем сессионным cookie");
    // Если нет Secure, записываем проблему.
    if (noSecure)
// Записываем проблему с Secure.
        add(out, Severity::Low, "WEB-COOKIE-SECURE", "Cookie без флага Secure", host,
// Делаем следующую маленькую часть работы.
            "Set-Cookie без Secure", "Перевести сайт на HTTPS и добавить флаг Secure");
    // Если нет SameSite, записываем проблему.
    if (noSameSite)
// Записываем проблему с SameSite.
        add(out, Severity::Low, "WEB-COOKIE-SAMESITE", "Cookie без атрибута SameSite", host,
// Делаем следующую маленькую часть работы.
            "Set-Cookie без SameSite", "Указать SameSite=Lax или SameSite=Strict");
// На этом блок заканчивается.
}

// Проверяем заголовки ответа, ничего не меняя на сервере.
void passiveHttpChecks(const std::string& host, uint16_t port, std::vector<Finding>& out,
// Делаем следующую маленькую часть работы.
                       const CancelFn& cancelled) {
    // Получаем ответ сервера.
    const std::string response = httpProbe(host, port, cancelled);
    // Если ответа нет, уходим.
    if (response.empty()) return;
    // Переводим ответ в нижний регистр.
    const std::string low = toLower(response);
    // Проверяем, что это ответ HTTP.
    if (low.rfind("http/1.", 0) != 0) return; // это не HTTP-ответ

    // Проверяем заголовок HSTS.
    if (!hasHeader(response, "Strict-Transport-Security"))
// Записываем проблему с HSTS.
        add(out, Severity::Low, "WEB-HSTS", "Нет заголовка Strict-Transport-Security", host,
// Делаем следующую маленькую часть работы.
            "HSTS не объявлен", "Включить HSTS: Strict-Transport-Security: max-age=31536000");
    // Проверяем заголовок CSP.
    if (!hasHeader(response, "Content-Security-Policy"))
// Записываем проблему с CSP.
        add(out, Severity::Low, "WEB-CSP", "Нет заголовка Content-Security-Policy", host,
// Делаем следующую маленькую часть работы.
            "CSP не объявлен", "Внедрить CSP и ограничить source-списки");
    // Проверяем запрет на определение типа файла.
    if (!hasHeader(response, "X-Content-Type-Options"))
// Записываем проблему с nosniff.
        add(out, Severity::Low, "WEB-NOSNIFF", "Нет X-Content-Type-Options: nosniff", host,
// Делаем следующую маленькую часть работы.
            "nosniff не объявлен", "Добавить X-Content-Type-Options: nosniff");
    // Проверяем защиту от вставки в рамку.
    if (!hasHeader(response, "X-Frame-Options") && low.find("frame-ancestors") == std::string::npos)
// Записываем проблему с рамками.
        add(out, Severity::Low, "WEB-CLICKJACK", "Нет защиты от clickjacking", host,
// Делаем следующую маленькую часть работы.
            "X-Frame-Options / frame-ancestors отсутствуют",
// Завершаем описание проблемы.
            "Добавить X-Frame-Options: DENY или CSP frame-ancestors");

    // Проверяем, не открыт ли доступ с любого сайта.
    if (lowerHeaderValue(response, "Access-Control-Allow-Origin") == "*")
// Записываем проблему с CORS.
        add(out, Severity::Medium, "WEB-CORS", "CORS разрешает любой источник", host,
// Делаем следующую маленькую часть работы.
            "Access-Control-Allow-Origin: *", "Ограничить список доверенных источников");

    // Проверяем флаги у куки.
    cookieChecks(response, host, out);

    // Ищем признаки списка файлов каталога.
    if (low.find("index of /") != std::string::npos ||
// Ищем другой признак списка файлов.
        low.find("directory listing") != std::string::npos ||
// Ищем ещё один признак списка файлов.
        low.find("<title>index of") != std::string::npos)
// Записываем проблему со списком каталога.
        add(out, Severity::Medium, "WEB-DIRLIST", "Включён листинг каталога", host,
// Делаем следующую маленькую часть работы.
            "В теле ответа обнаружен признак листинга каталога",
// Завершаем описание проблемы.
            "Отключить автоматическую генерацию списков каталогов на веб-сервере");

    // Проверяем, не ушёл ли ответ на другую страницу.
    if (low.substr(0, 12).find(" 30") != std::string::npos) {
        // Читаем адрес из заголовка Location.
        const std::string loc = lowerHeaderValue(response, "Location");
        // Проверяем, что адрес внешний.
        if ((loc.rfind("http://", 0) == 0 || loc.rfind("https://", 0) == 0) &&
// Проверяем, что в адресе нет нашего хоста.
            loc.find(toLower(host)) == std::string::npos)
// Записываем проблему с переходом.
            add(out, Severity::Medium, "WEB-REDIRECT", "Переход на внешний URL (индикатор open redirect)", host,
// Делаем следующую маленькую часть работы.
                "Location: " + loc.substr(0, 200),
// Завершаем описание проблемы.
                "Проверить, не принимает ли приложение внешний URL из параметров");
// На этом блок заканчивается.
    }
// На этом блок заканчивается.
}

// На этом группа заканчивается.
} // namespace

// Запускаем все проверки и собираем находки.
std::vector<Finding> run(const ScanResult& result, bool safeMode, CancelFn cancelled) {
    // Готовим список находок.
    std::vector<Finding> out;
    // Если проверки отмены нет, ставим простую.
    if (!cancelled) cancelled = [] { return false; };
    // Собираем открытые порты.
    std::vector<const PortResult*> open;
    // Добавляем в список только открытые порты.
    for (const auto& p : result.ports) if (p.state == PortState::Open) open.push_back(&p);

    // Проходим по каждому открытому порту.
    for (const PortResult* p : open) {
        // Проверяем, не попросили ли остановиться.
        if (cancelled()) break;
        // Берём имя хоста.
        std::string host = p->host;
        // Переводим баннер в нижний регистр.
        std::string banner = toLower(p->banner);

        // Разбираем FTP.
        if (p->port == 21) {
            // Готовим место для доказательства.
            std::string ev;
            // Проверяем анонимный вход.
            if (!safeMode && ftpAnonymous(host, p->port, ev))
// Записываем проблему с анонимным FTP.
                add(out, Severity::High, "FTP-ANON", "Разрешён анонимный FTP-доступ", host, ev,
// Делаем следующую маленькую часть работы.
                    "Отключить анонимный доступ или ограничить права чтения");
            // Проверяем старую версию vsftpd.
            if (banner.find("vsftpd 2.3.4") != std::string::npos)
// Записываем проблему со старым FTP-сервером.
                add(out, Severity::Critical, "VSFTPD-234", "Обнаружен vsftpd 2.3.4 (известный бэкдор)", host,
// Делаем следующую маленькую часть работы.
                    p->banner, "Немедленно обновить FTP-сервер");
// На этом блок заканчивается.
        }
        // Разбираем SSH.
        if (p->port == 22) {
            // Проверяем старые версии OpenSSH.
            if (banner.find("openssh_4.") != std::string::npos || banner.find("openssh_3.") != std::string::npos)
// Записываем проблему со старым SSH.
                add(out, Severity::High, "SSH-OLD", "Устаревшая версия OpenSSH", host, p->banner,
// Делаем следующую маленькую часть работы.
                    "Обновить OpenSSH до актуальной версии");
// На этом блок заканчивается.
        }
        // Разбираем веб-сервер с баннером.
        if ((p->port == 80 || p->port == 8080 || p->port == 8443) && !p->banner.empty()) {
            // Проверяем очень старые версии Apache и IIS.
            if (banner.find("apache/1.") != std::string::npos || banner.find("iis/6.0") != std::string::npos)
                // Записываем проблему с устаревшим веб-сервером.
                add(out, Severity::High, "WEB-OLD", "Устаревший веб-сервер", host, p->banner,
// Делаем следующую маленькую часть работы.
                    "Обновить веб-сервер и отключить ненужные модули");
            // Проверяем заголовок X-Powered-By, раскрывающий технологии сайта.
            if (banner.find("x-powered-by") != std::string::npos)
                // Записываем проблему с раскрытием технологий.
                add(out, Severity::Low, "INFO-LEAK", "Раскрывается технология через X-Powered-By", host,
// Делаем следующую маленькую часть работы.
                    p->banner, "Скрыть заголовок X-Powered-By");
            // Проверяем заголовок Server, раскрывающий версию сервера.
            if (banner.find("server:") != std::string::npos)
                // Записываем проблему с раскрытием версии веб-сервера.
                add(out, Severity::Low, "INFO-LEAK-SRV", "Раскрывается версия веб-сервера", host,
// Делаем следующую маленькую часть работы.
                    p->banner, "Убрать или заменить заголовок Server");
// На этом блок заканчивается.
        }
        // Проверяем порт telnet.
        if (p->port == 23)
            // Записываем проблему с открытым telnet.
            add(out, Severity::High, "TELNET", "Открыт telnet (передача данных в открытом виде)", host,
// Делаем следующую маленькую часть работы.
                p->banner, "Отключить telnet, использовать SSH");
        // Проверяем порт SMB.
        if (p->port == 445)
            // Записываем подсказку про открытый SMB.
            add(out, Severity::Medium, "SMB-OPEN", "Доступен SMB (445/tcp)", host, p->banner,
// Делаем следующую маленькую часть работы.
                "Проверить подпись SMB, отключить SMBv1, ограничить доступ по ACL");
        // Проверяем порт Redis.
        if (p->port == 6379) {
            // Готовим место для доказательства.
            std::string ev;
            // Проверяем вход без пароля.
            if (!safeMode && redisNoAuth(host, p->port, ev))
                // Записываем проблему с Redis без аутентификации.
                add(out, Severity::High, "REDIS-NOAUTH", "Redis доступен без аутентификации", host, ev,
// Делаем следующую маленькую часть работы.
                    "Включить requirepass и привязать Redis к 127.0.0.1");
// На этом блок заканчивается.
        }
        // Проверяем порт memcached.
        if (p->port == 11211) {
            // Готовим место для доказательства.
            std::string ev;
            // Проверяем, отдаёт ли memcached статистику без запроса.
            if (!safeMode && memcachedStats(host, p->port, ev))
                // Записываем проблему с открытым memcached.
                add(out, Severity::High, "MEMCACHED-OPEN", "Memcached отдаёт статистику без аутентификации", host, ev,
// Делаем следующую маленькую часть работы.
                    "Ограничить доступ к memcached фаерволом");
// На этом блок заканчивается.
        }
        // Проверяем, раскрыл ли MySQL свою версию в баннере.
        if (p->port == 3306 && banner.find("mysql") != std::string::npos)
            // Записываем проблему с раскрытой версией MySQL.
            add(out, Severity::Low, "MYSQL-BANNER", "Раскрыта версия MySQL", host, p->banner,
// Делаем следующую маленькую часть работы.
                "Скрыть версию в конфигурации сервера");
// На этом блок заканчивается.
    }

    // Read-only проверки HTTP-заголовков: только GET /, без модификации целевых данных.
    // Ограничиваем число зондирований, чтобы не растягивать сканирование.
    if (!safeMode) {
        // Считаем число зондирований.
        int probes = 0;
        // Проходим по открытым портам.
        for (const PortResult* p : open) {
            // Останавливаемся, когда достигли лимита зондирований.
            if (probes >= limits::kMaxHttpProbesPerScan) break;
            // Пропускаем порты, которые не относятся к веб-серверам.
            if (p->port != 80 && p->port != 8000 && p->port != 8080 && p->port != 8888) continue;
            // Увеличиваем счётчик зондирований.
            ++probes;
            // Запускаем пассивные проверки заголовков.
            passiveHttpChecks(p->host, p->port, out, cancelled);
// На этом блок заканчивается.
        }
// На этом блок заканчивается.
    }

    // Правила живут в данных (JSON), а не в C++: движок один, набор правил меняемый.
    if (!cancelled()) {
        // Запускаем встроенные правила и получаем их находки.
        auto fromRules = checkrules::evaluate(result, checkrules::builtin(), safeMode, cancelled);
        // Добавляем находки правил к общему списку.
        out.insert(out.end(), fromRules.begin(), fromRules.end());
// На этом блок заканчивается.
    }

    // Анализ сертификата — только TLS-handshake, без MITM и без запросов к приложению.
    // Не более двух хостов за запуск, чтобы не растягивать сканирование.
    if (!safeMode && !cancelled()) {
        // Считаем число проверенных хостов.
        int tlsProbes = 0;
        // Запоминаем хосты, которые уже проверили.
        std::unordered_set<std::string> probed;
        // Проходим по открытым портам.
        for (const PortResult* p : open) {
            // Останавливаемся после двух хостов.
            if (tlsProbes >= 2) break;
            // Берём только порты с шифрованием.
            if (p->port != 443 && p->port != 8443) continue;
            // Пропускаем хост, который уже проверяли.
            if (!probed.insert(p->host).second) continue;
            // Увеличиваем счётчик проверенных хостов.
            ++tlsProbes;
            // Получаем сведения о сертификате.
            const auto info = tls::inspect(QString::fromStdString(p->host), p->port, 2500, cancelled);
            // Готовим текстовое описание сертификата для доказательства.
            const std::string text = tls::toText(info).toStdString();
            // Превращаем каждую проблему сертификата в отдельную находку.
            for (int i = 0; i < info.issues.size(); ++i) {
                // Останавливаемся, если проверку отменили.
                if (cancelled()) break;
                // Читаем текст очередной проблемы.
                const std::string issue = info.issues[i].toStdString();
                // Записываем находку с описанием проблемы.
                add(out, Severity::Medium, "TLS-" + std::to_string(i + 1),
// Делаем следующую маленькую часть работы.
                    issue.c_str(), p->host, text,
// Делаем следующую маленькую часть работы.
                    "Проверить конфигурацию TLS и сертификат");
// На этом блок заканчивается.
            }
// На этом блок заканчивается.
        }
// На этом блок заканчивается.
    }

    // Сортируем находки от самой опасной к наименее опасной.
    std::sort(out.begin(), out.end(), [](const Finding& a, const Finding& b) {
        // Сравниваем уровни опасности: более высокий идёт раньше.
        return static_cast<int>(a.severity) > static_cast<int>(b.severity);
// На этом запись заканчивается.
    });
// Возвращаем результат тому, кто вызвал функцию.
    return out;
// На этом блок заканчивается.
}

// На этом группа заканчивается.
} // namespace pt::checks