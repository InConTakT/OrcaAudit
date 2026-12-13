// Говорим компилятору: включать этот файл только один раз.
#pragma once

// Подключаем типы фиксированной длины, например uint32_t.
#include <cstdint>
// Подключаем работу со строками.
#include <string>
// Подключаем списки значений.
#include <vector>

// Проверяем, что мы собираем программу для Windows.
// Проверяем, какие настройки включены.
#ifdef _WIN32
// Подключаем сетевые функции Windows.
#include <winsock2.h>
// Называем сокет Windows общим именем socket_t.
using socket_t = SOCKET;
// Для остальных систем делаем по-другому.
// Проверяем, какие настройки включены.
#else
// На Linux и других системах сокет — это файловый дескриптор.
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
// Называем сокет общим именем socket_t.
using socket_t = int;
// Проверяем, какие настройки включены.
#endif

// Открываем пространство имён сетевых функций pt::net.
namespace pt::net {

// Запускаем сетевую подсистему программы.
bool init();
// Завершаем работу сетевой подсистемы.
void cleanup();
// Проверяем, запущена ли программа с правами администратора.
bool isAdmin();

// Превращаем имя узла в IP-адрес.
uint32_t resolve(const std::string& host);
// Превращаем число обратно в текстовый IP-адрес.
std::string ipToString(uint32_t ip);
// Узнаём, с какого нашего адреса лучше идти к цели.
uint32_t sourceIpFor(const std::string& target);

// Ставим сокету предельное время ожидания приёма.
bool setRecvTimeout(socket_t s, int ms);
// Ставим сокету предельное время ожидания отправки.
bool setSendTimeout(socket_t s, int ms);
// Закрываем сокет.
void closeSocket(socket_t s);

// Соединяемся с узлом и возвращаем готовый сокет.
bool connectSocket(const std::string& host, uint16_t port, int timeoutMs, socket_t& out);
// Проверяем доступность порта простым TCP-соединением.
bool tcpConnect(const std::string& host, uint16_t port, int timeoutMs);
// Пингуем узел и при желании узнаём его TTL.
bool icmpPing(const std::string& host, int timeoutMs, int* ttl = nullptr);
// Читаем таблицу ARP — список соседей по сети.
std::vector<std::string> arpTable();

// На этом группа заканчивается.
} // namespace pt::net