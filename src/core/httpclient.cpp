// Подключаем описание HTTP-клиента.
#include "httpclient.h"

// Подключаем таймер для контроля времени ожидания.
#include <QElapsedTimer>

// Подключаем сетевой сокет Qt.
#include <QTcpSocket>

// Объявляем пространство имён HTTP.
namespace pt::http {

// Приводим все переводы строк к одному виду.
static QByteArray normalizeCrlf(QByteArray b) {
    // Сначала убираем двойные символы.
    b.replace("\r\n", "\n");
    // Затем ставим их обратно.
    b.replace("\n", "\r\n");
// Возвращаем результат тому, кто вызвал функцию.
    return b;
// На этом блок заканчивается.
}

// Добавляем в запрос требование закрыть соединение.
static QByteArray forceClose(QByteArray request) {
    // Приводим переводы строк к простому виду.
    request.replace("\r\n", "\n");
    // Ищем конец заголовков.
    const int end = request.indexOf("\n\n");
    // Если заголовков нет, только выравниваем строки.
    if (end < 0) return normalizeCrlf(request);
    // Разбиваем заголовки на строки.
    QByteArrayList lines = request.left(end).split('\n');
    // Помечаем, нашли ли нужный заголовок.
    bool found = false;
    // Проходим по всем строкам заголовков.
    for (QByteArray& line : lines) {
        // Убираем лишние пробелы вокруг строки.
        const QByteArray t = line.trimmed();
        // Проверяем, не является ли строка заголовком Connection.
        if (t.left(11).compare("Connection:", Qt::CaseInsensitive) == 0) {
            // Заменяем заголовок на нужный.
            line = "Connection: close";
            // Помечаем, что заголовок найден.
            found = true;
// На этом блок заканчивается.
        }
// На этом блок заканчивается.
    }
    // Если заголовка не было, добавляем его.
    if (!found) lines.append("Connection: close");
    // Собираем запрос обратно и возвращаем.
    return lines.join("\r\n") + "\r\n\r\n" + request.mid(end + 2);
// На этом блок заканчивается.
}

// Отправляем сырой запрос и читаем ответ.
Response sendRaw(const QString& host, int port, const QByteArray& request, int timeoutMs) {
    // Готовим место для ответа.
    Response res;
// Запоминаем значение «sock».
    QTcpSocket sock;
    // Подключаемся к серверу.
    sock.connectToHost(host, static_cast<quint16>(port));
    // Проверяем, удалось ли подключиться.
    if (!sock.waitForConnected(timeoutMs)) {
        // Записываем текст ошибки.
        res.error = sock.errorString();
// Возвращаем результат тому, кто вызвал функцию.
        return res;
// На этом блок заканчивается.
    }
    // Готовим запрос с закрытием соединения.
    QByteArray out = forceClose(request);
    // Отправляем запрос.
    sock.write(out);
    // Проверяем, что запрос ушёл.
    if (!sock.waitForBytesWritten(timeoutMs)) {
        // Записываем текст ошибки.
        res.error = sock.errorString();
// Возвращаем результат тому, кто вызвал функцию.
        return res;
// На этом блок заканчивается.
    }

    // Храним полученные байты.
    QByteArray data;
// Запоминаем значение «timer».
    QElapsedTimer timer;
    // Начинаем отсчёт времени.
    timer.start();
    // Читаем ответ, пока не вышло время.
    while (timer.elapsed() < timeoutMs) {
        // Считаем, сколько ещё ждать.
        const int remain = qMax(20, timeoutMs - static_cast<int>(timer.elapsed()));
        // Ждём новые данные.
        sock.waitForReadyRead(remain);
        // Забираем все доступные данные.
        while (sock.bytesAvailable() > 0) data += sock.readAll();
        // Проверяем, не закрыл ли сервер соединение.
        if (sock.state() == QAbstractSocket::UnconnectedState) break;
// На этом блок заканчивается.
    }
    // Закрываем соединение.
    sock.disconnectFromHost();
    // Если данных нет, помечаем ошибку.
    if (data.isEmpty() && res.error.isEmpty()) res.error = "Пустой ответ от сервера";
    // Сохраняем полученные байты.
    res.raw = data;
// Возвращаем результат тому, кто вызвал функцию.
    return res;
// На этом блок заканчивается.
}

// На этом группа заканчивается.
} // namespace pt::http