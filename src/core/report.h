// Подсказываем компилятору не подключать файл дважды.
#pragma once

// Подключаем строку Qt.
#include <QString>

// Подключаем строку standard.
#include <string>

// Подключаем описание типов.
#include "types.h"

// Объявляем рабочее пространство, описанное в другом файле.
namespace pt::workspace { struct Workspace; }

// Объявляем пространство имён отчётов.
namespace pt::report {

// Язык подписей в отчётах: "ru" (по умолчанию) или "en".
// Выбираем язык подписей.
void setLanguage(const QString& code);
// Запоминаем значение «language».
QString language();

// Готовим обычный текстовый отчёт.
std::string makeText(const ScanResult& r, const workspace::Workspace* ws = nullptr);
// Готовим отчёт в виде веб-страницы.
std::string makeHtml(const ScanResult& r, const workspace::Workspace* ws = nullptr);
// Готовим отчёт в виде JSON.
std::string makeJson(const ScanResult& r, const workspace::Workspace* ws = nullptr);

// На этом группа заканчивается.
} // namespace pt::report