// Берём готовый код из другого файла.
#include "smb.h"
// Берём готовый код из другого файла.
#include "net.h"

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
// Проверяем, какие настройки включены.
#else
// Берём готовый код из другого файла.
#include <sys/socket.h>
// Проверяем, какие настройки включены.
#endif

// Берём готовый код из другого файла.
#include <QByteArray>
// Берём готовый код из другого файла.
#include <QChar>
// Берём готовый код из другого файла.
#include <QElapsedTimer>
// Берём готовый код из другого файла.
#include <QString>

// Берём готовый код из другого файла.
#include <cstdint>
// Берём готовый код из другого файла.
#include <cstring>
// Берём готовый код из другого файла.
#include <vector>

// Собираем этот код в одну группу.
namespace pt::smb {
// Собираем этот код в одну группу.
namespace {

// Диалекты в том порядке, в котором они уходят в запросе. Индекс из SMB1-ответа
// является индексом именно в этом списке (kDialects[idx]).
const char* const kDialects[] = {
// Делаем следующую маленькую часть работы.
    "PC NETWORK PROGRAM 1.0",
// Делаем следующую маленькую часть работы.
    "LANMAN1.0",
// Делаем следующую маленькую часть работы.
    "Windows for Workgroups 3.1a",
// Делаем следующую маленькую часть работы.
    "LM1.2X002",
// Делаем следующую маленькую часть работы.
    "DOS LM1.2X002",
// Делаем следующую маленькую часть работы.
    "LANMAN2.1",
// Делаем следующую маленькую часть работы.
    "NT LM 0.12",
// Делаем следующую маленькую часть работы.
    "SMB 2.002",
// Делаем следующую маленькую часть работы.
    "SMB 2.???",
// Делаем следующую маленькую часть работы.
    "SMB 2.1",
// Делаем следующую маленькую часть работы.
    "SMB 3.0",
// Делаем следующую маленькую часть работы.
    "SMB 3.1.1",
// На этом описание заканчивается.
};
// Делаем следующую маленькую часть работы.
constexpr int kDialectCount = static_cast<int>(sizeof(kDialects) / sizeof(kDialects[0]));

// Первые семь диалектов — это семейство SMB1/CIFS.
bool isLegacySmb1(const QString& d) {
// Возвращаем результат тому, кто вызвал функцию.
    return d == QLatin1String("PC NETWORK PROGRAM 1.0") ||
// Делаем следующую маленькую часть работы.
           d == QLatin1String("LANMAN1.0") ||
// Делаем следующую маленькую часть работы.
           d == QLatin1String("Windows for Workgroups 3.1a") ||
// Делаем следующую маленькую часть работы.
           d == QLatin1String("LM1.2X002") ||
// Делаем следующую маленькую часть работы.
           d == QLatin1String("DOS LM1.2X002") ||
// Делаем следующую маленькую часть работы.
           d == QLatin1String("LANMAN2.1") ||
// Делаем следующую маленькую часть работы.
           d == QLatin1String("NT LM 0.12");
// На этом блок заканчивается.
}

// Запоминаем значение «isKnownSmb2».
bool isKnownSmb2(uint16_t v) {
// Возвращаем результат тому, кто вызвал функцию.
    return v == 0x0202 || v == 0x0210 || v == 0x0300 || v == 0x0311;
// На этом блок заканчивается.
}

// Запоминаем значение «smb2DialectName».
QString smb2DialectName(uint16_t v) {
// Функция switch: выполняет свою часть работы.
    switch (v) {
// Один из возможных вариантов.
    case 0x0202: return QStringLiteral("SMB 2.0");
// Один из возможных вариантов.
    case 0x0210: return QStringLiteral("SMB 2.1");
// Один из возможных вариантов.
    case 0x0300: return QStringLiteral("SMB 3.0");
// Один из возможных вариантов.
    case 0x0311: return QStringLiteral("SMB 3.1.1");
// Если не подошёл ни один вариант.
    default:     return QStringLiteral("SMB 2.x (0x%1)").arg(v, 4, 16, QChar('0'));
// На этом блок заканчивается.
    }
// На этом блок заканчивается.
}

// Запоминаем значение «readLe16».
uint16_t readLe16(const QByteArray& b, int off) {
// Функция if: выполняет свою часть работы.
    if (off < 0 || off + 1 >= b.size()) return 0;
// Возвращаем результат тому, кто вызвал функцию.
    return static_cast<uint16_t>(static_cast<uint8_t>(b[off]) |
// Делаем следующую маленькую часть работы.
                                 (static_cast<uint8_t>(b[off + 1]) << 8));
// На этом блок заканчивается.
}

// Из бинарного ответа оставляем только печатные ASCII-символы.
QString printableText(const QByteArray& b, int off) {
// Запоминаем значение «s».
    QString s;
// Функция for: выполняет свою часть работы.
    for (int i = qMax(0, off); i < b.size() && s.size() < 400; ++i) {
// Делаем следующую маленькую часть работы.
        const unsigned char c = static_cast<unsigned char>(b[i]);
// Функция if: выполняет свою часть работы.
        if (c >= 0x20 && c <= 0x7E) s.append(QLatin1Char(static_cast<char>(c)));
// На этом блок заканчивается.
    }
// Возвращаем результат тому, кто вызвал функцию.
    return s;
// На этом блок заканчивается.
}

// Запоминаем значение «addSecurityNotes».
void addSecurityNotes(SmbInfo& info) {
// Функция if: выполняет свою часть работы.
    if (isLegacySmb1(info.dialect)) {
// Делаем следующую маленькую часть работы.
        info.issues << QStringLiteral(
// Делаем следующую маленькую часть работы.
            "Согласован устаревший SMBv1 (%1): протокол содержит известные уязвимости "
// Делаем следующую маленькую часть работы.
            "и не поддерживает современную защиту. Рекомендуется отключить SMBv1 "
// Делаем следующую маленькую часть работы.
            "и использовать SMB 2/3 с подписью и шифрованием.")
// Делаем следующую маленькую часть работы.
            .arg(info.dialect);
// Функция if: выполняет свою часть работы.
        if (info.dialect == QLatin1String("NT LM 0.12")) {
// Делаем следующую маленькую часть работы.
            info.issues << QStringLiteral(
// Делаем следующую маленькую часть работы.
                "NT LM 0.12 дополнительно подразумевает устаревшую LM/NTLM-аутентификацию: "
// Делаем следующую маленькую часть работы.
                "включите NTLMv2 и отключите передачу LM-хэшей.");
// На этом блок заканчивается.
        }
// На этом блок заканчивается.
    }
// На этом блок заканчивается.
}

// Запрос SMB1 NEGOTIATE (32-байтовый заголовок + список диалектов).
QByteArray buildNegotiate(quint16 port) {
// Запоминаем значение «dialects».
    QByteArray dialects;
// Функция for: выполняет свою часть работы.
    for (int i = 0; i < kDialectCount; ++i) {
// Запоминаем значение «len».
        const int len = static_cast<int>(std::strlen(kDialects[i]));
// Делаем следующую маленькую часть работы.
        dialects.append(kDialects[i], len);
// Делаем следующую маленькую часть работы.
        dialects.append('\0');
// На этом блок заканчивается.
    }
// Делаем следующую маленькую часть работы.
    dialects.append('\0'); // список завершается двойным нулём

// Запоминаем значение «msg».
    QByteArray msg;
// Делаем следующую маленькую часть работы.
    msg.reserve(32 + 2 + dialects.size());
// Делаем следующую маленькую часть работы.
    msg.append(char(0xFF));                       // Protocol
// Делаем следующую маленькую часть работы.
    msg.append('S'); msg.append('M'); msg.append('B');
// Делаем следующую маленькую часть работы.
    msg.append(char(0x72));                       // Command: SMB_COM_NEGOTIATE
// Делаем следующую маленькую часть работы.
    msg.append(char(0));                          // ErrorClass
// Делаем следующую маленькую часть работы.
    msg.append(char(0));                          // Reserved
// Делаем следующую маленькую часть работы.
    msg.append(char(0));                          // ErrorCode
// Делаем следующую маленькую часть работы.
    msg.append(char(0));                          // Flags
// Делаем следующую маленькую часть работы.
    msg.append(char(0x01)); msg.append(char(0x00)); // Flags2 = 0x0001 (UNICODE, LE)
// Делаем следующую маленькую часть работы.
    msg.append(char(0)); msg.append(char(0));     // PIDHigh
// Функция for: выполняет свою часть работы.
    for (int i = 0; i < 8; ++i) msg.append(char(0)); // Signature
// Делаем следующую маленькую часть работы.
    msg.append(char(0)); msg.append(char(0));     // Reserved
// Делаем следующую маленькую часть работы.
    msg.append(char(0)); msg.append(char(0));     // TID
// Делаем следующую маленькую часть работы.
    msg.append(char(0)); msg.append(char(0));     // PID
// Делаем следующую маленькую часть работы.
    msg.append(char(0)); msg.append(char(0));     // UID
// Делаем следующую маленькую часть работы.
    msg.append(char(0)); msg.append(char(0));     // MID
// Делаем следующую маленькую часть работы.
    msg.append(char(0));                          // WordCount = 0
// Запоминаем значение «byteCount».
    const int byteCount = dialects.size();
// Делаем следующую маленькую часть работы.
    msg.append(char(byteCount & 0xFF));
// Делаем следующую маленькую часть работы.
    msg.append(char((byteCount >> 8) & 0xFF));
// Делаем следующую маленькую часть работы.
    msg.append(dialects);

// Функция if: выполняет свою часть работы.
    if (port == 139) {
        // NetBIOS Session Service: тип 0x00 + 3-байтовая длина big-endian.
        QByteArray frame;
// Делаем следующую маленькую часть работы.
        frame.reserve(4 + msg.size());
// Запоминаем значение «n».
        const int n = msg.size();
// Делаем следующую маленькую часть работы.
        frame.append(char(0x00));
// Делаем следующую маленькую часть работы.
        frame.append(char((n >> 16) & 0xFF));
// Делаем следующую маленькую часть работы.
        frame.append(char((n >> 8) & 0xFF));
// Делаем следующую маленькую часть работы.
        frame.append(char(n & 0xFF));
// Делаем следующую маленькую часть работы.
        frame.append(msg);
// Возвращаем результат тому, кто вызвал функцию.
        return frame;
// На этом блок заканчивается.
    }
    // Прямой TCP (445): сеансового префикса нет, SMB-сообщение идёт сразу.
    return msg;
// На этом блок заканчивается.
}

// Запоминаем значение «parseResponse».
void parseResponse(const QByteArray& resp, SmbInfo& info) {
    // Некоторые серверы всё же присылают 4-байтовый префикс длины:
    // 0x00 + 3-байтовая длина big-endian, за ним идёт сам SMB-заголовок.
    int off = 0;
// Функция if: выполняет свою часть работы.
    if (resp.size() >= 5 && static_cast<unsigned char>(resp[0]) == 0x00) {
// Делаем следующую маленькую часть работы.
        const unsigned char marker = static_cast<unsigned char>(resp[4]);
// Функция if: выполняет свою часть работы.
        if (marker == 0xFF || marker == 0xFE) off = 4;
// На этом блок заканчивается.
    }
// Функция if: выполняет свою часть работы.
    if (off >= resp.size()) {
// Делаем следующую маленькую часть работы.
        info.error = QStringLiteral("Ответ SMB слишком короткий");
// Возвращаем результат тому, кто вызвал функцию.
        return;
// На этом блок заканчивается.
    }

// Делаем следующую маленькую часть работы.
    info.banner = printableText(resp, off);
// Функция if: выполняет свою часть работы.
    if (resp.size() < off + 5) {
// Делаем следующую маленькую часть работы.
        info.error = QStringLiteral("Ответ SMB слишком короткий");
// Возвращаем результат тому, кто вызвал функцию.
        return;
// На этом блок заканчивается.
    }

    // --- SMB1 NEGOTIATE response: 0xFF "SMB", команда 0x72, word count >= 13 ---
    if (static_cast<unsigned char>(resp[off]) == 0xFF &&
// Делаем следующую маленькую часть работы.
        resp.mid(off + 1, 3) == QByteArray("SMB") &&
// Делаем следующую маленькую часть работы.
        static_cast<unsigned char>(resp[off + 4]) == 0x72) {
// Функция if: выполняет свою часть работы.
        if (resp.size() < off + 34) {
// Делаем следующую маленькую часть работы.
            info.error = QStringLiteral("Усечённый ответ SMB1 NEGOTIATE");
// Возвращаем результат тому, кто вызвал функцию.
            return;
// На этом блок заканчивается.
        }
// Запоминаем значение «wordCount».
        const int wordCount = static_cast<unsigned char>(resp[off + 31]);
// Функция if: выполняет свою часть работы.
        if (wordCount < 13) {
// Делаем следующую маленькую часть работы.
            info.error = QStringLiteral("Некорректный ответ SMB1: word count = %1").arg(wordCount);
// Возвращаем результат тому, кто вызвал функцию.
            return;
// На этом блок заканчивается.
        }
        // Первый параметр ответа — DialectIndex (uint16, little-endian),
        // он идёт сразу после байта word count (смещение 32 в заголовке).
        const uint16_t idx = readLe16(resp, off + 32);
// Функция if: выполняет свою часть работы.
        if (idx >= static_cast<uint16_t>(kDialectCount)) {
// Делаем следующую маленькую часть работы.
            info.error = QStringLiteral("Индекс диалекта %1 вне диапазона").arg(idx);
// Возвращаем результат тому, кто вызвал функцию.
            return;
// На этом блок заканчивается.
        }
// Делаем следующую маленькую часть работы.
        info.dialect = QString::fromLatin1(kDialects[idx]);
// Делаем следующую маленькую часть работы.
        info.ok = true;
// Делаем следующую маленькую часть работы.
        const unsigned char errorClass = static_cast<unsigned char>(resp[off + 5]);
// Делаем следующую маленькую часть работы.
        const unsigned char errorCode = static_cast<unsigned char>(resp[off + 7]);
// Функция if: выполняет свою часть работы.
        if (errorClass || errorCode) {
// Делаем следующую маленькую часть работы.
            info.issues << QStringLiteral("Сервер вернул SMB-ошибку (class %1, code %2)")
// Делаем следующую маленькую часть работы.
                           .arg(errorClass).arg(errorCode);
// На этом блок заканчивается.
        }
// Функция addSecurityNotes: выполняет свою часть работы.
        addSecurityNotes(info);
// Возвращаем результат тому, кто вызвал функцию.
        return;
// На этом блок заканчивается.
    }

    // --- SMB2 NEGOTIATE response: 0xFE "SMB" ---
    if (static_cast<unsigned char>(resp[off]) == 0xFE &&
// Делаем следующую маленькую часть работы.
        resp.mid(off + 1, 3) == QByteArray("SMB")) {
        // По заданию DialectRevision читаем по смещению 72 от начала SMB2-сообщения.
        // Для совместимости с реальными серверами дополнительно проверяем
        // смещения из спецификации (67) и вариант с учётом 4-байтового префикса (71).
        uint16_t revision = 0;
// Запоминаем значение «haveRevision».
        bool haveRevision = false;
// Делаем следующую маленькую часть работы.
        const int candidates[] = {72, 67, 71, 68};
// Функция for: выполняет свою часть работы.
        for (int shift : candidates) {
// Функция if: выполняет свою часть работы.
            if (off + shift + 1 >= resp.size()) continue;
// Запоминаем значение «v».
            const uint16_t v = readLe16(resp, off + shift);
// Функция if: выполняет свою часть работы.
            if (isKnownSmb2(v)) { revision = v; haveRevision = true; break; }
// Функция if: выполняет свою часть работы.
            if (shift == 72 && !haveRevision) { revision = v; haveRevision = true; }
// На этом блок заканчивается.
        }
// Функция if: выполняет свою часть работы.
        if (!haveRevision) {
// Делаем следующую маленькую часть работы.
            info.error = QStringLiteral("Усечённый ответ SMB2 NEGOTIATE");
// Возвращаем результат тому, кто вызвал функцию.
            return;
// На этом блок заканчивается.
        }
// Делаем следующую маленькую часть работы.
        info.dialect = smb2DialectName(revision);
// Делаем следующую маленькую часть работы.
        info.ok = true;
// Функция addSecurityNotes: выполняет свою часть работы.
        addSecurityNotes(info);
// Возвращаем результат тому, кто вызвал функцию.
        return;
// На этом блок заканчивается.
    }

// Делаем следующую маленькую часть работы.
    info.error = QStringLiteral("Неизвестный формат ответа SMB");
// На этом блок заканчивается.
}

// На этом группа заканчивается.
} // namespace

// Запоминаем значение «negotiate».
SmbInfo negotiate(const QString& host, quint16 port, int timeoutMs, CancelFn cancelled) {
// Запоминаем значение «info».
    SmbInfo info;
// Запоминаем значение «stopped».
    const auto stopped = [&cancelled]() { return cancelled && cancelled(); };

// Функция if: выполняет свою часть работы.
    if (host.trimmed().isEmpty()) {
// Делаем следующую маленькую часть работы.
        info.error = QStringLiteral("Пустой хост");
// Возвращаем результат тому, кто вызвал функцию.
        return info;
// На этом блок заканчивается.
    }
// Функция if: выполняет свою часть работы.
    if (timeoutMs <= 0) timeoutMs = 1500;
// Функция if: выполняет свою часть работы.
    if (stopped()) {
// Делаем следующую маленькую часть работы.
        info.error = QStringLiteral("Операция отменена");
// Возвращаем результат тому, кто вызвал функцию.
        return info;
// На этом блок заканчивается.
    }

// Делаем следующую маленькую часть работы.
    socket_t s{};
// Проверяем, какие настройки включены.
#ifdef _WIN32
// Делаем следующую маленькую часть работы.
    s = INVALID_SOCKET;
// Проверяем, какие настройки включены.
#endif
// Функция if: выполняет свою часть работы.
    if (!pt::net::connectSocket(host.toStdString(), port, timeoutMs, s)) {
// Делаем следующую маленькую часть работы.
        info.error = QStringLiteral("Не удалось подключиться к %1:%2").arg(host).arg(port);
// Возвращаем результат тому, кто вызвал функцию.
        return info;
// На этом блок заканчивается.
    }
// Функция if: выполняет свою часть работы.
    if (stopped()) {
// Вызываем pt::net::closeSocket — делаем нужное действие.
        pt::net::closeSocket(s);
// Делаем следующую маленькую часть работы.
        info.error = QStringLiteral("Операция отменена");
// Возвращаем результат тому, кто вызвал функцию.
        return info;
// На этом блок заканчивается.
    }

// Запоминаем значение «request».
    const QByteArray request = buildNegotiate(port);
// Запоминаем значение «sent».
    int sent = 0;
// Функция while: выполняет свою часть работы.
    while (sent < request.size()) {
// Функция if: выполняет свою часть работы.
        if (stopped()) {
// Вызываем pt::net::closeSocket — делаем нужное действие.
            pt::net::closeSocket(s);
// Делаем следующую маленькую часть работы.
            info.error = QStringLiteral("Операция отменена");
// Возвращаем результат тому, кто вызвал функцию.
            return info;
// На этом блок заканчивается.
        }
// Запоминаем значение «n».
        const int n = ::send(s, request.constData() + sent,
// Делаем следующую маленькую часть работы.
                             static_cast<int>(request.size()) - sent, 0);
// Проверяем, какие настройки включены.
#ifdef _WIN32
// Функция if: выполняет свою часть работы.
        if (n == SOCKET_ERROR) {
// Проверяем, какие настройки включены.
#else
// Функция if: выполняет свою часть работы.
        if (n < 0) {
// Проверяем, какие настройки включены.
#endif
// Вызываем pt::net::closeSocket — делаем нужное действие.
            pt::net::closeSocket(s);
// Делаем следующую маленькую часть работы.
            info.error = QStringLiteral("Ошибка отправки SMB-запроса");
// Возвращаем результат тому, кто вызвал функцию.
            return info;
// На этом блок заканчивается.
        }
// Функция if: выполняет свою часть работы.
        if (n == 0) {
// Вызываем pt::net::closeSocket — делаем нужное действие.
            pt::net::closeSocket(s);
// Делаем следующую маленькую часть работы.
            info.error = QStringLiteral("Соединение закрыто при отправке SMB-запроса");
// Возвращаем результат тому, кто вызвал функцию.
            return info;
// На этом блок заканчивается.
        }
// Делаем следующую маленькую часть работы.
        sent += n;
// На этом блок заканчивается.
    }

    // Короткий таймаут приёма: отмена проверяется между чтениями, а не раз в 1.5 с.
    pt::net::setRecvTimeout(s, qBound(20, timeoutMs, 200));

// Запоминаем значение «response».
    QByteArray response;
// Запоминаем значение «timer».
    QElapsedTimer timer;
// Делаем следующую маленькую часть работы.
    timer.start();
// Запоминаем значение «chunk».
    std::vector<char> chunk(2048);
// Функция while: выполняет свою часть работы.
    while (timer.elapsed() < timeoutMs) {
// Функция if: выполняет свою часть работы.
        if (stopped()) {
// Вызываем pt::net::closeSocket — делаем нужное действие.
            pt::net::closeSocket(s);
// Делаем следующую маленькую часть работы.
            info.error = QStringLiteral("Операция отменена");
// Возвращаем результат тому, кто вызвал функцию.
            return info;
// На этом блок заканчивается.
        }
// Запоминаем значение «n».
        const int n = ::recv(s, chunk.data(), static_cast<int>(chunk.size()), 0);
// Проверяем, какие настройки включены.
#ifdef _WIN32
// Запоминаем значение «failed».
        const bool failed = (n == SOCKET_ERROR);
// Проверяем, какие настройки включены.
#else
// Запоминаем значение «failed».
        const bool failed = (n < 0);
// Проверяем, какие настройки включены.
#endif
// Функция if: выполняет свою часть работы.
        if (failed) {
// Функция if: выполняет свою часть работы.
            if (response.isEmpty()) continue; // таймаут — ждём до конца отведённого времени
// Прекращаем перебор и выходим.
            break;                            // данные уже есть, дальше читать нечего
// На этом блок заканчивается.
        }
// Функция if: выполняет свою часть работы.
        if (n == 0) break;                     // сервер закрыл соединение
// Делаем следующую маленькую часть работы.
        response.append(chunk.data(), n);
// Функция if: выполняет свою часть работы.
        if (response.size() >= 8192) break;    // защита от слишком большого ответа
// На этом блок заканчивается.
    }
// Вызываем pt::net::closeSocket — делаем нужное действие.
    pt::net::closeSocket(s);

// Функция if: выполняет свою часть работы.
    if (stopped()) {
// Делаем следующую маленькую часть работы.
        info.error = QStringLiteral("Операция отменена");
// Возвращаем результат тому, кто вызвал функцию.
        return info;
// На этом блок заканчивается.
    }
// Функция if: выполняет свою часть работы.
    if (response.isEmpty()) {
// Делаем следующую маленькую часть работы.
        info.error = QStringLiteral("Пустой ответ от SMB-сервера");
// Возвращаем результат тому, кто вызвал функцию.
        return info;
// На этом блок заканчивается.
    }
// Функция parseResponse: выполняет свою часть работы.
    parseResponse(response, info);
// Возвращаем результат тому, кто вызвал функцию.
    return info;
// На этом блок заканчивается.
}

// Запоминаем значение «toText».
QString toText(const SmbInfo& info) {
// Запоминаем значение «out».
    QString out;
// Функция if: выполняет свою часть работы.
    if (info.ok) {
// Делаем следующую маленькую часть работы.
        out = QStringLiteral("SMB: согласованный диалект — %1")
// Делаем следующую маленькую часть работы.
                  .arg(info.dialect.isEmpty() ? QStringLiteral("не определён") : info.dialect);
// Делаем следующую маленькую часть работы.
    } else {
// Делаем следующую маленькую часть работы.
        out = QStringLiteral("SMB: ошибка — %1")
// Делаем следующую маленькую часть работы.
                  .arg(info.error.isEmpty() ? QStringLiteral("неизвестная ошибка") : info.error);
// На этом блок заканчивается.
    }
// Функция if: выполняет свою часть работы.
    if (!info.banner.isEmpty()) out += QStringLiteral("\nОтвет: %1").arg(info.banner);
// Функция for: выполняет свою часть работы.
    for (const QString& issue : info.issues) out += QStringLiteral("\n[!] %1").arg(issue);
// Возвращаем результат тому, кто вызвал функцию.
    return out;
// На этом блок заканчивается.
}

// На этом группа заканчивается.
} // namespace pt::smb