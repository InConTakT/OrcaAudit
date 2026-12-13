// Берём готовый код из другого файла.
#include "net.h"
// Берём готовый код из другого файла.
#include "utils.h"

// Проверяем, какие настройки включены.
#ifdef _WIN32
// Проверяем, какие настройки включены.
#ifndef WIN32_LEAN_AND_MEAN
// Задаём короткое имя для этого значения.
#define WIN32_LEAN_AND_MEAN
// Проверяем, какие настройки включены.
#endif
// Берём готовый код из другого файла.
#include <winsock2.h>
// Берём готовый код из другого файла.
#include <ws2tcpip.h>
// Берём готовый код из другого файла.
#include <iphlpapi.h>
// Берём готовый код из другого файла.
#include <windows.h>
// Проверяем, какие настройки включены.
#else
// Берём готовый код из другого файла.
#include <arpa/inet.h>
// Берём готовый код из другого файла.
#include <cerrno>
// Берём готовый код из другого файла.
#include <fcntl.h>
// Берём готовый код из другого файла.
#include <netdb.h>
// Берём готовый код из другого файла.
#include <netinet/ip.h>
// Берём готовый код из другого файла.
#include <netinet/ip_icmp.h>
// Берём готовый код из другого файла.
#include <sys/select.h>
// Берём готовый код из другого файла.
#include <sys/socket.h>
// Берём готовый код из другого файла.
#include <unistd.h>
// Проверяем, какие настройки включены.
#endif

// Берём готовый код из другого файла.
#include <algorithm>
// Берём готовый код из другого файла.
#include <cstring>

// Собираем этот код в одну группу.
namespace pt::net {

// Длина адреса сокета: в Windows это int, в Linux — socklen_t.
#ifdef _WIN32
using addrlen_t = int;
#else
using addrlen_t = socklen_t;
#endif

// Проверяем, какие настройки включены.
#ifdef _WIN32
// Делаем следующую маленькую часть работы.
static bool g_ready = false;
// Проверяем, какие настройки включены.
#endif

// Запоминаем значение «init».
bool init() {
// Проверяем, какие настройки включены.
#ifdef _WIN32
// Делаем следующую маленькую часть работы.
    WSADATA data{};
// Функция if: выполняет свою часть работы.
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) return false;
// Делаем следующую маленькую часть работы.
    g_ready = true;
// Проверяем, какие настройки включены.
#endif
// Возвращаем результат тому, кто вызвал функцию.
    return true;
// На этом блок заканчивается.
}

// Запоминаем значение «cleanup».
void cleanup() {
// Проверяем, какие настройки включены.
#ifdef _WIN32
// Функция if: выполняет свою часть работы.
    if (g_ready) WSACleanup();
// Делаем следующую маленькую часть работы.
    g_ready = false;
// Проверяем, какие настройки включены.
#endif
// На этом блок заканчивается.
}

// Запоминаем значение «isAdmin».
bool isAdmin() {
// Проверяем, какие настройки включены.
#ifdef _WIN32
// Запоминаем значение «token».
    HANDLE token = nullptr;
// Функция if: выполняет свою часть работы.
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) return false;
// Делаем следующую маленькую часть работы.
    TOKEN_ELEVATION elev{};
// Запоминаем значение «size».
    DWORD size = sizeof(elev);
// Запоминаем значение «ok».
    BOOL ok = GetTokenInformation(token, TokenElevation, &elev, sizeof(elev), &size);
// Функция CloseHandle: выполняет свою часть работы.
    CloseHandle(token);
// Возвращаем результат тому, кто вызвал функцию.
    return ok && elev.TokenIsElevated;
// Проверяем, какие настройки включены.
#else
// Возвращаем результат тому, кто вызвал функцию.
    return geteuid() == 0;
// Проверяем, какие настройки включены.
#endif
// На этом блок заканчивается.
}

// Запоминаем значение «resolve».
uint32_t resolve(const std::string& host) {
// Функция if: выполняет свою часть работы.
    if (isValidIpv4(host)) {
// Запоминаем значение «v».
        uint32_t v = 0;
// Функция for: выполняет свою часть работы.
        for (const auto& p : split(host, '.')) v = (v << 8) | static_cast<uint32_t>(std::atoi(p.c_str()));
// Возвращаем результат тому, кто вызвал функцию.
        return htonl(v);
// На этом блок заканчивается.
    }
// Делаем следующую маленькую часть работы.
    addrinfo hints{};
// Делаем следующую маленькую часть работы.
    hints.ai_family = AF_INET;
// Делаем следующую маленькую часть работы.
    hints.ai_socktype = SOCK_STREAM;
// Запоминаем значение «result».
    addrinfo* result = nullptr;
// Функция if: выполняет свою часть работы.
    if (getaddrinfo(host.c_str(), nullptr, &hints, &result) != 0 || !result) return 0;
// Запоминаем значение «ip».
    uint32_t ip = reinterpret_cast<sockaddr_in*>(result->ai_addr)->sin_addr.s_addr;
// Функция freeaddrinfo: выполняет свою часть работы.
    freeaddrinfo(result);
// Возвращаем результат тому, кто вызвал функцию.
    return ip;
// На этом блок заканчивается.
}

// Запоминаем значение «ipToString».
std::string ipToString(uint32_t ip) {
// Делаем следующую маленькую часть работы.
    in_addr a{};
// Делаем следующую маленькую часть работы.
    a.s_addr = ip;
// Делаем следующую маленькую часть работы.
    char buf[INET_ADDRSTRLEN]{};
// Запоминаем значение «text».
    const char* text = inet_ntop(AF_INET, &a, buf, sizeof(buf));
// Возвращаем результат тому, кто вызвал функцию.
    return text ? std::string(text) : std::string("0.0.0.0");
// На этом блок заканчивается.
}

// Запоминаем значение «sourceIpFor».
uint32_t sourceIpFor(const std::string& target) {
// Запоминаем значение «dst».
    uint32_t dst = resolve(target);
// Функция if: выполняет свою часть работы.
    if (!dst) return 0;
// Запоминаем значение «s».
    socket_t s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
// Проверяем, какие настройки включены.
#ifdef _WIN32
// Функция if: выполняет свою часть работы.
    if (s == INVALID_SOCKET) return 0;
// Проверяем, какие настройки включены.
#else
// Функция if: выполняет свою часть работы.
    if (s < 0) return 0;
// Проверяем, какие настройки включены.
#endif
// Делаем следующую маленькую часть работы.
    sockaddr_in addr{};
// Делаем следующую маленькую часть работы.
    addr.sin_family = AF_INET;
// Делаем следующую маленькую часть работы.
    addr.sin_addr.s_addr = dst;
// Делаем следующую маленькую часть работы.
    addr.sin_port = htons(80);
// Функция connect: выполняет свою часть работы.
    connect(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));
// Делаем следующую маленькую часть работы.
    sockaddr_in local{};
// Запоминаем значение «len».
    addrlen_t len = sizeof(local);
// Запоминаем значение «ip».
    uint32_t ip = 0;
// Функция if: выполняет свою часть работы.
    if (getsockname(s, reinterpret_cast<sockaddr*>(&local), &len) == 0) ip = local.sin_addr.s_addr;
// Функция closeSocket: выполняет свою часть работы.
    closeSocket(s);
// Функция if: выполняет свою часть работы.
    if (ip == 0 || ip == htonl(0x7F000001u)) {
// Делаем следующую маленькую часть работы.
        char name[256]{};
// Функция if: выполняет свою часть работы.
        if (gethostname(name, sizeof(name)) == 0) {
// Запоминаем значение «he».
            hostent* he = gethostbyname(name);
// Функция if: выполняет свою часть работы.
            if (he && he->h_addr_list[0]) std::memcpy(&ip, he->h_addr_list[0], 4);
// На этом блок заканчивается.
        }
// На этом блок заканчивается.
    }
// Возвращаем результат тому, кто вызвал функцию.
    return ip;
// На этом блок заканчивается.
}

// Запоминаем значение «setRecvTimeout».
bool setRecvTimeout(socket_t s, int ms) {
// Проверяем, какие настройки включены.
#ifdef _WIN32
// Запоминаем значение «v».
    DWORD v = static_cast<DWORD>(ms);
// Возвращаем результат тому, кто вызвал функцию.
    return setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&v), sizeof(v)) == 0;
// Проверяем, какие настройки включены.
#else
// Делаем следующую маленькую часть работы.
    timeval tv{};
// Делаем следующую маленькую часть работы.
    tv.tv_sec = ms / 1000;
// Делаем следующую маленькую часть работы.
    tv.tv_usec = (ms % 1000) * 1000;
// Возвращаем результат тому, кто вызвал функцию.
    return setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) == 0;
// Проверяем, какие настройки включены.
#endif
// На этом блок заканчивается.
}

// Запоминаем значение «setSendTimeout».
bool setSendTimeout(socket_t s, int ms) {
// Проверяем, какие настройки включены.
#ifdef _WIN32
// Запоминаем значение «v».
    DWORD v = static_cast<DWORD>(ms);
// Возвращаем результат тому, кто вызвал функцию.
    return setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, reinterpret_cast<const char*>(&v), sizeof(v)) == 0;
// Проверяем, какие настройки включены.
#else
// Делаем следующую маленькую часть работы.
    timeval tv{};
// Делаем следующую маленькую часть работы.
    tv.tv_sec = ms / 1000;
// Делаем следующую маленькую часть работы.
    tv.tv_usec = (ms % 1000) * 1000;
// Возвращаем результат тому, кто вызвал функцию.
    return setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv)) == 0;
// Проверяем, какие настройки включены.
#endif
// На этом блок заканчивается.
}

// Запоминаем значение «closeSocket».
void closeSocket(socket_t s) {
// Проверяем, какие настройки включены.
#ifdef _WIN32
// Функция if: выполняет свою часть работы.
    if (s != INVALID_SOCKET) closesocket(s);
// Проверяем, какие настройки включены.
#else
// Функция if: выполняет свою часть работы.
    if (s >= 0) ::close(s);
// Проверяем, какие настройки включены.
#endif
// На этом блок заканчивается.
}

// Запоминаем значение «connectSocket».
bool connectSocket(const std::string& host, uint16_t port, int timeoutMs, socket_t& out) {
// Запоминаем значение «ip».
    uint32_t ip = resolve(host);
// Функция if: выполняет свою часть работы.
    if (!ip) return false;
// Запоминаем значение «s».
    socket_t s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
// Проверяем, какие настройки включены.
#ifdef _WIN32
// Функция if: выполняет свою часть работы.
    if (s == INVALID_SOCKET) return false;
// Запоминаем значение «mode».
    u_long mode = 1;
// Функция ioctlsocket: выполняет свою часть работы.
    ioctlsocket(s, FIONBIO, &mode);
// Проверяем, какие настройки включены.
#else
// Функция if: выполняет свою часть работы.
    if (s < 0) return false;
// Запоминаем значение «flags».
    int flags = fcntl(s, F_GETFL, 0);
// Функция fcntl: выполняет свою часть работы.
    fcntl(s, F_SETFL, flags | O_NONBLOCK);
// Проверяем, какие настройки включены.
#endif
// Делаем следующую маленькую часть работы.
    sockaddr_in addr{};
// Делаем следующую маленькую часть работы.
    addr.sin_family = AF_INET;
// Делаем следующую маленькую часть работы.
    addr.sin_addr.s_addr = ip;
// Делаем следующую маленькую часть работы.
    addr.sin_port = htons(port);
// Запоминаем значение «rc».
    int rc = connect(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));
// Запоминаем значение «ok».
    bool ok = false;
// Проверяем, какие настройки включены.
#ifdef _WIN32
// Функция if: выполняет свою часть работы.
    if (rc == 0 || WSAGetLastError() == WSAEWOULDBLOCK) {
// Делаем следующую маленькую часть работы.
        fd_set w{}, e{};
// Функция FD_ZERO: выполняет свою часть работы.
        FD_ZERO(&w); FD_ZERO(&e);
// Функция FD_SET: выполняет свою часть работы.
        FD_SET(s, &w); FD_SET(s, &e);
// Делаем следующую маленькую часть работы.
        timeval tv{};
// Делаем следующую маленькую часть работы.
        tv.tv_sec = timeoutMs / 1000;
// Делаем следующую маленькую часть работы.
        tv.tv_usec = (timeoutMs % 1000) * 1000;
// Запоминаем значение «n».
        int n = select(0, nullptr, &w, &e, &tv);
// Функция if: выполняет свою часть работы.
        if (n > 0 && FD_ISSET(s, &w)) {
// Запоминаем значение «err».
            int err = 0; int len = sizeof(err);
// Функция getsockopt: выполняет свою часть работы.
            getsockopt(s, SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&err), &len);
// Делаем следующую маленькую часть работы.
            ok = (err == 0);
// На этом блок заканчивается.
        }
// На этом блок заканчивается.
    }
// Проверяем, какие настройки включены.
#else
// Функция if: выполняет свою часть работы.
    if (rc == 0 || errno == EINPROGRESS) {
// Делаем следующую маленькую часть работы.
        fd_set w{};
// Функция FD_ZERO: выполняет свою часть работы.
        FD_ZERO(&w); FD_SET(s, &w);
// Делаем следующую маленькую часть работы.
        timeval tv{};
// Делаем следующую маленькую часть работы.
        tv.tv_sec = timeoutMs / 1000;
// Делаем следующую маленькую часть работы.
        tv.tv_usec = (timeoutMs % 1000) * 1000;
// Функция if: выполняет свою часть работы.
        if (select(s + 1, nullptr, &w, nullptr, &tv) > 0) {
// Запоминаем значение «err».
            int err = 0; socklen_t len = sizeof(err);
// Функция getsockopt: выполняет свою часть работы.
            getsockopt(s, SOL_SOCKET, SO_ERROR, &err, &len);
// Делаем следующую маленькую часть работы.
            ok = (err == 0);
// На этом блок заканчивается.
        }
// На этом блок заканчивается.
    }
// Проверяем, какие настройки включены.
#endif
// Функция if: выполняет свою часть работы.
    if (!ok) { closeSocket(s); return false; }
// Проверяем, какие настройки включены.
#ifdef _WIN32
// Запоминаем значение «blocking».
    u_long blocking = 0;
// Функция ioctlsocket: выполняет свою часть работы.
    ioctlsocket(s, FIONBIO, &blocking);
// Проверяем, какие настройки включены.
#else
// Функция fcntl: выполняет свою часть работы.
    fcntl(s, F_SETFL, flags & ~O_NONBLOCK);
// Проверяем, какие настройки включены.
#endif
// Функция setRecvTimeout: выполняет свою часть работы.
    setRecvTimeout(s, timeoutMs);
// Функция setSendTimeout: выполняет свою часть работы.
    setSendTimeout(s, timeoutMs);
// Делаем следующую маленькую часть работы.
    out = s;
// Возвращаем результат тому, кто вызвал функцию.
    return true;
// На этом блок заканчивается.
}

// Запоминаем значение «tcpConnect».
bool tcpConnect(const std::string& host, uint16_t port, int timeoutMs) {
// Делаем следующую маленькую часть работы.
    socket_t s{};
// Проверяем, какие настройки включены.
#ifdef _WIN32
// Делаем следующую маленькую часть работы.
    s = INVALID_SOCKET;
// Проверяем, какие настройки включены.
#endif
// Функция if: выполняет свою часть работы.
    if (!connectSocket(host, port, timeoutMs, s)) return false;
// Функция closeSocket: выполняет свою часть работы.
    closeSocket(s);
// Возвращаем результат тому, кто вызвал функцию.
    return true;
// На этом блок заканчивается.
}

// Запоминаем значение «icmpPing».
bool icmpPing(const std::string& host, int timeoutMs, int* ttl) {
// Запоминаем значение «dst».
    uint32_t dst = resolve(host);
// Функция if: выполняет свою часть работы.
    if (!dst) return false;
// Запоминаем значение «s».
    socket_t s = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
// Проверяем, какие настройки включены.
#ifdef _WIN32
// Функция if: выполняет свою часть работы.
    if (s == INVALID_SOCKET) return false;
// Проверяем, какие настройки включены.
#else
// Функция if: выполняет свою часть работы.
    if (s < 0) return false;
// Проверяем, какие настройки включены.
#endif
// Функция setRecvTimeout: выполняет свою часть работы.
    setRecvTimeout(s, timeoutMs);
// Функция setSendTimeout: выполняет свою часть работы.
    setSendTimeout(s, timeoutMs);

// Проверяем, какие настройки включены.
#ifdef _WIN32
// Запоминаем значение «id».
    const uint16_t id = static_cast<uint16_t>(GetCurrentProcessId() & 0xFFFF);
// Проверяем, какие настройки включены.
#else
// Запоминаем значение «id».
    const uint16_t id = static_cast<uint16_t>(getpid() & 0xFFFF);
// Проверяем, какие настройки включены.
#endif
// Запоминаем значение «seq».
    const uint16_t seq = 1;
// Запоминаем значение «packet».
    std::vector<uint8_t> packet(64, 0);
// Делаем следующую маленькую часть работы.
    packet[0] = 8; packet[1] = 0;
// Делаем следующую маленькую часть работы.
    packet[4] = static_cast<uint8_t>(id >> 8); packet[5] = static_cast<uint8_t>(id);
// Делаем следующую маленькую часть работы.
    packet[6] = static_cast<uint8_t>(seq >> 8); packet[7] = static_cast<uint8_t>(seq);
// Функция for: выполняет свою часть работы.
    for (size_t i = 8; i < packet.size(); ++i) packet[i] = static_cast<uint8_t>('A' + (i % 26));
// Запоминаем значение «chk».
    uint16_t chk = pt::ipChecksum(packet.data(), packet.size());
// Делаем следующую маленькую часть работы.
    packet[2] = static_cast<uint8_t>(chk >> 8);
// Делаем следующую маленькую часть работы.
    packet[3] = static_cast<uint8_t>(chk & 0xFF);

// Делаем следующую маленькую часть работы.
    sockaddr_in addr{};
// Делаем следующую маленькую часть работы.
    addr.sin_family = AF_INET;
// Делаем следующую маленькую часть работы.
    addr.sin_addr.s_addr = dst;
// Запоминаем значение «ok».
    bool ok = false;
// Функция if: выполняет свою часть работы.
    if (sendto(s, reinterpret_cast<const char*>(packet.data()), static_cast<int>(packet.size()), 0,
// Делаем следующую маленькую часть работы.
               reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == static_cast<int>(packet.size())) {
// Запоминаем значение «buf».
        std::vector<uint8_t> buf(2048);
// Делаем следующую маленькую часть работы.
        sockaddr_in from{};
// Проверяем, какие настройки включены.
#ifdef _WIN32
// Запоминаем значение «flen».
        int flen = sizeof(from);
// Проверяем, какие настройки включены.
#else
// Запоминаем значение «flen».
        socklen_t flen = sizeof(from);
// Проверяем, какие настройки включены.
#endif
// Запоминаем значение «n».
        int n = recvfrom(s, reinterpret_cast<char*>(buf.data()), static_cast<int>(buf.size()), 0,
// Делаем следующую маленькую часть работы.
                         reinterpret_cast<sockaddr*>(&from), &flen);
// Функция if: выполняет свою часть работы.
        if (n >= 28) {
// Запоминаем значение «ihl».
            uint8_t ihl = static_cast<uint8_t>((buf[0] & 0x0F) * 4);
// Функция if: выполняет свою часть работы.
            if (ihl >= 20 && n >= ihl + 8) {
// Запоминаем значение «icmp».
                const uint8_t* icmp = buf.data() + ihl;
// Запоминаем значение «rid».
                uint16_t rid = static_cast<uint16_t>((icmp[4] << 8) | icmp[5]);
// Запоминаем значение «rseq».
                uint16_t rseq = static_cast<uint16_t>((icmp[6] << 8) | icmp[7]);
// Функция if: выполняет свою часть работы.
                if (icmp[0] == 0 && rid == id && rseq == seq && from.sin_addr.s_addr == dst) {
// Делаем следующую маленькую часть работы.
                    ok = true;
// Функция if: выполняет свою часть работы.
                    if (ttl) *ttl = buf[8];
// На этом блок заканчивается.
                }
// На этом блок заканчивается.
            }
// На этом блок заканчивается.
        }
// На этом блок заканчивается.
    }
// Функция closeSocket: выполняет свою часть работы.
    closeSocket(s);
// Возвращаем результат тому, кто вызвал функцию.
    return ok;
// На этом блок заканчивается.
}

// Запоминаем значение «arpTable».
std::vector<std::string> arpTable() {
// Запоминаем значение «out».
    std::vector<std::string> out;
// Проверяем, какие настройки включены.
#ifdef _WIN32
// Запоминаем значение «size».
    DWORD size = 0;
// Функция if: выполняет свою часть работы.
    if (GetIpNetTable(nullptr, &size, FALSE) != ERROR_INSUFFICIENT_BUFFER) return out;
// Запоминаем значение «storage».
    std::vector<uint8_t> storage(size);
// Запоминаем значение «table».
    auto* table = reinterpret_cast<MIB_IPNETTABLE*>(storage.data());
// Функция if: выполняет свою часть работы.
    if (GetIpNetTable(table, &size, FALSE) != NO_ERROR) return out;
// Функция for: выполняет свою часть работы.
    for (DWORD i = 0; i < table->dwNumEntries; ++i) {
// Запоминаем значение «row».
        const auto& row = table->table[i];
// Функция if: выполняет свою часть работы.
        if (row.dwType == 2 || row.dwType == 3) continue; // invalid / static placeholder
// Делаем следующую маленькую часть работы.
        in_addr a{}; a.s_addr = row.dwAddr;
// Делаем следующую маленькую часть работы.
        char ip[INET_ADDRSTRLEN]{};
// Функция inet_ntop: выполняет свою часть работы.
        inet_ntop(AF_INET, &a, ip, sizeof(ip));
// Делаем следующую маленькую часть работы.
        out.push_back(ip);
// На этом блок заканчивается.
    }
// Проверяем, какие настройки включены.
#else
// Запоминаем значение «data».
    std::string data;
// Функция if: выполняет свою часть работы.
    if (readFileLimited("/proc/net/arp", data, 256 * 1024)) {
// Функция for: выполняет свою часть работы.
        for (const auto& line : split(data, '\n')) {
// Приготавливаем «cols» для работы ниже.
            auto cols = split(line, ' ');
// Запоминаем значение «c».
            std::vector<std::string> c;
// Функция for: выполняет свою часть работы.
            for (const auto& x : cols) if (!x.empty()) c.push_back(x);
// Функция if: выполняет свою часть работы.
            if (c.size() > 3 && c[3] != "0x0") out.push_back(c[0]);
// На этом блок заканчивается.
        }
// На этом блок заканчивается.
    }
// Проверяем, какие настройки включены.
#endif
// Вызываем std::sort — делаем нужное действие.
    std::sort(out.begin(), out.end());
// Делаем следующую маленькую часть работы.
    out.erase(std::unique(out.begin(), out.end()), out.end());
// Возвращаем результат тому, кто вызвал функцию.
    return out;
// На этом блок заканчивается.
}

// На этом группа заканчивается.
} // namespace pt::net