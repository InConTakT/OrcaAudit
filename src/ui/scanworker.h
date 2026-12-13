// Подключаем этот файл только один раз.
#pragma once

// Подключаем основной класс Qt.
#include <QObject>
// Подключаем тип строки.
#include <QString>

// Подключаем средство безопасной проверки флага.
#include <atomic>

// Подключаем описание типов проверки.
#include "core/types.h"

// Разрешаем передавать настройки проверки между частями программы.
Q_DECLARE_METATYPE(pt::ScanOptions)
// Разрешаем передавать результат проверки между частями программы.
Q_DECLARE_METATYPE(pt::ScanResult)

// Начинаем пространство имён интерфейса.
namespace ui {

// Описываем ScanWorker: что в нём лежит и что он делает.
class ScanWorker : public QObject {
    // Включаем обработку сигналов в этом классе.
    Q_OBJECT
// Открываем общую часть класса.
// Дальше идут члены этого класса.
public:
// Функция ScanWorker: выполняет свою часть работы.
    explicit ScanWorker(QObject* parent = nullptr);

// Открываем функции, которые можно вызвать извне.
public slots:
    // Запускаем проверку.
    void start(const pt::ScanOptions& opt);
    // Останавливаем проверку.
    void cancel();

// Открываем сообщения, которые класс посылает другим.
// Дальше идут члены этого класса.
signals:
    // Сообщаем новую строку журнала.
    void logMessage(int level, const QString& text);
    // Сообщаем, сколько работы уже сделано.
    void progress(int value);
    // Сообщаем готовый результат.
    void finished(const pt::ScanResult& result);

// Открываем скрытую часть класса.
// Дальше идут члены этого класса.
private:
    // Храним признак остановки.
    std::atomic<bool> cancelled_{false};
// На этом описание заканчивается.
};

// На этом группа заканчивается.
} // namespace ui