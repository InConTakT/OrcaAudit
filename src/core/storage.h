// Подсказываем компилятору не подключать файл дважды.
#pragma once

// Подключаем строку Qt.
#include <QString>

// Подключаем работу с базой данных Qt.
#include <QSqlDatabase>

// Подключаем список.
#include <vector>

// Подключаем описание типов.
#include "types.h"

// Объявляем пространство имён хранения.
namespace pt::storage {

// Описываем ScanRow: что в нём лежит и что он делает.
struct ScanRow {
    // Храним номер сканирования.
    QString id;
    // Храним время начала.
    QString startedAt;
    // Храним время окончания.
    QString finishedAt;
    // Храним число хостов.
    int hosts = 0;
    // Храним число портов.
    int ports = 0;
    // Храним число находок.
    int findings = 0;
    // Храним оценку риска.
    int risk = 0;
// На этом описание заканчивается.
};

// Описываем Storage: что в нём лежит и что он делает.
class Storage {
// Помещаем следующие методы в открытую часть.
// Дальше идут члены этого класса.
public:
// Функция Storage: выполняет свою часть работы.
    explicit Storage(const QString& dbPath);
    // Закрываем хранилище при удалении.
    ~Storage();

    // Открываем базу данных.
    bool open(QString* error = nullptr);
    // Сохраняем результаты сканирования.
    bool saveScan(const ScanResult& r, QString* error = nullptr);
    // Загружаем результаты сканирования по номеру.
    bool loadScan(const QString& id, ScanResult* out, QString* error = nullptr);
    // Получаем список сохранённых сканирований.
    std::vector<ScanRow> listScans(int limit = 50, int offset = 0);
// Запоминаем значение «deleteScan».
    bool deleteScan(const QString& id);

// Помещаем следующие поля в скрытую часть.
// Дальше идут члены этого класса.
private:
    // Храним путь к файлу базы.
    QString dbPath_;
    // Храним имя соединения с базой.
    QString connectionName_;
    // Храним само соединение с базой.
    QSqlDatabase db_;
// На этом описание заканчивается.
};

// На этом группа заканчивается.
} // namespace pt::storage