// Берём готовый код из другого файла.
#include "proxy.h"

// Берём готовый код из другого файла.
#include <QDateTime>
// Берём готовый код из другого файла.
#include <QHostAddress>
// Берём готовый код из другого файла.
#include <QRegularExpression>
// Берём готовый код из другого файла.
#include <QTcpServer>
// Берём готовый код из другого файла.
#include <QTcpSocket>

// Собираем этот код в одну группу.
namespace pt {
// Собираем этот код в одну группу.
namespace {

// Делаем следующую маленькую часть работы.
constexpr int kMaxHeaderBytes = 64 * 1024;
// Делаем следующую маленькую часть работы.
constexpr int kMaxBodyBytes = 1024 * 1024;
// Делаем следующую маленькую часть работы.
constexpr int kMaxBufferBytes = kMaxHeaderBytes + kMaxBodyBytes;
// Делаем следующую маленькую часть работы.
constexpr qint64 kHeldTimeoutMs = 120000;

// В лог не должны попадать токены из query-строки.
QString redactRequestLine(const QString& line) {
// Делаем следующую маленькую часть работы.
    static const QRegularExpression secretRe(QStringLiteral("([?&][^=&\\s]+=)[^&\\s]+"));
// Запоминаем значение «out».
    QString out = line;
// Делаем следующую маленькую часть работы.
    out.replace(secretRe, QStringLiteral("\\1***"));
// Возвращаем результат тому, кто вызвал функцию.
    return out;
// На этом блок заканчивается.
}

// Запоминаем значение «headerEnd».
int headerEnd(const QByteArray& b) {
// Запоминаем значение «crlf».
    const int crlf = b.indexOf("\r\n\r\n");
// Запоминаем значение «lf».
    const int lf = b.indexOf("\n\n");
// Функция if: выполняет свою часть работы.
    if (crlf < 0) return lf;
// Функция if: выполняет свою часть работы.
    if (lf < 0) return crlf;
// Возвращаем результат тому, кто вызвал функцию.
    return qMin(crlf, lf);
// На этом блок заканчивается.
}

// Редакторы Qt (QPlainTextEdit) нормализуют переводы строк в LF.
// Прокси-парсер и целевые серверы ожидают CRLF — приводим к единому виду
// на всех скачках: перехват -> правка -> отправка.
QByteArray normalizeCrlf(QByteArray b) {
// Делаем следующую маленькую часть работы.
    b.replace("\r\n", "\n");
// Делаем следующую маленькую часть работы.
    b.replace("\n", "\r\n");
// Возвращаем результат тому, кто вызвал функцию.
    return b;
// На этом блок заканчивается.
}

// Заголовки, которые не должны уходить целевому серверу.
QByteArray stripProxyHeaders(QByteArray b) {
// Запоминаем значение «end».
    const int end = headerEnd(b);
// Функция if: выполняет свою часть работы.
    if (end < 0) return b;
// Запоминаем значение «head».
    const QByteArray head = b.left(end);
// Запоминаем значение «body».
    const QByteArray body = b.mid(end);
// Запоминаем значение «lines».
    QByteArrayList lines = head.split('\n');
// Запоминаем значение «kept».
    QByteArrayList kept;
// Делаем следующую маленькую часть работы.
    static const char* drop[] = { "Proxy-Connection:", "Proxy-Authorization:" };
// Функция for: выполняет свою часть работы.
    for (const QByteArray& line : lines) {
// Запоминаем значение «skip».
        bool skip = false;
// Запоминаем значение «t».
        const QByteArray t = line.trimmed();
// Функция for: выполняет свою часть работы.
        for (const char* d : drop) {
// Запоминаем значение «n».
            const int n = static_cast<int>(qstrlen(d));
// Функция if: выполняет свою часть работы.
            if (t.left(n).compare(d, Qt::CaseInsensitive) == 0) { skip = true; break; }
// На этом блок заканчивается.
        }
// Функция if: выполняет свою часть работы.
        if (!skip) kept.append(line);
// На этом блок заканчивается.
    }
// Возвращаем результат тому, кто вызвал функцию.
    return kept.join('\n') + body;
// На этом блок заканчивается.
}

// Запоминаем значение «headerValue».
QByteArray headerValue(const QByteArray& b, const char* name) {
// Запоминаем значение «end».
    int end = headerEnd(b);
// Функция if: выполняет свою часть работы.
    if (end < 0) return {};
// Запоминаем значение «lines».
    const QByteArrayList lines = QByteArray(b.left(end)).split('\n');
// Запоминаем значение «n».
    const int n = static_cast<int>(qstrlen(name));
// Функция for: выполняет свою часть работы.
    for (const QByteArray& raw : lines) {
// Запоминаем значение «line».
        QByteArray line = raw.trimmed();
// Функция if: выполняет свою часть работы.
        if (line.size() > n && line.left(n).compare(name, Qt::CaseInsensitive) == 0 && line[n] == ':')
// Возвращаем результат тому, кто вызвал функцию.
            return line.mid(n + 1).trimmed();
// На этом блок заканчивается.
    }
// Возвращаем результат тому, кто вызвал функцию.
    return {};
// На этом блок заканчивается.
}

// Запоминаем значение «contentLength».
int contentLength(const QByteArray& b) {
// Запоминаем значение «ok».
    bool ok = false;
// Запоминаем значение «v».
    int v = headerValue(b, "Content-Length").toInt(&ok);
// Возвращаем результат тому, кто вызвал функцию.
    return ok && v >= 0 ? v : 0;
// На этом блок заканчивается.
}

// Запоминаем значение «isChunked».
bool isChunked(const QByteArray& b) {
// Возвращаем результат тому, кто вызвал функцию.
    return headerValue(b, "Transfer-Encoding").toLower().contains("chunked");
// На этом блок заканчивается.
}

// Возвращает true, когда весь запрос (заголовки + тело) уже получен.
// Для chunked-body считаем chunks, для обычного — по Content-Length.
bool requestComplete(const QByteArray& b, int* outLen = nullptr) {
// Запоминаем значение «end».
    const int end = headerEnd(b);
// Функция if: выполняет свою часть работы.
    if (end < 0) return false;
// Запоминаем значение «headLen».
    const int headLen = end + 4;
// Функция if: выполняет свою часть работы.
    if (!isChunked(b)) {
// Запоминаем значение «need».
        const int need = headLen + contentLength(b);
// Функция if: выполняет свою часть работы.
        if (outLen) *outLen = need;
// Возвращаем результат тому, кто вызвал функцию.
        return b.size() >= need;
// На этом блок заканчивается.
    }
// Запоминаем значение «pos».
    int pos = headLen;
// Функция while: выполняет свою часть работы.
    while (pos < b.size()) {
// Запоминаем значение «eol».
        const int eol = b.indexOf('\n', pos);
// Функция if: выполняет свою часть работы.
        if (eol < 0) break;
// Запоминаем значение «sizeLine».
        QByteArray sizeLine = b.mid(pos, eol - pos).trimmed();
// Запоминаем значение «semi».
        const int semi = sizeLine.indexOf(';');
// Функция if: выполняет свою часть работы.
        if (semi >= 0) sizeLine = sizeLine.left(semi);
// Запоминаем значение «ok».
        bool ok = false;
// Запоминаем значение «chunk».
        const int chunk = sizeLine.toInt(&ok, 16);
// Функция if: выполняет свою часть работы.
        if (!ok) break;
// Делаем следующую маленькую часть работы.
        pos = eol + 1;
// Функция if: выполняет свою часть работы.
        if (chunk == 0) {
// Функция if: выполняет свою часть работы.
            if (outLen) *outLen = pos;
// Возвращаем результат тому, кто вызвал функцию.
            return true;
// На этом блок заканчивается.
        }
// Функция if: выполняет свою часть работы.
        if (pos + chunk + 2 > b.size()) break;
// Делаем следующую маленькую часть работы.
        pos += chunk + 2; // данные + завершающий CRLF
// На этом блок заканчивается.
    }
// Возвращаем результат тому, кто вызвал функцию.
    return false;
// На этом блок заканчивается.
}

// Запоминаем значение «forceClose».
QByteArray forceClose(QByteArray req) {
    // Работаем в LF внутри, собираем обратно в CRLF — иначе подставленный
    // Connection: close получает смешанные переводы строк.
    QByteArray b = normalizeCrlf(req);
// Делаем следующую маленькую часть работы.
    b.replace("\r\n", "\n");
// Запоминаем значение «end».
    const int end = b.indexOf("\n\n");
// Функция if: выполняет свою часть работы.
    if (end < 0) return normalizeCrlf(b);
// Запоминаем значение «lines».
    QByteArrayList lines = b.left(end).split('\n');
// Запоминаем значение «found».
    bool found = false;
// Функция for: выполняет свою часть работы.
    for (QByteArray& line : lines) {
// Запоминаем значение «t».
        const QByteArray t = line.trimmed();
// Функция if: выполняет свою часть работы.
        if (t.left(11).compare("Connection:", Qt::CaseInsensitive) == 0) {
// Делаем следующую маленькую часть работы.
            line = "Connection: close";
// Делаем следующую маленькую часть работы.
            found = true;
// На этом блок заканчивается.
        }
// На этом блок заканчивается.
    }
// Функция if: выполняет свою часть работы.
    if (!found) lines.append("Connection: close");
// Возвращаем результат тому, кто вызвал функцию.
    return lines.join("\r\n") + "\r\n\r\n" + b.mid(end + 2);
// На этом блок заканчивается.
}

// Запоминаем значение «targetFromRequest».
bool targetFromRequest(const QByteArray& req, QString& host, quint16& port) {
// Запоминаем значение «hv».
    QByteArray hv = headerValue(req, "Host");
// Функция if: выполняет свою часть работы.
    if (hv.isEmpty()) return false;
// Запоминаем значение «h».
    QByteArray h = hv;
// Запоминаем значение «colon».
    int colon = h.lastIndexOf(':');
// Функция if: выполняет свою часть работы.
    if (colon > 0) {
// Запоминаем значение «ok».
        bool ok = false;
// Запоминаем значение «p».
        int p = h.mid(colon + 1).toInt(&ok);
// Функция if: выполняет свою часть работы.
        if (ok && p > 0 && p < 65536) { port = static_cast<quint16>(p); h = h.left(colon); }
// На этом блок заканчивается.
    }
// Делаем следующую маленькую часть работы.
    host = QString::fromLatin1(h);
// Возвращаем результат тому, кто вызвал функцию.
    return !host.isEmpty();
// На этом блок заканчивается.
}

// На этом группа заканчивается.
} // namespace

// Вызываем ProxyServer::ProxyServer — делаем нужное действие.
ProxyServer::ProxyServer(QObject* parent) : QObject(parent) {
// Делаем следующую маленькую часть работы.
    server_ = new QTcpServer(this);
// Функция connect: выполняет свою часть работы.
    connect(server_, &QTcpServer::newConnection, this, &ProxyServer::onNewConnection);
// Делаем следующую маленькую часть работы.
    housekeeping_ = new QTimer(this);
// Делаем следующую маленькую часть работы.
    housekeeping_->setInterval(10000);
// Функция connect: выполняет свою часть работы.
    connect(housekeeping_, &QTimer::timeout, this, &ProxyServer::cleanupStale);
// Делаем следующую маленькую часть работы.
    housekeeping_->start();
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
ProxyServer::~ProxyServer() { stop(); }

// Делаем следующую маленькую часть работы.
bool ProxyServer::start(const QString& listenHost, quint16 port, QString* error) {
// Функция if: выполняет свою часть работы.
    if (server_->isListening()) stop();
// Запоминаем значение «addr».
    QHostAddress addr(listenHost);
// Функция if: выполняет свою часть работы.
    if (!server_->listen(addr, port)) {
// Функция if: выполняет свою часть работы.
        if (error) *error = server_->errorString();
// Возвращаем результат тому, кто вызвал функцию.
        return false;
// На этом блок заканчивается.
    }
// Сообщаем остальным, что это случилось.
    emit stateChanged(true);
// Сообщаем остальным, что это случилось.
    emit logMessage(QString("Прокси запущен на %1:%2").arg(listenHost).arg(port));
// Возвращаем результат тому, кто вызвал функцию.
    return true;
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void ProxyServer::stop() {
// Функция if: выполняет свою часть работы.
    if (server_->isListening()) server_->close();
// Функция for: выполняет свою часть работы.
    for (quint64 id : conns_.keys()) removeConn(id);
// Сообщаем остальным, что это случилось.
    emit stateChanged(false);
// Сообщаем остальным, что это случилось.
    emit logMessage("Прокси остановлен");
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
bool ProxyServer::isRunning() const { return server_->isListening(); }
// Делаем следующую маленькую часть работы.
void ProxyServer::setIntercept(bool on) { intercept_ = on; }

// Делаем следующую маленькую часть работы.
void ProxyServer::onNewConnection() {
// Функция while: выполняет свою часть работы.
    while (server_->hasPendingConnections()) {
// Запоминаем значение «browser».
        QTcpSocket* browser = server_->nextPendingConnection();
// Запоминаем значение «c».
        Conn c;
// Делаем следующую маленькую часть работы.
        c.browser = browser;
// Делаем следующую маленькую часть работы.
        c.id = nextId_++;
// Делаем следующую маленькую часть работы.
        conns_.insert(c.id, c);
// Запоминаем значение «id».
        const quint64 id = c.id;
// Функция connect: выполняет свою часть работы.
        connect(browser, &QTcpSocket::readyRead, this, [this, id] { onBrowserData(id); });
// Функция connect: выполняет свою часть работы.
        connect(browser, &QTcpSocket::disconnected, this, [this, id] { onPeerClosed(id, true); });
// На этом блок заканчивается.
    }
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void ProxyServer::removeConn(quint64 id) {
// Приготавливаем «it» для работы ниже.
    auto it = conns_.find(id);
// Функция if: выполняет свою часть работы.
    if (it == conns_.end()) return;
// Запоминаем значение «c».
    Conn c = *it;
// Делаем следующую маленькую часть работы.
    conns_.erase(it);
// Функция if: выполняет свою часть работы.
    if (c.browser) c.browser->deleteLater();
// Функция if: выполняет свою часть работы.
    if (c.target) c.target->deleteLater();
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void ProxyServer::sendToBrowser(quint64 id, const QByteArray& data) {
// Приготавливаем «it» для работы ниже.
    auto it = conns_.find(id);
// Функция if: выполняет свою часть работы.
    if (it == conns_.end() || !it->browser || it->browser->state() != QAbstractSocket::ConnectedState) return;
// Делаем следующую маленькую часть работы.
    it->browser->write(data);
// Делаем следующую маленькую часть работы.
    it->browser->flush();
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void ProxyServer::respondError(quint64 id, int code, const QString& reason) {
// Запоминаем значение «body».
    QByteArray body = reason.toUtf8();
// Запоминаем значение «reply».
    QByteArray reply = "HTTP/1.1 " + QByteArray::number(code) + " " + reason.toLatin1() +
// Делаем следующую маленькую часть работы.
        "\r\nContent-Length: " + QByteArray::number(body.size()) +
// Делаем следующую маленькую часть работы.
        "\r\nConnection: close\r\nContent-Type: text/plain; charset=utf-8\r\n\r\n" + body;
// Функция sendToBrowser: выполняет свою часть работы.
    sendToBrowser(id, reply);
// Функция removeConn: выполняет свою часть работы.
    removeConn(id);
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void ProxyServer::forwardRequest(quint64 id, const QByteArray& request) {
// Приготавливаем «it» для работы ниже.
    auto it = conns_.find(id);
// Функция if: выполняет свою часть работы.
    if (it == conns_.end()) return;
// Запоминаем значение «req».
    const QByteArray req = stripProxyHeaders(normalizeCrlf(request));
// Запоминаем значение «host».
    QString host;
// Запоминаем значение «port».
    quint16 port = 80;
// Функция if: выполняет свою часть работы.
    if (!targetFromRequest(req, host, port)) {
// Функция respondError: выполняет свою часть работы.
        respondError(id, 400, "Bad Request");
// Возвращаем результат тому, кто вызвал функцию.
        return;
// На этом блок заканчивается.
    }
// Делаем следующую маленькую часть работы.
    it->request = req;
// Делаем следующую маленькую часть работы.
    it->buffer.clear();
// Делаем следующую маленькую часть работы.
    it->requestSent = true;

// Запоминаем значение «target».
    QTcpSocket* target = new QTcpSocket(this);
// Делаем следующую маленькую часть работы.
    it->target = target;
// Запоминаем значение «toSend».
    const QByteArray toSend = forceClose(req);
// Функция connect: выполняет свою часть работы.
    connect(target, &QTcpSocket::connected, this, [this, id, toSend] {
// Приготавливаем «c» для работы ниже.
        auto c = conns_.find(id);
// Функция if: выполняет свою часть работы.
        if (c == conns_.end()) return;
// Делаем следующую маленькую часть работы.
        c->target->write(toSend);
// Делаем следующую маленькую часть работы.
        c->target->flush();
// На этом запись заканчивается.
    });
// Функция connect: выполняет свою часть работы.
    connect(target, &QTcpSocket::readyRead, this, [this, id] { onTargetData(id); });
// Функция connect: выполняет свою часть работы.
    connect(target, &QTcpSocket::disconnected, this, [this, id] { onPeerClosed(id, false); });
// Функция connect: выполняет свою часть работы.
    connect(target, &QAbstractSocket::errorOccurred, this, [this, id](QAbstractSocket::SocketError) {
// Приготавливаем «c» для работы ниже.
        auto c = conns_.find(id);
// Функция if: выполняет свою часть работы.
        if (c == conns_.end()) return;
// Сообщаем остальным, что это случилось.
        emit logMessage(QString("Ошибка соединения с целевым сервером (запрос #%1)").arg(id));
// На этом запись заканчивается.
    });
// Делаем следующую маленькую часть работы.
    target->connectToHost(host, port);
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void ProxyServer::onBrowserData(quint64 id) {
// Приготавливаем «it» для работы ниже.
    auto it = conns_.find(id);
// Функция if: выполняет свою часть работы.
    if (it == conns_.end() || !it->browser) return;
// Делаем следующую маленькую часть работы.
    it->buffer.append(it->browser->readAll());
    // Ограничиваем буфер: клиент не должен иметь possibility бесконечно
    // накапливать данные, не закрыв заголовки.
    if (it->buffer.size() > kMaxBufferBytes ||
// Делаем следующую маленькую часть работы.
        (headerEnd(it->buffer) < 0 && it->buffer.size() > kMaxHeaderBytes)) {
// Функция respondError: выполняет свою часть работы.
        respondError(id, 413, "Payload Too Large");
// Возвращаем результат тому, кто вызвал функцию.
        return;
// На этом блок заканчивается.
    }

// Запоминаем значение «c».
    Conn& c = *it;
// Функция if: выполняет свою часть работы.
    if (c.isConnect) {
// Функция if: выполняет свою часть работы.
        if (c.target && c.target->state() == QAbstractSocket::ConnectedState && !c.buffer.isEmpty()) {
// Делаем следующую маленькую часть работы.
            c.target->write(c.buffer);
// Делаем следующую маленькую часть работы.
            c.target->flush();
// Делаем следующую маленькую часть работы.
            c.buffer.clear();
// На этом блок заканчивается.
        }
// Возвращаем результат тому, кто вызвал функцию.
        return;
// На этом блок заканчивается.
    }
// Функция if: выполняет свою часть работы.
    if (c.requestHeld || c.requestSent) {
// Функция if: выполняет свою часть работы.
        if (c.target && c.target->state() == QAbstractSocket::ConnectedState && !c.buffer.isEmpty()) {
// Делаем следующую маленькую часть работы.
            c.target->write(c.buffer);
// Делаем следующую маленькую часть работы.
            c.target->flush();
// Делаем следующую маленькую часть работы.
            c.buffer.clear();
// На этом блок заканчивается.
        }
// Возвращаем результат тому, кто вызвал функцию.
        return;
// На этом блок заканчивается.
    }

// Запоминаем значение «need».
    int need = 0;
// Функция if: выполняет свою часть работы.
    if (!requestComplete(c.buffer, &need)) return;

// Запоминаем значение «request».
    QByteArray request = normalizeCrlf(c.buffer.left(need));
// Делаем следующую маленькую часть работы.
    c.buffer.remove(0, need);
// Делаем следующую маленькую часть работы.
    ++total_;
// Сообщаем остальным, что это случилось.
    emit statsChanged(total_, intercepted_);

// Запоминаем значение «firstLine».
    QByteArray firstLine = request.left(request.indexOf('\n')).trimmed();
// Функция if: выполняет свою часть работы.
    if (firstLine.startsWith("CONNECT ")) {
// Запоминаем значение «parts».
        QStringList parts = QString::fromLatin1(firstLine).split(' ', Qt::SkipEmptyParts);
// Функция if: выполняет свою часть работы.
        if (parts.size() < 2) { respondError(id, 400, "Bad Request"); return; }
// Запоминаем значение «hp».
        QString hp = parts[1];
// Запоминаем значение «host».
        QString host = hp;
// Запоминаем значение «port».
        quint16 port = 443;
// Запоминаем значение «colon».
        int colon = hp.lastIndexOf(':');
// Функция if: выполняет свою часть работы.
        if (colon > 0) { host = hp.left(colon); port = static_cast<quint16>(hp.mid(colon + 1).toUShort()); }
// Делаем следующую маленькую часть работы.
        c.isConnect = true;
// Запоминаем значение «target».
        QTcpSocket* target = new QTcpSocket(this);
// Делаем следующую маленькую часть работы.
        c.target = target;
// Функция connect: выполняет свою часть работы.
        connect(target, &QTcpSocket::connected, this, [this, id] {
// Функция sendToBrowser: выполняет свою часть работы.
            sendToBrowser(id, "HTTP/1.1 200 Connection Established\r\n\r\n");
// На этом запись заканчивается.
        });
// Функция connect: выполняет свою часть работы.
        connect(target, &QTcpSocket::readyRead, this, [this, id] { onTargetData(id); });
// Функция connect: выполняет свою часть работы.
        connect(target, &QTcpSocket::disconnected, this, [this, id] { onPeerClosed(id, false); });
// Делаем следующую маленькую часть работы.
        target->connectToHost(host, port);
// Сообщаем остальным, что это случилось.
        emit logMessage(QString("CONNECT %1:%2 — туннель без перехвата").arg(host).arg(port));
// Возвращаем результат тому, кто вызвал функцию.
        return;
// На этом блок заканчивается.
    }

// Функция if: выполняет свою часть работы.
    if (intercept_) {
// Делаем следующую маленькую часть работы.
        c.requestHeld = true;
// Делаем следующую маленькую часть работы.
        it->heldSinceMs = QDateTime::currentMSecsSinceEpoch();
// Делаем следующую маленькую часть работы.
        ++intercepted_;
// Сообщаем остальным, что это случилось.
        emit statsChanged(total_, intercepted_);
// Сообщаем остальным, что это случилось.
        emit requestCaptured(id, request);
// Сообщаем остальным, что это случилось.
        emit logMessage(QString("Перехвачен запрос #%1: %2")
// Делаем следующую маленькую часть работы.
                        .arg(id).arg(redactRequestLine(QString::fromLatin1(firstLine))));
// Возвращаем результат тому, кто вызвал функцию.
        return;
// На этом блок заканчивается.
    }
// Функция forwardRequest: выполняет свою часть работы.
    forwardRequest(id, request);
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void ProxyServer::onTargetData(quint64 id) {
// Приготавливаем «it» для работы ниже.
    auto it = conns_.find(id);
// Функция if: выполняет свою часть работы.
    if (it == conns_.end() || !it->target) return;
// Запоминаем значение «c».
    Conn& c = *it;
// Запоминаем значение «data».
    QByteArray data = it->target->readAll();
// Функция if: выполняет свою часть работы.
    if (data.isEmpty()) return;
// Функция if: выполняет свою часть работы.
    if (c.isConnect) {
// Функция sendToBrowser: выполняет свою часть работы.
        sendToBrowser(id, data);
// Возвращаем результат тому, кто вызвал функцию.
        return;
// На этом блок заканчивается.
    }
// Делаем следующую маленькую часть работы.
    c.buffer.append(data);
// Функция if: выполняет свою часть работы.
    if (c.buffer.size() > kMaxBufferBytes) {
// Сообщаем остальным, что это случилось.
        emit logMessage(QString("Ответ #%1 слишком большой, соединение закрыто").arg(id));
// Функция removeConn: выполняет свою часть работы.
        removeConn(id);
// На этом блок заканчивается.
    }
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void ProxyServer::onPeerClosed(quint64 id, bool fromBrowser) {
// Приготавливаем «it» для работы ниже.
    auto it = conns_.find(id);
// Функция if: выполняет свою часть работы.
    if (it == conns_.end()) return;
// Запоминаем значение «c».
    Conn c = *it;
// Функция if: выполняет свою часть работы.
    if (fromBrowser) {
// Функция if: выполняет свою часть работы.
        if (c.requestHeld || c.responseHeld) {
// Сообщаем остальным, что это случилось.
            emit logMessage(QString("Клиент закрыл соединение до подтверждения (запрос #%1)").arg(id));
// На этом блок заканчивается.
        }
// Функция removeConn: выполняет свою часть работы.
        removeConn(id);
// Возвращаем результат тому, кто вызвал функцию.
        return;
// На этом блок заканчивается.
    }
// Функция if: выполняет свою часть работы.
    if (c.isConnect) { removeConn(id); return; }
// Функция if: выполняет свою часть работы.
    if (c.buffer.isEmpty()) { removeConn(id); return; }
// Функция if: выполняет свою часть работы.
    if (intercept_) {
// Делаем следующую маленькую часть работы.
        c.responseHeld = true;
// Делаем следующую маленькую часть работы.
        it->responseHeld = true;
// Делаем следующую маленькую часть работы.
        it->heldSinceMs = QDateTime::currentMSecsSinceEpoch();
// Сообщаем остальным, что это случилось.
        emit responseCaptured(id, c.buffer);
// Сообщаем остальным, что это случилось.
        emit logMessage(QString("Перехвачен ответ #%1 (%2 байт)").arg(id).arg(c.buffer.size()));
// Возвращаем результат тому, кто вызвал функцию.
        return;
// На этом блок заканчивается.
    }
// Функция sendToBrowser: выполняет свою часть работы.
    sendToBrowser(id, c.buffer);
// Функция removeConn: выполняет свою часть работы.
    removeConn(id);
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void ProxyServer::approveRequest(quint64 id, const QByteArray& modified) {
// Приготавливаем «it» для работы ниже.
    auto it = conns_.find(id);
// Функция if: выполняет свою часть работы.
    if (it == conns_.end() || !it->requestHeld) return;
// Делаем следующую маленькую часть работы.
    it->requestHeld = false;
// Запоминаем значение «req».
    QByteArray req = modified.isEmpty() ? it->request : modified;
// Функция forwardRequest: выполняет свою часть работы.
    forwardRequest(id, req);
// Сообщаем остальным, что это случилось.
    emit logMessage(QString("Запрос #%1 отправлен").arg(id));
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void ProxyServer::dropRequest(quint64 id) {
// Приготавливаем «it» для работы ниже.
    auto it = conns_.find(id);
// Функция if: выполняет свою часть работы.
    if (it == conns_.end() || !it->requestHeld) return;
// Делаем следующую маленькую часть работы.
    it->requestHeld = false;
// Функция respondError: выполняет свою часть работы.
    respondError(id, 403, "Forbidden");
// Сообщаем остальным, что это случилось.
    emit logMessage(QString("Запрос #%1 отклонён").arg(id));
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void ProxyServer::approveResponse(quint64 id, const QByteArray& modified) {
// Приготавливаем «it» для работы ниже.
    auto it = conns_.find(id);
// Функция if: выполняет свою часть работы.
    if (it == conns_.end() || !it->responseHeld) return;
// Запоминаем значение «reply».
    QByteArray reply = normalizeCrlf(modified.isEmpty() ? it->buffer : modified);
// Делаем следующую маленькую часть работы.
    it->responseHeld = false;
// Функция sendToBrowser: выполняет свою часть работы.
    sendToBrowser(id, reply);
// Функция removeConn: выполняет свою часть работы.
    removeConn(id);
// Сообщаем остальным, что это случилось.
    emit logMessage(QString("Ответ #%1 отправлен").arg(id));
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void ProxyServer::dropResponse(quint64 id) {
// Приготавливаем «it» для работы ниже.
    auto it = conns_.find(id);
// Функция if: выполняет свою часть работы.
    if (it == conns_.end() || !it->responseHeld) return;
// Делаем следующую маленькую часть работы.
    it->responseHeld = false;
// Функция removeConn: выполняет свою часть работы.
    removeConn(id);
// Сообщаем остальным, что это случилось.
    emit logMessage(QString("Ответ #%1 отклонён").arg(id));
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void ProxyServer::cleanupStale() {
// Запоминаем значение «now».
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
// Функция for: выполняет свою часть работы.
    for (quint64 id : conns_.keys()) {
// Приготавливаем «it» для работы ниже.
        auto it = conns_.find(id);
// Функция if: выполняет свою часть работы.
        if (it == conns_.end()) continue;
// Запоминаем значение «c».
        const Conn& c = *it;
// Функция if: выполняет свою часть работы.
        if ((c.requestHeld || c.responseHeld) && c.heldSinceMs > 0 &&
// Делаем следующую маленькую часть работы.
            now - c.heldSinceMs > kHeldTimeoutMs) {
// Сообщаем остальным, что это случилось.
            emit logMessage(QString("Запрос #%1 закрыт по таймауту ожидания").arg(id));
// Функция removeConn: выполняет свою часть работы.
            removeConn(id);
// На этом блок заканчивается.
        }
// На этом блок заканчивается.
    }
// На этом блок заканчивается.
}

// На этом группа заканчивается.
} // namespace pt