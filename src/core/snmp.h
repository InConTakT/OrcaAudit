// Файл описания запросов SNMP.
#pragma once

// Подключаем строковый тип Qt.
#include <QString>
// Подключаем список строк.
#include <QStringList>
// Подключаем массив Qt.
#include <QVector>

// Подключаем функцию для отмены.
#include <functional>

// Открываем пространство имён SNMP.
namespace pt::snmp {

// Одно звено (varbind) из ответа SNMP-агента.
struct SnmpValue {
// Записываем адрес параметра.
    QString oid;   // OID в виде "1.3.6.1..."
// Записываем тип значения.
    QString type;  // BER-тип значения: INTEGER, OCTET STRING, NULL, OID и др.
// Записываем само значение текстом.
    QString value; // текстовое представление значения
// На этом описание заканчивается.
};

// Описываем SnmpResult: что в нём лежит и что он делает.
struct SnmpResult {
// Признак успешного ответа.
    bool ok = false;
// Текст ошибки, если она была.
    QString error;             // описание ошибки на русском языке
// Список полученных значений.
    QVector<SnmpValue> values;
// На этом описание заканчивается.
};

// Тип функции проверки отмены.
using CancelFn = std::function<bool()>;

// Минимальный SNMPv1 GetRequest по UDP. Community передаётся открытым текстом.
// Объявляем функцию запроса к агенту.
SnmpResult get(const QString& host, const QString& community = "public",
// Перечисляем адреса параметров по умолчанию.
               const QStringList& oids = {"1.3.6.1.2.1.1.1.0", "1.3.6.1.2.1.1.5.0", "1.3.6.1.2.1.1.6.0"},
// Задаём порт, время ожидания и отмену.
               quint16 port = 161, int timeoutMs = 1500, CancelFn cancelled = nullptr);

// На этом группа заканчивается.
} // namespace pt::snmp