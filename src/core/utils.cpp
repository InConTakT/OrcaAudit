// Подключаем объявления функций из нашего заголовка.
#include "utils.h"
// Подключаем кнопку-ограничения из типов.
#include "types.h"

// Если собираем под Windows, подключаем сетевые функции Windows.
#ifdef _WIN32
// Если короткий режим WinAPI ещё не включён, включаем его.
#ifndef WIN32_LEAN_AND_MEAN
// Включаем короткий режим WinAPI.
#define WIN32_LEAN_AND_MEAN
// Конец условия.
#endif
// Подключаем Winsock.
#include <winsock2.h>
// На других системах берём обычные сетевые заголовки.
#else
// Подключаем адреса и протоколы.
#include <netinet/in.h>
// Конец условия.
#endif

// Подключаем работу со временем.
#include <chrono>
// Подключаем проверку букв и пробелов.
#include <cctype>
// Подключаем перевод строк в числа.
#include <cstdlib>
// Подключаем работу с датой.
#include <ctime>
// Подключаем чтение файлов.
#include <fstream>
// Подключаем поток строк.
#include <sstream>

// Пишем string, vector и прочие имена просто, без std::.
using namespace std;

// Открываем наше пространство имён.
namespace pt {

// Убираем пробелы в начале и конце строки.
string trim(const string& text) {
    // BEGIN — первый знак, который не пробел.
    size_t begin = 0;
    // END — позиция сразу после последнего не-пробела.
    size_t end = text.size();
    // Сдвигаем BEGIN вправо, пока идут пробелы.
    while (begin < end && isspace(static_cast<unsigned char>(text[begin]))) begin++;
    // Сдвигаем END влево, пока идут пробелы.
    while (end > begin && isspace(static_cast<unsigned char>(text[end - 1]))) end--;
    // Отдаём среднюю часть строки без пробелов по краям.
    return text.substr(begin, end - begin);
}

// Переводим строку в нижний регистр.
string toLower(string text) {
    // Проходим по каждому знаку строки.
    for (size_t i = 0; i < text.size(); i++) {
        // Заменяем знак на его нижнюю версию.
        text[i] = static_cast<char>(tolower(static_cast<unsigned char>(text[i])));
    }
    // Отдаём переработанную строку.
    return text;
}

// Разбиваем строку на части по заданному знаку.
vector<string> split(const string& text, char sep) {
    // Готовим пустой список частей.
    vector<string> parts;
    // Здесь собираем текущую часть.
    string current;
    // Перебираем все знаки строки.
    for (char c : text) {
        // Если встретили разделитель, сохраняем часть.
        if (c == sep) {
            // Добавляем собранную часть в список.
            parts.push_back(current);
            // Начинаем собирать новую часть.
            current.clear();
        // Если разделителя нет, продолжаем собирать часть.
        } else {
            // Добавляем знак в текущую часть.
            current.push_back(c);
        }
    }
    // Сохраняем последнюю часть после последнего разделителя.
    parts.push_back(current);
    // Отдаём готовый список.
    return parts;
}

// Проверяем, есть ли одна строка внутри другой.
bool contains(const string& where, const string& what) {
    // Пустая искомая строка не считается найденной.
    if (what.empty()) return false;
    // Ищем совпадение и сообщаем, нашли или нет.
    if (where.find(what) != string::npos) return true;
    // Совпадения нет.
    return false;
}

// Проверяем, что строка похожа на IP-адрес вида 192.168.0.1.
bool isValidIpv4(const string& text) {
    // Разбиваем адрес на четыре части по точкам.
    vector<string> parts = split(text, '.');
    // Если частей не четыре, это не адрес.
    if (parts.size() != 4) return false;
    // Проверяем каждую часть отдельно.
    for (const string& part : parts) {
        // Пустая часть или слишком длинная — ошибка.
        if (part.empty() || part.size() > 3) return false;
        // Начинаем собирать число с нуля.
        int value = 0;
        // Перебираем знаки части.
        for (char c : part) {
            // Встретилась не цифра — адрес не подходит.
            if (c < '0' || c > '9') return false;
            // Добавляем очередную цифру к числу.
            value = value * 10 + (c - '0');
        }
        // Часть больше 255 не подходит.
        if (value > 255) return false;
    }
    // Все четыре части подошли.
    return true;
}

// Возвращаем текущее время в виде «ЧАСЫ:МИНУТЫ:СЕКУНДЫ».
string nowString() {
    // Забираем текущее время у системы.
    time_t t = time(nullptr);
    // Готовим место для разложенного времени.
    tm timeValue{};
// В Windows функция разложения времени называется localtime_s.
#ifdef _WIN32
    // Разлагаем время в локальном часовом поясе.
    localtime_s(&timeValue, &t);
// В остальных системах используется localtime_r.
#else
    // Разлагаем время в локальном часовом поясе.
    localtime_r(&t, &timeValue);
// Конец условия.
#endif
    // Готовим буфер под текст времени.
    char buffer[32]{};
    // Записываем в буфер часы, минуты и секунды.
    strftime(buffer, sizeof(buffer), "%H:%M:%S", &timeValue);
    // Отдаём получившийся текст.
    return string(buffer);
}

// Возвращаем текущее время по Гринвичу в формате ISO 8601.
string nowIso() {
    // Забираем текущее время у системы.
    time_t t = time(nullptr);
    // Готовим место для разложенного времени.
    tm timeValue{};
// В Windows функция разложения времени называется gmtime_s.
#ifdef _WIN32
    // Разлагаем время по Гринвичу.
    gmtime_s(&timeValue, &t);
// В остальных системах используется gmtime_r.
#else
    // Разлагаем время по Гринвичу.
    gmtime_r(&t, &timeValue);
// Конец условия.
#endif
    // Готовим буфер под текст времени.
    char buffer[32]{};
    // Записываем дату и время с суффиксом Z.
    strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%SZ", &timeValue);
    // Отдаём получившийся текст.
    return string(buffer);
}

// Считаем контрольную сумму IP-заголовка.
uint16_t ipChecksum(const uint8_t* data, size_t len) {
    // Начинаем суммировать с нуля.
    uint32_t sum = 0;
    // Берём данные по два байта за раз.
    for (size_t i = 0; i + 1 < len; i += 2) {
        // Складываем пару байтов как одно 16-битное число.
        sum += (static_cast<uint32_t>(data[i]) << 8) | data[i + 1];
    }
    // Если остался один байт, добавляем и его.
    if (len & 1) sum += static_cast<uint32_t>(data[len - 1]) << 8;
    // Переносим старшие разряды обратно в младшие, пока они есть.
    while (sum >> 16) sum = (sum & 0xFFFF) + (sum >> 16);
    // Инвертируем биты и отдаём результат.
    return static_cast<uint16_t>(~sum & 0xFFFF);
}

// Считаем контрольную сумму TCP с ложным заголовком из адресов.
uint16_t tcpChecksum(uint32_t src, uint32_t dst, const uint8_t* tcp, size_t len) {
    // Готовим двенадцать байт ложного заголовка.
    uint8_t pseudo[12]{};
    // Записываем адрес отправителя, байт за байтом.
    pseudo[0] = static_cast<uint8_t>(src >> 24);
    pseudo[1] = static_cast<uint8_t>(src >> 16);
    pseudo[2] = static_cast<uint8_t>(src >> 8);
    pseudo[3] = static_cast<uint8_t>(src);
    // Записываем адрес получателя, байт за байтом.
    pseudo[4] = static_cast<uint8_t>(dst >> 24);
    pseudo[5] = static_cast<uint8_t>(dst >> 16);
    pseudo[6] = static_cast<uint8_t>(dst >> 8);
    pseudo[7] = static_cast<uint8_t>(dst);
    // Восьмой байт нулевой, девятый содержит номер протокола TCP.
    pseudo[8] = 0;
    pseudo[9] = IPPROTO_TCP;
    // Записываем длину TCP-части старшим и младшим байтом.
    pseudo[10] = static_cast<uint8_t>((len >> 8) & 0xFF);
    pseudo[11] = static_cast<uint8_t>(len & 0xFF);
    // Собираем один список байт: ложный заголовок и сам TCP-блок.
    vector<uint8_t> bytes;
    // Копируем ложный заголовок в список.
    for (size_t i = 0; i < sizeof(pseudo); i++) bytes.push_back(pseudo[i]);
    // Добавляем в конец сам TCP-блок.
    for (size_t i = 0; i < len; i++) bytes.push_back(tcp[i]);
    // Считаем сумму по всему собранному списку.
    return ipChecksum(bytes.data(), bytes.size());
}

// Добавляем порт в список, если он подходит по диапазону.
static void addPort(vector<uint16_t>& out, int value) {
    // Порты бывают только от одного до 65535.
    if (value > 0 && value <= 65535) {
        // Добавляем подходящий порт в список.
        out.push_back(static_cast<uint16_t>(value));
    }
}

// Сортируем порты по возрастанию и убираем повторы.
static void cleanPorts(vector<uint16_t>& ports) {
    // Для каждого номера порта храним, встречался он или нет.
    bool seen[65536] = {};
    // Отмечаем все порты, которые уже есть в списке.
    for (uint16_t port : ports) seen[port] = true;
    // Очищаем список перед сборкой результата.
    ports.clear();
    // Проходим номера по порядку, поэтому результат сразу отсортирован.
    for (int i = 0; i < 65536; i++) {
        // Если такой порт был, добавляем его в список.
        if (seen[i]) ports.push_back(static_cast<uint16_t>(i));
    }
}

// Разбираем строку с портами и возвращаем список номеров.
vector<uint16_t> parsePorts(const string& spec) {
    // Заранее выбранные часто используемые порты.
    static const int top[] = {
        // Первая группа номеров.
        1,2,3,4,5,7,9,13,19,20,21,22,23,25,37,49,53,67,68,69,79,80,81,82,83,84,85,88,89,90,
        // Вторая группа номеров.
        99,110,111,113,119,123,135,137,138,139,143,161,162,179,389,427,443,445,465,512,513,514,
        // Третья группа номеров.
        515,520,523,548,554,587,593,623,626,631,636,873,902,989,990,993,995,1025,1026,1027,
        // Четвёртая группа номеров.
        1028,1029,1080,1099,1194,1433,1434,1521,1720,1723,1883,1900,2049,2082,2083,2086,2087,
        // Пятая группа номеров.
        2089,2095,2096,2121,2181,2375,2483,3128,3306,3389,3690,4443,4444,4567,5000,5060,5432,
        // Шестая группа номеров.
        5631,5632,5900,5901,5984,6000,6001,6379,6443,6666,6667,7001,7070,8000,8008,8009,8069,
        // Седьмая группа номеров.
        8080,8081,8088,8090,8098,8161,8181,8222,8443,8500,8545,8649,8880,8888,9000,9042,9090,
        // Последняя группа номеров.
        9092,9200,9418,9443,10000,11211,16379,27017,50000
    };
    // Готовим список портов.
    vector<uint16_t> out;
    // Убираем лишние пробелы вокруг строки.
    string s = trim(spec);
    // Приводим строку к нижнему регистру один раз.
    string lower = toLower(s);
    // Пустая строка, top1000 и 1-1000 означают первая тысяча портов.
    if (lower.empty() || lower == "top1000" || lower == "1-1000") {
        // Добавляем порты от одного до тысячи.
        for (int i = 1; i <= 1000; i++) addPort(out, i);
    // Быстрый набор берём из заранее составленного списка.
    } else if (lower == "top100" || lower == "-f" || lower == "fast") {
        // Копируем каждый порт из массива в список.
        for (size_t i = 0; i < sizeof(top) / sizeof(top[0]); i++) addPort(out, top[i]);
    // Все порты — это диапазон от одного до 65535.
    } else if (lower == "all" || lower == "-p-") {
        // Добавляем все возможные порты.
        for (int i = 1; i <= 65535; i++) addPort(out, i);
    // Иначе пользователь перечислил порты и диапазоны через запятую.
    } else {
        // Проходим по каждой части строки.
        for (const string& part : split(s, ',')) {
            // Убираем пробелы вокруг части.
            string p = trim(part);
            // Пустую часть пропускаем.
            if (p.empty()) continue;
            // Ищем тире — признак диапазона.
            size_t dash = p.find('-');
            // Если тире есть, разбираем диапазон.
            if (dash != string::npos) {
                // Читаем начало диапазона.
                int a = atoi(trim(p.substr(0, dash)).c_str());
                // Читаем конец диапазона.
                int b = atoi(trim(p.substr(dash + 1)).c_str());
                // Если начало позже конца, меняем местами.
                if (a > b) {
                    // Сохраняем начало во временной переменной.
                    int temp = a;
                    // Ставим конец на место начала.
                    a = b;
                    // Возвращаем сохранённое начало в конец.
                    b = temp;
                }
                // Добавляем все порты диапазона, не выходя за 65535.
                for (int i = a; i <= b && i <= 65535; i++) addPort(out, i);
            // Иначе это один порт.
            } else {
                // Добавляем один port.
                addPort(out, atoi(p.c_str()));
            }
        }
    }
    // Сортируем порты и убираем повторы.
    cleanPorts(out);
    // Если ничего не получилось, используем порт восемьдесят.
    if (out.empty()) addPort(out, 80);
    // Отдаём готовый список.
    return out;
}

// Переводим текст адреса в число.
static uint32_t ipNum(const string& text) {
    // Начинаем с нуля.
    uint32_t value = 0;
    // Берём каждую часть адреса и добавляем её к числу.
    for (const string& part : split(text, '.')) value = (value << 8) | static_cast<uint32_t>(atoi(part.c_str()));
    // Отдаём получившееся число.
    return value;
}

// Переводим число обратно в текст адреса.
static string numIp(uint32_t value) {
    // Собираем четыре части через точки.
    string result = to_string((value >> 24) & 0xFF) + "." + to_string((value >> 16) & 0xFF) + "." +
                    to_string((value >> 8) & 0xFF) + "." + to_string(value & 0xFF);
    // Отдаём готовый адрес.
    return result;
}

// Разворачиваем одну цель в список адресов.
vector<string> expandTargets(const string& spec, string* warning) {
    // Готовим пустой список адресов.
    vector<string> out;
    // Если передали переменную для предупреждения, очищаем её.
    if (warning) warning->clear();
    // Убираем пробелы вокруг цели.
    string s = trim(spec);
    // Пустая цель не даёт адресов.
    if (s.empty()) return out;

    // Цель с собакой означает файл со списком адресов.
    if (s.size() > 4 && s.front() == '@') {
        // Здесь будет содержимое файла.
        string data;
        // Читаем файл, но не больше одного мегабайта.
        if (readFileLimited(s.substr(1), data, 1024 * 1024)) {
            // Перебираем строки файла.
            for (string line : split(data, '\n')) {
                // Убираем пробелы вокруг строки.
                line = trim(line);
                // Пустые строки и комментарии пропускаем.
                if (!line.empty() && line[0] != '#') out.push_back(line);
            }
        }
        // Файл разобран, другие варианты уже не нужны.
        return out;
    }

    // Ищем дробь — признак подсети вида 192.168.0.0/24.
    size_t slash = s.find('/');
    // Если дробь есть, разворачиваем подсеть.
    if (slash != string::npos) {
        // Берём адрес до дроби.
        string base = s.substr(0, slash);
        // Читаем длину маски после дроби.
        int prefix = atoi(s.substr(slash + 1).c_str());
        // Неправильный адрес или маска вне пределов — возвращаем пусто.
        if (!isValidIpv4(base) || prefix < 8 || prefix > 30) return out;
        // Переводим адрес в число.
        uint32_t net = ipNum(base);
        // Считаем маску по длине префикса.
        uint32_t mask = 0xFFFFFFFFu << (32 - prefix);
        // Находим первый адрес подсети.
        uint32_t first = net & mask;
        // Считаем, сколько адресов нужно перебрать.
        uint32_t count = 1u << (32 - prefix);
        // Ограничиваем очень большие подсети.
        if (count > limits::kMaxHostsPerTarget) {
            // Оставляем не больше 4095 адресов.
            count = static_cast<uint32_t>(limits::kMaxHostsPerTarget);
            // Сообщаем пользователю, что список урезан.
            if (warning) {
                // Собираем текст предупреждения по частям.
                *warning = "CIDR " + s + ": включено 4095 адресов (лимит 4096, запрошено " +
                           to_string(1u << (32 - prefix)) + ")";
            }
        }
        // Добавляем адреса подсети, пропуская нулевой.
        for (uint32_t i = 1; i < count; i++) out.push_back(numIp(first + i));
        // Подсеть разобрана.
        return out;
    }

    // Ищем последнее тире — признак диапазона вида 192.168.0.1-20.
    size_t dash = s.rfind('-');
    // Если тире есть, разворачиваем диапазон.
    if (dash != string::npos) {
        // Берём адрес до тире.
        string base = s.substr(0, dash);
        // Читаем последний номер после тире.
        int last = atoi(s.substr(dash + 1).c_str());
        // Разбиваем адрес на четыре части.
        vector<string> parts = split(base, '.');
        // Если адрес не подходит, возвращаем пусто.
        if (parts.size() != 4 || !isValidIpv4(base)) return out;
        // Читаем первый номер из последней части адреса.
        int first = atoi(parts[3].c_str());
        // Собираем начало адреса без последней части.
        string prefix = parts[0] + "." + parts[1] + "." + parts[2] + ".";
        // Если конец раньше начала, диапазон неверный.
        if (last < first) return out;
        // Ограничиваем слишком большой диапазон.
        if (last - first > static_cast<int>(limits::kMaxHostsPerTarget)) {
            // Сообщаем пользователю об ограничении.
            if (warning) *warning = "Диапазон " + s + " ограничен 4096 адресами";
            // Ничего не добавляем.
            return out;
        }
        // Добавляем все адреса диапазона.
        for (int i = first; i <= last; i++) out.push_back(prefix + to_string(i));
        // Диапазон разобран.
        return out;
    }

    // Обычная цель — просто добавляем её как есть.
    out.push_back(s);
    // Отдаём список.
    return out;
}

// Убираем из списка те цели, которые попали под исключения.
vector<string> applyExcludes(vector<string> targets, const string& excludes) {
    // Если исключений нет, возвращаем исходный список.
    if (trim(excludes).empty()) return targets;
    // Разбиваем исключения по запятым.
    vector<string> ex = split(excludes, ',');
    // Убираем пробелы вокруг каждого исключения.
    for (string& e : ex) e = trim(e);
    // Готовим список оставшихся целей.
    vector<string> out;
    // Перебираем все цели.
    for (const string& t : targets) {
        // Пока считаем, что цель оставляем.
        bool skip = false;
        // Сравниваем цель с каждым исключением.
        for (const string& e : ex) {
            // Пустые исключения пропускаем.
            if (e.empty()) continue;
            // Полное совпадение или начало со звёздочкой означает пропуск.
            if (e.back() == '*') {
                // Берём часть исключения без звёздочки.
                string start = e.substr(0, e.size() - 1);
                // Проверяем, начинается ли цель с этой части.
                if (t.rfind(start, 0) == 0) skip = true;
            // Без звёздочки требуется полное совпадение.
            } else if (t == e) {
                // Помечаем цель на пропуск.
                skip = true;
            }
            // Дальше сравнивать не нужно.
            if (skip) break;
        }
        // Добавляем цель, если она не исключена.
        if (!skip) out.push_back(t);
    }
    // Отдаём очищенный список.
    return out;
}

// Заменяем опасные знаки на безопасные для HTML.
string escapeHtml(const string& text) {
    // Готовим место для результата.
    string out;
    // Перебираем каждый знак строки.
    for (char c : text) {
        // Амперсанд пишем как специальную запись.
        if (c == '&') out += "&amp;";
        // Открывающую скобку заменяем.
        else if (c == '<') out += "&lt;";
        // Закрывающую скобку заменяем.
        else if (c == '>') out += "&gt;";
        // Кавычку заменяем.
        else if (c == '"') out += "&quot;";
        // Переход строки заменяем тегом br.
        else if (c == '\n') out += "<br>";
        // Остальные знаки оставляем как есть.
        else out += c;
    }
    // Отдаём безопасный текст.
    return out;
}

// Читаем файл, но не больше заданного числа байт.
bool readFileLimited(const string& path, string& out, size_t maxBytes) {
    // Открываем файл для чтения байтов.
    ifstream file(path, ios::binary);
    // Если файл не открылся, сообщаем об ошибке.
    if (!file) return false;
    // Очищаем результат перед чтением.
    out.clear();
    // Заранее reservим небольшой объём, чтобы не перевыделять память.
    size_t reserveSize = maxBytes;
    // Не reservим больше восьми килобайт за раз.
    if (reserveSize > 8192) reserveSize = 8192;
    // Готовим место под первые байты.
    out.reserve(reserveSize);
    // Готовим буфер для чтения кусками.
    char buffer[8192];
    // Читаем, пока не набрали лимит.
    while (out.size() < maxBytes) {
        // Считаем, сколько байт ещё можно прочитать.
        size_t rest = maxBytes - out.size();
        // Не читаем больше размера буфера.
        if (rest > sizeof(buffer)) rest = sizeof(buffer);
        // Читаем очередную порцию.
        file.read(buffer, static_cast<streamsize>(rest));
        // Запоминаем, сколько байт реально прочитали.
        streamsize got = file.gcount();
        // Добавляем прочитанное к результату.
        if (got > 0) out.append(buffer, static_cast<size_t>(got));
        // Если прочитали меньше, чем просили, файл закончился.
        if (got < static_cast<streamsize>(rest)) break;
    }
    // Файл прочитан успешно.
    return true;
}

// Закрываем наше пространство имён.
} // namespace pt
