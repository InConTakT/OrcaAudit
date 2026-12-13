// Подключаем описания функций из нашего заголовка.
#include "scanner.h"
// Подключаем дополнительные проверки.
#include "checks.h"
// Подключаем сетевые помощники проекта.
#include "net.h"
// Подключаем помощники для строк и времени.
#include "utils.h"

// Проверяем, что мы собираем программу для Windows.
// Проверяем, какие настройки включены.
#ifdef _WIN32
// Проверяем, что короткий режим WinAPI ещё не включён.
// Проверяем, какие настройки включены.
#ifndef WIN32_LEAN_AND_MEAN
// Включаем короткий режим WinAPI.
#define WIN32_LEAN_AND_MEAN
// Проверяем, какие настройки включены.
#endif
// Подключаем сетевые функции Windows.
#include <winsock2.h>
// Подключаем функции для IP-адресов.
#include <ws2tcpip.h>
// Подключаем расширения Windows-сокетов.
#include <mstcpip.h>
// Подключаем общие функции Windows.
#include <windows.h>
// Проверяем, какие настройки включены.
#endif

// Подключаем алгоритмы.
#include <algorithm>
// Подключаем атомарные счётчики для потоков.
#include <atomic>
// Подключаем проверку букв и пробелов.
#include <cctype>
// Подключаем работу со временем.
#include <chrono>
// Подключаем копирование участков памяти.
#include <cstring>
// Подключаем перевод строк в числа.
#include <cstdlib>
// Подключаем работу с датой.
#include <ctime>
// Подключаем блокировки для потоков.
#include <mutex>
// Подключаем потоки.
#include <thread>
// Подключаем словарь без порядка.
#include <unordered_map>
// Подключаем множество без порядка.
#include <unordered_set>
// Подключаем тип списка.
#include <vector>

// Открываем пространство имён сканера pt::scan.
namespace pt::scan {
// Открываем безымянное пространство имён — его содержимое видно только этому файлу.
namespace {

// Описываем RawIp: что в нём лежит и что он делает.
struct RawIp {
    // Версия и длина заголовка, тип службы и общая длина пакета.
    uint8_t verIhl = 0x45; uint8_t tos = 0; uint16_t totalLength = 0;
    // Номер пакета, флаги фрагментации, время жизни и номер протокола.
    uint16_t id = 0; uint16_t frag = 0; uint8_t ttl = 64; uint8_t proto = 6;
    // Контрольная сумма, адрес отправителя и адрес получателя.
    uint16_t checksum = 0; uint32_t src = 0; uint32_t dst = 0;
// На этом описание заканчивается.
};

// Описываем RawTcp: что в нём лежит и что он делает.
struct RawTcp {
    // Порты отправителя и получателя и номера последовательности.
    uint16_t srcPort = 0; uint16_t dstPort = 0; uint32_t seq = 0; uint32_t ack = 0;
    // Длина заголовка, флаги и размер окна.
    uint8_t offRes = 0x50; uint8_t flags = 0; uint16_t window = 0;
    // Контрольная сумма и номер срочных данных.
    uint16_t checksum = 0; uint16_t urgent = 0;
// На этом описание заканчивается.
};

// Собираем готовый IP-пакет с TCP-заголовком для отправки.
std::vector<uint8_t> buildPacket(uint32_t src, uint32_t dst, uint16_t sport,
// Делаем следующую маленькую часть работы.
                                 uint16_t dport, uint8_t flags, uint16_t id) {
    // Готовим TCP-часть пакета.
    RawTcp tcp;
    // Записываем порт отправителя в сетевом порядке байтов.
    tcp.srcPort = htons(sport);
    // Записываем порт получателя в сетевом порядке байтов.
    tcp.dstPort = htons(dport);
    // Записываем номер последовательности.
    tcp.seq = htonl(1000);
    // Записываем размер окна приёма.
    tcp.window = htons(8192);
    // Записываем нужные флаги пакета.
    tcp.flags = flags;
    // Считаем контрольную сумму TCP-части.
    tcp.checksum = htons(pt::tcpChecksum(src, dst, reinterpret_cast<const uint8_t*>(&tcp), sizeof(tcp)));

    // Готовим IP-часть пакета.
    RawIp ip;
    // Записываем общую длину пакета.
    ip.totalLength = htons(sizeof(RawIp) + sizeof(RawTcp));
    // Записываем номер пакета.
    ip.id = htons(id);
    // Записываем адрес отправителя.
    ip.src = src;
    // Записываем адрес получателя.
    ip.dst = dst;
    // Считаем контрольную сумму IP-части.
    ip.checksum = htons(pt::ipChecksum(reinterpret_cast<const uint8_t*>(&ip), sizeof(ip)));

    // Готовим место под весь пакет.
    std::vector<uint8_t> out(sizeof(RawIp) + sizeof(RawTcp));
    // Копируем IP-часть в начало пакета.
    std::memcpy(out.data(), &ip, sizeof(ip));
    // Копируем TCP-часть следом за ней.
    std::memcpy(out.data() + sizeof(ip), &tcp, sizeof(tcp));
// Возвращаем результат тому, кто вызвал функцию.
    return out;
// На этом блок заканчивается.
}

// Отправляем готовый пакет по адресу получателя.
bool sendRaw(socket_t s, const std::vector<uint8_t>& packet, uint32_t dst) {
    // Готовим структуру адреса.
    sockaddr_in addr{};
    // Указываем, что это адрес IPv4.
    addr.sin_family = AF_INET;
    // Записываем адрес получателя.
    addr.sin_addr.s_addr = dst;
    // Отправляем пакет и проверяем, что ушли все байты.
    return sendto(s, reinterpret_cast<const char*>(packet.data()), static_cast<int>(packet.size()), 0,
// Делаем следующую маленькую часть работы.
                  reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == static_cast<int>(packet.size());
// На этом блок заканчивается.
}

// Убираем из ответа непечатаемые знаки.
std::string printable(const std::string& raw) {
    // Готовим строку для результата.
    std::string out;
    // Проходим по всем знакам ответа.
    for (unsigned char c : raw) {
        // Возврат каретки просто пропускаем.
        if (c == '\r') continue;
        // Перевод строки оставляем, но не даём им идти подряд.
        if (c == '\n') { if (!out.empty() && out.back() != '\n') out += '\n'; continue; }
        // Обычные печатные знаки добавляем как есть.
        if (c >= 32 && c < 127) out += static_cast<char>(c);
        // Табуляцию заменяем пробелом.
        else if (c == '\t') out += ' ';
        // Остальные знаки заменяем точкой.
        else out += '.';
// На этом блок заканчивается.
    }
// Возвращаем результат тому, кто вызвал функцию.
    return out;
// На этом блок заканчивается.
}

// Подключаемся к порту и читаем приветствие службы.
std::string grabBanner(const std::string& host, uint16_t port, int timeoutMs,
// Делаем следующую маленькую часть работы.
                       const CancelFn& cancelled) {
    // Готовим сокет.
    socket_t s{};
// Для Windows нужно особое значение сокета.
// Проверяем, какие настройки включены.
#ifdef _WIN32
    // Помечаем сокет как пустой.
    s = INVALID_SOCKET;
// Проверяем, какие настройки включены.
#endif
    // Подключаемся к серверу; если не вышло, возвращаем пустой ответ.
    if (!net::connectSocket(host, port, timeoutMs, s)) return {};

    // Здесь будет запрос-приветствие для службы.
    std::string probe;
    // 443 исключён: это TLS, обычный HTTP-запрос не даёт осмысленного баннера.
    // Для веб-портов шлём обычный HTTP-запрос.
    if (port == 80 || port == 8080 || port == 8000 || port == 8888)
// Делаем следующую маленькую часть работы.
        probe = "GET / HTTP/1.0\r\nHost: " + host + "\r\nUser-Agent: OrcaAudit\r\n\r\n";
    // Для почтовых серверов представляемся командой EHLO.
    else if (port == 25 || port == 587)
// Делаем следующую маленькую часть работы.
        probe = "EHLO example.com\r\n";
    // Для почтового ящика просим состояние папки.
    else if (port == 110)
// Делаем следующую маленькую часть работы.
        probe = "STAT\r\n";

    // Если запрос приготовлен, действуем.
    if (!probe.empty()) {
        // Отправляем запрос службе.
        send(s, probe.c_str(), static_cast<int>(probe.size()), 0);
// Делаем следующую маленькую часть работы.
    } else {
        // FTP/SSH/БД сами присылают приветствие — ждём первого пакета.
    }
    // Готовим место под ответ.
    std::vector<char> buf(4096);
    // Если нас попросили остановиться, закрываем сокет и выходим.
    if (cancelled && cancelled()) { net::closeSocket(s); return {}; }
    // Читаем ответ службы.
    int n = recv(s, buf.data(), static_cast<int>(buf.size()) - 1, 0);
    // Закрываем соединение.
    net::closeSocket(s);
    // Если ответа нет, возвращаем пустую строку.
    if (n <= 0) return {};
    // Ставим нулевой знак в конец ответа.
    buf[static_cast<size_t>(n)] = '\0';
    // Убираем непечатаемые знаки из ответа.
    std::string text = printable(std::string(buf.data(), static_cast<size_t>(n)));
    // Обрезаем слишком длинный ответ.
    if (text.size() > 400) text.resize(400);
// Возвращаем результат тому, кто вызвал функцию.
    return text;
// На этом блок заканчивается.
}

// Называем службу по номеру порта.
const char* knownService(uint16_t port) {
// Функция switch: выполняет свою часть работы.
    switch (port) {
// Один из возможных вариантов.
    case 21: return "ftp"; case 22: return "ssh"; case 23: return "telnet";
// Один из возможных вариантов.
    case 25: return "smtp"; case 53: return "dns"; case 80: return "http";
// Один из возможных вариантов.
    case 110: return "pop3"; case 111: return "rpcbind"; case 123: return "ntp";
// Один из возможных вариантов.
    case 135: return "msrpc"; case 139: return "netbios"; case 143: return "imap";
// Один из возможных вариантов.
    case 161: return "snmp"; case 389: return "ldap"; case 443: return "https";
// Один из возможных вариантов.
    case 445: return "smb"; case 465: return "smtps"; case 587: return "smtp";
// Один из возможных вариантов.
    case 631: return "ipp"; case 993: return "imaps"; case 995: return "pop3s";
// Один из возможных вариантов.
    case 1080: return "socks"; case 1433: return "mssql"; case 1521: return "oracle";
// Один из возможных вариантов.
    case 2049: return "nfs"; case 3306: return "mysql"; case 3389: return "rdp";
// Один из возможных вариантов.
    case 5432: return "postgresql"; case 5900: return "vnc"; case 6379: return "redis";
// Один из возможных вариантов.
    case 8080: return "http-proxy"; case 8443: return "https-alt"; case 9200: return "elasticsearch";
// Один из возможных вариантов.
    case 11211: return "memcached"; case 27017: return "mongodb";
    // Неизвестный порт так и называем.
    default: return "unknown";
// На этом блок заканчивается.
    }
// На этом блок заканчивается.
}

// Угадываем службу по баннеру и порту.
std::string detectService(const PortResult& p) {
    // Приводим баннер к нижнему регистру.
    std::string b = toLower(p.banner);
    // Если в баннере видно веб-сервер, это HTTP.
    if (b.find("apache") != std::string::npos || b.find("nginx") != std::string::npos ||
// Делаем следующую маленькую часть работы.
        b.find("http/1.") != std::string::npos || b.find("microsoft-iis") != std::string::npos)
// Возвращаем результат тому, кто вызвал функцию.
        return "http";
    // OpenSSH выдаёт себя строкой в баннере.
    if (b.find("openssh") != std::string::npos) return "ssh";
    // FTP-серверы узнаём по их строкам.
    if (b.find("vsftpd") != std::string::npos || b.find("ftp") != std::string::npos) return "ftp";
    // Почтовые серверы узнаём по их строкам.
    if (b.find("postfix") != std::string::npos || b.find("smtp") != std::string::npos) return "smtp";
    // MySQL узнаём по строке в баннере.
    if (b.find("mysql") != std::string::npos) return "mysql";
    // Redis узнаём по строке в баннере.
    if (b.find("redis") != std::string::npos) return "redis";
    // Начало «SSH-» тоже означает SSH.
    if (b.find("ssh-") != std::string::npos) return "ssh";
    // Иначе зовём службу по номеру порта.
    return knownService(p.port);
// На этом блок заканчивается.
}

// Вытаскиваем номер версии из баннера.
std::string detectVersion(const std::string& banner) {
    // Готовим список строк, по которым ищем версию.
    static const char* keys[] = {"Apache/", "nginx/", "OpenSSH_", "vsftpd ", "Postfix ",
// Делаем следующую маленькую часть работы.
                                 "MySQL", "Redis v", "Microsoft-IIS/", "PHP/", "OpenSSL/"};
    // Пробуем каждую строку по очереди.
    for (const char* k : keys) {
        // Ищем строку в баннере.
        size_t pos = banner.find(k);
        // Если строки нет, пробуем следующую.
        if (pos == std::string::npos) continue;
        // Запоминаем место сразу после строки.
        size_t start = pos + std::strlen(k);
        // Начинаем собирать версию с этого места.
        size_t end = start;
        // Забираем буквы, цифры, точки, дефисы и подчёркивания.
        while (end < banner.size() && (std::isalnum(static_cast<unsigned char>(banner[end])) ||
// Делаем следующую маленькую часть работы.
               banner[end] == '.' || banner[end] == '-' || banner[end] == '_')) ++end;
        // Если что-то набралось, возвращаем версию.
        if (end > start) return banner.substr(start, end - start);
// На этом блок заканчивается.
    }
    // Версию не нашли — возвращаем пустую строку.
    return {};
// На этом блок заканчивается.
}

// Угадываем систему по времени жизни пакета и открытым портам.
std::string guessOs(int ttl, const std::vector<PortResult>& ports) {
    // Без TTL систему не определить.
    if (ttl <= 0) return "не определена";
    // Небольшой TTL обычно у Linux и Unix.
    if (ttl <= 64) return "Linux/Unix (TTL " + std::to_string(ttl) + ")";
    // Средний TTL похож на Windows.
    if (ttl <= 128) {
        // Проверяем, открыты ли порты Windows.
        bool windows = false;
        // Ищем порты SMB и RPC.
        for (const auto& p : ports) if (p.port == 135 || p.port == 139 || p.port == 445) windows = true;
        // Если порты нашлись, это точно Windows.
        if (windows) return "Windows (TTL " + std::to_string(ttl) + ", SMB/RPC)";
        // Иначе может быть Windows или FreeBSD.
        return "Windows/ FreeBSD (TTL " + std::to_string(ttl) + ")";
// На этом блок заканчивается.
    }
    // Большой TTL обычно у сетевого оборудования.
    return "сетевое устройство (TTL " + std::to_string(ttl) + ")";
// На этом блок заканчивается.
}

// Проверяем TCP-порты одного хоста в несколько потоков.
void tcpScanHost(const std::string& host, const std::vector<uint16_t>& ports,
// Делаем следующую маленькую часть работы.
                 const ScanOptions& opt, std::vector<PortResult>& out,
// Делаем следующую маленькую часть работы.
                 const ProgressFn& reportProgress, CancelFn cancelled,
// Делаем следующую маленькую часть работы.
                 std::atomic<int>& done, std::mutex& outMutex, int totalSteps) {
    // Счётчик следующего порта для потоков.
    std::atomic<size_t> next{0};
    // Запоминаем, сколько портов надо проверить.
    const size_t total = ports.size();
    // Выбираем число потоков: не больше числа портов.
    int workers = std::max(1, std::min(opt.concurrency, static_cast<int>(total)));
    // Готовим пул потоков.
    std::vector<std::thread> pool;
    // Запускаем нужное число потоков.
    for (int w = 0; w < workers; ++w) {
        // Готовим функцию проверки портов для потока.
        pool.emplace_back([&]() {
            // Работаем, пока сканирование не отменили.
            while (!cancelled()) {
                // Забираем себе следующий порт по номеру.
                size_t i = next.fetch_add(1);
                // Если порты кончились, выходим.
                if (i >= total) break;
                // Запоминаем проверяемый порт.
                uint16_t port = ports[i];
                // Готовим запись о порте.
                PortResult r;
                // Записываем хост, порт и протокол.
                r.host = host; r.port = port; r.protocol = "tcp";
                // Соединяемся и помечаем порт открытым или закрытым.
                r.state = net::tcpConnect(host, port, opt.timeoutMs) ? PortState::Open : PortState::Closed;
                // Для открытого порта пробуем узнать службу, если это разрешено.
                if (r.state == PortState::Open && opt.serviceScan && !opt.safeMode) {
                    // Забираем баннер службы.
                    r.banner = grabBanner(host, port, opt.timeoutMs, cancelled);
                    // Определяем службу.
                    r.service = detectService(r);
                    // Определяем версию службы.
                    r.version = detectVersion(r.banner);
                // Иначе поступаем проще.
                } else {
                    // Называем службу по номеру порта.
                    r.service = knownService(port);
// На этом блок заканчивается.
                }
                // Записываем результат в общий список под блокировкой.
                {
                    // Занимаем мьютекс до конца блока.
                    std::lock_guard<std::mutex> lock(outMutex);
                    // Добавляем результат порта в список.
                    out.push_back(std::move(r));
// На этом блок заканчивается.
                }
                // Считаем, сколько портов уже проверено.
                const int d = ++done;
                // Единственный источник прогресса — атомарный счётчик, значение
                // монотонно и всегда в процентах.
                reportProgress(std::min(99, d * 100 / std::max(1, totalSteps)));
// На этом блок заканчивается.
            }
// На этом запись заканчивается.
        });
// На этом блок заканчивается.
    }
    // Ждём, пока все потоки закончат работу.
    for (auto& t : pool) t.join();
// На этом блок заканчивается.
}

// Проверяем порты SYN-сканом: сами шлём пакеты и читаем ответы.
void synScanHost(const std::string& host, const std::vector<uint16_t>& ports,
// Делаем следующую маленькую часть работы.
                 const ScanOptions& opt, std::vector<PortResult>& out,
// Делаем следующую маленькую часть работы.
                 LogFn log, CancelFn cancelled) {
    // SYN-скану нужны сырые сокеты: в Windows — права администратора,
    // в Linux — root или выданное право CAP_NET_RAW.
#ifdef _WIN32
    if (!net::isAdmin()) {
        // Сообщаем в журнал, что скан пропущен.
        log("[!] SYN-скан требует прав администратора — пропущен");
        // Выходим из функции.
        return;
    }
#endif
    // Узнаём адрес хоста.
    uint32_t dst = net::resolve(host);
    // Выбираем адрес отправителя.
    uint32_t src = net::sourceIpFor(host);
    // Если адреса определить не удалось, сообщаем и выходим.
    if (!dst || !src) { log("[!] Не удалось определить адреса для SYN-скана"); return; }

    // Открываем сырой сокет для отправки пакетов.
    // В Windows подходит IPPROTO_IP, в Linux для отправки нужен IPPROTO_RAW.
#ifdef _WIN32
    socket_t sender = socket(AF_INET, SOCK_RAW, IPPROTO_IP);
#else
    socket_t sender = socket(AF_INET, SOCK_RAW, IPPROTO_RAW);
#endif
// Для Windows сокет проверяют по особому значению.
// Проверяем, какие настройки включены.
#ifdef _WIN32
    // Если отправитель не открылся, сообщаем и выходим.
    if (sender == INVALID_SOCKET) { log("[!] Не удалось открыть RAW-отправитель"); return; }
    // Готовим флаг для включения сборки заголовков.
    BOOL on = TRUE;
    // Просим систему позволить нам самим собирать IP-заголовок.
    setsockopt(sender, IPPROTO_IP, IP_HDRINCL, reinterpret_cast<const char*>(&on), sizeof(on));
// Для остальных систем делаем по-другому.
// Проверяем, какие настройки включены.
#else
    // Без отправителя скан не пойдёт — сообщаем и выходим.
    if (sender < 0) {
        log("[!] Не удалось открыть RAW-сокет: нужны права root или CAP_NET_RAW");
        return;
    }
    // Готовим тот же флаг для других систем.
    int on = 1;
    // И включаем сборку IP-заголовков.
    setsockopt(sender, IPPROTO_IP, IP_HDRINCL, &on, sizeof(on));
// Проверяем, какие настройки включены.
#endif

    // Открываем сырой сокет для чтения ответов.
    // В Linux читаем именно TCP-сегменты, в Windows — все пакеты через IPPROTO_IP.
#ifdef _WIN32
    socket_t sniffer = socket(AF_INET, SOCK_RAW, IPPROTO_IP);
#else
    socket_t sniffer = socket(AF_INET, SOCK_RAW, IPPROTO_TCP);
#endif
// На Windows приёмник нужно настроить дополнительно.
// Проверяем, какие настройки включены.
#ifdef _WIN32
    // Без приёмника скан невозможен — закрываем отправитель и выходим.
    if (sniffer == INVALID_SOCKET) { net::closeSocket(sender); log("[!] Не удалось открыть RAW-приёмник"); return; }
    // Готовим адрес для привязки приёмника.
    sockaddr_in bindAddr{};
    // Указываем семейство адресов IPv4.
    bindAddr.sin_family = AF_INET;
    // Записываем адрес отправителя.
    bindAddr.sin_addr.s_addr = src;
    // Привязываем приёмник к этому адресу.
    bind(sniffer, reinterpret_cast<sockaddr*>(&bindAddr), sizeof(bindAddr));
    // Готовим флаг включения перехвата всех пакетов.
    DWORD flag = 1;
    // Просим Windows присылать приёмнику все входящие пакеты.
    if (WSAIoctl(sniffer, SIO_RCVALL, &flag, sizeof(flag), nullptr, 0, nullptr, nullptr, nullptr) != 0) {
        // Если режим не включился, сообщаем в журнал.
        log("[!] SIO_RCVALL недоступен — SYN-скан пропущен");
        // Закрываем оба сокета и выходим.
        net::closeSocket(sniffer); net::closeSocket(sender); return;
// На этом блок заканчивается.
    }
// Для остальных систем делаем по-другому.
// Проверяем, какие настройки включены.
#else
    // Если приёмник не открылся, закрываем отправитель и выходим.
    if (sniffer < 0) { net::closeSocket(sender); return; }
// Проверяем, какие настройки включены.
#endif
    // Ставим приёмнику короткий таймаут чтения.
    net::setRecvTimeout(sniffer, 200);

    // Выбираем исходные порты по имени хоста.
    uint16_t basePort = static_cast<uint16_t>(40000 + (std::hash<std::string>{}(host) % 15000));
    // Готовим список исходных портов для каждого скана.
    std::vector<uint16_t> localPorts(ports.size());
    // Для каждого целевого порта шлём свой SYN-пакет.
    for (size_t i = 0; i < ports.size() && !cancelled(); ++i) {
        // Записываем исходный порт для этого скана.
        localPorts[i] = static_cast<uint16_t>(basePort + (i % 15000));
        // Отправляем SYN-пакет на целевой порт.
        sendRaw(sender, buildPacket(src, dst, localPorts[i], ports[i], 0x02,
// Делаем следующую маленькую часть работы.
                                    static_cast<uint16_t>(1000 + i)), dst);
// На этом блок заканчивается.
    }

    // Пока считаем все порты фильтруемыми.
    std::vector<PortState> states(ports.size(), PortState::Filtered);
    // Запоминаем, до какого времени читаем ответы.
    auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(std::max(1500, opt.timeoutMs * 3));
    // Считаем, сколько портов уже ответило.
    size_t answered = 0;
    // Читаем ответы, пока есть время и не все порты ответили.
    while (!cancelled() && answered < ports.size() && std::chrono::steady_clock::now() < deadline) {
        // Готовим место под пришедший пакет.
        std::vector<uint8_t> buf(65535);
        // Читаем очередные данные.
        int n = recv(sniffer, reinterpret_cast<char*>(buf.data()), static_cast<int>(buf.size()), 0);
        // Слишком короткий пакет пропускаем.
        if (n < 40) continue;
        // Узнаём длину IP-заголовка.
        uint8_t ihl = static_cast<uint8_t>((buf[0] & 0x0F) * 4);
        // Не TCP или пакет короче заголовков — пропускаем.
        if (ihl < 20 || n < ihl + 20 || buf[9] != IPPROTO_TCP) continue;
        // Разбираем IP-заголовок.
        RawIp ip{};
        // Копируем заголовок из пакета.
        std::memcpy(&ip, buf.data(), sizeof(ip));
        // Ответ пришёл не для нашей пары адресов — пропускаем.
        if (ip.src != dst || ip.dst != src) continue;
        // Разбираем TCP-заголовок.
        RawTcp tcp{};
        // Копируем его после IP-заголовка.
        std::memcpy(&tcp, buf.data() + ihl, sizeof(tcp));
        // Узнаём наш исходный порт.
        uint16_t dport = ntohs(tcp.dstPort);
        // Узнаём порт цели, который ответил.
        uint16_t sport = ntohs(tcp.srcPort);
        // Ищем, к какому нашему скану это ответ.
        for (size_t i = 0; i < ports.size(); ++i) {
            // Порты не совпали — идём дальше.
            if (localPorts[i] != dport || ports[i] != sport) continue;
            // Пришли SYN и ACK — порт открыт.
            if ((tcp.flags & 0x12) == 0x12) {
                // Помечаем порт открытым.
                states[i] = PortState::Open;
                // Вежливо рвём соединение RST-пакетом.
                sendRaw(sender, buildPacket(src, dst, dport, sport, 0x04,
// Делаем следующую маленькую часть работы.
                                            static_cast<uint16_t>(2000 + i)), dst);
            // Иначе проверяем флаг RST.
            } else if (tcp.flags & 0x04) {
                // Помечаем порт закрытым.
                states[i] = PortState::Closed;
            // Другие флаги нам не интересны — идём дальше.
            } else continue;
            // Считаем порт отвеченным.
            ++answered;
            // Ответ разобран — выходим из перебора.
            break;
// На этом блок заканчивается.
        }
// На этом блок заканчивается.
    }

    // Собираем результат по каждому порту.
    for (size_t i = 0; i < ports.size() && !cancelled(); ++i) {
        // Готовим запись о порте.
        PortResult r;
        // Записываем хост, порт и протокол.
        r.host = host; r.port = ports[i]; r.protocol = "tcp";
        // Записываем состояние порта.
        r.state = states[i];
        // Называем службу по номеру порта.
        r.service = knownService(ports[i]);
        // Для открытого порта собираем подробности, если это разрешено.
        if (r.state == PortState::Open && opt.serviceScan && !opt.safeMode) {
            // Забираем баннер службы.
            r.banner = grabBanner(host, ports[i], opt.timeoutMs, cancelled);
            // Определяем службу.
            r.service = detectService(r);
            // Определяем версию службы.
            r.version = detectVersion(r.banner);
// На этом блок заканчивается.
        }
        // Добавляем результат в общий список.
        out.push_back(std::move(r));
// На этом блок заканчивается.
    }
    // Закрываем приёмник.
    net::closeSocket(sniffer);
    // Закрываем отправитель.
    net::closeSocket(sender);
// На этом блок заканчивается.
}

// Проверяем UDP-порты посылкой коротких датаграмм.
void udpScanHost(const std::string& host, const std::vector<uint16_t>& ports,
// Делаем следующую маленькую часть работы.
                  const ScanOptions& opt, std::vector<PortResult>& out,
// Делаем следующую маленькую часть работы.
                  const ProgressFn& reportProgress, std::atomic<int>& done, int totalSteps,
// Делаем следующую маленькую часть работы.
                  CancelFn cancelled) {
    // Узнаём адрес хоста.
    const uint32_t ip = net::resolve(host);
    // Если адрес не нашёлся, выходим.
    if (!ip) return;

    // Счётчик следующего порта для потоков.
    std::atomic<size_t> next{0};
    // Запоминаем, сколько портов надо проверить.
    const size_t total = ports.size();
    // Выбираем число потоков: не больше числа портов.
    int workers = std::max(1, std::min(opt.concurrency, static_cast<int>(total)));
    // Блокировка для записи в общий список.
    std::mutex outMutex;
    // Готовим пул потоков.
    std::vector<std::thread> pool;
    // Запускаем нужное число потоков.
    for (int w = 0; w < workers; ++w) {
        // Готовим функцию проверки портов для потока.
        pool.emplace_back([&]() {
            // Работаем, пока сканирование не отменили.
            while (!cancelled()) {
                // Забираем себе следующий порт по номеру.
                const size_t i = next.fetch_add(1);
                // Если порты кончились, выходим.
                if (i >= total) break;
                // Запоминаем проверяемый порт.
                const uint16_t port = ports[i];
                // Открываем UDP-сокет.
                socket_t s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
// Для Windows сокет проверяют по особому значению.
// Проверяем, какие настройки включены.
#ifdef _WIN32
                // Если сокет не открылся, берём следующий порт.
                if (s == INVALID_SOCKET) continue;
// Для остальных систем делаем по-другому.
// Проверяем, какие настройки включены.
#else
                // Без сокета берём следующий порт.
                if (s < 0) continue;
// Проверяем, какие настройки включены.
#endif
                // Ставим сокету таймаут ожидания.
                net::setRecvTimeout(s, opt.timeoutMs);
                // Готовим адрес службы.
                sockaddr_in addr{};
                // Записываем семейство адресов, адрес хоста и порт службы.
                addr.sin_family = AF_INET; addr.sin_addr.s_addr = ip; addr.sin_port = htons(port);
                // Привязываем сокет к адресу службы.
                connect(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));
                // В обычном режиме отправляем пробную датаграмму.
                if (!opt.safeMode) {
                    // Готовим короткий пробный текст.
                    const char payload[] = "PENTEST";
                    // Отправляем его службе.
                    send(s, payload, sizeof(payload) - 1, 0);
// На этом блок заканчивается.
                }
                // Готовим место под ответ.
                std::vector<char> buf(512);
                // Ждём ответ службы.
                int n = recv(s, buf.data(), static_cast<int>(buf.size()), 0);
                // Готовим запись о порте.
                PortResult r;
                // Записываем хост, порт и протокол.
                r.host = host; r.port = port; r.protocol = "udp";
                // Называем службу по номеру порта.
                r.service = knownService(port);
                // Если ответ пришёл, порт открыт.
                if (n > 0) {
                    // Помечаем порт открытым.
                    r.state = PortState::Open;
                    // Ставим нулевой знак в конец ответа.
                    buf[static_cast<size_t>(n)] = '\0';
                    // Сохраняем очищенный ответ до 200 знаков.
                    r.banner = printable(std::string(buf.data(), static_cast<size_t>(n))).substr(0, 200);
                // Если ответа нет, разбираем причину.
                } else {
// На Windows узнаём точную причину ошибки.
// Проверяем, какие настройки включены.
#ifdef _WIN32
                    // Запрашиваем код последней ошибки.
                    int err = WSAGetLastError();
                    // Отказ соединения означает закрытый порт, иначе считаем фильтруемым.
                    r.state = (err == WSAECONNRESET) ? PortState::Closed : PortState::OpenFiltered;
// Для остальных систем делаем по-другому.
// Проверяем, какие настройки включены.
#else
                    // Считаем порт фильтруемым.
                    r.state = PortState::OpenFiltered;
// Проверяем, какие настройки включены.
#endif
// На этом блок заканчивается.
                }
                // Записываем результат в общий список под блокировкой.
                {
                    // Занимаем мьютекс до конца блока.
                    std::lock_guard<std::mutex> lock(outMutex);
                    // Добавляем результат порта в список.
                    out.push_back(std::move(r));
// На этом блок заканчивается.
                }
                // Закрываем сокет.
                net::closeSocket(s);
                // Считаем, сколько портов уже проверено.
                const int d = ++done;
                // Сообщаем новый процент выполнения.
                reportProgress(std::min(99, d * 100 / std::max(1, totalSteps)));
// На этом блок заканчивается.
            }
// На этом запись заканчивается.
        });
// На этом блок заканчивается.
    }
    // Ждём, пока все потоки закончат работу.
    for (auto& t : pool) t.join();
// На этом блок заканчивается.
}

// На этом группа заканчивается.
} // namespace

// Запускаем сканирование по всем целям и портам.
ScanResult run(const ScanOptions& opt, LogFn log, ProgressFn progress, CancelFn cancelled) {
    // Готовим итог сканирования.
    ScanResult result;
    // Если журнала нет, ставим пустую функцию.
    if (!log) log = [](const std::string&) {};
    // Если функции прогресса нет, тоже ставим пустую.
    if (!progress) progress = [](int) {};
    // Без функции отмены считаем, что отмены не будет.
    if (!cancelled) cancelled = [] { return false; };

    // Даём скану уникальный номер.
    result.id = "scan-" + nowIso() + "-" + std::to_string(std::time(nullptr) % 100000);
    // Записываем время начала скана.
    result.startedAt = nowIso();

    // Собираем сырой список целей.
    std::vector<std::string> raw;
    // Разбираем каждую цель из настроек.
    for (const auto& t : opt.targets) {
        // Сюда запишем предупреждение о цели.
        std::string warning;
        // Разворачиваем цель в список адресов.
        auto part = expandTargets(t, &warning);
        // Если было предупреждение, пишем его в журнал.
        if (!warning.empty()) log("[!] " + warning);
        // Добавляем адреса в общий список.
        raw.insert(raw.end(), part.begin(), part.end());
// На этом блок заканчивается.
    }
    // Убираем из списка исключённые цели.
    std::vector<std::string> targets = applyExcludes(raw, opt.exclude);
    // Если целей не осталось, сообщаем и возвращаем пустой итог.
    if (targets.empty()) { log("[!] Список целей пуст"); return result; }

    // Сообщаем в журнал число целей и портов.
    log("[*] Целей: " + std::to_string(targets.size()) + ", портов: " + std::to_string(opt.ports.size()));
    // Считаем общее число шагов с учётом UDP-скана.
    const int totalSteps = static_cast<int>(targets.size() * (opt.ports.size() +
// Делаем следующую маленькую часть работы.
                          ((opt.udpScan && !opt.safeMode) ? opt.ports.size() : 0)));

    // Монотонный прогресс: все потоки пишут в один атомарный максимум.
    std::atomic<int> progressValue{0};
    // Готовим функцию отчёта о прогрессе.
    ProgressFn reportProgress = [&progress, &progressValue](int v) {
        // Ограничиваем процент диапазоном от 0 до 99.
        const int clamped = std::max(0, std::min(99, v));
        // Смотрим текущее значение прогресса.
        int prev = progressValue.load();
        // Поднимаем прогресс, если новый процент больше.
        while (clamped > prev && !progressValue.compare_exchange_weak(prev, clamped)) {}
        // Передаём итоговый процент наружу.
        progress(progressValue.load());
// На этом описание заканчивается.
    };
    // Счётчик проверенных портов для всех потоков.
    std::atomic<int> done{0};
    // Блокировка для записи в общий список.
    std::mutex outMutex;

    // Сканируем каждую цель по очереди.
    for (const auto& target : targets) {
        // Если скан отменили, прекращаем перебор.
        if (cancelled()) break;
        // Готовим запись о хосте.
        HostResult hr;
        // Записываем адрес хоста.
        hr.host = target;
        // Если включён пинг, сначала проверяем живость хоста.
        if (opt.pingFirst) {
            // Здесь будет время жизни пакета.
            int ttl = 0;
            // Проверяем ответ хоста на ICMP-пинг.
            hr.alive = net::icmpPing(target, opt.timeoutMs, &ttl);
            // Записываем TTL.
            hr.ttl = ttl;
            // Сообщаем, ответил ли хост на пинг.
            log(hr.alive ? "[+] " + target + " отвечает на ICMP (TTL " + std::to_string(ttl) + ")"
// Делаем следующую маленькую часть работы.
                         : "[!] " + target + " не ответил на ICMP (RAW-сокет может быть недоступлен) — "
// Делаем следующую маленькую часть работы.
                           "проверяем порты напрямую");
        // Без пинга ничего не проверяем.
        } else {
            // Считаем хост живым.
            hr.alive = true;
// На этом блок заканчивается.
        }
        // Запоминаем место записи хоста в итоге.
        const size_t hostIndex = result.hosts.size();
        // Добавляем запись о хосте в результат.
        result.hosts.push_back(hr);

        // ICMP — лишь подсказка для TTL/ОС. Отсутствие ответа НЕ пропускает порты.
        // Если разрешён SYN-скан, проверяем порты им.
        if (opt.synScan && !opt.safeMode) {
            // Сообщаем в журнал начало SYN-скана.
            log("[*] SYN-скан " + target);
            // Запускаем SYN-скан этого хоста.
            synScanHost(target, opt.ports, opt, result.ports, log, cancelled);
            // Засчитываем все порты как проверенные.
            done.fetch_add(static_cast<int>(opt.ports.size()));
        // Во всех остальных случаях.
        } else {
            // Запускаем обычный TCP-скан этого хоста.
            tcpScanHost(target, opt.ports, opt, result.ports, reportProgress,
// Делаем следующую маленькую часть работы.
                        cancelled, done, outMutex, totalSteps);
// На этом блок заканчивается.
        }
        // Если нужен UDP-скан, проверяем и его.
        if (opt.udpScan && !opt.safeMode) {
            // Сообщаем в журнал начало UDP-скана.
            log("[*] UDP-скан " + target);
            // Запускаем UDP-скан этого хоста.
            udpScanHost(target, opt.ports, opt, result.ports, reportProgress,
// Делаем следующую маленькую часть работы.
                        done, totalSteps, cancelled);
// На этом блок заканчивается.
        }

        // Если на ICMP хост не отвечал, но открытые порты есть — считаем его живым.
        if (!result.hosts[hostIndex].alive) {
            // Просматриваем все результаты портов.
            for (const auto& p : result.ports) {
                // Ищем открытый порт этой цели.
                if (p.host == target && p.state == PortState::Open) {
                    // Нашли — помечаем хост живым.
                    result.hosts[hostIndex].alive = true;
                    // Сообщаем в журнал.
                    log("[+] " + target + " доступен по TCP/UDP, хотя не ответил на ICMP");
                    // Дальше искать не нужно.
                    break;
// На этом блок заканчивается.
                }
// На этом блок заканчивается.
            }
// На этом блок заканчивается.
        }
// На этом блок заканчивается.
    }

    // Один проход по портам вместо O(хосты × порты).
    // Группируем порты по хостам в словарь.
    std::unordered_map<std::string, std::vector<const PortResult*>> byHost;
    // Заранее готовим место в словаре.
    byHost.reserve(result.hosts.size());
    // Заполняем словарь указателями на результаты портов.
    for (const auto& p : result.ports) byHost[p.host].push_back(&p);

    // Если включено определение системы, угадываем её для каждого хоста.
    if (opt.osDetect) {
        // Проходим по всем хостам.
        for (auto& h : result.hosts) {
            // Готовим список портов этого хоста.
            std::vector<PortResult> hp;
            // Ищем порты хоста в словаре.
            auto it = byHost.find(h.host);
            // Если порты нашлись, копируем их.
            if (it != byHost.end()) {
                // Готовим место под порты.
                hp.reserve(it->second.size());
                // Копируем каждый порт в список.
                for (const auto* p : it->second) hp.push_back(*p);
// На этом блок заканчивается.
            }
            // Записываем угаданную систему.
            h.os = guessOs(h.ttl, hp);
// На этом блок заканчивается.
        }
// На этом блок заканчивается.
    }
    // Если включены проверки и скан не отменили, запускаем их.
    if (opt.checks && !cancelled()) {
        // Сообщаем в журнал начало проверок.
        log("[*] Проверки по результатам сканирования");
        // Выполняем проверки и сохраняем находки.
        result.findings = checks::run(result, opt.safeMode, cancelled);
// На этом блок заканчивается.
    }
    // Убираем дубли находок: один и тот же (хост, ID) не должен inflating risk score.
    {
        // Множество уже встречавшихся ключей.
        std::unordered_set<std::string> seen;
        // Список находок без повторов.
        std::vector<Finding> unique;
        // Готовим место под находки.
        unique.reserve(result.findings.size());
        // Проходим по всем находкам.
        for (const auto& f : result.findings) {
            // Составляем ключ находки из хоста и номера.
            const std::string key = f.host + "|" + f.id;
            // Если ключ новый, сохраняем находку.
            if (seen.insert(key).second) unique.push_back(f);
// На этом блок заканчивается.
        }
        // Заменяем находки на очищенный список.
        result.findings.swap(unique);
// На этом блок заканчивается.
    }
    // Записываем время окончания скана.
    result.finishedAt = nowIso();
    // Сообщаем, что готово 100 процентов.
    progress(100);
    // Сообщаем в журнал итоги скана.
    log("[+] Сканирование завершено: хостов " + std::to_string(result.hosts.size()) +
// Делаем следующую маленькую часть работы.
        ", портов " + std::to_string(result.ports.size()) +
// Делаем следующую маленькую часть работы.
        ", находок " + std::to_string(result.findings.size()));
// Возвращаем результат тому, кто вызвал функцию.
    return result;
// На этом блок заканчивается.
}

// На этом группа заканчивается.
} // namespace pt::scan