// Подключаем описание функции из нашего заголовочного файла.
#include "tls.h"

// Подключаем работу с датами.
#include <QDateTime>
// Подключаем чтение имён перечислений.
#include <QMetaEnum>
// Подключаем список с повторяющимися ключами.
#include <QMultiMap>
// Подключаем тип сертификата.
#include <QSslCertificate>
// Подключаем тип шифра.
#include <QSslCipher>
// Подключаем защищённый сокет.
#include <QSslSocket>

// Собираем код проверки TLS в отдельную группу.
namespace pt::tls {
// Собираем вспомогательные функции в отдельную группу.
namespace {

// Перечисления TlsV1_0 / TlsV1_1 и DTLSv1_0 объявлены устаревшими в Qt 6.3,
// но используются намеренно: по ним определяется устаревшая версия протокола.
// Проверяем, какой компилятор нас собирает.
// Проверяем, какие настройки включены.
#if defined(__GNUC__)
// Сохраняем текущие настройки предупреждений.
#pragma GCC diagnostic push
// Не ругаемся на устаревшие имена протоколов.
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
// Если компилятор другой, берём его настройки.
// Проверяем, какие настройки включены.
#elif defined(_MSC_VER)
// Сохраняем текущие настройки предупреждений.
#pragma warning(push)
// Не ругаемся на устаревшие имена протоколов.
#pragma warning(disable : 4996)
// Проверяем, какие настройки включены.
#endif

// Возвращает имя протокола и флаг устаревшей версии (ниже TLS 1.2).
// Узнаём имя протокола и его возраст.
QString protocolName(QSsl::SslProtocol proto, bool* outdated)
// Начинаем блок.
{
    // Сначала считаем версию нормальной.
    if (outdated) *outdated = false;
    // Смотрим, какая версия передана.
    switch (proto) {
    // Если это TLS 1.0...
    case QSsl::TlsV1_0:
        // Отмечаем старую версию.
        if (outdated) *outdated = true;
// Возвращаем результат тому, кто вызвал функцию.
        return QStringLiteral("TLSv1.0");
    // Если это TLS 1.1...
    case QSsl::TlsV1_1:
        // Отмечаем старую версию.
        if (outdated) *outdated = true;
// Возвращаем результат тому, кто вызвал функцию.
        return QStringLiteral("TLSv1.1");
    // Если это TLS 1.2...
    case QSsl::TlsV1_2:
// Возвращаем результат тому, кто вызвал функцию.
        return QStringLiteral("TLSv1.2");
    // Если это TLS 1.3...
    case QSsl::TlsV1_3:
// Возвращаем результат тому, кто вызвал функцию.
        return QStringLiteral("TLSv1.3");
    // Если разрешены версии от 1.0...
    case QSsl::TlsV1_0OrLater:
    // ...или любые версии...
    case QSsl::AnyProtocol:
// Возвращаем результат тому, кто вызвал функцию.
        return QStringLiteral("TLSv1.0+");
    // Если разрешены версии от 1.1...
    case QSsl::TlsV1_1OrLater:
// Возвращаем результат тому, кто вызвал функцию.
        return QStringLiteral("TLSv1.1+");
    // Если разрешены версии от 1.2...
    case QSsl::TlsV1_2OrLater:
    // ...или только безопасные версии...
    case QSsl::SecureProtocols:
// Возвращаем результат тому, кто вызвал функцию.
        return QStringLiteral("TLSv1.2+");
    // Если разрешены версии от 1.3...
    case QSsl::TlsV1_3OrLater:
// Возвращаем результат тому, кто вызвал функцию.
        return QStringLiteral("TLSv1.3+");
    // Если это DTLS 1.0...
    case QSsl::DtlsV1_0:
    // ...или версии от него...
    case QSsl::DtlsV1_0OrLater:
        // Отмечаем старую версию.
        if (outdated) *outdated = true;
// Возвращаем результат тому, кто вызвал функцию.
        return QStringLiteral("DTLSv1.0");
    // Если это DTLS 1.2...
    case QSsl::DtlsV1_2:
    // ...или версии от него...
    case QSsl::DtlsV1_2OrLater:
// Возвращаем результат тому, кто вызвал функцию.
        return QStringLiteral("DTLSv1.2");
    // Если версия неизвестна...
    case QSsl::UnknownProtocol:
    // ...или значение не описано...
    default:
        // Выходим из проверки.
        break;
// На этом блок заканчивается.
    }
    // SslV2 / SslV3 есть в старых версиях Qt, но отсутствуют в Qt 6,
    // поэтому определяем их по имени через мета-перечисление.
    // Узнаём имя версии по списку известных значений.
    const QString key = QString::fromLatin1(
        // Читаем имя из перечисления.
        QMetaEnum::fromType<QSsl::SslProtocol>().key(static_cast<int>(proto)));
    // Проверяем, не старый ли это SSL.
    if (key.contains(QStringLiteral("SslV2"), Qt::CaseInsensitive) ||
        // Проверяем ещё одну старую версию.
        key.contains(QStringLiteral("SslV3"), Qt::CaseInsensitive)) {
        // Отмечаем старую версию.
        if (outdated) *outdated = true;
// На этом блок заканчивается.
    }
// Возвращаем результат тому, кто вызвал функцию.
    return key.isEmpty() ? QStringLiteral("Unknown") : key;
// На этом блок заканчивается.
}

// Проверяем, какой компилятор нас собирает.
// Проверяем, какие настройки включены.
#if defined(__GNUC__)
// Готовим файл к сборке.
#pragma GCC diagnostic pop
// Если компилятор другой, делаем то же для него.
// Проверяем, какие настройки включены.
#elif defined(_MSC_VER)
// Готовим файл к сборке.
#pragma warning(pop)
// Проверяем, какие настройки включены.
#endif

// Только DNS-имена и IP-адреса из SAN (e-mail нас не интересует).
// Собираем имена сайтов и адреса из сертификата.
QStringList sanNames(const QSslCertificate& cert)
// Начинаем блок.
{
    // Готовим пустой список результатов.
    QStringList out;
    // Читаем все дополнительные имена сертификата.
    const QMultiMap<QSsl::AlternativeNameEntryType, QString> names = cert.subjectAlternativeNames();
// Функция for: выполняет свою часть работы.
    for (auto it = names.cbegin(); it != names.cend(); ++it) {
        // Берём только имена сайтов и адреса.
        if (it.key() != QSsl::DnsEntry && it.key() != QSsl::IpAddressEntry) continue;
        // Убираем лишние пробелы вокруг имени.
        const QString value = it.value().trimmed();
        // Записываем имя, если оно новое.
        if (!value.isEmpty() && !out.contains(value, Qt::CaseInsensitive)) out.append(value);
// На этом блок заканчивается.
    }
// Возвращаем результат тому, кто вызвал функцию.
    return out;
// На этом блок заканчивается.
}

// Простое сравнение имени хоста с именем из сертификата (без регулярных выражений).
// Сравниваем имя сайта с именем из сертификата.
bool nameMatches(const QString& host, const QString& name)
// Начинаем блок.
{
    // Приводим имя сайта к одному виду.
    const QString h = host.trimmed().toLower();
    // Приводим имя сертификата к одному виду.
    QString n = name.trimmed().toLower();
    // Если хоть одно имя пустое, совпадения нет.
    if (h.isEmpty() || n.isEmpty()) return false;
    // Убираем звёздочку в начале имени.
    if (n.startsWith(QStringLiteral("*."))) n = n.mid(2); // поддомен по wildcard
    // Если после этого имя пустое, совпадения нет.
    if (n.isEmpty()) return false;
// Возвращаем результат тому, кто вызвал функцию.
    return h == n || h.endsWith(QStringLiteral(".") + n);
// На этом блок заканчивается.
}

// В Qt 6 нет отдельного метода signatureAlgorithm(): ищем слабую подпись в toText().
// Ищем слабую подпись в тексте сертификата.
bool weakSignature(const QSslCertificate& cert)
// Начинаем блок.
{
    // Читаем сертификат как обычный текст.
    const QString text = cert.toText();
    // Начинаем поиск с самого начала.
    int pos = 0;
    // Будем искать до конца текста.
    while (true) {
        // Ищем строку с названием подписи.
        pos = text.indexOf(QStringLiteral("signature algorithm"), pos, Qt::CaseInsensitive);
        // Если больше ничего не найдено, выходим.
        if (pos < 0) break;
        // Ищем конец этой строки.
        int end = text.indexOf(QLatin1Char('\n'), pos);
        // Если конца нет, берём конец текста.
        if (end < 0) end = text.size();
        // Если строка пустая, выходим.
        if (end <= pos) break;
        // Берём одну строку и приводим её к нижнему регистру.
        const QString line = text.mid(pos, end - pos).toLower();
        // Если там написано MD5 или SHA1, подпись слабая.
        if (line.contains(QStringLiteral("md5")) || line.contains(QStringLiteral("sha1"))) return true;
        // Продолжаем поиск со следующей строки.
        pos = end;
// На этом блок заканчивается.
    }
// Возвращаем результат тому, кто вызвал функцию.
    return false;
// На этом блок заканчивается.
}

// Переводим дату в понятный текст.
QString isoDate(const QDateTime& dt)
// Начинаем блок.
{
// Возвращаем результат тому, кто вызвал функцию.
    return dt.isValid() ? dt.toString(Qt::ISODate) : QString();
// На этом блок заканчивается.
}

// Берём первое имя из списка или пустоту.
QString firstOrEmpty(const QStringList& values)
// Начинаем блок.
{
// Возвращаем результат тому, кто вызвал функцию.
    return values.isEmpty() ? QString() : values.first();
// На этом блок заканчивается.
}

// Заполняем поля из сертификата, ничего не отправляя в сеть.
// Записываем данные сертификата в результат.
void fillCertificate(TlsInfo& info, const QSslCertificate& cert)
// Начинаем блок.
{
    // Берём имя владельца.
    info.subject = cert.subjectDisplayName();
    // Если имени нет, берём его из сертификата.
    if (info.subject.isEmpty()) info.subject = firstOrEmpty(cert.subjectInfo(QSslCertificate::CommonName));
    // Берём имя издателя.
    info.issuer = cert.issuerDisplayName();
    // Если имени нет, берём организацию.
    if (info.issuer.isEmpty()) info.issuer = firstOrEmpty(cert.issuerInfo(QSslCertificate::Organization));
    // Записываем серийный номер.
    info.serial = QString::fromLatin1(cert.serialNumber().toHex());
    // Записываем дату начала действия.
    info.validFrom = isoDate(cert.effectiveDate());
    // Записываем дату окончания действия.
    info.validTo = isoDate(cert.expiryDate());
    // Записываем дополнительные имена.
    info.san = sanNames(cert);
// На этом блок заканчивается.
}

// Формируем список проблем безопасности на русском языке.
// Собираем найденные проблемы в один список.
void collectIssues(TlsInfo& info, const QSslCertificate& cert, const QString& host, bool outdated)
// Начинаем блок.
{
    // Если версия старая, добавляем проблему.
    if (outdated) info.issues.append(QStringLiteral("Устаревшая версия TLS (ниже 1.2)"));
    // Проверяем, получили ли сертификат.
    if (cert.isNull()) {
        // Записываем, что сертификата нет.
        info.issues.append(QStringLiteral("Сертификат сервера не получен"));
        // Больше проверять нечего.
        return;
// На этом блок заканчивается.
    }

    // Проверяем, не подписал ли сертификат себя сам.
    if (cert.isSelfSigned()) info.issues.append(QStringLiteral("Самоподписанный сертификат"));

    // Узнаём текущее время.
    const QDateTime now = QDateTime::currentDateTime();
    // Берём дату начала действия.
    const QDateTime from = cert.effectiveDate();
    // Берём дату окончания действия.
    const QDateTime to = cert.expiryDate();
    // Проверяем, не истёк ли срок.
    if (to.isValid() && to < now) info.issues.append(QStringLiteral("Срок действия сертификата истёк"));
    // Проверяем, не рано ли он ещё действует.
    if (from.isValid() && from > now) info.issues.append(QStringLiteral("Сертификат ещё не вступил в силу"));
    // Проверяем подпись.
    if (weakSignature(cert)) info.issues.append(QStringLiteral("Слабый алгоритм подписи (MD5 или SHA1)"));

    // Если альтернативных имён нет, добавляем проблему.
    if (info.san.isEmpty()) {
        // Записываем, что альтернативных имён нет.
        info.issues.append(QStringLiteral("Отсутствуют альтернативные имена (SAN)"));
// На этом блок заканчивается.
    }
    // Пока считаем, что имя не совпало.
    bool matched = false;
// Функция for: выполняет свою часть работы.
    for (const QString& name : info.san) {
        // Если имя подходит, запоминаем это и выходим.
        if (nameMatches(host, name)) { matched = true; break; }
// На этом блок заканчивается.
    }
    // Если имени нет, проверяем обычное имя владельца.
    if (!matched) {
        // Берём все имена владельца.
        const QStringList cn = cert.subjectInfo(QSslCertificate::CommonName);
// Функция for: выполняет свою часть работы.
        for (const QString& name : cn) {
            // Если имя подходит, запоминаем это и выходим.
            if (nameMatches(host, name)) { matched = true; break; }
// На этом блок заканчивается.
        }
// На этом блок заканчивается.
    }
    // Если имя так и не подошло, добавляем проблему.
    if (!matched) info.issues.append(QStringLiteral("Имя хоста не совпадает с SAN/CN сертификата"));
// На этом блок заканчивается.
}

// На этом группа заканчивается.
} // namespace

// Проверяем сертификат сервера.
TlsInfo inspect(const QString& host, int port, int timeoutMs, CancelFn cancelled)
// Начинаем блок.
{
    // Готовим пустой результат.
    TlsInfo info;
    // Проверяем, задан ли хост.
    if (host.trimmed().isEmpty()) {
        // Записываем ошибку.
        info.error = QStringLiteral("Не задан хост");
// Возвращаем результат тому, кто вызвал функцию.
        return info;
// На этом блок заканчивается.
    }
    // Проверяем номер порта.
    if (port < 1 || port > 65535) {
        // Записываем ошибку.
        info.error = QStringLiteral("Некорректный номер порта");
// Возвращаем результат тому, кто вызвал функцию.
        return info;
// На этом блок заканчивается.
    }
    // Проверяем, не отменили ли проверку.
    if (cancelled && cancelled()) {
        // Записываем ошибку.
        info.error = QStringLiteral("Проверка отменена");
// Возвращаем результат тому, кто вызвал функцию.
        return info;
// На этом блок заканчивается.
    }

    // Проверяем, есть ли в Qt поддержка SSL.
// Проверяем, какие настройки включены.
#ifdef QT_NO_SSL
    // Записываем, что поддержки нет.
    info.error = QStringLiteral("Qt собрана без поддержки SSL/TLS");
// Возвращаем результат тому, кто вызвал функцию.
    return info;
// Если поддержка есть, проверяем сервер.
// Проверяем, какие настройки включены.
#else
// Запоминаем значение «socket».
    QSslSocket socket;
    // Цепочка проверяется вручную по полям сертификата, поэтому VerifyNone.
    // Не проверяем цепочку автоматически.
    socket.setPeerVerifyMode(QSslSocket::VerifyNone);
    // Не прерываем handshake на SSL-ошибках: сертификат нужно прочитать даже при них.
    // Не останавливаемся из-за ошибок SSL.
    socket.ignoreSslErrors();
    // Подключаемся к серверу.
    socket.connectToHostEncrypted(host, static_cast<quint16>(port));
    // Ждём окончания handshake.
    if (!socket.waitForEncrypted(qMax(1, timeoutMs))) {
        // Записываем сообщение об ошибке.
        info.error = socket.errorString();
        // Если ошибка пустая, придумываем свою.
        if (info.error.isEmpty()) info.error = QStringLiteral("TLS-handshake не завершён");
// На этом блок заканчивается.
    }
    // Отмена проверяется до и после блокирующего handshake (Qt не даёт прервать waitForEncrypted).
    // Проверяем отмену ещё раз.
    if (cancelled && cancelled()) {
        // Записываем ошибку.
        info.error = QStringLiteral("Проверка отменена");
// Возвращаем результат тому, кто вызвал функцию.
        return info;
// На этом блок заканчивается.
    }

    // Считаем версию нормальной.
    bool outdated = false;
    // Узнаём имя протокола.
    info.protocol = protocolName(socket.protocol(), &outdated);
    // Берём шифр соединения.
    const QSslCipher cipher = socket.sessionCipher();
    // Если шифр есть, записываем его имя.
    if (!cipher.isNull()) info.cipher = cipher.name();

    // Берём сертификат сервера.
    const QSslCertificate cert = socket.peerCertificate();
    // Отмечаем, что сертификат получен.
    info.ok = !cert.isNull();
    // Записываем данные сертификата.
    if (info.ok) fillCertificate(info, cert);
    // Собираем найденные проблемы.
    collectIssues(info, cert, host, outdated);
// Возвращаем результат тому, кто вызвал функцию.
    return info;
// Проверяем, какие настройки включены.
#endif
// На этом блок заканчивается.
}

// Собираем понятный текст с результатом проверки.
QString toText(const TlsInfo& info)
// Начинаем блок.
{
    // Готовим пустой список строк.
    QStringList lines;
    // Записываем заголовок.
    lines.append(QStringLiteral("Проверка TLS:"));
    // Записываем, получили сертификат или нет.
    lines.append(QStringLiteral("  Статус: ") +
                 // Берём нужное слово в зависимости от результата.
                 (info.ok ? QStringLiteral("сертификат получен") : QStringLiteral("сертификат не получен")));
    // Если была ошибка, записываем её.
    if (!info.error.isEmpty()) lines.append(QStringLiteral("  Ошибка: ") + info.error);
    // Записываем название протокола.
    lines.append(QStringLiteral("  Протокол: ") +
                 // Если протокол неизвестен, пишем это слово.
                 (info.protocol.isEmpty() ? QStringLiteral("неизвестно") : info.protocol));
    // Если шифр известен, записываем его.
    if (!info.cipher.isEmpty()) lines.append(QStringLiteral("  Шифр: ") + info.cipher);
    // Если известен владелец, записываем его.
    if (!info.subject.isEmpty()) lines.append(QStringLiteral("  Владелец: ") + info.subject);
    // Если известен издатель, записываем его.
    if (!info.issuer.isEmpty()) lines.append(QStringLiteral("  Издатель: ") + info.issuer);
    // Если есть серийный номер, записываем его.
    if (!info.serial.isEmpty()) lines.append(QStringLiteral("  Серийный номер: ") + info.serial);
    // Записываем дату начала действия.
    if (!info.validFrom.isEmpty()) lines.append(QStringLiteral("  Действителен с: ") + info.validFrom);
    // Записываем дату окончания действия.
    if (!info.validTo.isEmpty()) lines.append(QStringLiteral("  Действителен до: ") + info.validTo);
    // Записываем дополнительные имена через запятую.
    if (!info.san.isEmpty()) lines.append(QStringLiteral("  SAN: ") + info.san.join(QStringLiteral(", ")));
    // Проверяем, нашлись ли проблемы.
    if (info.issues.isEmpty()) {
        // Записываем, что проблем нет.
        lines.append(QStringLiteral("  Проблемы не обнаружены"));
// Делаем следующую маленькую часть работы.
    } else {
        // Записываем заголовок списка проблем.
        lines.append(QStringLiteral("  Обнаруженные проблемы:"));
// Функция for: выполняет свою часть работы.
        for (const QString& issue : info.issues) lines.append(QStringLiteral("    - ") + issue);
// На этом блок заканчивается.
    }
// Возвращаем результат тому, кто вызвал функцию.
    return lines.join(QLatin1Char('\n'));
// На этом блок заканчивается.
}

// На этом группа заканчивается.
} // namespace pt::tls