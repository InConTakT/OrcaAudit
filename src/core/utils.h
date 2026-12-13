// Говорим компилятору: включать этот файл только один раз.
#pragma once

// Подключаем типы с точным размером.
#include <cstdint>
// Подключаем работу со строками.
#include <string>
// Подключаем работу со списками.
#include <vector>

// Открываем наше пространство имён pt.
namespace pt {

// Убираем лишние пробелы в начале и конце строки.
std::string trim(const std::string& s);
// Переводим строку в нижний регистр.
std::string toLower(std::string s);
// Разбиваем строку на части по заданному знаку.
std::vector<std::string> split(const std::string& s, char sep);
// Проверяем, есть ли одна строка внутри другой.
bool contains(const std::string& where, const std::string& what);
// Проверяем, что строка похожа на IP-адрес.
bool isValidIpv4(const std::string& s);
// Запоминаем значение «nowString».
std::string nowString();
// Запоминаем значение «nowIso».
std::string nowIso(); // ISO 8601 UTC для логов и отчётов

// Возвращает контрольную сумму в host order. Вызывающий обязан применить htons().
// Считаем контрольную сумму для заголовка.
uint16_t ipChecksum(const uint8_t* data, size_t len);
// Считаем контрольную сумму для TCP с адресами.
uint16_t tcpChecksum(uint32_t src, uint32_t dst, const uint8_t* tcp, size_t len);

// Разбираем строку с портами и возвращаем список номеров.
std::vector<uint16_t> parsePorts(const std::string& spec);
// Разворачиваем цели в список адресов.
std::vector<std::string> expandTargets(const std::string& spec, std::string* warning = nullptr);
// Убираем из списка цели, которые нужно пропустить.
std::vector<std::string> applyExcludes(std::vector<std::string> targets, const std::string& excludes);

// Заменяем опасные знаки на безопасные для HTML.
std::string escapeHtml(const std::string& s);

// Читаем файл, но не больше заданного размера.
bool readFileLimited(const std::string& path, std::string& out, size_t maxBytes = 4 * 1024 * 1024);

// На этом группа заканчивается.
} // namespace pt