// Защищаем файл от повторного подключения.
#pragma once

// Подключаем тип строки.
#include <QString>
// Подключаем тип списка.
#include <QVector>

// Подключаем общие типы проекта.
#include "types.h"

// Открываем пространство имён учебных заданий.
namespace pt::labs {

// Учебное задание, привязанное к идентификатору находки из checks.cpp.
struct Lab {
    // Сохраняем номер задания.
    QString id;
    // Сохраняем название задания.
    QString title;
    // Сохраняем само задание.
    QString task;
    // Сохраняем подсказку.
    QString hint;
    // Сохраняем номер нужной находки.
    QString findingId;
    // Сохраняем описание задания.
    QString description;
// На этом описание заканчивается.
};

// Результат проверки задания по результатам скана.
struct Result {
    // Отмечаем, выполнено ли задание.
    bool done = false;
    // Сохраняем сообщение о результате.
    QString message;
// На этом описание заканчивается.
};

// Запоминаем значение «all».
QVector<Lab> all();
// Проверяем одно задание по результатам скана.
Result evaluate(const Lab& lab, const pt::ScanResult& scan);
// Считаем, сколько заданий выполнено.
int completedCount(const QVector<Lab>& labs, const pt::ScanResult& scan);

// На этом группа заканчивается.
} // namespace pt::labs