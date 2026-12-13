// Говорим компилятору: включать этот файл только один раз.
#pragma once

// Подключаем строки Qt.
#include <QString>
// Подключаем списки строк Qt.
#include <QStringList>
// Подключаем контейнер-список Qt.
#include <QVector>

// Подключаем хранимые функции (для отмены операции).
#include <functional>

// Открываем пространство имён DNS-запросов pt::dns.
namespace pt::dns {

// Одна запись из секции answer ответа DNS.
struct DnsRecord {
// Запоминаем значение «type».
    QString type;   // текстовый тип записи: A, AAAA, CNAME, MX, TXT, NS, SOA, PTR
// Запоминаем значение «name».
    QString name;   // имя владельца записи (с учётом сжатия имён)
// Запоминаем значение «value».
    QString value;  // форматированное содержимое RDATA
    // Время жизни записи в секундах.
    quint32 ttl = 0;
// На этом описание заканчивается.
};
// На этом блок заканчивается.

// Итог всего запроса: успех, ошибка и найденные записи.
struct DnsResult {
    // Признак того, что запрос прошёл успешно.
    bool ok = false;
// Запоминаем значение «error».
    QString error;              // описание ошибки на русском языке
// Запоминаем значение «records».
    QVector<DnsRecord> records; // записи, удалось ли разобрать до ошибки
// На этом описание заканчивается.
};
// На этом блок заканчивается.

// Тип функции, которая сообщает об отмене операции.
using CancelFn = std::function<bool()>;

// Рекурсивный DNS-запрос по UDP к указанному серверу (порт 53).
DnsResult query(const QString& domain, const QString& type = "A",
// Запоминаем значение «server».
                const QString& server = "8.8.8.8", int timeoutMs = 1500,
// Запоминаем значение «cancelled».
                CancelFn cancelled = nullptr);

// Типы записей, поддерживаемые парсером.
QStringList supportedTypes();

// На этом группа заканчивается.
} // namespace pt::dns