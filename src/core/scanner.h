// Защищаем файл от повторного подключения.
#pragma once

// Подключаем обёртки для функций.
#include <functional>
// Подключаем работу со строками.
#include <string>

// Подключаем общие типы проекта.
#include "types.h"

// Открываем пространство имён сканера pt::scan.
namespace pt::scan {

// Запоминаем значение «LogFn».
using LogFn = std::function<void(const std::string&)>;
// Запоминаем значение «ProgressFn».
using ProgressFn = std::function<void(int)>;
// Запоминаем значение «CancelFn».
using CancelFn = std::function<bool()>;

// Запускаем сканирование по всем целям и портам.
ScanResult run(const ScanOptions& opt, LogFn log, ProgressFn progress, CancelFn cancelled);

// На этом группа заканчивается.
} // namespace pt::scan