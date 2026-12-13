// Подключаем описание панели журнала.
#include "logpanel.h"
// Подключаем цвета оформления.
#include "theme.h"

// Подключаем переключатель.
#include <QCheckBox>
// Подключаем рамку панели инструментов.
#include <QFrame>
// Подключаем заголовок.
#include <QLabel>
// Подключаем цвет.
#include <QColor>
// Подключаем дату и время.
#include <QDateTime>
// Подключаем работу с JSON.
#include <QJsonDocument>
// Подключаем отдельное поле JSON.
#include <QJsonObject>
// Подключаем работу с файлом.
#include <QFile>
// Подключаем ряд кнопок.
#include <QHBoxLayout>
// Подключаем поле ввода.
#include <QLineEdit>
// Подключаем окно сообщения.
#include <QMessageBox>
// Подключаем кнопку.
#include <QPushButton>
// Подключаем вид текста.
#include <QTextCharFormat>
// Подключаем указатель в тексте.
#include <QTextCursor>
// Подключаем столбец элементов.
#include <QVBoxLayout>

// Начинаем пространство имён интерфейса.
namespace ui {
// Начинаем скрытую часть файла.
namespace {
// Подписи для интерфейса: полные слова вместо непонятных аббревиатур.
// Подбираем подпись для уровня записи.
const char* tag(int level) {
// Функция switch: выполняет свою часть работы.
    switch (level) {
// Один из возможных вариантов.
    case 1: return "Успех";
// Один из возможных вариантов.
    case 2: return "Уязвимость";
// Один из возможных вариантов.
    case 3: return "Внимание";
// Если не подошёл ни один вариант.
    default: return "Информация";
// На этом блок заканчивается.
    }
// На этом блок заканчивается.
}
// На этом функция заканчивается.

// Стабильный машиночитаемый уровень для orcaaudit_events.jsonl — не зависит от подписей UI.
// Подбираем короткий код уровня для файла.
const char* levelCode(int level) {
// Функция switch: выполняет свою часть работы.
    switch (level) {
// Один из возможных вариантов.
    case 1: return "ok";
// Один из возможных вариантов.
    case 2: return "vuln";
// Один из возможных вариантов.
    case 3: return "warn";
// Если не подошёл ни один вариант.
    default: return "info";
// На этом блок заканчивается.
    }
// На этом блок заканчивается.
}
// Подбираем цвет для уровня записи.
QString color(int level) {
// Функция switch: выполняет свою часть работы.
    switch (level) {
// Один из возможных вариантов.
    case 1: return theme::colorSuccess();
// Один из возможных вариантов.
    case 2: return theme::colorDanger();
// Один из возможных вариантов.
    case 3: return theme::colorWarn();
// Если не подошёл ни один вариант.
    default: return "#8FA2A2";
// На этом блок заканчивается.
    }
// На этом блок заканчивается.
}
// На этом группа заканчивается.
} // namespace

// Вызываем LogPanel::LogPanel — делаем нужное действие.
LogPanel::LogPanel(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // Компактная панель инструментов одной строкой.
    auto* toolbar = new QFrame(this);
    toolbar->setObjectName("logToolbar");
    auto* bar = new QHBoxLayout(toolbar);
    bar->setContentsMargins(12, 6, 12, 6);
    bar->setSpacing(8);

    // Заголовок показывает сам док-виджет — внутренний дубликат не нужен.
    auto* title = new QLabel(tr("Журнал"), toolbar);
    title->setObjectName("logTitle");
    title->hide();

    filter_ = new QLineEdit(toolbar);
    filter_->setPlaceholderText(tr("Фильтр..."));
    filter_->setClearButtonEnabled(true);
    filter_->setMinimumWidth(180);
    filter_->setMaximumWidth(320);
    connect(filter_, &QLineEdit::textChanged, this, &LogPanel::refresh);
    bar->addWidget(filter_);

    const QString names[] = { tr("Информация"), tr("Успех"), tr("Уязвимости"), tr("Внимание") };
    const char* hints[] = {
        "Служебные сообщения и ход работы",
        "Успешно завершённые действия",
        "Найденные уязвимости и находки Medium+",
        "Ошибки и предупреждения"
    };
    for (int i = 0; i < 4; ++i) {
        show_[i] = new QCheckBox(names[i], toolbar);
        show_[i]->setChecked(true);
        show_[i]->setToolTip(QString::fromUtf8(hints[i]));
        connect(show_[i], &QCheckBox::toggled, this, &LogPanel::refresh);
        bar->addWidget(show_[i]);
    }

    bar->addStretch(1);

    autoscroll_ = new QPushButton(tr("Автопрокрутка"), toolbar);
    autoscroll_->setCheckable(true);
    autoscroll_->setChecked(true);
    autoscroll_->setToolTip(tr("Автоматически прокручивать журнал к последней записи"));
    bar->addWidget(autoscroll_);

    auto* clearBtn = new QPushButton(tr("Очистить"), toolbar);
    connect(clearBtn, &QPushButton::clicked, this, &LogPanel::clear);
    bar->addWidget(clearBtn);

    auto* saveBtn = new QPushButton(tr("Сохранить в файл"), toolbar);
    connect(saveBtn, &QPushButton::clicked, this, &LogPanel::save);
    bar->addWidget(saveBtn);

    auto* floatBtn = new QPushButton(QStringLiteral("⧉"), toolbar);
    floatBtn->setObjectName("logFloat");
    floatBtn->setFixedSize(28, 26);
    floatBtn->setToolTip(tr("В отдельное окно / вернуть в док"));
    connect(floatBtn, &QPushButton::clicked, this, &LogPanel::floatRequested);
    bar->addWidget(floatBtn);

    auto* closeBtn = new QPushButton(QStringLiteral("✕"), toolbar);
    closeBtn->setObjectName("logClose");
    closeBtn->setFixedSize(28, 26);
    closeBtn->setToolTip(tr("Скрыть журнал"));
    connect(closeBtn, &QPushButton::clicked, this, &LogPanel::closeRequested);
    bar->addWidget(closeBtn);

    root->addWidget(toolbar);

    view_ = new QPlainTextEdit(this);
    view_->setObjectName("logView");
    view_->setReadOnly(true);
    view_->setLineWrapMode(QPlainTextEdit::NoWrap);
    view_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    root->addWidget(view_, 1);
}


void LogPanel::setContext(const QString& context) { context_ = context; }

// Добавляем новую запись в журнал.
void LogPanel::append(int level, const QString& text) {
    // Готовим новую запись.
    Entry e;
    // Записываем уровень записи.
    e.level = level;
    // Берём текущее время по Гринвичу.
    const QDateTime now = QDateTime::currentDateTimeUtc();
    // Записываем короткое время для показа на экране.
    e.time = now.toString("HH:mm:ss");
    // Записываем полное время для файлов журнала.
    e.iso = now.toString(Qt::ISODate);
    // Записываем контекст, в котором сделана запись.
    e.context = context_;
    // Записываем текст записи.
    e.text = text;
    // Добавляем запись в общий список.
    entries_.push_back(e);
    // Убираем самые старые записи, если их стало больше двадцати тысяч.
    if (entries_.size() > 20000) entries_.remove(0, entries_.size() - 20000);
    // Показываем записи заново.
    refresh();
// На этом блок заканчивается.
}

// Показываем записи с учётом фильтра.
void LogPanel::refresh() {
    // Очищаем поле вывода.
    view_->clear();
    // Читаем текст фильтра.
    const QString needle = filter_->text();
    // Готовим курсор для записи текста.
    QTextCursor cursor(view_->document());
    // Проходим по всем записям журнала.
    for (const Entry& e : entries_) {
        // Пропускаем вид записей, который выключен переключателем.
        if (!show_[qBound(0, e.level, 3)]->isChecked()) continue;
        // Пропускаем запись, если она не содержит текст фильтра.
        if (!needle.isEmpty() && !e.text.contains(needle, Qt::CaseInsensitive)) continue;
        // Перемещаем курсор в конец текста.
        cursor.movePosition(QTextCursor::End);
        // Готовим формат текста для этого уровня записи.
        QTextCharFormat fmt;
        // Задаём цвет текста.
        fmt.setForeground(QColor(color(e.level)));
        // Применяем формат к курсору.
        cursor.setCharFormat(fmt);
        // Записываем строку с временем, подписью уровня и текстом.
        cursor.insertText(QString("[%1] %2  %3\n").arg(e.time, tag(e.level), e.text));
// На этом блок заканчивается.
    }
    // Прокручиваем журнал к концу, если включена автопрокрутка.
    if (autoscroll_->isChecked()) view_->moveCursor(QTextCursor::End);
// На этом блок заканчивается.
}

// Очищаем журнал.
void LogPanel::clear() {
// Делаем следующую маленькую часть работы.
    entries_.clear();
    // Очищаем поле вывода.
    view_->clear();
// На этом блок заканчивается.
}

// Сохраняем журнал в файлы.
void LogPanel::save() {
    // Готовим обычный текст журнала.
    QString text;
    // Готовим строки в формате JSON.
    QByteArray jsonLines;
    // Проходим по всем записям журнала.
    for (const Entry& e : entries_) {
        // Добавляем строку с полным временем, подписью уровня, контекстом и текстом.
        text += QString("[%1] [%2] %3  %4\n")
// Делаем следующую маленькую часть работы.
                    .arg(e.iso, tag(e.level), e.context.isEmpty() ? QStringLiteral("—") : e.context, e.text);
        // Готовим объект JSON для записи.
        QJsonObject obj;
        // Записываем время.
        obj.insert("ts", e.iso);
        // Записываем код уровня.
        obj.insert("level", levelCode(e.level));
        // Записываем контекст.
        obj.insert("context", e.context);
        // Записываем текст.
        obj.insert("message", e.text);
        // Добавляем компактную строку JSON к остальным.
        jsonLines += QJsonDocument(obj).toJson(QJsonDocument::Compact) + "\n";
// На этом блок заканчивается.
    }
    // Открываем файл обычного текста журнала.
    QFile f("orcaaudit_report.log");
    // Открываем файл событий в формате JSON.
    QFile jf("orcaaudit_events.jsonl");
    // Записываем обычный текст и запоминаем успех.
    const bool okText = f.open(QIODevice::WriteOnly | QIODevice::Text) && f.write(text.toUtf8()) >= 0;
    // Записываем строки JSON и запоминаем успех.
    const bool okJson = jf.open(QIODevice::WriteOnly | QIODevice::Text) && jf.write(jsonLines) >= 0;
    // Если хотя бы один файл не записался, сообщаем о проблеме.
    if (!okText || !okJson) {
        // Показываем предупреждение.
        QMessageBox::warning(this, "Журнал", "Не удалось записать файлы журнала");
        // Заканчиваем.
        return;
// На этом блок заканчивается.
    }
    // Сообщаем, что журнал сохранён.
    QMessageBox::information(this, "Журнал", "Журнал сохранён в orcaaudit_report.log и orcaaudit_events.jsonl");
// На этом блок заканчивается.
}

// На этом группа заканчивается.
} // namespace ui