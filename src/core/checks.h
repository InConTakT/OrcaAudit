// Подсказываем компилятору не подключать файл дважды.
#pragma once

// Подключаем возможность хранить функцию.
#include <functional>

// Подключаем список.
#include <vector>

// Подключаем описание типов.
#include "types.h"

// Объявляем пространство имён проверок.
namespace pt::checks {

// Запоминаем значение «CancelFn».
using CancelFn = std::function<bool()>;

// safeMode = true отключает все активные зондирования (HTTP/FTP/Redis/Memcached),
// остаются только проверки по уже собранным баннерам.
// Запускаем проверки и собираем найденные проблемы.
std::vector<Finding> run(const ScanResult& result, bool safeMode = false,
// Запоминаем значение «cancelled».
                         CancelFn cancelled = nullptr);

// На этом группа заканчивается.
} // namespace pt::checks