// Подключаем описание функций трассировки.
#include "traceroute.h"

// Подключаем сетевые функции.
#include "net.h"
// Подключаем разные мелкие функции.
#include "utils.h"

// Подключаем замер времени.
#include <QElapsedTimer>
// Подключаем запросы к службе имён.
#include <QHostInfo>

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
// Подключаем перевод адресов Windows.
#include <ws2tcpip.h>
// Подключаем общие функции Windows.
#include <windows.h>
// Для остальных систем делаем по-другому.
// Проверяем, какие настройки включены.
#else
// Подключаем перевод адресов.
#include <arpa/inet.h>
// Подключаем описание IP-заголовка.
#include <netinet/ip.h>
// Подключаем описание ICMP-пакетов.
#include <netinet/ip_icmp.h>
// Подключаем функции сокетов.
#include <sys/socket.h>
// Подключаем общие функции системы.
#include <unistd.h>
// Проверяем, какие настройки включены.
#endif

// Подключаем алгоритмы.
#include <algorithm>
// Подключаем работу со списками.
#include <vector>

// Открываем пространство имён трассировки pt::trace.
namespace pt::trace {
// Начинаем скрытую часть файла.
namespace {

// Делаем следующую маленькую часть работы.
constexpr int kPacketSize = 64;      // Размер ICMP Echo-пакета.
// Делаем следующую маленькую часть работы.
constexpr int kMaxAllowedHops = 255; // Ограничение значения TTL.
// Делаем следующую маленькую часть работы.
constexpr int kRecvSliceMs = 100;    // Шаг ожидания ответа: частая проверка отмены.
// Делаем следующую маленькую часть работы.
constexpr int kMaxMisses = 3;        // Столько TTL без ответа завершают трассировку.

// Проверяем, что сокет открыт.
bool socketValid(socket_t s) {
// Проверяем, что мы собираем программу для Windows.
// Проверяем, какие настройки включены.
#ifdef _WIN32
    // На Windows закрытый сокет отмечен особым значением.
    return s != INVALID_SOCKET;
// Для остальных систем делаем по-другому.
// Проверяем, какие настройки включены.
#else
    // В остальных системах ошибку отмечают отрицательным числом.
    return s >= 0;
// Проверяем, какие настройки включены.
#endif
// На этом блок заканчивается.
}

// RAII-защита: закрывает RAW-сокет на всех путях выхода из цикла.
class SocketGuard {
// Открываем общую часть класса.
// Дальше идут члены этого класса.
public:
    // Запоминаем сокет, который нужно будет закрыть.
    explicit SocketGuard(socket_t s) : m_s(s) {}
    // При уничтожении закрываем сокет, если он был открыт.
    ~SocketGuard() { if (socketValid(m_s)) pt::net::closeSocket(m_s); }
    // Запрещаем копирование, чтобы сокет не закрыли дважды.
    SocketGuard(const SocketGuard&) = delete;
    // Запрещаем присваивание по той же причине.
    SocketGuard& operator=(const SocketGuard&) = delete;
    // Отдаём сохранённый сокет.
    socket_t get() const { return m_s; }

// Открываем скрытую часть класса.
// Дальше идут члены этого класса.
private:
    // Храним сокет.
    socket_t m_s;
// На этом описание заканчивается.
};

// Запоминаем значение «currentProcessId».
uint16_t currentProcessId() {
// Проверяем, что мы собираем программу для Windows.
// Проверяем, какие настройки включены.
#ifdef _WIN32
    // Берём номер процесса в Windows.
    return static_cast<uint16_t>(GetCurrentProcessId() & 0xFFFF);
// Для остальных систем делаем по-другому.
// Проверяем, какие настройки включены.
#else
    // Берём номер процесса в остальных системах.
    return static_cast<uint16_t>(getpid() & 0xFFFF);
// Проверяем, какие настройки включены.
#endif
// На этом блок заканчивается.
}

// Читаем двухбайтовое число из байтов пакета.
uint16_t read16(const uint8_t* p) {
    // Собираем число из двух байтов: первый байт — старший.
    return static_cast<uint16_t>((static_cast<uint16_t>(p[0]) << 8) | p[1]);
// На этом блок заканчивается.
}

// Создаёт ICMP Echo Request с корректной контрольной суммой.
std::vector<uint8_t> makeEcho(uint16_t id, uint16_t seq) {
    // Готовим пакет заданного размера, заполненный нулями.
    std::vector<uint8_t> packet(kPacketSize, 0);
// Делаем следующую маленькую часть работы.
    packet[0] = 8; // Echo Request
    // Записываем нулевой код.
    packet[1] = 0;
    // Записываем старший байт идентификатора.
    packet[4] = static_cast<uint8_t>(id >> 8);
    // Записываем младший байт идентификатора.
    packet[5] = static_cast<uint8_t>(id & 0xFF);
    // Записываем старший байт номера пакета.
    packet[6] = static_cast<uint8_t>(seq >> 8);
    // Записываем младший байт номера пакета.
    packet[7] = static_cast<uint8_t>(seq & 0xFF);
    // Заполняем поле данных буквами английского алфавита по кругу.
    for (size_t i = 8; i < packet.size(); ++i) {
        // Ставим очередную букву.
        packet[i] = static_cast<uint8_t>('A' + (i % 26));
// На этом блок заканчивается.
    }
    // ipChecksum возвращает значение в host order — записываем байтами в network order.
    const uint16_t chk = pt::ipChecksum(packet.data(), packet.size());
    // Записываем старший байт контрольной суммы.
    packet[2] = static_cast<uint8_t>(chk >> 8);
    // Записываем младший байт контрольной суммы.
    packet[3] = static_cast<uint8_t>(chk & 0xFF);
// Возвращаем результат тому, кто вызвал функцию.
    return packet;
// На этом блок заканчивается.
}

// Проверяет, что ICMP-ошибка содержит именно наш Echo Request.
bool embeddedEchoMatches(const uint8_t* data, int len, int offset,
// Делаем следующую маленькую часть работы.
                         uint16_t id, uint16_t seq) {
    // Минимально: IP-заголовок (20) + первые 8 байт исходной датаграммы.
    if (len < offset + 20 + 8) return false;
    // Читаем длину заголовка вложенного IP-пакета.
    const int eihl = static_cast<int>(data[offset] & 0x0F) * 4;
    // Отбрасываем пакет с слишком коротким заголовком или обрезанными данными.
    if (eihl < 20 || len < offset + eihl + 8) return false;
    // Находим начало вложенного Echo Request.
    const uint8_t* echo = data + offset + eihl;
    // Проверяем тип пакета, идентификатор и номер.
    return echo[0] == 8 && read16(echo + 4) == id && read16(echo + 6) == seq;
// На этом блок заканчивается.
}

// На этом группа заканчивается.
} // namespace

// Трассируем маршрут до узла: отправляем пакеты с растущим числом переходов.
TraceResult run(const QString& host, int maxHops, int timeoutMs, CancelFn cancelled,
                HopFn onHop) {
    // Готовим результат трассировки.
    TraceResult result;
    // Запоминаем цель в том виде, в котором её задал пользователь.
    result.target = host;

    // Ограничиваем число переходов допустимыми пределами.
    maxHops = std::clamp(maxHops, 1, kMaxAllowedHops);
    // Не допускаем нулевого или отрицательного таймаута.
    timeoutMs = std::max(timeoutMs, 1);

    // Переводим имя узла в адрес.
    const uint32_t dst = pt::net::resolve(host.toStdString());
    // Если адрес получить не удалось, сообщаем об ошибке.
    if (!dst) {
        // Записываем текст ошибки.
        result.error = QStringLiteral("Не удалось разрешить имя узла: %1").arg(host);
// Возвращаем результат тому, кто вызвал функцию.
        return result;
// На этом блок заканчивается.
    }
    // Запоминаем адрес цели.
    result.target = QString::fromStdString(pt::net::ipToString(dst));

    // Берём идентификатор пакета из номера процесса.
    const uint16_t id = currentProcessId();
    // Отмечаем, что цель пока не достигнута.
    bool reached = false;
    // Отмечаем, что отмены пока не было.
    bool stoppedByCancel = false;
    // Отмечаем, что ошибки сокета пока не было.
    bool socketError = false;
    // Считаем число переходов подряд без ответа.
    int misses = 0;

// Функция for: выполняет свою часть работы.
    for (int ttl = 1; ttl <= maxHops; ++ttl) {
        // Останавливаемся, если пользователь отменил трассировку.
        if (cancelled && cancelled()) {
            // Запоминаем, что остановка произошла по отмене.
            stoppedByCancel = true;
            // Выходим из цикла.
            break;
// На этом блок заканчивается.
        }

        // Открываем новый RAW-сокет для отправки ICMP-пакетов; защита закроет его при выходе.
        SocketGuard guard(socket(AF_INET, SOCK_RAW, IPPROTO_ICMP));
        // Если сокет не открылся, запоминаем ошибку.
        if (!socketValid(guard.get())) {
            // Отмечаем ошибку сокета.
            socketError = true;
            // Выходим из цикла.
            break;
// На этом блок заканчивается.
        }

// Проверяем, что мы собираем программу для Windows.
// Проверяем, какие настройки включены.
#ifdef _WIN32
        // На Windows значение TTL задаётся числом типа DWORD.
        DWORD ttlValue = static_cast<DWORD>(ttl);
// Для остальных систем делаем по-другому.
// Проверяем, какие настройки включены.
#else
        // В остальных системах значение TTL задаётся обычным числом.
        int ttlValue = ttl;
// Проверяем, какие настройки включены.
#endif
        // Устанавливаем для сокета нужное число переходов.
        if (setsockopt(guard.get(), IPPROTO_IP, IP_TTL,
// Делаем следующую маленькую часть работы.
                       reinterpret_cast<const char*>(&ttlValue), sizeof(ttlValue)) != 0) {
            // Если установить не удалось, запоминаем ошибку.
            socketError = true;
            // Выходим из цикла.
            break;
// На этом блок заканчивается.
        }

        // Короткие интервалы ожидания не дают отмене «залипнуть» на полном таймауте.
        pt::net::setRecvTimeout(guard.get(), std::min(timeoutMs, kRecvSliceMs));
        // Задаём полный таймаут для отправки.
        pt::net::setSendTimeout(guard.get(), timeoutMs);

        // Номер пакета равен числу переходов.
        const uint16_t seq = static_cast<uint16_t>(ttl);
        // Собираем ICMP Echo Request.
        const std::vector<uint8_t> packet = makeEcho(id, seq);

        // Готовим адрес получателя.
        sockaddr_in addr{};
        // Указываем семейство адресов IPv4.
        addr.sin_family = AF_INET;
// Делаем следующую маленькую часть работы.
        addr.sin_addr.s_addr = dst; // pt::net::resolve уже вернул network order
        // Отправляем пакет и проверяем, что он ушёл целиком.
        const bool sent = sendto(guard.get(), reinterpret_cast<const char*>(packet.data()),
// Делаем следующую маленькую часть работы.
                                 static_cast<int>(packet.size()), 0,
// Делаем следующую маленькую часть работы.
                                 reinterpret_cast<const sockaddr*>(&addr), sizeof(addr))
// Делаем следующую маленькую часть работы.
                          == static_cast<int>(packet.size());

        // Пока считаем, что узел на этом переходе не найден.
        bool hopFound = false;
        // Ждём ответ только после успешной отправки.
        if (sent) {
            // Готовим буфер для ответа.
            std::vector<uint8_t> buf(2048);
            // Запускаем замер времени ожидания.
            QElapsedTimer timer;
// Делаем следующую маленькую часть работы.
            timer.start();

            // Ждём ответ, пока не вышел таймаут.
            while (timer.elapsed() < timeoutMs) {
                // Останавливаемся, если пользователь отменил трассировку.
                if (cancelled && cancelled()) {
                    // Запоминаем отмену.
                    stoppedByCancel = true;
                    // Выходим из ожидания.
                    break;
// На этом блок заканчивается.
                }

                // Готовим адрес отправителя ответа.
                sockaddr_in from{};
// Проверяем, что мы собираем программу для Windows.
// Проверяем, какие настройки включены.
#ifdef _WIN32
                // На Windows длина адреса задаётся числом типа int.
                int flen = sizeof(from);
// Для остальных систем делаем по-другому.
// Проверяем, какие настройки включены.
#else
                // В остальных системах длина адреса задаётся числом типа socklen_t.
                socklen_t flen = sizeof(from);
// Проверяем, какие настройки включены.
#endif
                // Читаем очередной ответ.
                const int n = recvfrom(guard.get(), reinterpret_cast<char*>(buf.data()),
// Делаем следующую маленькую часть работы.
                                       static_cast<int>(buf.size()), 0,
// Делаем следующую маленькую часть работы.
                                       reinterpret_cast<sockaddr*>(&from), &flen);
// Функция if: выполняет свою часть работы.
                if (n <= 0) continue; // таймаут/ошибка — продолжаем в рамках бюджета

                // Читаем длину IP-заголовка ответа.
                const int ihl = static_cast<int>(buf[0] & 0x0F) * 4;
                // Отбрасываем слишком короткий ответ.
                if (ihl < 20 || n < ihl + 8) continue;
                // Находим начало ICMP-части ответа.
                const uint8_t* icmp = buf.data() + ihl;
                // Читаем тип ICMP-пакета.
                const uint8_t type = icmp[0];

                // Пока считаем, что ответ не относится к нашему пакету.
                bool match = false;
// Функция if: выполняет свою часть работы.
                if (type == 11) { // Time Exceeded: проверяем вложенный Echo
                    // Проверяем, что внутри ошибки лежит наш Echo Request.
                    match = embeddedEchoMatches(buf.data(), n, ihl + 8, id, seq);
// Делаем следующую маленькую часть работы.
                } else if (type == 0) { // Echo Reply: проверяем id/seq
                    // Проверяем идентификатор и номер в ответе.
                    match = read16(icmp + 4) == id && read16(icmp + 6) == seq;
// На этом блок заканчивается.
                }
// Функция if: выполняет свою часть работы.
                if (!match) continue; // чужой пакет — игнорируем

// Запоминаем значение «hop».
                Hop hop;
                // Запоминаем число переходов.
                hop.ttl = ttl;
                // Запоминаем адрес ответившего узла.
                hop.address = QString::fromStdString(pt::net::ipToString(from.sin_addr.s_addr));
                // Запоминаем время ответа.
                hop.rttMs = static_cast<int>(timer.elapsed());
                // Если это ответ от конечного узла, узнаём его имя.
                if (type == 0) {
                    // Обратный DNS только для конечного узла: одна операция за всю трассировку.
                    const QString name = QHostInfo::fromName(hop.address).hostName();
                    // Запоминаем имя, если оно отличается от адреса.
                    if (name != hop.address) hop.host = name;
                    // Отмечаем, что цель достигнута.
                    reached = true;
// На этом блок заканчивается.
                }
                // Добавляем переход в результат.
                result.hops.append(hop);
                // Сообщаем интерфейсу о новом хопе сразу, не дожидаясь конца трассировки.
                if (onHop) onHop(hop);
                // Отмечаем, что узел на этом переходе найден.
                hopFound = true;
// Прекращаем перебор и выходим.
                break;
// На этом блок заканчивается.
            }
// На этом блок заканчивается.
        }

        // Выходим из цикла, если трассировку отменили.
        if (stoppedByCancel) break;
        // Смотрим, ответил ли узел на этом переходе.
        if (hopFound) {
            // Сбрасываем счётчик промахов.
            misses = 0;
            // Заканчиваем, если дошли до цели.
            if (reached) break;
        } else {
            // Показываем пропущенный переход как отдельный хоп с "* * *".
            Hop miss;
            miss.ttl = ttl;
            miss.address = QStringLiteral("* * *");
            miss.rttMs = -1;
            miss.timedOut = true;
            result.hops.append(miss);
            // И этот хоп сразу уходит в интерфейс.
            if (onHop) onHop(miss);
            // После нескольких промахов маршрут дальше не строится.
            if (++misses >= kMaxMisses) break;
// На этом блок заканчивается.
        }
// На этом блок заканчивается.
    }

    // Считаем трассировку успешной, если дошли до цели или нашли хотя бы один узел.
    // Одни только таймауты успехом не считаются.
    const bool anyReply = std::any_of(result.hops.cbegin(), result.hops.cend(),
                                      [](const Hop& h) { return !h.timedOut; });
    result.ok = reached || anyReply;
    // Если трассировка не удалась, объясняем причину.
    if (!result.ok) {
        // Проверяем, была ли ошибка сокета.
        if (socketError) {
            // Сообщаем про права администратора.
            result.error = QStringLiteral(
// Делаем следующую маленькую часть работы.
                "Не удалось создать RAW-сокет или установить TTL (нужны права root/администратора)");
        // Проверяем, была ли отмена.
        } else if (stoppedByCancel) {
            // Сообщаем про отмену пользователем.
            result.error = QStringLiteral("Трассировка отменена пользователем");
        // Во всех остальных случаях узлы просто не ответили.
        } else {
            // Сообщаем, сколько переходов подряд не дали ответа.
            result.error = QStringLiteral("Нет ответа от узлов: %1 TTL подряд без ответа")
// Делаем следующую маленькую часть работы.
                               .arg(kMaxMisses);
// На этом блок заканчивается.
        }
// На этом блок заканчивается.
    }
// Возвращаем результат тому, кто вызвал функцию.
    return result;
// На этом блок заканчивается.
}

// На этом группа заканчивается.
} // namespace pt::trace