// Подключаем объявления плагинов.
#include "plugins.h"
// Подключаем встроенные проверки.
#include "builtinplugins.h"

// Подключаем работу с каталогами.
#include <QDir>
// Подключаем проверку библиотек.
#include <QLibrary>
// Подключаем загрузчик плагинов.
#include <QPluginLoader>

// Открываем пространство имён плагинов.
namespace pt::plugins {

// Загружаем все плагины из каталога.
QVector<Loaded> loadAll(const QString& dir, QStringList* errors) {
    // Готовим список загруженных плагинов.
    QVector<Loaded> result;
    // Открываем заданный каталог.
    const QDir folder(dir);
    // Проверяем, что каталог есть.
    if (!folder.exists()) {
        // Готовим сообщение об отсутствии каталога.
        const QString message = QStringLiteral("Каталог плагинов не существует: %1").arg(dir);
        // Добавляем сообщение в список ошибок.
        if (errors) errors->append(message);
// Возвращаем результат тому, кто вызвал функцию.
        return result;
// На этом блок заканчивается.
    }

    // Собираем имена файлов в каталоге.
    const QStringList files =
// Делаем следующую маленькую часть работы.
        folder.entryList(QDir::Files | QDir::Readable | QDir::NoDotAndDotDot, QDir::Name);
// Функция for: выполняет свою часть работы.
    for (const QString& name : files) {
        // Обычные файлы (README, конфиги и т.п.) не являются плагинами: пропускаем молча.
        // Пропускаем файлы, которые не являются библиотеками.
        if (!QLibrary::isLibrary(name)) continue;

        // Получаем полный путь к файлу.
        const QString path = folder.absoluteFilePath(name);
        // Готовим загрузчик для этого файла.
        QPluginLoader loader(path);
        // Пытаемся получить объект плагина.
        QObject* instance = loader.instance();
        // Проверяем, удалось ли загрузить плагин.
        if (!instance) {
            // Библиотека найдена, но как плагин не загрузилась (например, нет зависимости).
            // Готовим запись о неудачной загрузке.
            Loaded item;
            // Сохраняем путь к файлу.
            item.path = path;
            // Сохраняем текст ошибки.
            item.error = QStringLiteral("Не удалось загрузить плагин %1: %2")
// Делаем следующую маленькую часть работы.
                             .arg(path)
// Делаем следующую маленькую часть работы.
                             .arg(loader.errorString());
            // Добавляем ошибку в общий список.
            if (errors) errors->append(item.error);
            // Добавляем запись в результат.
            result.push_back(item);
// Переходим к следующему элементу.
            continue;
// На этом блок заканчивается.
        }

        // Приводим объект к нужному интерфейсу.
        CheckPluginInterface* iface = qobject_cast<CheckPluginInterface*>(instance);
        // Готовим запись об одном плагине.
        Loaded item;
        // Сохраняем путь к файлу.
        item.path = path;
        // QPluginLoader не выгружает библиотеку при уничтожении локального объекта,
        // поэтому экземпляр остаётся живым; QPointer лишь отслеживает его удаление.
        // Сохраняем слежку за жизнью объекта.
        item.object = instance;
        // Сохраняем интерфейс проверки.
        item.iface = iface;
        // Проверяем, подходит ли интерфейс.
        if (!iface) {
            // Сохраняем сообщение о неподходящем интерфейсе.
            item.error = QStringLiteral("Плагин не реализует CheckPluginInterface: %1").arg(path);
            // Добавляем ошибку в общий список.
            if (errors) errors->append(item.error);
// На этом блок заканчивается.
        }
        // Добавляем плагин в результат.
        result.push_back(item);
// На этом блок заканчивается.
    }
// Возвращаем результат тому, кто вызвал функцию.
    return result;
// На этом блок заканчивается.
}

// Возвращаем встроенные проверки.
QVector<Loaded> builtinAll() { return pt::builtin::all(); }

// Запускаем все подходящие плагины.
std::vector<pt::Finding> runAll(const QVector<Loaded>& plugins, const pt::ScanResult& scan) {
    // Готовим общий список находок.
    std::vector<pt::Finding> all;
// Функция for: выполняет свою часть работы.
    for (const Loaded& plugin : plugins) {
        // Если плагин уже выгружен, QPointer станет nullptr: не трогаем висящий iface.
        // Пропускаем плагины, которые нельзя использовать.
        if (!plugin.enabled || !plugin.valid() || !plugin.object) continue;
        // Получаем находки от плагина.
        const std::vector<pt::Finding> found = plugin.iface->check(scan);
        // Добавляем их в общий список.
        all.insert(all.end(), found.begin(), found.end());
// На этом блок заканчивается.
    }
// Возвращаем результат тому, кто вызвал функцию.
    return all;
// На этом блок заканчивается.
}

// На этом группа заканчивается.
} // namespace pt::plugins