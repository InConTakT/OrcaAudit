// Подключаем объявления рабочей сессии.
#include "workspace.h"
// Подключаем список заданий.
#include "labs.h"

// Подключаем работу с датой и временем.
#include <QDateTime>
// Подключаем работу с каталогами.
#include <QDir>
// Подключаем работу с файлами.
#include <QFile>
// Подключаем сведения о файле.
#include <QFileInfo>
// Подключаем массив JSON.
#include <QJsonArray>
// Подключаем документ JSON.
#include <QJsonDocument>
// Подключаем объект JSON.
#include <QJsonObject>
// Подключаем значение JSON.
#include <QJsonValue>
// Подключаем стандартные каталоги.
#include <QStandardPaths>

// Открываем пространство имён рабочей сессии.
namespace pt::workspace {
// Открываем внутренний блок с служебными функциями.
namespace {

// Единый формат метки времени для рабочих файлов: UTC в ISO 8601.
QString nowIso() {
    // Записываем время в формате ISO.
    return QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
// На этом блок заканчивается.
}

// Сохраняем сообщение об ошибке.
void setError(QString* error, const QString& message) {
    // Записываем ошибку, если есть куда.
    if (error) *error = message;
// На этом блок заканчивается.
}

// Превращаем доказательства в массив JSON.
QJsonArray evidenceToJson(const QVector<Evidence>& items) {
    // Готовим пустой массив.
    QJsonArray array;
// Функция for: выполняет свою часть работы.
    for (const Evidence& e : items) {
        // Готовим один объект.
        QJsonObject object;
        // Сохраняем номер находки.
        object.insert(QStringLiteral("findingId"), e.findingId);
        // Сохраняем адрес хоста.
        object.insert(QStringLiteral("host"), e.host);
        // Сохраняем вид записи.
        object.insert(QStringLiteral("kind"), e.kind);
        // Сохраняем данные.
        object.insert(QStringLiteral("data"), e.data);
        // Добавляем объект в массив.
        array.append(object);
// На этом блок заканчивается.
    }
// Возвращаем результат тому, кто вызвал функцию.
    return array;
// На этом блок заканчивается.
}

// Читаем доказательства из значения JSON.
QVector<Evidence> evidenceFromJson(const QJsonValue& value) {
    // Готовим пустой список.
    QVector<Evidence> out;
    // Проверяем, что это массив.
    if (!value.isArray()) return out;
    // Берём массив из значения.
    const QJsonArray array = value.toArray();
    // Готовим место для записей.
    out.reserve(array.size());
// Функция for: выполняет свою часть работы.
    for (const QJsonValue& item : array) {
        // Пропускаем элементы, которые не являются объектами.
        if (!item.isObject()) continue;
        // Приводим элемент к объекту.
        const QJsonObject object = item.toObject();
        // Готовим новое доказательство.
        Evidence e;
        // Читаем номер находки.
        e.findingId = object.value(QStringLiteral("findingId")).toString();
        // Читаем адрес хоста.
        e.host      = object.value(QStringLiteral("host")).toString();
        // Читаем вид записи.
        e.kind      = object.value(QStringLiteral("kind")).toString();
        // Читаем данные.
        e.data      = object.value(QStringLiteral("data")).toString();
        // Добавляем доказательство в список.
        out.push_back(e);
// На этом блок заканчивается.
    }
// Возвращаем результат тому, кто вызвал функцию.
    return out;
// На этом блок заканчивается.
}

// Превращаем прогресс заданий в массив JSON.
QJsonArray labsToJson(const QVector<LabProgress>& items) {
    // Готовим пустой массив.
    QJsonArray array;
// Функция for: выполняет свою часть работы.
    for (const LabProgress& p : items) {
        // Готовим один объект.
        QJsonObject object;
        // Сохраняем номер задания.
        object.insert(QStringLiteral("id"), p.id);
        // Сохраняем признак выполнения.
        object.insert(QStringLiteral("done"), p.done);
        // Сохраняем заметку.
        object.insert(QStringLiteral("note"), p.note);
        // Добавляем объект в массив.
        array.append(object);
// На этом блок заканчивается.
    }
// Возвращаем результат тому, кто вызвал функцию.
    return array;
// На этом блок заканчивается.
}

// Читаем прогресс заданий из значения JSON.
QVector<LabProgress> labsFromJson(const QJsonValue& value) {
    // Готовим пустой список.
    QVector<LabProgress> out;
    // Проверяем, что это массив.
    if (!value.isArray()) return out;
    // Берём массив из значения.
    const QJsonArray array = value.toArray();
    // Готовим место для записей.
    out.reserve(array.size());
// Функция for: выполняет свою часть работы.
    for (const QJsonValue& item : array) {
        // Пропускаем элементы, которые не являются объектами.
        if (!item.isObject()) continue;
        // Приводим элемент к объекту.
        const QJsonObject object = item.toObject();
        // Готовим новую запись о задании.
        LabProgress p;
        // Читаем номер задания.
        p.id   = object.value(QStringLiteral("id")).toString();
        // Читаем признак выполнения.
        p.done = object.value(QStringLiteral("done")).toBool(false);
        // Читаем заметку.
        p.note = object.value(QStringLiteral("note")).toString();
        // Добавляем запись в список.
        out.push_back(p);
// На этом блок заканчивается.
    }
// Возвращаем результат тому, кто вызвал функцию.
    return out;
// На этом блок заканчивается.
}

// На этом группа заканчивается.
} // namespace

// Запоминаем значение «defaultPath».
QString defaultPath() {
    // Узнаём каталог данных приложения.
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    // Если каталог данных недоступен, используем файл в текущем каталоге.
    return dir.isEmpty() ? QStringLiteral("orcaaudit-workspace.json")
// Делаем следующую маленькую часть работы.
                         : dir + QStringLiteral("/orcaaudit-workspace.json");
// На этом блок заканчивается.
}

// Превращаем рабочую сессию в текст JSON.
QString toJson(const Workspace& ws) {
    // Готовим корневой объект.
    QJsonObject root;
    // Сохраняем версию формата.
    root.insert(QStringLiteral("version"), QStringLiteral("1"));
    // Сохраняем название работы.
    root.insert(QStringLiteral("name"), ws.name);
    // Сохраняем разрешение.
    root.insert(QStringLiteral("authorization"), ws.authorization);
    // Сохраняем разрешённые цели.
    root.insert(QStringLiteral("scope"), ws.scope);
    // Сохраняем заметки.
    root.insert(QStringLiteral("notes"), ws.notes);
    // Если метка времени не задана, формируем её при сериализации.
    // Сохраняем время обновления.
    root.insert(QStringLiteral("updatedAt"), ws.updatedAt.isEmpty() ? nowIso() : ws.updatedAt);
    // Сохраняем доказательства.
    root.insert(QStringLiteral("evidence"), evidenceToJson(ws.evidence));
    // Сохраняем прогресс заданий.
    root.insert(QStringLiteral("labs"), labsToJson(ws.labs));

    // Готовим документ с отступами.
    const QJsonDocument document(root);
// Возвращаем результат тому, кто вызвал функцию.
    return QString::fromUtf8(document.toJson(QJsonDocument::Indented));
// На этом блок заканчивается.
}

// Читаем рабочую сессию из текста JSON.
bool fromJson(const QByteArray& json, Workspace* ws, QString* error) {
    // Проверяем, что есть куда загрузить сессию.
    if (!ws) {
        // Сообщаем об отсутствии места для загрузки.
        setError(error, QStringLiteral("некуда загрузить рабочую сессию"));
// Возвращаем результат тому, кто вызвал функцию.
        return false;
// На этом блок заканчивается.
    }

    // Готовим место для ошибки разбора.
    QJsonParseError parseError{};
    // Читаем документ из текста.
    const QJsonDocument document = QJsonDocument::fromJson(json, &parseError);
    // Проверяем, что текст прочитан и содержит объект.
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        // Сообщаем, что JSON не подходит.
        setError(error, QStringLiteral("некорректный JSON рабочей сессии: %1")
// Делаем следующую маленькую часть работы.
                            .arg(parseError.errorString()));
// Возвращаем результат тому, кто вызвал функцию.
        return false;
// На этом блок заканчивается.
    }

    // Берём корневой объект из документа.
    const QJsonObject root = document.object();
    // Неизвестную версию отклоняем, но отсутствующее поле версии разрешаем.
    // Читаем версию файла.
    const QJsonValue version = root.value(QStringLiteral("version"));
    // Проверяем, что версия нам известна.
    if (!version.isUndefined() && !version.isNull() && version.toString() != QStringLiteral("1")) {
        // Сообщаем о неподдерживаемой версии.
        setError(error, QStringLiteral("неподдерживаемая версия файла рабочей сессии"));
// Возвращаем результат тому, кто вызвал функцию.
        return false;
// На этом блок заканчивается.
    }

    // Сбрасываем состояние к значениям по умолчанию: отсутствующие поля не наследуются.
    // Очищаем сессию перед загрузкой.
    *ws = Workspace{};
    // Читаем название работы.
    ws->name         = root.value(QStringLiteral("name")).toString(ws->name);
    // Читаем разрешение.
    ws->authorization = root.value(QStringLiteral("authorization")).toString();
    // Читаем разрешённые цели.
    ws->scope        = root.value(QStringLiteral("scope")).toString();
    // Читаем заметки.
    ws->notes        = root.value(QStringLiteral("notes")).toString();
    // Читаем время обновления.
    ws->updatedAt    = root.value(QStringLiteral("updatedAt")).toString();
    // Читаем доказательства.
    ws->evidence     = evidenceFromJson(root.value(QStringLiteral("evidence")));
    // Читаем прогресс заданий.
    ws->labs         = labsFromJson(root.value(QStringLiteral("labs")));
// Возвращаем результат тому, кто вызвал функцию.
    return true;
// На этом блок заканчивается.
}

// Сохраняем рабочую сессию в файл.
bool save(const Workspace& ws, const QString& path, QString* error) {
    // Проверяем, что путь не пустой.
    if (path.isEmpty()) {
        // Сообщаем о пустом пути.
        setError(error, QStringLiteral("путь к файлу рабочей сессии пуст"));
// Возвращаем результат тому, кто вызвал функцию.
        return false;
// На этом блок заканчивается.
    }

    // Файл может лежать в ещё не существующем каталоге данных приложения.
    // Узнаём каталог, где лежит файл.
    const QString dir = QFileInfo(path).absolutePath();
// Функция if: выполняет свою часть работы.
    if (!dir.isEmpty() && !QDir().mkpath(dir)) {
        // Сообщаем, что каталог создать не удалось.
        setError(error, QStringLiteral("не удалось создать каталог: %1").arg(dir));
// Возвращаем результат тому, кто вызвал функцию.
        return false;
// На этом блок заканчивается.
    }

// Запоминаем значение «file».
    QFile file(path);
    // Открываем файл на запись.
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        // Сообщаем, что открыть файл не удалось.
        setError(error, QStringLiteral("не удалось открыть файл для записи: %1")
// Делаем следующую маленькую часть работы.
                            .arg(file.errorString()));
// Возвращаем результат тому, кто вызвал функцию.
        return false;
// На этом блок заканчивается.
    }

    // Готовим текст сессии в байтах.
    const QByteArray data = toJson(ws).toUtf8();
    // Проверяем, что всё записалось.
    if (file.write(data) != static_cast<qint64>(data.size())) {
        // Сообщаем, что записать файл не удалось.
        setError(error, QStringLiteral("не удалось записать файл рабочей сессии: %1")
// Делаем следующую маленькую часть работы.
                            .arg(file.errorString()));
        // Закрываем файл.
        file.close();
// Возвращаем результат тому, кто вызвал функцию.
        return false;
// На этом блок заканчивается.
    }
    // Закрываем файл.
    file.close();
// Возвращаем результат тому, кто вызвал функцию.
    return true;
// На этом блок заканчивается.
}

// Загружаем рабочую сессию из файла.
bool load(const QString& path, Workspace* ws, QString* error) {
    // Проверяем, что есть куда загрузить сессию.
    if (!ws) {
        // Сообщаем об отсутствии места для загрузки.
        setError(error, QStringLiteral("некуда загрузить рабочую сессию"));
// Возвращаем результат тому, кто вызвал функцию.
        return false;
// На этом блок заканчивается.
    }

// Запоминаем значение «file».
    QFile file(path);
    // Проверяем, что файл существует.
    if (!file.exists()) {
        // Сообщаем, что файл не найден.
        setError(error, QStringLiteral("файл рабочей сессии не найден: %1").arg(path));
// Возвращаем результат тому, кто вызвал функцию.
        return false;
// На этом блок заканчивается.
    }
    // Открываем файл для чтения.
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        // Сообщаем, что открыть файл не удалось.
        setError(error, QStringLiteral("не удалось открыть файл рабочей сессии: %1")
// Делаем следующую маленькую часть работы.
                            .arg(file.errorString()));
// Возвращаем результат тому, кто вызвал функцию.
        return false;
// На этом блок заканчивается.
    }
    // Читаем файл и разбираем его содержимое.
    return fromJson(file.readAll(), ws, error);
// На этом блок заканчивается.
}

// Обновляем сессию по результатам скана.
void syncFromScan(Workspace* ws, const pt::ScanResult& scan) {
    // Проверяем, что сессия задана.
    if (!ws) return;

    // Ручные доказательства сохраняем в исходном порядке, находки добавляем заново,
    // чтобы повторная синхронизация не создавала дубликаты.
    // Готовим новый список доказательств.
    QVector<Evidence> merged;
// Функция for: выполняет свою часть работы.
    for (const Evidence& e : ws->evidence) {
        // Оставляем только ручные записи.
        if (e.kind == QStringLiteral("manual")) merged.push_back(e);
// На этом блок заканчивается.
    }
// Функция for: выполняет свою часть работы.
    for (const pt::Finding& finding : scan.findings) {
        // Готовим новое доказательство.
        Evidence e;
        // Сохраняем номер находки.
        e.findingId = QString::fromStdString(finding.id);
        // Сохраняем адрес хоста.
        e.host      = QString::fromStdString(finding.host);
        // Отмечаем, что запись пришла из скана.
        e.kind      = QStringLiteral("finding");
        // Сохраняем данные находки.
        e.data      = QString::fromStdString(finding.evidence);
        // Добавляем доказательство в список.
        merged.push_back(e);
// На этом блок заканчивается.
    }
    // Заменяем старые доказательства новыми.
    ws->evidence = merged;

    // Прогресс обновляем на месте: заметки и уже выполненные задания не теряются.
    // Берём список всех заданий.
    const QVector<labs::Lab> catalogue = labs::all();
// Функция for: выполняет свою часть работы.
    for (LabProgress& progress : ws->labs) {
// Функция for: выполняет свою часть работы.
        for (const labs::Lab& lab : catalogue) {
            // Пропускаем задания с другим номером.
            if (lab.id != progress.id) continue;
            // Отмечаем задание выполненным, если скан его нашёл.
            if (labs::evaluate(lab, scan).done) progress.done = true;
            // Заканчиваем поиск нужного задания.
            break;
// На этом блок заканчивается.
        }
// На этом блок заканчивается.
    }
// На этом блок заканчивается.
}

// На этом группа заканчивается.
} // namespace pt::workspace