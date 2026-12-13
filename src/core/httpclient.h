// Подсказываем компилятору не подключать файл дважды.
#pragma once

// Подключаем строку Qt.
#include <QString>

// Подключаем набор байтов Qt.
#include <QByteArray>

// Объявляем пространство имён HTTP.
namespace pt::http {

// Описываем Response: что в нём лежит и что он делает.
struct Response {
    // Храним сырые байты ответа.
    QByteArray raw;
    // Храним текст ошибки.
    QString error;
    // Проверяем, что ошибки нет.
    bool ok() const { return error.isEmpty(); }
// На этом описание заканчивается.
};

// Выполняет сырой HTTP/1.1-запрос. HTTPS не поддерживается (нет TLS в проекте).
// Отправляем запрос и получаем ответ.
Response sendRaw(const QString& host, int port, const QByteArray& request, int timeoutMs = 3000);

// На этом группа заканчивается.
} // namespace pt::http