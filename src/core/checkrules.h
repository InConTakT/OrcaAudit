// Файл описания правил проверки.
#pragma once

// Подключаем функцию для отмены.
#include <functional>
// Подключаем обычные строки.
#include <string>
// Подключаем обычный список.
#include <vector>

// Подключаем массив байтов Qt.
#include <QByteArray>
// Подключаем строковый тип Qt.
#include <QString>
// Подключаем массив Qt.
#include <QVector>

// Подключаем общие типы проекта.
#include "types.h"

// Открываем пространство имён правил.
namespace pt::checkrules {

// Описание проверки в данных (без сетевого кода): движок отделён от правил.
struct Rule {
// Записываем короткое имя правила.
    QString id;
// Записываем название правила.
    QString title;
// Записываем важность находки.
    QString severity;       // "info"|"low"|"medium"|"high"|"critical"
// Записываем порт или список портов.
    QString port;           // "" = любой порт, или "21", или "80,8080"
// Записываем шаблон для ответа сервера.
    QString bannerRegex;    // QRegularExpression по баннеру в нижнем регистре
// Записываем совет по исправлению.
    QString recommendation;
// Записываем доказательство.
    QString evidence;       // статический текст; если пусто — сам баннер
// Признак включённого правила.
    bool active = true;
// На этом описание заканчивается.
};

// Тип набора правил.
using Rules = QVector<Rule>;

// Встроенный набор правил, повторяющий базовые проверки checks.cpp.
// Объявляем встроенный набор правил.
Rules builtin();

// Загрузка/сохранение набора правил в JSON (см. toJson/fromJson).
// Объявляем загрузку правил из файла.
bool load(const QString& path, Rules* out, QString* error = nullptr);
// Объявляем сохранение правил в файл.
bool save(const QString& path, const Rules& rules, QString* error = nullptr);

// Проверка обязательных полей и корректности значения severity.
// Объявляем проверку правил.
bool validate(const Rules& rules, QString* error = nullptr);

// Применение правил к уже собранным результатам сканирования.
// safeMode = true полностью отключает правила: активные зондирования живут в checks.cpp.
// Объявляем применение правил к результатам.
std::vector<pt::Finding> evaluate(const pt::ScanResult& scan, const Rules& rules,
// Задаём безопасный режим.
                                  bool safeMode = false,
// Задаём функцию отмены.
                                  std::function<bool()> cancelled = nullptr);

// Сериализация в формат {"version":"1","rules":[...]}.
// Объявляем превращение правил в JSON.
QString toJson(const Rules& rules);
// Объявляем чтение правил из JSON.
bool fromJson(const QByteArray& json, Rules* out, QString* error = nullptr);

// На этом группа заканчивается.
} // namespace pt::checkrules