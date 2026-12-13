// Подсказываем компилятору не подключать файл дважды.
#pragma once

// Подключаем список с быстрым поиском Qt.
#include <QHash>

// Подключаем базовый класс объектов Qt.
#include <QObject>

// Подключаем таймер Qt.
#include <QTimer>

// Подключаем набор байтов Qt.
#include <QByteArray>

// Подключаем строку Qt.
#include <QString>

// Подключаем целые числа фиксированного размера.
#include <cstdint>

// Объявляем сервер без подключения его заголовка.
class QTcpServer;

// Объявляем сокет без подключения его заголовка.
class QTcpSocket;

// Объявляем основное пространство имён.
namespace pt {

// Описываем ProxyServer: что в нём лежит и что он делает.
class ProxyServer : public QObject {
    // Помечаем класс как объект Qt.
    Q_OBJECT
// Помещаем следующие методы в открытую часть.
// Дальше идут члены этого класса.
public:
// Функция ProxyServer: выполняет свою часть работы.
    explicit ProxyServer(QObject* parent = nullptr);
    // Закрываем прокси-сервер при удалении.
    ~ProxyServer() override;

    // Запускаем прокси на адресе и порту.
    bool start(const QString& listenHost, quint16 port, QString* error = nullptr);
    // Останавливаем прокси.
    void stop();
    // Проверяем, работает ли прокси.
    bool isRunning() const;
    // Включаем или выключаем перехват.
    void setIntercept(bool on);
// Запоминаем значение «intercept».
    bool intercept() const { return intercept_; }

// Объявляем сигналы прокси.
// Дальше идут члены этого класса.
signals:
    // Сообщаем текст для журнала.
    void logMessage(const QString& text);
    // Сообщаем о перехваченном запросе.
    void requestCaptured(quint64 id, const QByteArray& request);
    // Сообщаем о перехваченном ответе.
    void responseCaptured(quint64 id, const QByteArray& response);
    // Сообщаем об изменении счётчиков.
    void statsChanged(int total, int intercepted);
    // Сообщаем об изменении состояния.
    void stateChanged(bool running);

// Объявляем открытые слоты.
public slots:
    // Пропускаем задержанный запрос.
    void approveRequest(quint64 id, const QByteArray& modified);
    // Отбрасываем задержанный запрос.
    void dropRequest(quint64 id);
    // Пропускаем задержанный ответ.
    void approveResponse(quint64 id, const QByteArray& modified);
    // Отбрасываем задержанный ответ.
    void dropResponse(quint64 id);

// Объявляем скрытые слоты.
private slots:
    // Принимаем новое соединение.
    void onNewConnection();

// Помещаем следующие поля в скрытую часть.
// Дальше идут члены этого класса.
private:
// Описываем Conn: что в нём лежит и что он делает.
    struct Conn {
        // Храним сокет со стороны браузера.
        QTcpSocket* browser = nullptr;
        // Храним сокет со стороны целевого сервера.
        QTcpSocket* target = nullptr;
        // Храним пока неполные данные.
        QByteArray buffer;
        // Храним сам запрос.
        QByteArray request;
        // Храним номер соединения.
        quint64 id = 0;
        // Помечаем туннель CONNECT.
        bool isConnect = false;
        // Помечаем задержанный запрос.
        bool requestHeld = false;
        // Помечаем задержанный ответ.
        bool responseHeld = false;
        // Помечаем уже отправленный запрос.
        bool requestSent = false;
        // Храним время начала задержки.
        qint64 heldSinceMs = 0; // для таймаута отложенного запроса/ответа
// На этом описание заканчивается.
    };

    // Читаем данные от браузера.
    void onBrowserData(quint64 id);
    // Читаем данные от целевого сервера.
    void onTargetData(quint64 id);
    // Реагируем на закрытие соединения.
    void onPeerClosed(quint64 id, bool fromBrowser);
// Запоминаем значение «removeConn».
    void removeConn(quint64 id);
    // Отправляем запрос целевому серверу.
    void forwardRequest(quint64 id, const QByteArray& request);
    // Отправляем данные браузеру.
    void sendToBrowser(quint64 id, const QByteArray& data);
    // Отвечаем браузеру ошибкой.
    void respondError(quint64 id, int code, const QString& reason);
    // Убираем старые задержанные соединения.
    void cleanupStale();

    // Храним сервер, который слушает порт.
    QTcpServer* server_ = nullptr;
    // Храним таймер проверки старых соединений.
    QTimer* housekeeping_ = nullptr;
    // Храним все соединения по их номерам.
    QHash<quint64, Conn> conns_;
    // Храним номер следующего соединения.
    quint64 nextId_ = 1;
    // Помечаем, включён ли перехват.
    bool intercept_ = false;
    // Считаем все запросы.
    int total_ = 0;
    // Считаем перехваченные запросы.
    int intercepted_ = 0;
// На этом описание заканчивается.
};

// На этом группа заканчивается.
} // namespace pt