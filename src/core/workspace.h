// Защищаем файл от повторного подключения.
#pragma once

// Подключаем тип для работы с байтами.
#include <QByteArray>
// Подключаем тип строки.
#include <QString>
// Подключаем тип списка.
#include <QVector>

// Подключаем общие типы проекта.
#include "types.h"

// Открываем пространство имён рабочей сессии.
namespace pt::workspace {

// Один элемент доказательства: из находки скана или добавленный пользователем вручную.
struct Evidence {
    // Сохраняем номер находки.
    QString findingId;
    // Сохраняем адрес хоста.
    QString host;
    // Сохраняем вид записи.
    QString kind;   // "finding" — из скана, "manual" — ручная запись
    // Сохраняем сами данные.
    QString data;
// На этом описание заканчивается.
};

// Прогресс учебного задания: заметка пользователя сохраняется при синхронизации.
struct LabProgress {
    // Сохраняем номер задания.
    QString id;
    // Отмечаем, выполнено ли задание.
    bool done = false;
    // Сохраняем заметку пользователя.
    QString note;
// На этом описание заканчивается.
};

// Рабочая сессия: кто выдал разрешение, разрешённые цели и собранные материалы.
struct Workspace {
    // Сохраняем название работы.
    QString name = QStringLiteral("Новая работа");
    // Сохраняем разрешение на проверку.
    QString authorization;   // кто выдал разрешение / документ о разрешении
    // Сохраняем разрешённые цели.
    QString scope;           // разрешённые цели
    // Сохраняем заметки.
    QString notes;
    // Храним собранные доказательства.
    QVector<Evidence> evidence;
    // Храним прогресс заданий.
    QVector<LabProgress> labs;
    // Сохраняем время последнего обновления.
    QString updatedAt;       // ISO 8601 UTC
// На этом описание заканчивается.
};

// Каталог данных приложения (AppDataLocation) + "/orcaaudit-workspace.json".
QString defaultPath();

// Сохраняем рабочую сессию в файл.
bool save(const Workspace& ws, const QString& path, QString* error = nullptr);
// Загружаем рабочую сессию из файла.
bool load(const QString& path, Workspace* ws, QString* error = nullptr);

// Превращаем рабочую сессию в текст JSON.
QString toJson(const Workspace& ws);
// Читаем рабочую сессию из текста JSON.
bool fromJson(const QByteArray& json, Workspace* ws, QString* error = nullptr);

// Заменяет доказательства из находок, сохраняя ручные записи и прогресс заданий.
// Обновляем сессию по результатам скана.
void syncFromScan(Workspace* ws, const pt::ScanResult& scan);

// На этом группа заканчивается.
} // namespace pt::workspace