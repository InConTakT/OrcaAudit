// Подключаем заголовок этого модуля.
#include "snmp.h"

// Подключаем массив байтов.
#include <QByteArray>
// Подключаем таймер.
#include <QElapsedTimer>
// Подключаем строковую константу.
#include <QLatin1String>
// Подключаем генератор случайных чисел.
#include <QRandomGenerator>
// Подключаем UDP-сокет.
#include <QUdpSocket>

// Подключаем алгоритмы.
#include <algorithm>
// Подключаем границы типов.
#include <climits>
// Подключаем числовые ограничения.
#include <limits>

// Открываем пространство имён SNMP.
namespace pt::snmp {
// Открываем внутреннее пространство имён.
namespace {

// Теги BER, используемые SNMPv1.
// Задаём номер целого типа.
constexpr quint8 kInteger = 0x02;
// Задаём номер строки байтов.
constexpr quint8 kOctetString = 0x04;
// Задаём номер пустого значения.
constexpr quint8 kNull = 0x05;
// Задаём номер адреса параметра.
constexpr quint8 kOid = 0x06;
// Задаём номер списка.
constexpr quint8 kSequence = 0x30;
// Задаём номер запроса.
constexpr quint8 kGetRequest = 0xA0;
// Задаём номер ответа.
constexpr quint8 kGetResponse = 0xA2;

// Прикладные типы SNMP, которые полезно вывести в читаемом виде.
// Задаём номер адреса.
constexpr quint8 kIpAddress = 0x40;
// Задаём номер счётчика.
constexpr quint8 kCounter32 = 0x41;
// Задаём номер меры.
constexpr quint8 kGauge32 = 0x42;
// Задаём номер времени.
constexpr quint8 kTimeTicks = 0x43;
// Задаём номер большого счётчика.
constexpr quint8 kCounter64 = 0x46;

// Добавление TLV: тег, длина (короткая или длинная форма BER) и значение.
// Объявляем функцию добавления блока.
void appendTlv(QByteArray& out, quint8 tag, const QByteArray& payload) {
// Записываем метку блока.
    out.append(static_cast<char>(tag));
// Считаем размер данных.
    const qsizetype n = payload.size();
// Проверяем короткую длину.
    if (n < 128) {
// Записываем короткую длину.
        out.append(static_cast<char>(static_cast<quint8>(n)));
// Делаем следующую маленькую часть работы.
    } else {
        // Длинная форма: 0x80 | количество байт длины, затем длина big-endian.
// Приводим размер к числу.
        quint64 v = static_cast<quint64>(n);
// Считаем число байт длины.
        int bytes = 0;
// Считаем байты до нуля.
        for (quint64 t = v; t > 0; t >>= 8) ++bytes;
// Записываем признак длинной формы.
        out.append(static_cast<char>(static_cast<quint8>(0x80 | bytes)));
// Функция for: выполняет свою часть работы.
        for (int i = bytes - 1; i >= 0; --i) {
// Записываем очередной байт длины.
            out.append(static_cast<char>(static_cast<quint8>((v >> (8 * i)) & 0xFF)));
// На этом блок заканчивается.
        }
// На этом блок заканчивается.
    }
// Записываем сами данные.
    out.append(payload);
// На этом блок заканчивается.
}

// Минимальное представление целого со знаком в дополнительном коде.
// Объявляем функцию записи целого числа.
QByteArray encodeInteger(qint64 value) {
// Готовим место для байтов.
    QByteArray body;
// Проверяем отрицательное число.
    const bool negative = value < 0;
// Берём модуль числа.
    quint64 v = negative ? (~static_cast<quint64>(value) + 1) : static_cast<quint64>(value);
// Пока есть байты, продолжаем.
    while (v > 0) {
// Вписываем байт в начало.
        body.prepend(static_cast<char>(static_cast<quint8>(v & 0xFF)));
// Сдвигаем число.
        v >>= 8;
// На этом блок заканчивается.
    }
// Для нуля записываем один байт.
    if (body.isEmpty()) body.append(char(0));
// Смотрим первый байт.
    const quint8 first = static_cast<quint8>(body.at(0));
// Добавляем ноль для положительного числа.
    if (!negative && (first & 0x80)) body.prepend(char(0));
// Добавляем единицы для отрицательного числа.
    if (negative && !(first & 0x80)) body.prepend(static_cast<char>(0xFF));
// Возвращаем результат тому, кто вызвал функцию.
    return body;
// На этом блок заканчивается.
}

// Кодирование одного подидентификатора OID в base-128.
// Объявляем функцию записи части адреса.
void appendBase128(quint64 value, QByteArray& out) {
// Готовим место для части.
    QByteArray part;
// Записываем младшие семь битов.
    part.append(static_cast<char>(static_cast<quint8>(value & 0x7F)));
// Сдвигаем число.
    value >>= 7;
// Пока есть ещё биты, продолжаем.
    while (value > 0) {
// Вписываем байт в начало.
        part.prepend(static_cast<char>(static_cast<quint8>(0x80 | (value & 0x7F))));
// Сдвигаем число.
        value >>= 7;
// На этом блок заканчивается.
    }
// Добавляем часть к результату.
    out.append(part);
// На этом блок заканчивается.
}

// Объявляем функцию разбора адреса.
bool encodeOid(const QString& oid, QByteArray& out) {
// Убираем лишние пробелы.
    const QString text = oid.trimmed();
// Проверяем пустую строку.
    if (text.isEmpty()) return false;
// Делим строку на части.
    const QStringList parts = text.split(QLatin1Char('.'));
// Проверяем число частей.
    if (parts.size() < 2) return false;

// Готовим список чисел.
    QVector<quint64> arcs;
// Функция for: выполняет свою часть работы.
    for (const QString& part : parts) {
// Проверяем пустую часть.
        if (part.isEmpty()) return false;
// Функция for: выполняет свою часть работы.
        for (const QChar ch : part) {
// Проверяем, что это цифра.
            if (!ch.isDigit()) return false;
// На этом блок заканчивается.
        }
// Готовим признак удачи.
        bool converted = false;
// Переводим часть в число.
        const quint64 v = part.toULongLong(&converted, 10);
// Проверяем удачу.
        if (!converted) return false;
// Записываем число в список.
        arcs.append(v);
// На этом блок заканчивается.
    }
// Готовим место для байтов.
    QByteArray body;
    // Первые две дуги кодируются одним числом: 40 * X + Y.
// Записываем первые две дуги вместе.
    appendBase128(40 * arcs.at(0) + arcs.at(1), body);
// Записываем остальные дуги.
    for (int i = 2; i < arcs.size(); ++i) appendBase128(arcs.at(i), body);
// Сохраняем результат.
    out = body;
// Возвращаем результат тому, кто вызвал функцию.
    return true;
// На этом блок заканчивается.
}

// Объявляем функцию чтения адреса.
QString decodeOid(const QByteArray& body, bool& ok) {
// Пока считаем, что не получилось.
    ok = false;
// Проверяем пустые байты.
    if (body.isEmpty()) return QString();

// Готовим список чисел.
    QVector<quint64> arcs;
// Начинаем с нуля.
    quint64 value = 0;
// Считаем байты одного числа.
    quint64 count = 0;
// Функция for: выполняет свою часть работы.
    for (const char raw : body) {
// Приводим байт к числу.
        const quint8 byte = static_cast<quint8>(raw);
// Проверяем, не вышло ли число за границу.
        if (value > (std::numeric_limits<quint64>::max() >> 7)) return QString();
// Добавляем семь битов.
        value = (value << 7) | (byte & 0x7F);
// Увеличиваем счётчик.
        ++count;
// Проверяем конец числа.
        if (!(byte & 0x80)) {
// Записываем число в список.
            arcs.append(value);
// Сбрасываем число.
            value = 0;
// Сбрасываем счётчик.
            count = 0;
// На этом блок заканчивается.
        }
// На этом блок заканчивается.
    }
// Проверяем незавершённый байт.
    if (count != 0 || arcs.isEmpty()) return QString(); // незавершённый байт

// Берём первое число.
    const quint64 first = arcs.takeFirst();
// Считаем первую дугу.
    const quint64 x = qMin<quint64>(first / 40, 2);
// Считаем вторую дугу.
    const quint64 y = first - x * 40;
// Готовим список частей.
    QStringList parts;
// Записываем первую дугу.
    parts.append(QString::number(x));
// Записываем вторую дугу.
    parts.append(QString::number(y));
// Записываем остальные дуги.
    for (const quint64 arc : arcs) parts.append(QString::number(arc));
// Отмечаем удачу.
    ok = true;
// Возвращаем результат тому, кто вызвал функцию.
    return parts.join(QLatin1Char('.'));
// На этом блок заканчивается.
}

// Описываем Tlv: что в нём лежит и что он делает.
struct Tlv {
// Записываем метку блока.
    quint8 tag = 0;
// Записываем начало данных.
    qsizetype valueOffset = 0;
// Записываем длину данных.
    qsizetype valueLength = 0;
// Записываем позицию после блока.
    qsizetype next = 0; // позиция после значения
// На этом описание заканчивается.
};

// Чтение одного TLV в пределах limit с проверкой всех границ.
// Объявляем функцию чтения блока.
bool readTlv(const QByteArray& packet, qsizetype pos, qsizetype limit, Tlv& out) {
// Проверяем границы пакета.
    if (pos < 0 || limit > packet.size() || pos > limit - 2) return false;

// Записываем метку блока.
    out.tag = static_cast<quint8>(packet.at(pos));
// Читаем байт длины.
    const quint8 lenByte = static_cast<quint8>(packet.at(pos + 1));
// Начинаем с нулевой длины.
    qsizetype length = 0;
// Считаем размер заголовка.
    qsizetype header = 2;

// Проверяем короткую длину.
    if ((lenByte & 0x80) == 0) {
// Берём длину из байта.
        length = lenByte;
// Делаем следующую маленькую часть работы.
    } else {
// Запоминаем значение «n».
        const int n = lenByte & 0x7F;
        // Длина 0x80 означает неопределённую форму — она не поддерживается.
// Проверяем число байт и границы.
        if (n == 0 || n > 4 || pos > limit - 2 - n) return false;
// Функция for: выполняет свою часть работы.
        for (int i = 0; i < n; ++i) {
// Проверяем, не вышло ли число за границу.
            if (length > (std::numeric_limits<qsizetype>::max() >> 8)) return false;
// Добавляем очередной байт длины.
            length = (length << 8) | static_cast<quint8>(packet.at(pos + 2 + i));
// На этом блок заканчивается.
        }
// Учитываем байты длины в заголовке.
        header = 2 + n;
// На этом блок заканчивается.
    }
// Проверяем, что данные помещаются.
    if (length > limit - pos - header) return false;

// Записываем начало данных.
    out.valueOffset = pos + header;
// Записываем длину данных.
    out.valueLength = length;
// Записываем позицию после блока.
    out.next = out.valueOffset + length;
// Возвращаем результат тому, кто вызвал функцию.
    return true;
// На этом блок заканчивается.
}

// Объявляем функцию чтения целого числа.
bool decodeInteger(const QByteArray& packet, const Tlv& tlv, qint64& value) {
// Проверяем метку и длину.
    if (tlv.tag != kInteger || tlv.valueLength < 1 || tlv.valueLength > 8) return false;
// Проверяем знак числа.
    const bool negative = (static_cast<quint8>(packet.at(tlv.valueOffset)) & 0x80) != 0;
// Готовим число с нужным знаком.
    quint64 u = negative ? std::numeric_limits<quint64>::max() : 0;
// Функция for: выполняет свою часть работы.
    for (qsizetype i = 0; i < tlv.valueLength; ++i) {
// Добавляем очередной байт.
        u = (u << 8) | static_cast<quint8>(packet.at(tlv.valueOffset + i));
// На этом блок заканчивается.
    }
// Записываем число в результат.
    value = static_cast<qint64>(u);
// Возвращаем результат тому, кто вызвал функцию.
    return true;
// На этом блок заканчивается.
}

// Объявляем функцию чтения положительного числа.
quint64 decodeUnsigned(const QByteArray& packet, const Tlv& tlv, bool& ok) {
// Проверяем длину числа.
    ok = tlv.valueLength >= 1 && tlv.valueLength <= 8;
// Если длина не подошла, возвращаем ноль.
    if (!ok) return 0;
// Начинаем с нуля.
    quint64 value = 0;
// Функция for: выполняет свою часть работы.
    for (qsizetype i = 0; i < tlv.valueLength; ++i) {
// Добавляем очередной байт.
        value = (value << 8) | static_cast<quint8>(packet.at(tlv.valueOffset + i));
// На этом блок заканчивается.
    }
// Возвращаем результат тому, кто вызвал функцию.
    return value;
// На этом блок заканчивается.
}

// Объявляем функцию описания ошибки.
QString errorStatusText(qint64 status, qint64 index) {
// Готовим текст ошибки.
    QString text;
// Смотрим код ошибки.
    switch (status) {
// Код 1: ответ слишком большой.
    case 1: text = QStringLiteral("слишком большой ответ (tooBig)"); break;
// Код 2: объект не найден.
    case 2: text = QStringLiteral("объект не найден (noSuchName)"); break;
// Код 3: значение не подходит.
    case 3: text = QStringLiteral("некорректное значение (badValue)"); break;
// Код 4: объект только для чтения.
    case 4: text = QStringLiteral("объект доступен только для чтения (readOnly)"); break;
// Код 5: общая ошибка агента.
    case 5: text = QStringLiteral("общая ошибка агента (genErr)"); break;
// Код 6: доступа нет.
    case 6: text = QStringLiteral("нет доступа (noAccess)"); break;
// Код 7: неверный тип.
    case 7: text = QStringLiteral("неверный тип (wrongType)"); break;
// Код 8: неверная длина.
    case 8: text = QStringLiteral("неверная длина (wrongLength)"); break;
// Код 9: неверный вид значения.
    case 9: text = QStringLiteral("неверное кодирование (wrongEncoding)"); break;
// Код 10: объект недоступен.
    case 10: text = QStringLiteral("объект не доступен (noCreation)"); break;
// Код 11: значение нельзя изменить.
    case 11: text = QStringLiteral("значение не может быть изменено (inconsistentValue)"); break;
// Код 12: ресурс недоступен.
    case 12: text = QStringLiteral("ресурс недоступен (resourceUnavailable)"); break;
// Код 13: не удалось зафиксировать значение.
    case 13: text = QStringLiteral("ошибка фиксации значения (commitFailed)"); break;
// Код 14: изменение отклонено.
    case 14: text = QStringLiteral("отклонено (undoFailed)"); break;
// Код 15: нет прав.
    case 15: text = QStringLiteral("нет прав (authorizationError)"); break;
// Код 16: объект не создать.
    case 16: text = QStringLiteral("объект не может быть создан (notWritable)"); break;
// Для остальных кодов пишем сам код.
    default: text = QString("код %1").arg(status); break;
// На этом блок заканчивается.
    }
// Собираем текст ошибки.
    QString result = QString("Ошибка SNMP-агента: %1").arg(text);
// Добавляем номер переменной.
    if (index > 0) result += QString(", переменная №%1").arg(index);
// Возвращаем результат тому, кто вызвал функцию.
    return result;
// На этом блок заканчивается.
}

// Объявляем функцию чтения значения.
void decodeValue(const QByteArray& packet, const Tlv& tlv,
// Перечисляем тип и значение.
                 QString& type, QString& value, bool& ok) {
// Пока считаем, что всё хорошо.
    ok = true;
// Смотрим метку значения.
    switch (tlv.tag) {
// Начинаем разбор целого числа.
    case kInteger: {
// Готовим число.
        qint64 number = 0;
// Если число не прочитано, уходим.
        if (!decodeInteger(packet, tlv, number)) { ok = false; return; }
// Записываем тип числа.
        type = QStringLiteral("INTEGER");
// Записываем само число.
        value = QString::number(number);
// Заканчиваем этот случай.
        break;
// На этом блок заканчивается.
    }
// Начинаем разбор строки байтов.
    case kOctetString: {
// Берём сами байты.
        const QByteArray raw = packet.mid(tlv.valueOffset, tlv.valueLength);
// Записываем тип строки.
        type = QStringLiteral("OCTET STRING");
// Пробуем прочитать как текст.
        const QString utf8 = QString::fromUtf8(raw);
// Проверяем, что текст подошёл.
        if (!utf8.contains(QChar(0xFFFD)) && !utf8.contains(QChar('\0'))) {
// Записываем текст.
            value = utf8;
// Заканчиваем этот случай.
            break;
// На этом блок заканчивается.
        }
        // Если UTF-8 не подошёл, пробуем однобайтовую кодировку Latin1.
// Готовим строку для простых символов.
        QString latin;
// Пока считаем, что все символы печатные.
        bool printable = true;
// Функция for: выполняет свою часть работы.
        for (const char ch : raw) {
// Приводим байт к числу.
            const quint8 byte = static_cast<quint8>(ch);
// Проверяем, что символ печатный.
            if (byte == 0 || (byte < 0x20 && byte != '\t' && byte != '\n' && byte != '\r')) {
// Отмечаем, что символ не подошёл.
                printable = false;
// Заканчиваем перебор.
                break;
// На этом блок заканчивается.
            }
// Добавляем символ в строку.
            latin.append(QChar(byte));
// На этом блок заканчивается.
        }
        // Настоящие двоичные данные показываем шестнадцатеричным дампом.
// Проверяем, что все символы печатные.
        if (printable) {
// Записываем простую строку.
            value = latin;
// Иначе показываем байты числами.
        } else {
// Переводим байты в шестнадцатеричный вид.
            const QByteArray hex = raw.toHex();
// Добавляем приставку 0x.
            value = QLatin1String("0x") + QString::fromLatin1(hex.constData(), hex.size());
// На этом блок заканчивается.
        }
// Заканчиваем этот случай.
        break;
// На этом блок заканчивается.
    }
// Разбираем пустое значение.
    case kNull:
// Проверяем, что длина равна нулю.
        if (tlv.valueLength != 0) ok = false;
// Записываем тип пустого значения.
        type = QStringLiteral("NULL");
// Записываем само значение.
        value = QStringLiteral("NULL");
// Заканчиваем этот случай.
        break;
// Начинаем разбор адреса параметра.
    case kOid: {
// Пока считаем, что не получилось.
        bool oidOk = false;
// Читаем адрес из байтов.
        const QString oid = decodeOid(packet.mid(tlv.valueOffset, tlv.valueLength), oidOk);
// Если адрес не прочитан, уходим.
        if (!oidOk) { ok = false; return; }
// Записываем тип адреса.
        type = QStringLiteral("OID");
// Записываем сам адрес.
        value = oid;
// Заканчиваем этот случай.
        break;
// На этом блок заканчивается.
    }
// Начинаем разбор адреса сети.
    case kIpAddress: {
// Проверяем, что байтов ровно четыре.
        if (tlv.valueLength != 4) { ok = false; return; }
// Записываем тип адреса сети.
        type = QStringLiteral("IpAddress");
// Собираем адрес из четырёх чисел.
        value = QString("%1.%2.%3.%4")
// Берём первый байт.
            .arg(static_cast<quint8>(packet.at(tlv.valueOffset)))
// Берём второй байт.
            .arg(static_cast<quint8>(packet.at(tlv.valueOffset + 1)))
// Берём третий байт.
            .arg(static_cast<quint8>(packet.at(tlv.valueOffset + 2)))
// Берём четвёртый байт.
            .arg(static_cast<quint8>(packet.at(tlv.valueOffset + 3)));
// Заканчиваем этот случай.
        break;
// На этом блок заканчивается.
    }
// Один из возможных вариантов.
    case kCounter32:
// Один из возможных вариантов.
    case kGauge32:
// Один из возможных вариантов.
    case kTimeTicks: {
// Запоминаем значение «numberOk».
        bool numberOk = false;
// Запоминаем значение «number».
        const quint64 number = decodeUnsigned(packet, tlv, numberOk);
// Функция if: выполняет свою часть работы.
        if (!numberOk) { ok = false; return; }
// Делаем следующую маленькую часть работы.
        type = tlv.tag == kCounter32 ? QStringLiteral("Counter32")
// Делаем следующую маленькую часть работы.
             : (tlv.tag == kGauge32 ? QStringLiteral("Gauge32") : QStringLiteral("TimeTicks"));
// Делаем следующую маленькую часть работы.
        value = QString::number(number);
// Прекращаем перебор и выходим.
        break;
// На этом блок заканчивается.
    }
// Один из возможных вариантов.
    case kCounter64: {
// Запоминаем значение «numberOk».
        bool numberOk = false;
// Запоминаем значение «number».
        const quint64 number = decodeUnsigned(packet, tlv, numberOk);
// Функция if: выполняет свою часть работы.
        if (!numberOk) { ok = false; return; }
// Делаем следующую маленькую часть работы.
        type = QStringLiteral("Counter64");
// Делаем следующую маленькую часть работы.
        value = QString::number(number);
// Прекращаем перебор и выходим.
        break;
// На этом блок заканчивается.
    }
// Если не подошёл ни один вариант.
    default: {
// Делаем следующую маленькую часть работы.
        type = QString("UNKNOWN(0x%1)").arg(tlv.tag, 2, 16, QChar('0'));
// Запоминаем значение «hex».
        const QByteArray hex = packet.mid(tlv.valueOffset, tlv.valueLength).toHex();
// Делаем следующую маленькую часть работы.
        value = QLatin1String("0x") + QString::fromLatin1(hex.constData(), hex.size());
// Прекращаем перебор и выходим.
        break;
// На этом блок заканчивается.
    }
// На этом блок заканчивается.
    }
// На этом блок заканчивается.
}

// Ожидание датаграммы с проверкой отмены и общим таймаутом.
bool waitForReply(QUdpSocket& sock, int timeoutMs, const CancelFn& cancelled, QString* error) {
// Функция if: выполняет свою часть работы.
    if (cancelled && cancelled()) {
// Делаем следующую маленькую часть работы.
        *error = QStringLiteral("Операция отменена");
// Возвращаем результат тому, кто вызвал функцию.
        return false;
// На этом блок заканчивается.
    }
// Запоминаем значение «timer».
    QElapsedTimer timer;
// Делаем следующую маленькую часть работы.
    timer.start();
// Функция while: выполняет свою часть работы.
    while (true) {
// Функция if: выполняет свою часть работы.
        if (cancelled && cancelled()) {
// Делаем следующую маленькую часть работы.
            *error = QStringLiteral("Операция отменена");
// Возвращаем результат тому, кто вызвал функцию.
            return false;
// На этом блок заканчивается.
        }
// Запоминаем значение «remain».
        const qint64 remain = static_cast<qint64>(timeoutMs) - timer.elapsed();
// Функция if: выполняет свою часть работы.
        if (remain <= 0) {
// Делаем следующую маленькую часть работы.
            *error = QStringLiteral("Тайм-аут ожидания ответа SNMP");
// Возвращаем результат тому, кто вызвал функцию.
            return false;
// На этом блок заканчивается.
        }
// Запоминаем значение «slice».
        const int slice = static_cast<int>(qMin<qint64>(remain, 50));
// Делаем следующую маленькую часть работы.
        sock.waitForReadyRead(slice);
// Функция if: выполняет свою часть работы.
        if (sock.hasPendingDatagrams()) return true;
// На этом блок заканчивается.
    }
// На этом блок заканчивается.
}

// На этом группа заканчивается.
} // namespace

// Запоминаем значение «get».
SnmpResult get(const QString& host, const QString& community, const QStringList& oids,
// Делаем следующую маленькую часть работы.
               quint16 port, int timeoutMs, CancelFn cancelled) {
// Запоминаем значение «res».
    SnmpResult res;
// Функция if: выполняет свою часть работы.
    if (cancelled && cancelled()) {
// Делаем следующую маленькую часть работы.
        res.error = QStringLiteral("Операция отменена");
// Возвращаем результат тому, кто вызвал функцию.
        return res;
// На этом блок заканчивается.
    }
// Функция if: выполняет свою часть работы.
    if (host.trimmed().isEmpty()) {
// Делаем следующую маленькую часть работы.
        res.error = QStringLiteral("Не задан адрес SNMP-агента");
// Возвращаем результат тому, кто вызвал функцию.
        return res;
// На этом блок заканчивается.
    }
// Функция if: выполняет свою часть работы.
    if (oids.isEmpty()) {
// Делаем следующую маленькую часть работы.
        res.error = QStringLiteral("Не заданы OID для запроса");
// Возвращаем результат тому, кто вызвал функцию.
        return res;
// На этом блок заканчивается.
    }
// Запоминаем значение «timeout».
    const int timeout = qMax(1, timeoutMs);

    // Кодирование varbind-ов: каждый OID со значением NULL.
    QByteArray varbinds;
// Функция for: выполняет свою часть работы.
    for (const QString& oid : oids) {
// Запоминаем значение «oidBody».
        QByteArray oidBody;
// Функция if: выполняет свою часть работы.
        if (!encodeOid(oid, oidBody)) {
// Делаем следующую маленькую часть работы.
            res.error = QString("Некорректный OID: %1").arg(oid);
// Возвращаем результат тому, кто вызвал функцию.
            return res;
// На этом блок заканчивается.
        }
// Запоминаем значение «varbind».
        QByteArray varbind;
// Функция appendTlv: выполняет свою часть работы.
        appendTlv(varbind, kOid, oidBody);
// Функция appendTlv: выполняет свою часть работы.
        appendTlv(varbind, kNull, QByteArray());
// Функция appendTlv: выполняет свою часть работы.
        appendTlv(varbinds, kSequence, varbind);
// На этом блок заканчивается.
    }

// Запоминаем значение «requestId».
    const qint32 requestId = QRandomGenerator::global()->bounded(1, INT_MAX);
// Запоминаем значение «pdu».
    QByteArray pdu;
// Функция appendTlv: выполняет свою часть работы.
    appendTlv(pdu, kInteger, encodeInteger(requestId));
// Функция appendTlv: выполняет свою часть работы.
    appendTlv(pdu, kInteger, encodeInteger(0)); // error-status
// Функция appendTlv: выполняет свою часть работы.
    appendTlv(pdu, kInteger, encodeInteger(0)); // error-index
// Функция appendTlv: выполняет свою часть работы.
    appendTlv(pdu, kSequence, varbinds);

// Запоминаем значение «messageBody».
    QByteArray messageBody;
// Функция appendTlv: выполняет свою часть работы.
    appendTlv(messageBody, kInteger, encodeInteger(0)); // version = SNMPv1
// Функция appendTlv: выполняет свою часть работы.
    appendTlv(messageBody, kOctetString, community.toUtf8());
// Функция appendTlv: выполняет свою часть работы.
    appendTlv(messageBody, kGetRequest, pdu);

// Запоминаем значение «request».
    QByteArray request;
// Функция appendTlv: выполняет свою часть работы.
    appendTlv(request, kSequence, messageBody);

// Запоминаем значение «sock».
    QUdpSocket sock;
// Делаем следующую маленькую часть работы.
    sock.connectToHost(host.trimmed(), port);
// Функция if: выполняет свою часть работы.
    if (sock.write(request.constData(), request.size()) != request.size()) {
// Делаем следующую маленькую часть работы.
        res.error = QString("Не удалось отправить SNMP-запрос: %1").arg(sock.errorString());
// Возвращаем результат тому, кто вызвал функцию.
        return res;
// На этом блок заканчивается.
    }
// Делаем следующую маленькую часть работы.
    sock.waitForBytesWritten(timeout);

// Запоминаем значение «waitError».
    QString waitError;
// Функция if: выполняет свою часть работы.
    if (!waitForReply(sock, timeout, cancelled, &waitError)) {
// Делаем следующую маленькую часть работы.
        res.error = waitError;
// Возвращаем результат тому, кто вызвал функцию.
        return res;
// На этом блок заканчивается.
    }
// Запоминаем значение «reply».
    const QByteArray reply = sock.readAll();
// Делаем следующую маленькую часть работы.
    sock.close();

// Функция if: выполняет свою часть работы.
    if (reply.isEmpty()) {
// Делаем следующую маленькую часть работы.
        res.error = QStringLiteral("Пустой ответ SNMP-агента");
// Возвращаем результат тому, кто вызвал функцию.
        return res;
// На этом блок заканчивается.
    }

// Запоминаем значение «ok».
    bool ok = false;
// Запоминаем значение «message».
    Tlv message;
// Функция if: выполняет свою часть работы.
    if (!readTlv(reply, 0, reply.size(), message) || message.tag != kSequence) {
// Делаем следующую маленькую часть работы.
        res.error = QStringLiteral("Некорректная структура ответа SNMP");
// Возвращаем результат тому, кто вызвал функцию.
        return res;
// На этом блок заканчивается.
    }

// Запоминаем значение «pos».
    qsizetype pos = message.valueOffset;
// Запоминаем значение «messageLimit».
    const qsizetype messageLimit = message.next;

// Запоминаем значение «versionTlv».
    Tlv versionTlv;
// Функция if: выполняет свою часть работы.
    if (!readTlv(reply, pos, messageLimit, versionTlv)) {
// Делаем следующую маленькую часть работы.
        res.error = QStringLiteral("Повреждён SNMP-ответ: отсутствует версия");
// Возвращаем результат тому, кто вызвал функцию.
        return res;
// На этом блок заканчивается.
    }
// Запоминаем значение «version».
    qint64 version = -1;
// Функция if: выполняет свою часть работы.
    if (!decodeInteger(reply, versionTlv, version)) {
// Делаем следующую маленькую часть работы.
        res.error = QStringLiteral("Ожидалось целое значение версии SNMP");
// Возвращаем результат тому, кто вызвал функцию.
        return res;
// На этом блок заканчивается.
    }
// Функция if: выполняет свою часть работы.
    if (version != 0) {
// Делаем следующую маленькую часть работы.
        res.error = QStringLiteral("Поддерживается только SNMPv1");
// Возвращаем результат тому, кто вызвал функцию.
        return res;
// На этом блок заканчивается.
    }
// Делаем следующую маленькую часть работы.
    pos = versionTlv.next;

// Запоминаем значение «communityTlv».
    Tlv communityTlv;
// Функция if: выполняет свою часть работы.
    if (!readTlv(reply, pos, messageLimit, communityTlv) || communityTlv.tag != kOctetString) {
// Делаем следующую маленькую часть работы.
        res.error = QStringLiteral("Ожидалась строка community в ответе SNMP");
// Возвращаем результат тому, кто вызвал функцию.
        return res;
// На этом блок заканчивается.
    }
// Делаем следующую маленькую часть работы.
    pos = communityTlv.next;

// Запоминаем значение «pduTlv».
    Tlv pduTlv;
// Функция if: выполняет свою часть работы.
    if (!readTlv(reply, pos, messageLimit, pduTlv)) {
// Делаем следующую маленькую часть работы.
        res.error = QStringLiteral("Повреждён SNMP-ответ: отсутствует PDU");
// Возвращаем результат тому, кто вызвал функцию.
        return res;
// На этом блок заканчивается.
    }
// Функция if: выполняет свою часть работы.
    if (pduTlv.tag != kGetResponse) {
// Делаем следующую маленькую часть работы.
        res.error = QString("Неожиданный тип PDU в ответе SNMP: 0x%1")
// Делаем следующую маленькую часть работы.
            .arg(pduTlv.tag, 2, 16, QChar('0'));
// Возвращаем результат тому, кто вызвал функцию.
        return res;
// На этом блок заканчивается.
    }
// Делаем следующую маленькую часть работы.
    pos = pduTlv.valueOffset;
// Запоминаем значение «pduLimit».
    const qsizetype pduLimit = pduTlv.next;

// Запоминаем значение «idTlv».
    Tlv idTlv;
// Функция if: выполняет свою часть работы.
    if (!readTlv(reply, pos, pduLimit, idTlv)) {
// Делаем следующую маленькую часть работы.
        res.error = QStringLiteral("Повреждён PDU SNMP: отсутствует идентификатор запроса");
// Возвращаем результат тому, кто вызвал функцию.
        return res;
// На этом блок заканчивается.
    }
// Запоминаем значение «responseId».
    qint64 responseId = -1;
// Функция if: выполняет свою часть работы.
    if (!decodeInteger(reply, idTlv, responseId)) {
// Делаем следующую маленькую часть работы.
        res.error = QStringLiteral("Некорректный идентификатор запроса SNMP");
// Возвращаем результат тому, кто вызвал функцию.
        return res;
// На этом блок заканчивается.
    }
// Функция if: выполняет свою часть работы.
    if (responseId != requestId) {
// Делаем следующую маленькую часть работы.
        res.error = QStringLiteral("Идентификатор запроса SNMP не совпадает");
// Возвращаем результат тому, кто вызвал функцию.
        return res;
// На этом блок заканчивается.
    }
// Делаем следующую маленькую часть работы.
    pos = idTlv.next;

// Запоминаем значение «statusTlv».
    Tlv statusTlv;
// Функция if: выполняет свою часть работы.
    if (!readTlv(reply, pos, pduLimit, statusTlv)) {
// Делаем следующую маленькую часть работы.
        res.error = QStringLiteral("Повреждён PDU SNMP: отсутствует код ошибки");
// Возвращаем результат тому, кто вызвал функцию.
        return res;
// На этом блок заканчивается.
    }
// Запоминаем значение «status».
    qint64 status = 0;
// Функция if: выполняет свою часть работы.
    if (!decodeInteger(reply, statusTlv, status)) {
// Делаем следующую маленькую часть работы.
        res.error = QStringLiteral("Некорректный код ошибки SNMP");
// Возвращаем результат тому, кто вызвал функцию.
        return res;
// На этом блок заканчивается.
    }
// Делаем следующую маленькую часть работы.
    pos = statusTlv.next;

// Запоминаем значение «indexTlv».
    Tlv indexTlv;
// Функция if: выполняет свою часть работы.
    if (!readTlv(reply, pos, pduLimit, indexTlv)) {
// Делаем следующую маленькую часть работы.
        res.error = QStringLiteral("Повреждён PDU SNMP: отсутствует индекс ошибки");
// Возвращаем результат тому, кто вызвал функцию.
        return res;
// На этом блок заканчивается.
    }
// Запоминаем значение «errorIndex».
    qint64 errorIndex = 0;
// Функция if: выполняет свою часть работы.
    if (!decodeInteger(reply, indexTlv, errorIndex)) {
// Делаем следующую маленькую часть работы.
        res.error = QStringLiteral("Некорректный индекс ошибки SNMP");
// Возвращаем результат тому, кто вызвал функцию.
        return res;
// На этом блок заканчивается.
    }
// Функция if: выполняет свою часть работы.
    if (status != 0) {
// Делаем следующую маленькую часть работы.
        res.error = errorStatusText(status, errorIndex);
// Возвращаем результат тому, кто вызвал функцию.
        return res;
// На этом блок заканчивается.
    }
// Делаем следующую маленькую часть работы.
    pos = indexTlv.next;

// Запоминаем значение «listTlv».
    Tlv listTlv;
// Функция if: выполняет свою часть работы.
    if (!readTlv(reply, pos, pduLimit, listTlv) || listTlv.tag != kSequence) {
// Делаем следующую маленькую часть работы.
        res.error = QStringLiteral("Ожидался список переменных SNMP");
// Возвращаем результат тому, кто вызвал функцию.
        return res;
// На этом блок заканчивается.
    }
// Делаем следующую маленькую часть работы.
    pos = listTlv.valueOffset;
// Запоминаем значение «listLimit».
    const qsizetype listLimit = listTlv.next;

// Функция while: выполняет свою часть работы.
    while (pos < listLimit) {
// Функция if: выполняет свою часть работы.
        if (cancelled && cancelled()) {
// Делаем следующую маленькую часть работы.
            res.error = QStringLiteral("Операция отменена");
// Возвращаем результат тому, кто вызвал функцию.
            return res;
// На этом блок заканчивается.
        }
// Запоминаем значение «varbind».
        Tlv varbind;
// Функция if: выполняет свою часть работы.
        if (!readTlv(reply, pos, listLimit, varbind) || varbind.tag != kSequence) {
// Делаем следующую маленькую часть работы.
            res.error = QStringLiteral("Некорректная переменная в ответе SNMP");
// Возвращаем результат тому, кто вызвал функцию.
            return res;
// На этом блок заканчивается.
        }
// Запоминаем значение «vp».
        qsizetype vp = varbind.valueOffset;
// Запоминаем значение «varbindLimit».
        const qsizetype varbindLimit = varbind.next;

// Запоминаем значение «oidTlv».
        Tlv oidTlv;
// Функция if: выполняет свою часть работы.
        if (!readTlv(reply, vp, varbindLimit, oidTlv) || oidTlv.tag != kOid) {
// Делаем следующую маленькую часть работы.
            res.error = QStringLiteral("Ожидался OID в переменной SNMP");
// Возвращаем результат тому, кто вызвал функцию.
            return res;
// На этом блок заканчивается.
        }
// Запоминаем значение «oidOk».
        bool oidOk = false;
// Запоминаем значение «oid».
        const QString oid = decodeOid(reply.mid(oidTlv.valueOffset, oidTlv.valueLength), oidOk);
// Функция if: выполняет свою часть работы.
        if (!oidOk) {
// Делаем следующую маленькую часть работы.
            res.error = QStringLiteral("Некорректный OID в ответе SNMP");
// Возвращаем результат тому, кто вызвал функцию.
            return res;
// На этом блок заканчивается.
        }
// Делаем следующую маленькую часть работы.
        vp = oidTlv.next;

// Запоминаем значение «valueTlv».
        Tlv valueTlv;
// Функция if: выполняет свою часть работы.
        if (!readTlv(reply, vp, varbindLimit, valueTlv)) {
// Делаем следующую маленькую часть работы.
            res.error = QStringLiteral("Отсутствует значение в переменной SNMP");
// Возвращаем результат тому, кто вызвал функцию.
            return res;
// На этом блок заканчивается.
        }
// Функция if: выполняет свою часть работы.
        if (valueTlv.next != varbindLimit) {
// Делаем следующую маленькую часть работы.
            res.error = QStringLiteral("Лишние данные в переменной SNMP");
// Возвращаем результат тому, кто вызвал функцию.
            return res;
// На этом блок заканчивается.
        }

// Запоминаем значение «item».
        SnmpValue item;
// Делаем следующую маленькую часть работы.
        item.oid = oid;
// Функция decodeValue: выполняет свою часть работы.
        decodeValue(reply, valueTlv, item.type, item.value, ok);
// Функция if: выполняет свою часть работы.
        if (!ok) {
// Делаем следующую маленькую часть работы.
            res.error = QStringLiteral("Некорректное значение в ответе SNMP");
// Возвращаем результат тому, кто вызвал функцию.
            return res;
// На этом блок заканчивается.
        }
// Делаем следующую маленькую часть работы.
        res.values.append(item);
// Делаем следующую маленькую часть работы.
        pos = varbind.next;
// На этом блок заканчивается.
    }

// Делаем следующую маленькую часть работы.
    res.ok = true;
// Возвращаем результат тому, кто вызвал функцию.
    return res;
// На этом блок заканчивается.
}

// На этом группа заканчивается.
} // namespace pt::snmp