// Подключаем описание вкладок.
#include "tabs.h"
// Подключаем буфер обмена для кнопки «Копировать».
#include <QApplication>
// Подключаем события показа и скрытия виджета.
#include <QHideEvent>
#include <QShowEvent>
#include <QClipboard>
// Подключаем открытие папки плагинов.
#include <QDesktopServices>
#include <QUrl>
// Подключаем политики изменения размера.
#include <QSizePolicy>
// Подключаем описание разделов меню.
#include "navmodel.h"
// Подключаем цвета и оформление.
#include "theme.h"
// Подключаем запросы к службе имён.
#include "core/dns.h"
// Подключаем обмен по протоколу файлов.
#include "core/smb.h"
// Подключаем запросы по протоколу управления.
#include "core/snmp.h"
// Подключаем проверку сертификатов.
#include "core/tls.h"
// Подключаем трассировку маршрута.
#include "core/traceroute.h"
// Подключаем разные мелкие функции.
#include "core/utils.h"

// Подключаем запуск работы в другом потоке.
#include <QtConcurrent/QtConcurrentRun>
// Подключаем алгоритмы.
#include <algorithm>
// Подключаем сохранение функций.
#include <functional>
// Подключаем флажок.
#include <QCheckBox>
// Подключаем цвет.
#include <QColor>
// Подключаем кисть для заливки ячеек.
#include <QBrush>
// Подключаем анимацию появления строк.
#include <QVariantAnimation>
// Подключаем кривые сглаживания анимации.
#include <QEasingCurve>
// Подключаем безопасный указатель на объект.
#include <QPointer>
// Подключаем базовый класс событий.
#include <QEvent>
// Подключаем умные указатели для флага завершения.
#include <memory>
// Подключаем выпадающий список.
#include <QComboBox>
// Подключаем данные программы.
#include <QCoreApplication>
// Подключаем дату и время.
#include <QDateTime>
// Подключаем папки.
#include <QDir>
// Подключаем окно выбора файла.
#include <QFileDialog>
// Подключаем сведения о файле.
#include <QFileInfo>
// Подключаем шрифт.
#include <QFont>
// Подключаем раскладку формы.
#include <QFormLayout>
// Подключаем наблюдатель за фоновой задачей.
#include <QFutureWatcher>
// Подключаем раскладку по клеткам.
#include <QGridLayout>
// Подключаем группу полей.
#include <QGroupBox>
// Подключаем заголовок таблицы.
#include <QHeaderView>
// Подключаем окно ввода.
#include <QInputDialog>
// Подключаем сочетания клавиш.
#include <QKeySequence>
// Подключаем сетевой адрес.
#include <QHostAddress>
// Подключаем раскладку по строке.
#include <QHBoxLayout>
// Подключаем надпись.
#include <QLabel>
// Подключаем строку ввода.
#include <QLineEdit>
// Подключаем обычный список.
#include <QListWidget>
// Подключаем окно сообщения.
#include <QMessageBox>
// Подключаем сетевые адаптеры.
#include <QNetworkInterface>
// Подключаем рисование.
#include <QPainter>
// Подключаем поле простого текста.
#include <QPlainTextEdit>
// Подключаем стандартные папки.
#include <QStandardPaths>
// Подключаем таймер.
#include <QTimer>
// Подключаем конический градиент для луча радара.
#include <QConicalGradient>
// Подключаем тригонометрию.
#include <QtMath>
// Подключаем полосу выполнения.
#include <QProgressBar>
// Подключаем кнопку.
#include <QPushButton>
// Подключаем область прокрутки.
#include <QScrollArea>
// Подключаем правила изменения размера.
#include <QSizePolicy>
// Подключаем разделитель.
#include <QSplitter>
// Подключаем поле с числом.
#include <QSpinBox>
// Подключаем переключатель страниц.
#include <QStackedWidget>
// Подключаем вкладки.
#include <QTabWidget>
// Подключаем таблицу.
#include <QTableWidget>
// Подключаем строку таблицы.
#include <QTableWidgetItem>
// Подключаем дерево.
#include <QTreeWidget>
// Подключаем строку дерева.
#include <QTreeWidgetItem>
// Подключаем большое текстовое поле.
#include <QTextEdit>
// Подключаем адрес ссылки.
#include <QUrl>
// Подключаем раскладку по столбцу.
#include <QVBoxLayout>
// Подключаем список карточек.
#include <QVector>

// Объявляем пространство имён интерфейса.
namespace ui {
// Начинаем скрытое пространство имён.
namespace {

// Небольшой радар: вращающийся луч на главном экране.
class RadarWidget : public QWidget {
public:
    explicit RadarWidget(QWidget* parent = nullptr) : QWidget(parent) {
        setObjectName("radar");
        setFixedSize(132, 132);
        timer_ = new QTimer(this);
        // 30 мс — примерно 33 кадра в секунду: плавно и почти не грузит ЦП.
        timer_->setInterval(30);
        connect(timer_, &QTimer::timeout, this, [this] {
            angle_ = (angle_ + 3) % 360;
            update();
        });
    }

    // Непрерывное вращение, пока главный экран виден.
    void startAnimation() {
        timer_->start();
        update();
    }

    void stopAnimation() { timer_->stop(); }

    // Новый результат сканирования — начинаем проход с нуля.
    void sweep() {
        angle_ = 0;
        startAnimation();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const QRectF area = rect().adjusted(6, 6, -6, -6);
        const QPointF c = area.center();
        const qreal rad = qMin(area.width(), area.height()) / 2.0;

        // Сетка и крест.
        p.setPen(QPen(QColor("#2C5A7A"), 1));
        p.setBrush(Qt::NoBrush);
        for (int i = 1; i <= 3; ++i) p.drawEllipse(c, rad * i / 3.0, rad * i / 3.0);
        p.drawLine(QLineF(c.x() - rad, c.y(), c.x() + rad, c.y()));
        p.drawLine(QLineF(c.x(), c.y() - rad, c.x(), c.y() + rad));

        // Светящийся сектор луча.
        QConicalGradient glow(c, angle_);
        glow.setColorAt(0.0, QColor(74, 158, 255, 0));
        glow.setColorAt(0.78, QColor(74, 158, 255, 30));
        glow.setColorAt(1.0, QColor(74, 158, 255, 150));
        p.setPen(Qt::NoPen);
        p.setBrush(glow);
        p.drawEllipse(c, rad, rad);

        // Сам луч и центр.
        const qreal a = qDegreesToRadians(static_cast<qreal>(angle_));
        p.setPen(QPen(QColor("#4A9EFF"), 2));
        p.drawLine(QLineF(c, QPointF(c.x() + rad * qCos(a), c.y() + rad * qSin(a))));
        p.setBrush(QColor("#4A9EFF"));
        p.drawEllipse(c, 3, 3);
    }

private:
    QTimer* timer_ = nullptr;
    int angle_ = 0;
};

// Общая основа для небольших анимаций в разных разделах.
class AnimWidget : public QWidget {
public:
    AnimWidget(QWidget* parent, int w, int h) : QWidget(parent) {
        setFixedSize(w, h);
        setObjectName("anim");
        auto* timer = new QTimer(this);
        timer->setInterval(45);
        connect(timer, &QTimer::timeout, this, [this] {
            phase_ = (phase_ + 3) % 360;
            update();
        });
        timer->start();
    }

protected:
    int phase_ = 0;
};

// Сканирование: пакеты, бегущие по линии.
class FlowWidget : public AnimWidget {
public:
    explicit FlowWidget(QWidget* parent) : AnimWidget(parent, 88, 30) {}
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const qreal y = height() / 2.0;
        p.setPen(QPen(QColor("#2C5A7A"), 2));
        p.drawLine(QLineF(8, y, width() - 8, y));
        for (int i = 0; i < 3; ++i) {
            const qreal t = qSin(qDegreesToRadians(phase_ + i * 80.0)) * 0.5 + 0.5;
            const qreal x = 10 + t * (width() - 20);
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(74, 158, 255, 120 + i * 45));
            p.drawEllipse(QPointF(x, y), 4 - i, 4 - i);
        }
    }
};

// Протоколы: бегущая волна.
class WaveWidget : public AnimWidget {
public:
    explicit WaveWidget(QWidget* parent) : AnimWidget(parent, 88, 30) {}
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        QPen pen(QColor("#4A9EFF"), 2);
        p.setPen(pen);
        QPointF prev;
        for (int x = 6; x <= width() - 6; x += 3) {
            const qreal y = height() / 2.0 + qSin((x + phase_) / 9.0) * 6.0;
            if (x > 6) p.drawLine(prev, QPointF(x, y));
            prev = QPointF(x, y);
        }
    }
};

// Wi-Fi / Bluetooth: антенна с расходящимися волнами и знак Bluetooth.
// Свой таймер и движение по координатам: одну только пульсацию видно плохо.
class AirWidget : public QWidget {
public:
    explicit AirWidget(QWidget* parent) : QWidget(parent) {
        setFixedSize(88, 30);
        setObjectName("anim");
        auto* timer = new QTimer(this);
        timer->setInterval(30);
        connect(timer, &QTimer::timeout, this, [this] {
            phase_ = (phase_ + 6) % 360;
            update();
        });
        timer->start();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);

        // Три кольца расходятся от антенны и гаснут — полный цикл 1,8 с.
        const QPointF center(20, 23);
        const qreal wave = (phase_ % 180) / 180.0;
        for (int i = 0; i < 3; ++i) {
            const qreal t = wave - i * 0.22;
            if (t < 0.0 || t > 1.0) continue;
            const qreal r = 4 + t * 16;
            const int alpha = qMax(20, int(220 * (1.0 - t)));
            p.setPen(QPen(QColor(74, 158, 255, alpha), 2));
            p.drawArc(QRectF(center.x() - r, center.y() - r, 2 * r, 2 * r),
                      180 * 16, 180 * 16);
        }
        // Яркая точка бежит по дуге — это движение видно сразу.
        const qreal sweep = qDegreesToRadians(qreal(180 + phase_ % 180));
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#9CC8FF"));
        p.drawEllipse(QPointF(center.x() + 19 * qCos(sweep),
                              center.y() + 19 * qSin(sweep)), 2.5, 2.5);
        p.setBrush(QColor("#4A9EFF"));
        p.drawEllipse(center, 3, 3);

        // Bluetooth: руна и маркер, едущий вверх-вниз по её стойке.
        p.setPen(QPen(QColor("#35C9B8"), 2));
        p.setBrush(Qt::NoBrush);
        const qreal x = 60, top = 5, middle = 15, bottom = 25;
        p.drawLine(QPointF(x, top), QPointF(x, bottom));
        p.drawLine(QPointF(x, top), QPointF(x + 7, middle - 3));
        p.drawLine(QPointF(x + 7, middle - 3), QPointF(x, middle));
        p.drawLine(QPointF(x, middle), QPointF(x + 7, middle + 3));
        p.drawLine(QPointF(x + 7, middle + 3), QPointF(x, bottom));
        p.drawLine(QPointF(x - 5, middle - 4), QPointF(x + 5, middle + 4));
        const qreal t = (qSin(qDegreesToRadians(qreal(phase_))) + 1.0) / 2.0;
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#A7F3E6"));
        p.drawEllipse(QPointF(x, top + t * (bottom - top)), 3, 3);
    }

private:
    int phase_ = 0;
};

// Web: вращающийся каркас глобуса.
class GlobeWidget : public AnimWidget {
public:
    explicit GlobeWidget(QWidget* parent) : AnimWidget(parent, 62, 62) {}
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const QPointF c = rect().center();
        const qreal r = 24;
        p.setPen(QPen(QColor("#4A9EFF"), 1.5));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(c, r, r);
        p.drawLine(QLineF(c.x() - r, c.y(), c.x() + r, c.y()));
        const qreal a = qCos(qDegreesToRadians(phase_)) * r;
        const qreal b = qSin(qDegreesToRadians(phase_)) * r;
        p.drawEllipse(QRectF(c.x() - qAbs(a), c.y() - r, 2 * qAbs(a), 2 * r));
        p.drawEllipse(QRectF(c.x() - r, c.y() - qAbs(b), 2 * r, 2 * qAbs(b)));
    }
};

// Лаборатория: поднимающиеся пузырьки в колбе.
class BubblesWidget : public AnimWidget {
public:
    explicit BubblesWidget(QWidget* parent) : AnimWidget(parent, 62, 62) {}
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const QPointF c = rect().center();
        p.setPen(QPen(QColor("#2C5A7A"), 2));
        p.setBrush(Qt::NoBrush);
        p.drawLine(QLineF(c.x() - 7, 9, c.x() - 7, 23));
        p.drawLine(QLineF(c.x() + 7, 9, c.x() + 7, 23));
        p.drawLine(QLineF(c.x() - 7, 9, c.x() + 7, 9));
        p.drawEllipse(QRectF(c.x() - 19, c.y() - 10, 38, 36));
        for (int i = 0; i < 3; ++i) {
            const qreal t = ((phase_ + i * 120) % 360) / 360.0;
            const qreal y = c.y() + 24 - t * 32;
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(74, 158, 255, 90 + i * 45));
            p.drawEllipse(QPointF(c.x() - 10 + i * 10, y), 3 + i, 3 + i);
        }
    }
};

// Правила: вращающаяся шестерня.
class GearWidget : public AnimWidget {
public:
    explicit GearWidget(QWidget* parent) : AnimWidget(parent, 62, 62) {}
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const QPointF c = rect().center();
        p.save();
        p.translate(c);
        p.rotate(phase_);
        p.setPen(QPen(QColor("#4A9EFF"), 4));
        for (int i = 0; i < 8; ++i) {
            p.rotate(45);
            p.drawLine(QLineF(0, -17, 0, -24));
        }
        p.restore();
        p.setPen(QPen(QColor("#4A9EFF"), 2));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(c, 15, 15);
        p.setBrush(QColor("#2C5A7A"));
        p.drawEllipse(c, 5, 5);
    }
};

// Плагины: орбиты с точками.
class OrbitWidget : public AnimWidget {
public:
    explicit OrbitWidget(QWidget* parent) : AnimWidget(parent, 62, 62) {}
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const QPointF c = rect().center();
        p.setPen(QPen(QColor("#2C5A7A"), 1));
        p.setBrush(Qt::NoBrush);
        for (int i = 1; i <= 3; ++i) p.drawEllipse(c, i * 7, i * 7);
        p.setPen(Qt::NoPen);
        for (int i = 0; i < 3; ++i) {
            const qreal a = qDegreesToRadians(phase_ * (i + 1) + i * 90.0);
            const qreal r = 7 + i * 7;
            p.setBrush(QColor(74, 158, 255, 110 + i * 45));
            p.drawEllipse(QPointF(c.x() + r * qCos(a), c.y() + r * qSin(a)), 3, 3);
        }
    }
};

// Находки: столбики уровня риска.
class BarsWidget : public AnimWidget {
public:
    explicit BarsWidget(QWidget* parent) : AnimWidget(parent, 88, 30) {}
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);
        for (int i = 0; i < 5; ++i) {
            const qreal t = qSin(qDegreesToRadians(phase_ + i * 45.0)) * 0.5 + 0.5;
            const qreal h = 5 + t * 17;
            p.setBrush(QColor(74, 158, 255, 90 + i * 30));
            p.drawRoundedRect(QRectF(8 + i * 15, height() - 4 - h, 9, h), 2, 2);
        }
    }
};

// Пустое состояние трассировки: нарисованный значок маршрута из трёх узлов.
// Текстовый глиф выглядит мелким, поэтому сеть рисуем средствами QPainter.
class TraceRouteIcon : public QWidget {
public:
    explicit TraceRouteIcon(QWidget* parent = nullptr) : QWidget(parent) {
        setObjectName("traceEmptyIcon");
        setFixedSize(112, 40);
        setAttribute(Qt::WA_TransparentForMouseEvents, true);
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const qreal y = height() / 2.0;
        const int nodes[] = { 16, 56, 96 };

        // Пунктирная линия маршрута между узлами.
        p.setPen(QPen(QColor("#2C5A7A"), 2, Qt::DashLine));
        p.drawLine(QLineF(nodes[0], y, nodes[2], y));

        // Узлы: крайние — контуры, средний — активный узел с подсветкой.
        for (int i = 0; i < 3; ++i) {
            const QPointF c(nodes[i], y);
            const bool active = (i == 1);
            if (active) {
                QColor glow = QColor(theme::colorAccent());
                glow.setAlpha(45);
                p.setPen(Qt::NoPen);
                p.setBrush(glow);
                p.drawEllipse(c, 12, 12);
            }
            p.setPen(QPen(QColor(theme::colorAccent()), 2));
            p.setBrush(QColor(active ? theme::colorAccent() : "#0B0F19"));
            p.drawEllipse(c, 6, 6);
        }
    }
};

// Делаем карточку с числом и подписью.
QWidget* metricCard(const QString& caption, QWidget* parent, QLabel*& valueOut) {
// Запоминаем значение «w».
    auto* w = new QFrame(parent);
    // Строка показания, а не карточка: отделена тонкой линией.
    w->setObjectName("scanCard");
    auto* box = new QHBoxLayout(w);
    box->setContentsMargins(12, 8, 12, 8);
    box->setSpacing(8);
    // Делаем надпись с названием.
    auto* name = new QLabel(caption, w);
    name->setObjectName("metricCaption");
    // Делаем надпись с числом.
    auto* value = new QLabel("0", w);
    value->setObjectName("metric");
    // Подпись слева, число справа — как в приборе.
    box->addWidget(name, 1);
    box->addWidget(value, 0, Qt::AlignRight);
    // Отдаём надпись с числом наружу.
    valueOut = value;
// Возвращаем результат тому, кто вызвал функцию.
    return w;
// На этом блок заканчивается.
}

// Делаем группу полей с заголовком.
QGroupBox* group(const QString& title, QWidget* parent) {
// Запоминаем значение «g».
    auto* g = new QGroupBox(title, parent);
// Возвращаем результат тому, кто вызвал функцию.
    return g;
// На этом блок заканчивается.
}

// Подбираем цвет под важность находки.
QString severityColor(pt::Severity s) {
    // Смотрим, какая важность была передана.
    switch (s) {
    // Для самой высокой важности берём красный цвет.
    case pt::Severity::Critical: return "#EF4444";
    // Для высокой важности берём оранжевый цвет.
    case pt::Severity::High: return "#F97316";
    // Для средней важности берём жёлтый цвет.
    case pt::Severity::Medium: return "#EAB308";
    // Для низкой и информационной важности — приглушённый серо-голубой.
    case pt::Severity::Low:
    default: return "#64748B";
// На этом блок заканчивается.
    }
// На этом блок заканчивается.
}

// Подбираем цвет по строковому коду важности из правил.
QColor severityColorByCode(const QString& code) {
    const QString value = code.trimmed().toLower();
    if (value == QStringLiteral("critical")) return QColor("#EF4444");
    if (value == QStringLiteral("high")) return QColor("#F97316");
    if (value == QStringLiteral("medium")) return QColor("#EAB308");
    return QColor("#64748B");
}

// Фон для «пилюли» важности в таблице правил.
QColor severityBadgeBackground(const QString& code) {
    const QString value = code.trimmed().toLower();
    if (value == QStringLiteral("critical")) return QColor("#3B1D24");
    if (value == QStringLiteral("high")) return QColor("#3B2A18");
    if (value == QStringLiteral("medium")) return QColor("#3B3518");
    return QColor("#1E293B");
}

// Любой сетевой запрос уходит в пул потоков: GUI не должен замирать на таймауте.
// Объявляем шаблон для запуска работы в другом потоке.
template <typename T, typename Fn>
// Запускаем работу и ждём её окончания.
void runAsync(QObject* owner, Fn fn, std::function<void(const T&)> onDone) {
    // Делаем наблюдателя за фоновой задачей.
    auto* watcher = new QFutureWatcher<T>(owner);
    // Когда работа закончится, показываем её результат.
    QObject::connect(watcher, &QFutureWatcher<T>::finished, owner, [watcher, onDone]() {
        // Передаём результат наружу.
        onDone(watcher->result());
// Делаем следующую маленькую часть работы.
        watcher->deleteLater();
// На этом запись заканчивается.
    });
    // Отдаём задачу в общий поток.
    watcher->setFuture(QtConcurrent::run(fn));
// На этом блок заканчивается.
}

// Приводим важность из списка к строке.
QString severityComboName(const QString& code) {
    // Проверяем самую высокую важность.
    if (code == "critical") return QStringLiteral("critical");
    // Проверяем высокую важность.
    if (code == "high") return QStringLiteral("high");
    // Проверяем среднюю важность.
    if (code == "medium") return QStringLiteral("medium");
    // Проверяем низкую важность.
    if (code == "low") return QStringLiteral("low");
// Возвращаем результат тому, кто вызвал функцию.
    return QStringLiteral("info");
// На этом блок заканчивается.
}

// Один адрес этой машины: IPv4 и имя адаптера, которому он принадлежит.
struct LocalAddress {
    // Храним сам адрес.
    QString ip;
    // Храним имя адаптера.
    QString adapter;
// На этом описание заканчивается.
};

// Ядро сканера разрешает только IPv4 (net::resolve), поэтому IPv6-адреса
// в список не попадают. Петлевой адрес есть всегда, даже без сети.
// Собираем адреса этой машины.
QList<LocalAddress> detectLocalAddresses() {
    // Готовим пустой список адресов.
    QList<LocalAddress> out;
    // Добавляем петлевой адрес.
    out.append({ QStringLiteral("127.0.0.1"), QStringLiteral("loopback") });
    // Запоминаем уже найденные адреса.
    QStringList seen{ QStringLiteral("127.0.0.1") };
// Функция for: выполняет свою часть работы.
    for (const auto& iface : QNetworkInterface::allInterfaces()) {
        // Смотрим состояние адаптера.
        const QNetworkInterface::InterfaceFlags flags = iface.flags();
        // Пропускаем выключенные адаптеры.
        if (!(flags & QNetworkInterface::IsUp) || !(flags & QNetworkInterface::IsRunning)) continue;
// Функция for: выполняет свою часть работы.
        for (const auto& entry : iface.addressEntries()) {
            // Берём сам адрес.
            const QHostAddress ip = entry.ip();
            // Пропускаем адреса не IPv4.
            if (ip.protocol() != QHostAddress::IPv4Protocol) continue;
            // Переводим адрес в текст.
            const QString text = ip.toString();
            // Пропускаем пустой и уже найденный адрес.
            if (text == QStringLiteral("0.0.0.0") || seen.contains(text)) continue;
            // Запоминаем адрес.
            seen.append(text);
            // Добавляем адрес с именем адаптера.
            out.append({ text, iface.humanReadableName() });
// На этом блок заканчивается.
        }
// На этом блок заканчивается.
    }
// Возвращаем результат тому, кто вызвал функцию.
    return out;
// На этом блок заканчивается.
}

// Название типа внешнего плагина зависит от системы.
QString pluginKindLabel() {
#ifdef Q_OS_WIN
    return QStringLiteral("DLL");
#else
    return QStringLiteral("SO");
#endif
}

// На этом группа заканчивается.
} // namespace

// ------------------------------------------------------------------ Дашборд

// Вызываем SignalWidget::SignalWidget — делаем нужное действие.
SignalWidget::SignalWidget(QWidget* parent) : QWidget(parent) {
    // Задаём высоту экрана.
    setFixedHeight(76);
    // Делаем таймер для движения сигнала.
    auto* timer = new QTimer(this);
    // Задаём частоту срабатывания таймера.
    timer->setInterval(70);
    // При каждом срабатывании двигаем сигнал.
    connect(timer, &QTimer::timeout, this, [this] {
        // Сдвигаем сигнал вперёд.
        phase_ += 0.0022;
        // Начинаем сначала, когда сдвиг стал слишком большим.
        if (phase_ > 1.0) phase_ -= 1.0;
        // Перерисовываем экран.
        update();
// На этом запись заканчивается.
    });
    // Включаем таймер.
    timer->start();
// На этом блок заканчивается.
}

// Рисуем сигнал на экране.
void SignalWidget::paintEvent(QPaintEvent*) {
    // Готовим инструмент для рисования.
    QPainter p(this);
    // Выключаем сглаживание линий.
    p.setRenderHint(QPainter::Antialiasing, false);
    // Узнаём ширину и высоту экрана.
    const int w = width(), h = height();
    // Заливаем экран тёмным цветом.
    p.fillRect(rect(), QColor("#0A1A28"));

    // Фиксированный спектр: естественный «след» сканирования, а не декоративный шум.
    // Задаём высоту полосок spectra.
    static const int spectrum[] = {
        // Первая строка высот.
        18,24,15,31,42,27,19,36,55,38,22,29,47,64,41,26,
        // Вторая строка высот.
        33,58,72,49,30,38,66,81,54,35,44,62,88,57,39,28,
        // Третья строка высот.
        46,70,53,34,25,41,59,76,48,31,22,37,52,68,43,27,
        // Четвёртая строка высот.
        35,49,61,40,24,30,45,57,36,21,28,39,51,33,20,26
// На этом описание заканчивается.
    };
    // Считаем число полосок.
    const int n = static_cast<int>(sizeof(spectrum) / sizeof(spectrum[0]));
    // Считаем ширину одной полоски.
    const double step = static_cast<double>(w) / n;
// Функция for: выполняет свою часть работы.
    for (int i = 0; i < n; ++i) {
        // Считаем высоту полоски.
        const int bh = qMax(2, static_cast<int>(spectrum[i] * 0.58 * (h - 10)));
        // Считаем положение полоски.
        const QRectF r(i * step + 1, h - 5 - bh, qMax(1.0, step - 2), bh);
        // Проверяем, potrzebна ли яркая полоска.
        const bool hot = spectrum[i] >= 70;
        // Выбираем цвет полоски.
        QColor c = hot ? QColor(theme::colorAccent()) : QColor("#2C5A7A");
        // Задаём прозрачность цвета.
        c.setAlpha(hot ? 230 : 120);
        // Рисуем полоску.
        p.fillRect(r, c);
// На этом блок заканчивается.
    }

    // Считаем положение движущейся линии.
    const int sx = static_cast<int>(phase_ * w);
    // Выбираем светлый цвет линии.
    p.setPen(QPen(QColor("#EAF4FA"), 1));
    // Рисуем движущуюся линию.
    p.drawLine(sx, 4, sx, h - 4);

    // Выбираем цвет нижней линии.
    p.setPen(QPen(QColor("#1D3B52"), 1));
    // Рисуем линию внизу экрана.
    p.drawLine(0, h - 1, w, h - 1);
// На этом блок заканчивается.
}

// ------------------------------------------------------------------ Карта маршрута

// Вызываем TraceMapWidget::TraceMapWidget — делаем нужное действие.
TraceMapWidget::TraceMapWidget(QWidget* parent) : QWidget(parent) {
    // Задаём минимальную высоту карты.
    setMinimumHeight(150);
    // Растягиваем карту по ширине и держим высоту фиксированной.
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
// На этом блок заканчивается.
}

// Запоминаем маршрут и готовим карту к перерисовке.
void TraceMapWidget::setHops(const QVector<pt::trace::Hop>& hops) {
    // Сохраняем список хопов.
    hops_ = hops;
    // Считаем, сколько узлов будет в одной строке.
    const int cols = qMin(6, qMax(1, hops_.size()));
    // Считаем, сколько строк узлов получится.
    const int rows = (hops_.size() + cols - 1) / cols;
    // Подбираем высоту карты под число строк.
    setFixedHeight(qMax(150, 24 + rows * 58 + 10));
    // Просим перерисовать карту.
    update();
// На этом блок заканчивается.
}

// Рисуем карту маршрута по хопам.
void TraceMapWidget::paintEvent(QPaintEvent*) {
    // Готовим инструмент для рисования.
    QPainter p(this);
    // Включаем сглаживание линий.
    p.setRenderHint(QPainter::Antialiasing);
    // Заливаем карту тёмным цветом.
    p.fillRect(rect(), QColor("#0A1A28"));
    // Проверяем, есть ли пройденные хопы. Пустая карта не рисуется:
    // подсказку показывает таблица, чтобы текст не дублировался.
    if (hops_.isEmpty()) return;

    // Считаем число узлов.
    const int n = hops_.size();
    // Считаем число колонок.
    const int cols = qMin(6, n);
    // Считаем ширину одной клетки.
    const double cellW = static_cast<double>(width()) / cols;
    // Задаём высоту клетки.
    const double cellH = 58.0;
    // Задаём отступ сверху.
    const double top = 24.0;

    // Соединения между соседними хопами (including переход на следующую строку).
    p.setPen(QPen(QColor("#2C5A7A"), 2));
    // Соединяем соседние узлы линиями.
    for (int i = 0; i + 1 < n; ++i) {
        // Считаем точку текущего узла.
        const QPointF a((i % cols + 0.5) * cellW, top + (i / cols) * cellH);
        // Считаем точку следующего узла.
        const QPointF b(((i + 1) % cols + 0.5) * cellW, top + ((i + 1) / cols) * cellH);
        // Рисуем линию между узлами.
        p.drawLine(a, b);
// На этом блок заканчивается.
    }

    // Рисуем сами узлы с подписями.
    for (int i = 0; i < n; ++i) {
        // Берём текущий хоп.
        const auto& hop = hops_[i];
        // Считаем центр узла.
        const QPointF center((i % cols + 0.5) * cellW, top + (i / cols) * cellH);
        // Проверяем, последний ли это узел.
        const bool last = (i == n - 1);
        // Последний узел выделяем цветом, остальные делаем тёмными.
        p.setBrush(QColor(last ? theme::colorAccent() : "#1D3B52"));
        // Подбираем цвет обводки узла.
        p.setPen(QPen(QColor(last ? theme::colorAccent() : "#7A9AB0"), 1));
        // Рисуем кружок узла.
        p.drawEllipse(center, 7, 7);
        // Выбираем светлый цвет подписи.
        p.setPen(QColor("#EAF4FA"));
        // Берём текущий шрифт.
        QFont f = p.font();
        // Уменьшаем шрифт подписи.
        f.setPointSize(8);
        // Применяем шрифт.
        p.setFont(f);
        // Собираем подпись с номером и адресом.
        const QString label = QString("TTL %1 · %2").arg(hop.ttl).arg(hop.address);
        // Пишем подпись под узлом.
        p.drawText(QRectF(center.x() - cellW / 2, center.y() + 10, cellW, 24),
// Делаем следующую маленькую часть работы.
                   Qt::AlignHCenter | Qt::TextWordWrap, label);
// На этом блок заканчивается.
    }
// На этом блок заканчивается.
}

// ------------------------------------------------------------------ Таблица маршрута

// Цвет задержки: зелёный до 30 мс, жёлтый до 100 мс, красный дальше и на таймауте.
QColor rttColor(int rttMs, bool timedOut) {
    // Проверяем, был ли таймаут.
    if (timedOut || rttMs < 0) return QColor("#F87171");
    // Проверяем быстрый ответ.
    if (rttMs < 30) return QColor("#34D399");
    // Проверяем приемлемый ответ.
    if (rttMs <= 100) return QColor("#FBBF24");
    // Всё остальное — медленный ответ.
    return QColor("#F87171");
}

// Мини-полоса задержки из шести сегментов.
QString pingBar(int rttMs) {
    // Ограничиваем число заполненных сегментов.
    const int filled = qBound(1, (rttMs + 9) / 20, 6);
    // Готовим пустую полосу.
    QString bar(6, QChar(0x2591));
    // Заполняем её по размеру задержки.
    for (int i = 0; i < filled; ++i) bar[i] = QChar(0x2588);
    // Возвращаем готовую полосу.
    return bar;
}

// Вызываем TraceRouteTable::TraceRouteTable — делаем нужное действие.
TraceRouteTable::TraceRouteTable(QWidget* parent) : QTableWidget(0, 5, parent) {
    // Задаём оформление таблицы.
    setObjectName("traceTable");
    // Готовим названия колонок.
    const QStringList columns = {
        tr("Хоп (#)"), tr("IP-адрес"), tr("Имя хоста (PTR / Hostname)"),
        tr("Задержка (RTT, мс)"), tr("Визуализация пинга / Статус")
    };
    // Устанавливаем шапку.
    setHorizontalHeaderLabels(columns);
    // Номер хопа — узкая колонка фиксированной ширины.
    horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
    horizontalHeader()->resizeSection(0, 62);
    // Адрес и задержку пользователь может подгонять сам.
    horizontalHeader()->setSectionResizeMode(1, QHeaderView::Interactive);
    horizontalHeader()->resizeSection(1, 150);
    // Имя хоста занимает всё свободное место.
    horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    horizontalHeader()->setSectionResizeMode(3, QHeaderView::Interactive);
    horizontalHeader()->resizeSection(3, 135);
    horizontalHeader()->setSectionResizeMode(4, QHeaderView::Interactive);
    horizontalHeader()->resizeSection(4, 210);
    // Номера строк не нужны: хоп уже пронумерован в первой колонке.
    verticalHeader()->hide();
    verticalHeader()->setDefaultSectionSize(34);
    // Выделяем целую строку и запрещаем редактирование.
    setSelectionBehavior(QAbstractItemView::SelectRows);
    setEditTriggers(QAbstractItemView::NoEditTriggers);
    setAlternatingRowColors(true);
    setShowGrid(false);
    // Таблица растягивается на всю ширину панели результата.
    setMinimumHeight(220);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    // Подсказка живёт в области прокрутки, поэтому не закрывает шапку колонок.
    viewport()->installEventFilter(this);
    emptyState_ = new QWidget(viewport());
    emptyState_->setObjectName("traceEmptyOverlay");
    emptyState_->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    auto* emptyBox = new QVBoxLayout(emptyState_);
    emptyBox->setContentsMargins(16, 8, 16, 16);
    emptyBox->setAlignment(Qt::AlignCenter);

    auto* card = new QFrame(emptyState_);
    card->setObjectName("traceEmptyCard");
    card->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    auto* cardBox = new QVBoxLayout(card);
    cardBox->setContentsMargins(24, 20, 24, 20);
    cardBox->setSpacing(8);

    auto* icon = new TraceRouteIcon(card);
    auto* title = new QLabel(tr("Маршрут ещё не построен"), card);
    title->setObjectName("traceEmptyTitle");
    title->setAlignment(Qt::AlignCenter);
    auto* subtitle = new QLabel(
        tr("Укажите целевой узел сверху и нажмите «Трассировать», чтобы увидеть цепочку хопов"),
        card);
    subtitle->setObjectName("traceEmptySubtitle");
    subtitle->setWordWrap(true);
    subtitle->setAlignment(Qt::AlignCenter);
    subtitle->setMaximumWidth(420);
    cardBox->addWidget(icon);
    cardBox->addWidget(title);
    cardBox->addWidget(subtitle);
    emptyBox->addWidget(card, 0, Qt::AlignCenter);

    // Размещаем подсказку и показываем её до первой трассировки.
    placeEmptyState();
    showEmptyState(true);
}

// Держим подсказку внутри видимой области таблицы.
void TraceRouteTable::placeEmptyState() {
    // Проверяем, что подсказка создана.
    if (emptyState_) emptyState_->setGeometry(viewport()->rect());
}

// Перехватываем изменение размера области прокрутки.
bool TraceRouteTable::eventFilter(QObject* watched, QEvent* event) {
    // Реагируем только на размер viewport().
    if (watched == viewport() && event->type() == QEvent::Resize) placeEmptyState();
    // Отдаём событие дальше таблице.
    return QTableWidget::eventFilter(watched, event);
}

// Подгоняем подсказку после изменения размера самой таблицы.
void TraceRouteTable::resizeEvent(QResizeEvent* event) {
    // Вызываем стандартную обработку.
    QTableWidget::resizeEvent(event);
    // Обновляем геометрию подсказки.
    placeEmptyState();
}

// Показываем или скрываем подсказку пустого состояния.
void TraceRouteTable::showEmptyState(bool visible) {
    // Проверяем, что подсказка создана.
    if (!emptyState_) return;
    // Показываем её поверх пустой таблицы.
    if (visible) {
        placeEmptyState();
        emptyState_->raise();
        emptyState_->show();
    } else {
        emptyState_->hide();
    }
}

// Заполняем одну строку данными хопа.
void TraceRouteTable::fillRow(int row, const pt::trace::Hop& hop) {
    // Проверяем, был ли таймаут.
    const bool timeout = hop.timedOut || hop.address.isEmpty()
                         || hop.address == QStringLiteral("* * *");
    // Берём цвет задержки.
    const QColor color = rttColor(hop.rttMs, timeout);
    // Готовим моноширинный шрифт для адреса и задержки.
    QFont mono = font();
    mono.setFamily(QStringLiteral("JetBrains Mono"));
    mono.setStyleHint(QFont::Monospace);

    // Номер хопа по центру узкой колонки.
    auto* number = new QTableWidgetItem(QString::number(row + 1));
    number->setTextAlignment(Qt::AlignCenter);
    number->setForeground(QBrush(QColor("#94A3B8")));
    number->setToolTip(tr("TTL %1").arg(hop.ttl));
    setItem(row, 0, number);

    // IP-адрес или три звездочки при таймауте.
    auto* address = new QTableWidgetItem(timeout ? QStringLiteral("* * *") : hop.address);
    address->setFont(mono);
    address->setForeground(QBrush(timeout ? QColor("#64748B") : QColor("#E2E8F0")));
    setItem(row, 1, address);

    // Имя хоста из PTR; если его нет, ставим прочерк.
    auto* host = new QTableWidgetItem(timeout || hop.host.isEmpty()
                                      ? QStringLiteral("—") : hop.host);
    host->setForeground(QBrush(timeout ? QColor("#64748B") : QColor("#CBD5E1")));
    setItem(row, 2, host);

    // Задержка с цветовой подсветкой по порогам.
    auto* rtt = new QTableWidgetItem(timeout ? tr("таймаут")
                                             : QStringLiteral("%1 мс").arg(hop.rttMs));
    rtt->setFont(mono);
    rtt->setTextAlignment(Qt::AlignCenter);
    rtt->setForeground(QBrush(color));
    setItem(row, 3, rtt);

    // Статус с мини-полосой задержки.
    const QString status = timeout ? tr("Таймаут") : tr("Доступен");
    auto* state = new QTableWidgetItem(timeout ? QStringLiteral("● ") + status
                                              : QStringLiteral("● %1  %2").arg(status, pingBar(hop.rttMs)));
    state->setForeground(QBrush(color));
    state->setBackground(QBrush(QColor(color.red(), color.green(), color.blue(), 26)));
    setItem(row, 4, state);
}

// Добавляем хоп в конец таблицы и плавно подсвечиваем новую строку.
void TraceRouteTable::appendHop(const pt::trace::Hop& hop) {
    // Запоминаем хоп для копирования и карты.
    hops_.append(hop);
    // Вставляем строку под предыдущей.
    const int row = rowCount();
    insertRow(row);
    // Заполняем её.
    fillRow(row, hop);
    // Подсказка больше не нужна.
    showEmptyState(false);
    // Прокручиваем к свежему хопу.
    scrollToBottom();

    // Мягко проявляем строку, чтобы появление хопа выглядело плавно.
    const int generation = generation_;
    auto* animation = new QVariantAnimation(this);
    animation->setDuration(380);
    animation->setStartValue(QColor(59, 130, 246, 80));
    animation->setEndValue(QColor(59, 130, 246, 0));
    animation->setEasingCurve(QEasingCurve::OutQuad);
    connect(animation, &QVariantAnimation::valueChanged, this,
            [this, row, generation](const QVariant& value) {
        // Проверяем, что таблица не была очищена во время анимации.
        if (generation != generation_ || row >= rowCount()) return;
        // Задаём полупрозрачный фон всем ячейкам строки.
        const QBrush background(value.value<QColor>());
        for (int col = 0; col < columnCount(); ++col)
            if (QTableWidgetItem* cell = item(row, col)) cell->setBackground(background);
    });
    connect(animation, &QVariantAnimation::finished, this, [this, row, generation]() {
        // После проявления восстанавливаем обычное оформление строки.
        if (generation != generation_ || row >= rowCount() || row >= hops_.size()) return;
        fillRow(row, hops_.at(row));
    });
    connect(animation, &QVariantAnimation::finished, animation, &QObject::deleteLater);
    animation->start();
}

// Заменяем все хопы готовым результатом без лишней перерисовки.
void TraceRouteTable::setHops(const QVector<pt::trace::Hop>& hops) {
    // Сбрасываем анимации предыдущей трассировки.
    ++generation_;
    // Сохраняем новый маршрут.
    hops_ = hops;
    // Переиспользуем строки, если число хопов совпадает.
    if (rowCount() != hops_.size()) setRowCount(hops_.size());
    // Заполняем строки.
    for (int i = 0; i < hops_.size(); ++i) fillRow(i, hops_.at(i));
    // Прячем подсказку, если хопы появились.
    showEmptyState(hops_.isEmpty());
}

// Очищаем таблицу и возвращаем подсказку.
void TraceRouteTable::clearHops() {
    // Сбрасываем анимации и хопы.
    ++generation_;
    hops_.clear();
    setRowCount(0);
    // Показываем подсказку пустого состояния.
    showEmptyState(true);
}

// Собираем текст маршрута для кнопки «Копировать».
QString TraceRouteTable::hopsToText() const {
    // Готовим список строк.
    QStringList lines;
    for (int i = 0; i < hops_.size(); ++i) {
        // Берём очередной хоп.
        const auto& hop = hops_.at(i);
        // Таймаут копируется отдельной строкой.
        if (hop.timedOut) {
            lines += QStringLiteral("%1. * * *  таймаут").arg(i + 1);
        } else {
            lines += QStringLiteral("%1. %2  %3 мс  %4")
                         .arg(i + 1).arg(hop.address).arg(hop.rttMs).arg(hop.host);
        }
    }
    // Возвращаем текст маршрута.
    return lines.join('\n');
}

// Простой значок для карточки раздела.
QString moduleIcon(int kind) {
    switch (kind) {
    case 0: return QStringLiteral("▦");
    case 2: return QStringLiteral("◎");
    case 3: return QStringLiteral("⚑");
    case 4: return QStringLiteral("⇄");
    case 5: return QStringLiteral("▤");
    case 6: return QStringLiteral("≡");
    case 7: return QStringLiteral("⬡");
    case 9: return QStringLiteral("≈");
    default: return QStringLiteral("◈");
    }
}

// Короткая подпись раздела: на экране только существительные.
QString shortHint(const QString& section) {
    if (section == QStringLiteral("Сканирование")) return QStringLiteral("сеть и порты");
    if (section == QStringLiteral("Протоколы")) return QStringLiteral("DNS, SNMP, SMB, TLS");
    if (section == QStringLiteral("Web")) return QStringLiteral("прокси и запросы");
    if (section == QStringLiteral("Wi-Fi / BT")) return QStringLiteral("сети и устройства");
    if (section == QStringLiteral("Лаборатория")) return QStringLiteral("учебные задания");
    if (section == QStringLiteral("Правила")) return QStringLiteral("проверки");
    if (section == QStringLiteral("Плагины")) return QStringLiteral("расширения");
    if (section == QStringLiteral("Находки")) return QStringLiteral("риски и исправления");
    return QString();
}

// Вызываем DashboardTab::DashboardTab — делаем нужное действие.
DashboardTab::DashboardTab(QWidget* parent) : QWidget(parent) {
    // Делаем основную раскладку экрана.
    auto* root = new QVBoxLayout(this);
    // Убираем отступы вокруг раскладки.
    root->setContentsMargins(0, 0, 0, 0);
    // Задаём промежуток между блоками.
    root->setSpacing(12);


    // Верх экрана: заголовок и сонар на всю ширину.
    auto* hero = new QFrame(this);
    hero->setObjectName("hero");
    auto* heroBox = new QHBoxLayout(hero);
    heroBox->setContentsMargins(24, 18, 24, 18);
    heroBox->setSpacing(20);
    auto* heroText = new QVBoxLayout();
    heroText->setSpacing(2);
    auto* heading = new QLabel(tr("Главное меню"), hero);
    heading->setObjectName("pageTitle");
    auto* lead = new QLabel(tr("Риск, находки и открытые порты"), hero);
    lead->setObjectName("subtitle");
    heroText->addWidget(heading);
    heroText->addWidget(lead);
    heroBox->addLayout(heroText, 1);
    radar_ = new RadarWidget(hero);
    heroBox->addWidget(radar_, 0, Qt::AlignRight | Qt::AlignVCenter);
    root->addWidget(hero);

    // KPI-виджеты: крупные числа в одну линию.
    struct Metric { const char* caption; QLabel*& out; };
    const Metric defs[] = {
        {QT_TR_NOOP("Хосты"), hosts_},
        {QT_TR_NOOP("Порты"), ports_},
        {QT_TR_NOOP("Находки"), findings_},
        {QT_TR_NOOP("Риск /100"), risk_},
        {QT_TR_NOOP("Обновлено"), runtime_}
    };
    auto* kpis = new QHBoxLayout();
    kpis->setSpacing(12);
    for (int i = 0; i < 5; ++i) {
        QWidget* card = metricCard(tr(defs[i].caption), this, defs[i].out);
        card->setObjectName("kpiCard");
        kpis->addWidget(card, 1);
    }
    root->addLayout(kpis);

    // Индикатор риска под KPI: пустой до первой проверки.
    riskBar_ = new QProgressBar(this);
    riskBar_->setObjectName("riskBar");
    riskBar_->setRange(0, 100);
    riskBar_->setValue(0);
    riskBar_->setFixedHeight(8);
    riskBar_->setTextVisible(false);
    root->addWidget(riskBar_);

    // Модули: аккуратная сетка 3x2, описание короткое, подробности в подсказке.
    auto* scroll = new QScrollArea(this);
    scroll->setObjectName("menuScroll");
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto* content = new QWidget(scroll);
    auto* grid = new QGridLayout(content);
    grid->setContentsMargins(0, 6, 0, 0);
    grid->setHorizontalSpacing(12);
    grid->setVerticalSpacing(12);

    const QHash<QString, QString> hints = {
        { QStringLiteral("Сканирование"),
          tr("По умолчанию проверяется этот компьютер. Укажите IP, домен или сеть — "
             "и будет проанализирована удалённая система (нужно разрешение владельца).") },
        { QStringLiteral("Протоколы"), tr("Ручной разбор DNS, SNMP, SMB, TLS и трассировка пути до цели.") },
        { QStringLiteral("Web"), tr("Локальный прокси, повтор запросов, перебор нагрузок и декодер.") },
        { QStringLiteral("Wi-Fi / BT"),
          tr("Сканеры Wi-Fi и Bluetooth: активные сети, устройства и скрытые (приватные) точки доступа.") },
        { QStringLiteral("Лаборатория"), tr("Учебные задания с подсказками и проверкой результата.") },
        { QStringLiteral("Правила"), tr("Готовые и свои проверки: можно посмотреть, изменить и применить к скану.") },
        { QStringLiteral("Плагины"), tr("Дополнительные проверки из подключаемых файлов.") },
        { QStringLiteral("Находки"), tr("Результаты проверки, уровень риска и советы, что исправить.") }
    };

    int row = 0;
    int col = 0;
    for (const auto& group : ui::navGroups()) {
        if (group.title == QStringLiteral("Главное меню")) continue;
        auto* caption = new QLabel(navLabel(group.title), content);
        caption->setObjectName("groupTitle");
        grid->addWidget(caption, row, 0, 1, 3);
        row++;
        for (const auto& item : group.items) {
            auto* card = new QFrame(content);
            card->setObjectName("moduleCard");
            auto* box = new QHBoxLayout(card);
            box->setContentsMargins(14, 12, 14, 12);
            box->setSpacing(12);
            auto* icon = new QLabel(moduleIcon(item.iconKind), card);
            icon->setObjectName("moduleIcon");
            auto* text = new QVBoxLayout();
            auto* name = new QLabel(navLabel(item.label), card);
            name->setObjectName("moduleTitle");
            auto* desc = new QLabel(shortHint(item.label), card);
            desc->setObjectName("subtitle");
            desc->setWordWrap(true);
            desc->setToolTip(hints.value(item.label, QString()));
            text->addWidget(name);
            text->addWidget(desc);
            box->addWidget(icon);
            box->addLayout(text, 1);
            auto* open = new QPushButton(tr("Открыть"), card);
            open->setObjectName(QStringLiteral("menuOpen"));
            const QString section = item.label;
            connect(open, &QPushButton::clicked, this, [this, section] { emit openSection(section); });
            box->addWidget(open, 0, Qt::AlignRight);
            if (item.label == QStringLiteral("Находки")) {
                // Итоговый раздел занимает весь нижний ряд.
                grid->addWidget(card, row, 0, 1, 3);
                col = 0;
                row++;
            } else {
                grid->addWidget(card, row, col);
                col++;
                if (col == 3) { col = 0; row++; }
            }
        }
        if (col != 0) { col = 0; row++; }
    }
    grid->setRowStretch(row, 1);
    scroll->setWidget(content);
    root->addWidget(scroll, 1);
// На этом блок заканчивается.
}

// Показываем главный экран — запускаем плавное вращение радара.
void DashboardTab::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    if (radar_) static_cast<RadarWidget*>(radar_)->startAnimation();
}

// Скрываем экран — останавливаем таймер, чтобы не тратить ЦП впустую.
void DashboardTab::hideEvent(QHideEvent* event) {
    QWidget::hideEvent(event);
    if (radar_) static_cast<RadarWidget*>(radar_)->stopAnimation();
}

// Заполняем карточки сводки результатами сканирования.
void DashboardTab::setResult(const pt::ScanResult& r) {
    // Новые данные пришли — показываем один проход луча.
    if (radar_) static_cast<RadarWidget*>(radar_)->sweep();
    // Готовим счётчик открытых портов.
    size_t open = 0;
    // Считаем открытые порты.
    for (const auto& p : r.ports) if (p.state == pt::PortState::Open) ++open;
    // Показываем число хостов с плавным счётом.
    motion::countTo(hosts_, static_cast<int>(r.hosts.size()));
    // Показываем число открытых портов.
    motion::countTo(ports_, static_cast<int>(open));
    // Показываем число находок.
    motion::countTo(findings_, static_cast<int>(r.findings.size()));
    // Считаем уровень риска.
    const int score = pt::riskScore(r);
    // Показываем риск в карточке.
    motion::countTo(risk_, score, QStringLiteral("/100"));
    // Добавляем подсказку с расшифровкой риска.
    risk_->setToolTip(QString("Уровень риска: %1").arg(QString::fromUtf8(pt::riskLevel(score))));
    // Внимание живёт на самом числе: спокойное до проблемы, тёплое при ней.
    if (score >= 75) risk_->setStyleSheet(QStringLiteral("color:#EF4444;"));
    else if (score >= 40) risk_->setStyleSheet(QStringLiteral("color:#F97316;"));
    else if (score >= 15) risk_->setStyleSheet(QStringLiteral("color:#EAB308;"));
    else risk_->setStyleSheet(QStringLiteral("color:#3B82F6;"));
    // Заполняем индикатор риска под KPI.
    if (riskBar_) riskBar_->setValue(score);
    // Показываем время последнего обновления.
    runtime_->setText(QDateTime::currentDateTime().toString("HH:mm:ss"));
    // Подробный список находок теперь живёт в одном месте — в разделе «Находки».
}

// ------------------------------------------------------------------ Сканирование

// Вызываем ScanTab::ScanTab — делаем нужное действие.
ScanTab::ScanTab(QWidget* parent) : QWidget(parent) {
    // Делаем основную раскладку экрана.
    auto* root = new QVBoxLayout(this);
    // Убираем отступы вокруг раскладки.
    root->setContentsMargins(0, 0, 0, 0);
    // Задаём промежуток между блоками.
    root->setSpacing(8);

    // Шапка мастера: текущий шаг и кнопки перехода.
    auto* nav = new QHBoxLayout();
    // Делаем надпись с номером шага.
    stepLabel_ = new QLabel(this);
    // Помечаем надпись как заголовок раздела.
    stepLabel_->setObjectName("sectionTitle");
    // Делаем кнопку возврата к прошлому шагу.
    back_ = new QPushButton("Назад", this);
    // Помечаем кнопку возврата особым именем.
    back_->setObjectName("wizardBack");
    // Делаем кнопку перехода к следующему шагу.
    next_ = new QPushButton("Далее", this);
    // Помечаем кнопку как главную.
    next_->setObjectName("primary");
    // Добавляем надпись шага в строку навигации.
    nav->addWidget(stepLabel_, 1);
    // Добавляем кнопку возврата в строку навигации.
    nav->addWidget(back_);
    // Добавляем кнопку перехода в строку навигации.
    nav->addWidget(next_);
    nav->addWidget(new FlowWidget(this));
    // Добавляем строку навигации на экран.
    root->addLayout(nav);

    // Делаем переключатель страниц мастера.
    wizard_ = new QStackedWidget(this);
    // Помечаем переключатель особым именем.
    wizard_->setObjectName("wizard");
    // Добавляем мастер на экран.
    root->addWidget(wizard_, 1);

    // Шаг 0 — цель и параметры сканирования.
    auto* targetPage = new QWidget(wizard_);
    // Форма читается удобнее, когда её ширина ограничена и прижата к левому краю.
    // Настройки цели и параметров проверки.
    auto* targetGroup = group("Цель", targetPage);
    auto* form = new QFormLayout(targetGroup);
    // Ровная правая линия полей с отступом 16px от края карточки.
    form->setContentsMargins(16, 12, 16, 12);
    form->setHorizontalSpacing(16);
    form->setVerticalSpacing(6);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    target_ = new QLineEdit(targetGroup);
    target_->setPlaceholderText(
        "Оставьте пустым — эта машина. IP, домен, CIDR, диапазон или @файл — другая система");
    form->addRow("Цель (необязательно)", target_);
    ports_ = new QLineEdit("top100", targetGroup);
    exclude_ = new QLineEdit("", targetGroup);
    timeout_ = new QSpinBox(targetGroup);
    timeout_->setRange(50, 10000);
    timeout_->setValue(800);
    timeout_->setSuffix(" мс");
    threads_ = new QSpinBox(targetGroup);
    threads_->setRange(1, 256);
    threads_->setValue(64);
    ports_->setMinimumWidth(180);
    timeout_->setMinimumWidth(180);
    threads_->setMinimumWidth(180);
    timeout_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    threads_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    form->addRow("Порты", ports_);
    form->addRow("Исключить", exclude_);
    form->addRow("Таймаут, мс", timeout_);
    form->addRow("Потоки", threads_);

    localBlock_ = new QWidget(targetGroup);
    auto* localLayout = new QVBoxLayout(localBlock_);
    localLayout->setContentsMargins(0, 0, 0, 0);
    localLayout->setSpacing(4);
    auto* addressHint = new QLabel(
        "Петлевой адрес и IPv4-адреса активных сетевых адаптеров этой машины. "
        "Отметьте те, которые нужно проверить.", localBlock_);
    addressHint->setObjectName("subtitle");
    addressHint->setWordWrap(true);
    localAddresses_ = new QWidget(localBlock_);
    auto* addressLayout = new QVBoxLayout(localAddresses_);
    addressLayout->setContentsMargins(0, 0, 0, 0);
    auto* refresh = new QPushButton("Обновить адреса", localBlock_);
    connect(refresh, &QPushButton::clicked, this, &ScanTab::refreshLocalAddresses);
    localLayout->addWidget(addressHint);
    localLayout->addWidget(localAddresses_);
    localLayout->addWidget(refresh);
    form->addRow("Адреса", localBlock_);
    refreshLocalAddresses();

    authGroup_ = group("Разрешение", targetPage);
    auto* authLayout = new QVBoxLayout(authGroup_);
    authConfirm_ = new QCheckBox("Разрешение на тестирование получено", authGroup_);
    auto* authHint = new QLabel(
        "Удалённую систему можно проверять только с разрешения владельца. Кто выдал "
        "разрешение и на какую область, записывается в рабочем пространстве "
        "раздела «Лаборатория» и попадает в отчёт.", authGroup_);
    authHint->setObjectName("subtitle");
    authHint->setWordWrap(true);
    authLayout->addWidget(authConfirm_);
    authLayout->addWidget(authHint);

    // Две колонки: настройки слева, живой предпросмотр справа.
    auto* targetLayout = new QHBoxLayout(targetPage);
    targetLayout->setContentsMargins(0, 0, 0, 0);
    targetLayout->setSpacing(16);
    auto* leftColumn = new QVBoxLayout();
    leftColumn->setSpacing(10);
    leftColumn->addWidget(targetGroup);
    leftColumn->addWidget(authGroup_);
    leftColumn->addStretch();

    auto* previewPanel = new QFrame(targetPage);
    previewPanel->setObjectName("previewPanel");
    auto* previewBox = new QVBoxLayout(previewPanel);
    previewBox->setContentsMargins(16, 16, 16, 16);
    previewBox->setSpacing(10);
    auto* previewTitle = new QLabel(tr("Предпросмотр"), previewPanel);
    previewTitle->setObjectName("sectionTitle");
    preview_ = new QLabel(previewPanel);
    preview_->setObjectName("previewText");
    preview_->setWordWrap(true);
    preview_->setTextFormat(Qt::RichText);

    auto* commandTitle = new QLabel(tr("Команда сканирования"), previewPanel);
    commandTitle->setObjectName("sectionTitle");
    previewCommand_ = new QPlainTextEdit(previewPanel);
    previewCommand_->setObjectName("previewCommand");
    previewCommand_->setReadOnly(true);
    previewCommand_->setMinimumHeight(90);

    ready_ = new QLabel(previewPanel);
    ready_->setObjectName("readyStatus");
    previewBox->addWidget(previewTitle);
    previewBox->addWidget(preview_);
    previewBox->addWidget(commandTitle);
    previewBox->addWidget(previewCommand_);
    previewBox->addStretch(1);
    previewBox->addWidget(ready_);
    targetLayout->addLayout(leftColumn, 1);
    targetLayout->addWidget(previewPanel, 1);

    connect(target_, &QLineEdit::textChanged, this, [this] {
        authConfirm_->setChecked(false);
        updateTargetMode();
        updatePreview();
    });
    connect(ports_, &QLineEdit::textChanged, this, [this] { updatePreview(); });
    connect(timeout_, QOverload<int>::of(&QSpinBox::valueChanged), this, [this] { updatePreview(); });
    connect(threads_, QOverload<int>::of(&QSpinBox::valueChanged), this, [this] { updatePreview(); });
    connect(authConfirm_, &QCheckBox::toggled, this, [this] { setRunning(running_); updatePreview(); });
    updatePreview();

    wizard_->addWidget(targetPage);

    // Шаг 1 — методы сканирования и безопасный режим.
    auto* methodsPage = new QWidget(wizard_);
    // Делаем раскладку страницы методов.
    auto* methodsLayout = new QVBoxLayout(methodsPage);
    // Убираем отступы вокруг раскладки.
    methodsLayout->setContentsMargins(0, 0, 0, 0);
    // Делаем группу методов.
    auto* optGroup = group("Методы", methodsPage);
    // Делаем раскладку по клеткам внутри группы.
    auto* ol = new QGridLayout(optGroup);
    // Задаём промежуток между столбцами.
    ol->setHorizontalSpacing(12);
    // Задаём промежуток между строками.
    ol->setVerticalSpacing(6);
    // Делаем флажок ICMP-проверки и включаем его.
    ping_ = new QCheckBox("Проверка ICMP", optGroup); ping_->setChecked(true);
    // Делаем флажок SYN-сканирования.
#ifdef Q_OS_WIN
    syn_ = new QCheckBox("SYN-скан (права admin)", optGroup);
#else
    syn_ = new QCheckBox("SYN-скан (права root)", optGroup);
#endif
    // Делаем флажок UDP-сканирования.
    udp_ = new QCheckBox("UDP-скан", optGroup);
    // Делаем флажок сбора баннеров и включаем его.
    service_ = new QCheckBox("Баннеры и версии", optGroup); service_->setChecked(true);
    // Делаем флажок определения ОС и включаем его.
    os_ = new QCheckBox("ОС по TTL", optGroup); os_->setChecked(true);
    // Делаем флажок активных проверок и включаем его.
    checks_ = new QCheckBox("Проверки", optGroup); checks_->setChecked(true);
    // Делаем флажок безопасного режима.
    safe_ = new QCheckBox("Безопасный режим", optGroup);
    // Объясняем в подсказке, что отключает безопасный режим.
    safe_->setToolTip("Только TCP connect и ICMP: без SYN/UDP, баннеров и активных проверок");
    // Собираем все флажки в один список.
    QCheckBox* boxes[] = {ping_, syn_, udp_, service_, os_, checks_, safe_};
    // Раскладываем флажки по клеткам в два столбца.
    for (int i = 0; i < 7; ++i) ol->addWidget(boxes[i], i / 2, i % 2);
    // Безопасный режим выключает остальные агрессивные методы.
    connect(safe_, &QCheckBox::toggled, this, [this](bool on) {
        // Отключаем SYN-скан в безопасном режиме.
        syn_->setDisabled(on);
        // Отключаем UDP-скан в безопасном режиме.
        udp_->setDisabled(on);
        // Отключаем баннеры и активные проверки.
        service_->setDisabled(on);
        // В безопасном режиме снимаем отметки с SYN- и UDP-скана.
        if (on) { syn_->setChecked(false); udp_->setChecked(false); }
// На этом запись заканчивается.
    });
    // Добавляем группу методов на страницу.
    methodsLayout->addWidget(optGroup);
    // Добавляем упругий отступ в конец страницы.
    methodsLayout->addStretch();
    // Показываем страницу методов в мастере.
    wizard_->addWidget(methodsPage);

    // Шаг 2 — результат: таблица портов, детали, прогресс и управление.
    auto* resultPage = new QWidget(wizard_);
    // Делаем раскладку страницы результата.
    auto* resultLayout = new QVBoxLayout(resultPage);
    // Убираем отступы вокруг раскладки.
    resultLayout->setContentsMargins(0, 0, 0, 0);
    // Задаём промежуток между блоками.
    resultLayout->setSpacing(8);

    // Делаем разделитель с таблицей и деталями.
    auto* splitter = new QSplitter(Qt::Vertical, resultPage);
    // Делаем таблицу с семью колонками.
    table_ = new QTableWidget(0, 7, splitter);
    // Задаём названия колонок таблицы.
    table_->setHorizontalHeaderLabels({"Хост", "Порт", "Прото", "Статус", "Сервис", "Версия", "Баннер"});
    // Растягиваем колонку баннера на всю ширину.
    table_->horizontalHeader()->setSectionResizeMode(6, QHeaderView::Stretch);
    // Выделяем в таблице сразу всю строку.
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    // Запрещаем править таблицу напрямую.
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    // Сортируем сами: встроенная сортировка QTableWidget перетасовывает строки
    // прямо во время записи и теряет приоритет открытых портов.
    table_->setSortingEnabled(false);
    // При клике по заголовку сортируем таблицу сами.
    connect(table_->horizontalHeader(), &QHeaderView::sectionClicked, this, [this](int column) {
        // Игнорируем клик во время нашей записи и по пустому заголовку.
        if (sortGuard_ || column < 0 || column > 6) return;
        // Меняем направление сортировки при повторном клике.
        sortOrder_ = (sortColumn_ == column && sortOrder_ == Qt::AscendingOrder)
// Делаем следующую маленькую часть работы.
                     ? Qt::DescendingOrder : Qt::AscendingOrder;
        // Запоминаем колонку сортировки.
        sortColumn_ = column;
        // Перестраиваем таблицу в новом порядке.
        rebuildTable(sortColumn_, sortOrder_);
        // Включаем защиту, чтобы не зациклить сортировку.
        sortGuard_ = true;
        // Показываем стрелку сортировки в заголовке.
        table_->horizontalHeader()->setSortIndicator(sortColumn_, sortOrder_);
        // Выключаем защиту.
        sortGuard_ = false;
// На этом запись заканчивается.
    });
    // Делаем поле с деталями выбранного порта.
    detail_ = new QTextEdit(splitter);
    // Запрещаем править поле деталей.
    detail_->setReadOnly(true);
    // Задаём подсказку в поле деталей.
    detail_->setPlaceholderText("Детали порта");
    // Добавляем таблицу в разделитель.
    splitter->addWidget(table_);
    // Добавляем поле деталей в разделитель.
    splitter->addWidget(detail_);
    // Задаём начальные высоты частей разделителя.
    splitter->setSizes({420, 180});
    // При клике по строке показываем её ячейки в деталях.
    connect(table_, &QTableWidget::cellClicked, this, [this](int row, int) {
        // Проверяем, что строка существует.
        if (row < 0 || row >= table_->rowCount()) return;
        // Готовим текст деталей.
        QString text;
        // Собираем все ячейки выбранной строки.
        for (int c = 0; c < table_->columnCount(); ++c)
// Делаем следующую маленькую часть работы.
            text += QString("%1: %2\n").arg(table_->horizontalHeaderItem(c)->text(),
// Делаем следующую маленькую часть работы.
                                            table_->item(row, c) ? table_->item(row, c)->text() : "");
        // Показываем собранный текст в деталях.
        detail_->setPlainText(text);
// На этом запись заканчивается.
    });
    // Добавляем разделитель на страницу результата.
    resultLayout->addWidget(splitter, 1);

    // Делаем кнопку запуска сканирования.
    start_ = new QPushButton("Сканировать", resultPage);
    // Помечаем кнопку как главную.
    start_->setObjectName("primary");
    // Делаем кнопку остановки сканирования.
    cancel_ = new QPushButton("Остановить", resultPage);
    // Помечаем кнопку как опасную.
    cancel_->setObjectName("danger");
    // Пока сканирование не идёт, остановка недоступна.
    cancel_->setEnabled(false);
    // Соединяем кнопку запуска с началом сканирования.
    connect(start_, &QPushButton::clicked, this, &ScanTab::onStart);
    // Соединяем кнопку остановки с запросом на остановку.
    connect(cancel_, &QPushButton::clicked, this, &ScanTab::cancelRequested);
    // Делаем полосу выполнения.
    progress_ = new QProgressBar(resultPage);
    // Задаём границы полосы выполнения.
    progress_->setRange(0, 100);
    // Обнуляем полосу выполнения.
    progress_->setValue(0);
    // Делаем строку с прогрессом и кнопками.
    auto* buttons = new QHBoxLayout();
    // Добавляем полосу выполнения в строку.
    buttons->addWidget(progress_, 1);
    // Добавляем кнопку запуска в строку.
    buttons->addWidget(start_);
    // Добавляем кнопку остановки в строку.
    buttons->addWidget(cancel_);
    // Добавляем строку кнопок на страницу.
    resultLayout->addLayout(buttons);
    // Показываем страницу результата в мастере.
    wizard_->addWidget(resultPage);

    // Кнопка возврата показывает прошлый шаг мастера.
    connect(back_, &QPushButton::clicked, this, [this] { showStep(step_ - 1); });
    // Кнопка перехода показывает следующий шаг мастера.
    connect(next_, &QPushButton::clicked, this, [this] { showStep(step_ + 1); });
    // Показываем первый шаг мастера.
    showStep(0);
    // Переводим мастер в состояние ожидания.
    setRunning(false);
    // По умолчанию активна эта машина: цель пуста, адреса уже определены.
    updateTargetMode();
// На этом блок заканчивается.
}

// Показываем нужный шаг мастера.
void ScanTab::showStep(int step) {
    const int previous = step_;
    // Ограничиваем номер шага допустимыми значениями.
    step_ = qBound(0, step, 2);
    // Показываем страницу выбранного шага.
    wizard_->setCurrentIndex(step_);
    // Готовим названия шагов.
    static const char* names[] = {"Цель", "Методы", "Результат"};
    // Пишем номер и название текущего шага.
    stepLabel_->setText(QString("Шаг %1 из 3 · %2")
                        .arg(step_ + 1).arg(QString::fromUtf8(names[step_])));
    // Кнопка возврата доступна не с первого шага.
    back_->setEnabled(step_ > 0);
    // Кнопку перехода прячем на последнем шаге.
    next_->setVisible(step_ < 2);
    // Анимируем появление шага в сторону перехода.
    const int dx = step_ == previous ? 0 : (step_ > previous ? 28 : -28);
    motion::fadeIn(wizard_->currentWidget(), 240, dx);
    motion::fadeIn(stepLabel_, 200, dx / 2);
// На этом блок заканчивается.
}

// Собираем параметры сканирования из полей формы.
pt::ScanOptions ScanTab::options() const {
    // Готовим пустые параметры.
    pt::ScanOptions o;
    // Пустая цель — отмеченные адреса этой машины, иначе — введённая цель.
    if (remoteMode()) {
        for (const auto& s : target_->text().split(',', Qt::SkipEmptyParts))
            o.targets.push_back(s.trimmed().toStdString());
    } else {
        for (auto* box : localAddresses_->findChildren<QCheckBox*>())
            if (box->isChecked()) o.targets.push_back(box->property("ip").toString().toStdString());
    }
    // Разбираем перечень портов.
    o.ports = pt::parsePorts(ports_->text().toStdString());
    // Записываем исключения.
    o.exclude = exclude_->text().toStdString();
    // Записываем таймаут.
    o.timeoutMs = timeout_->value();
    // Записываем число потоков.
    o.concurrency = threads_->value();
    // Записываем признак ICMP-проверки.
    o.pingFirst = ping_->isChecked();
    // Записываем признак SYN-сканирования.
    o.synScan = syn_->isChecked();
    // Записываем признак UDP-сканирования.
    o.udpScan = udp_->isChecked();
    // Записываем признак сбора баннеров.
    o.serviceScan = service_->isChecked();
    // Записываем признак определения ОС.
    o.osDetect = os_->isChecked();
    // Записываем признак активных проверок.
    o.checks = checks_->isChecked();
    // Записываем признак безопасного режима.
    o.safeMode = safe_->isChecked();
// Возвращаем результат тому, кто вызвал функцию.
    return o;
// На этом блок заканчивается.
}

// Заполняем таблицу результатами сканирования.
void ScanTab::setResult(const pt::ScanResult& r) {
    // Запоминаем строки результата.
    resultRows_ = r.ports;
    // Задаём число строк таблицы.
    table_->setRowCount(static_cast<int>(resultRows_.size()));
    // Перестраиваем таблицу в текущем порядке сортировки.
    rebuildTable(sortColumn_, sortOrder_);
    // Подгоняем ширину колонок под содержимое.
    table_->resizeColumnsToContents();
    // Пишем сводку сканирования в детали.
    detail_->setPlainText(QString("%1 · Хостов: %2 · Портов: %3 · Находок: %4")
// Делаем следующую маленькую часть работы.
                          .arg(QDateTime::currentDateTime().toString("HH:mm:ss"))
// Делаем следующую маленькую часть работы.
                          .arg(r.hosts.size()).arg(r.ports.size()).arg(r.findings.size()));
// На этом блок заканчивается.
}

// Перестраиваем таблицу портов в заданном порядке.
void ScanTab::rebuildTable(int sortColumn, Qt::SortOrder order) {
    // Включаем защиту от лишних вызовов сортировки.
    sortGuard_ = true;
    // Готовим список указателей на строки результата.
    std::vector<const pt::PortResult*> rows;
    // Резервируем место под все строки.
    rows.reserve(resultRows_.size());
    // Собираем указатели на все строки.
    for (const auto& p : resultRows_) rows.push_back(&p);
    // Сортируем строки по выбранной колонке.
    std::stable_sort(rows.begin(), rows.end(), [sortColumn, order](const pt::PortResult* a,
// Делаем следующую маленькую часть работы.
                                                                   const pt::PortResult* b) {
        // Запоминаем, открыт ли первый порт.
        const bool ao = a->state == pt::PortState::Open;
        // Запоминаем, открыт ли второй порт.
        const bool bo = b->state == pt::PortState::Open;
// Функция if: выполняет свою часть работы.
        if (ao != bo) return ao; // открытые порты — первичный ключ всегда
        // Готовим результат сравнения колонки.
        int cmp = 0;
        // Сравниваем строки по выбранной колонке.
        switch (sortColumn) {
        // Сравниваем по хосту.
        case 0: cmp = a->host.compare(b->host); break;
        // Сравниваем по номеру порта.
        case 1: cmp = (a->port > b->port) - (a->port < b->port); break;
        // Сравниваем по протоколу.
        case 2: cmp = a->protocol.compare(b->protocol); break;
        // Сравниваем по статусу порта.
        case 3: cmp = std::string(pt::stateName(a->state)).compare(pt::stateName(b->state)); break;
        // Сравниваем по названию сервиса.
        case 4: cmp = a->service.compare(b->service); break;
        // Сравниваем по версии.
        case 5: cmp = a->version.compare(b->version); break;
        // Сравниваем по баннеру.
        case 6: cmp = a->banner.compare(b->banner); break;
        // Для остальных колонок ничего не делаем.
        default: break;
// На этом блок заканчивается.
        }
        // При равных значениях сравниваем хост и порт.
        if (cmp == 0) {
            // Сначала сравниваем хосты.
            if (a->host != b->host) return a->host < b->host;
            // Потом сравниваем порты.
            return a->port < b->port;
// На этом блок заканчивается.
        }
        // Учитываем выбранное направление сортировки.
        return order == Qt::AscendingOrder ? cmp < 0 : cmp > 0;
// На этом запись заканчивается.
    });
    // При необходимости меняем число строк таблицы.
    if (table_->rowCount() != static_cast<int>(rows.size()))
// Делаем следующую маленькую часть работы.
        table_->setRowCount(static_cast<int>(rows.size()));
    // Заполняем таблицу отсортированными строками.
    for (size_t i = 0; i < rows.size(); ++i) {
        // Берём текущую строку результата.
        const pt::PortResult& p = *rows[i];
        // Считаем номер строки таблицы.
        const int row = static_cast<int>(i);
        // Готовим помощник для записи одной ячейки.
        auto set = [this, row](int col, const QString& v) {
            // Убираем старую ячейку.
            delete table_->takeItem(row, col);
            // Записываем новую ячейку.
            table_->setItem(row, col, new QTableWidgetItem(v));
// На этом описание заканчивается.
        };
        // Записываем хост.
        set(0, QString::fromStdString(p.host));
        // Записываем порт.
        set(1, QString::number(p.port));
        // Записываем протокол.
        set(2, QString::fromStdString(p.protocol));
        // Записываем статус.
        set(3, pt::stateName(p.state));
        // Записываем сервис.
        set(4, QString::fromStdString(p.service));
        // Записываем версию.
        set(5, QString::fromStdString(p.version));
        // Записываем баннер одной строкой.
        set(6, QString::fromStdString(p.banner).replace('\n', ' '));
        // Открытые порты выделяем зелёным цветом.
        QColor c = p.state == pt::PortState::Open ? QColor(theme::colorSuccess()) : QColor("#7A9AB0");
        // Красим текст статуса выбранным цветом.
        table_->item(row, 3)->setForeground(c);
// На этом блок заканчивается.
    }
    // Выключаем защиту сортировки.
    sortGuard_ = false;
// На этом блок заканчивается.
}

void ScanTab::updatePreview() {
    if (!preview_ || !ready_ || !previewCommand_) return;

    const QString entered = target_->text().trimmed();
    const bool local = entered.isEmpty();
    const QString target = local ? tr("этот компьютер") : entered;

    // Выбранные сетевые интерфейсы берём из реальных флажков левой панели.
    QString interfaces;
    if (local) {
        QStringList names;
        for (QCheckBox* box : localAddresses_->findChildren<QCheckBox*>()) {
            if (box->isChecked()) names << box->text();
        }
        interfaces = names.isEmpty() ? tr("все локальные") : names.join(QStringLiteral(", "));
    } else {
        interfaces = tr("удалённая цель");
    }

    auto row = [](const QString& key, const QString& value) {
        return QStringLiteral("<tr><td style='color:#94A3B8;padding-right:14px;'>%1</td>"
                              "<td style='color:#E2E8F0;'>%2</td></tr>")
            .arg(key.toHtmlEscaped(), value.toHtmlEscaped());
    };
    QString html = QStringLiteral("<table cellpadding='2' cellspacing='0'>");
    html += row(tr("Цель"), target);
    html += row(tr("Порты"), ports_->text());
    html += row(tr("Таймаут"), QStringLiteral("%1 мс").arg(timeout_->value()));
    html += row(tr("Потоки"), QString::number(threads_->value()));
    html += row(tr("Интерфейсы"), interfaces);
    html += QStringLiteral("</table>");
    preview_->setText(html);

    const QString command = QStringLiteral("orca scan --target %1 --ports %2 --timeout %3 --threads %4")
        .arg(local ? QStringLiteral("local") : entered, ports_->text())
        .arg(timeout_->value())
        .arg(threads_->value());
    previewCommand_->setPlainText(command);

    const bool ready = local || authConfirm_->isChecked();
    ready_->setText(ready ? tr("● Готово к запуску") : tr("● Нужно разрешение на тестирование"));
    ready_->setStyleSheet(ready
        ? QStringLiteral("color:#34D399;background:rgba(16,185,129,0.12);"
                         "border:1px solid #10B981;border-radius:14px;padding:4px 10px;")
        : QStringLiteral("color:#FCD34D;background:rgba(234,179,8,0.12);"
                         "border:1px solid #EAB308;border-radius:14px;padding:4px 10px;"));
}

// Делаем следующую маленькую часть работы.
void ScanTab::setProgress(int value) { progress_->setValue(qBound(0, value, 100)); }

// Делаем следующую маленькую часть работы.
void ScanTab::setRunning(bool running) {
    running_ = running;
    start_->setEnabled(!running && authorized());
    cancel_->setEnabled(running);
    if (running) motion::pulse(progress_, 1200);
    else motion::stopPulse(progress_);
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void ScanTab::refreshLocalAddresses() {
// Запоминаем значение «layout».
    auto* layout = static_cast<QVBoxLayout*>(localAddresses_->layout());
    // Состояние отметок сохраняется при обновлении; новые адреса включены.
    QHash<QString, bool> wasChecked;
// Функция while: выполняет свою часть работы.
    while (QLayoutItem* item = layout->takeAt(0)) {
// Функция if: выполняет свою часть работы.
        if (auto* box = qobject_cast<QCheckBox*>(item->widget())) {
// Делаем следующую маленькую часть работы.
            wasChecked.insert(box->property("ip").toString(), box->isChecked());
// Делаем следующую маленькую часть работы.
            box->deleteLater();
// На этом блок заканчивается.
        }
// Удаляем ненужное, чтобы не занимать память.
        delete item;
// На этом блок заканчивается.
    }
// Функция for: выполняет свою часть работы.
    for (const auto& address : detectLocalAddresses()) {
// Запоминаем значение «box».
        auto* box = new QCheckBox(QString("%1 — %2").arg(address.ip, address.adapter), localAddresses_);
// Делаем следующую маленькую часть работы.
        box->setProperty("ip", address.ip);
// Делаем следующую маленькую часть работы.
        box->setChecked(wasChecked.value(address.ip, true));
// Делаем следующую маленькую часть работы.
        layout->addWidget(box);
// На этом блок заканчивается.
    }
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
bool ScanTab::remoteMode() const {
    // Цель введена — анализируем удалённую систему.
    return !target_->text().trimmed().isEmpty();
}

void ScanTab::updateTargetMode() {
    // По умолчанию активны адреса этой машины; всё остальное появляется,
    // как только пользователь вводит другую цель.
    const bool remote = remoteMode();
    const bool authWasVisible = authGroup_->isVisible();
    localBlock_->setVisible(!remote);
    exclude_->setVisible(remote);
    auto* form = qobject_cast<QFormLayout*>(localBlock_->parentWidget()->layout());
    if (form) {
        if (auto* label = form->labelForField(exclude_)) label->setVisible(remote);
    }
    authGroup_->setVisible(remote);
    if (remote && !authWasVisible) motion::fadeIn(authGroup_, 220, 14);
    if (!remote && authWasVisible) motion::fadeIn(localBlock_, 220, -14);
    setRunning(running_);
}

bool ScanTab::authorized() const {
    // Для своей машины разрешение не нужно; удалённую — только с подтверждением.
    return !remoteMode() || authConfirm_->isChecked();
}

// Делаем следующую маленькую часть работы.
ScanDefaults ScanTab::defaults() const {
// Запоминаем значение «d».
    ScanDefaults d;
// Делаем следующую маленькую часть работы.
    d.ports = ports_->text();
// Делаем следующую маленькую часть работы.
    d.timeoutMs = timeout_->value();
// Делаем следующую маленькую часть работы.
    d.threads = threads_->value();
// Делаем следующую маленькую часть работы.
    d.safeMode = safe_->isChecked();
// Возвращаем результат тому, кто вызвал функцию.
    return d;
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void ScanTab::setDefaults(const ScanDefaults& d) {
// Делаем следующую маленькую часть работы.
    ports_->setText(d.ports);
// Делаем следующую маленькую часть работы.
    timeout_->setValue(qBound(timeout_->minimum(), d.timeoutMs, timeout_->maximum()));
// Делаем следующую маленькую часть работы.
    threads_->setValue(qBound(threads_->minimum(), d.threads, threads_->maximum()));
// Делаем следующую маленькую часть работы.
    safe_->setChecked(d.safeMode);
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void ScanTab::onStart() {
// Запоминаем значение «o».
    pt::ScanOptions o = options();
// Функция if: выполняет свою часть работы.
    if (o.targets.empty()) {
// Сообщаем остальным, что это случилось.
        emit logMessage(3, remoteMode() ? "Укажите цель сканирования"
                                        : "Отметьте хотя бы один адрес этой машины");
// Возвращаем результат тому, кто вызвал функцию.
        return;
// На этом блок заканчивается.
    }
// Функция if: выполняет свою часть работы.
    if (!authorized()) {
// Сообщаем остальным, что это случилось.
        emit logMessage(3, "Подтвердите разрешение на тестирование цели");
// Функция showStep: выполняет свою часть работы.
        showStep(0);
// Возвращаем результат тому, кто вызвал функцию.
        return;
// На этом блок заканчивается.
    }
// Функция if: выполняет свою часть работы.
    if (o.ports.size() > pt::limits::kConfirmPortThreshold) {
// Приготавливаем «answer» для работы ниже.
        auto answer = QMessageBox::question(this, "Большой диапазон портов",
// Функция QString: выполняет свою часть работы.
            QString("Выбрано %1 портов. Сканирование может занять длительное время. Продолжить?")
// Делаем следующую маленькую часть работы.
                .arg(o.ports.size()), QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
// Функция if: выполняет свою часть работы.
        if (answer != QMessageBox::Yes) {
// Сообщаем остальным, что это случилось.
            emit logMessage(3, "Сканирование отменено: сузьте диапазон портов");
// Возвращаем результат тому, кто вызвал функцию.
            return;
// На этом блок заканчивается.
        }
// Сообщаем остальным, что это случилось.
        emit logMessage(3, QString("Внимание: запуск сканирования %1 портов").arg(o.ports.size()));
// На этом блок заканчивается.
    }
// Делаем следующую маленькую часть работы.
    progress_->setValue(0);
// Сообщаем остальным, что это случилось.
    emit scanRequested(o);
// На этом блок заканчивается.
}

// ------------------------------------------------------------------ Web

// Вызываем WebTab::WebTab — делаем нужное действие.
WebTab::WebTab(QWidget* parent) : QWidget(parent) {
// Запоминаем значение «root».
    auto* root = new QVBoxLayout(this);
// Делаем следующую маленькую часть работы.
    root->setContentsMargins(0, 0, 0, 0);
// Делаем следующую маленькую часть работы.
    root->setSpacing(8);

// Запоминаем значение «seg».
    auto* seg = new QHBoxLayout();
// Запоминаем значение «bProxy».
    auto* bProxy = new QPushButton("Прокси", this);
// Запоминаем значение «bReq».
    auto* bReq = new QPushButton("Запросы", this);
// Запоминаем значение «bDec».
    auto* bDec = new QPushButton("Декодер", this);
// Функция for: выполняет свою часть работы.
    for (QPushButton* b : {bProxy, bReq, bDec}) b->setCheckable(true);
// Делаем следующую маленькую часть работы.
    bProxy->setChecked(true);
// Делаем следующую маленькую часть работы.
    seg->addWidget(bProxy); seg->addWidget(bReq); seg->addWidget(bDec); seg->addStretch();
    seg->addWidget(new GlobeWidget(this));
// Делаем следующую маленькую часть работы.
    root->addLayout(seg);

// Запоминаем значение «stack».
    auto* stack = new QStackedWidget(this);
// Делаем следующую маленькую часть работы.
    root->addWidget(stack, 1);

// Приготавливаем «addScreenHint» для работы ниже.
    auto addScreenHint = [](QVBoxLayout* layout, const QString& text) {
// Запоминаем значение «hint».
        auto* hint = new QLabel(text);
// Делаем следующую маленькую часть работы.
        hint->setObjectName("subtitle");
// Делаем следующую маленькую часть работы.
        hint->setWordWrap(true);
// Делаем следующую маленькую часть работы.
        layout->addWidget(hint);
// На этом описание заканчивается.
    };

    // --- Экран 1: прокси и перехват ---
    auto* proxyPage = new QWidget(stack);
// Запоминаем значение «proxyLayout».
    auto* proxyLayout = new QVBoxLayout(proxyPage);
// Делаем следующую маленькую часть работы.
    proxyLayout->setContentsMargins(0, 0, 0, 0);
// Делаем следующую маленькую часть работы.
    proxyLayout->setSpacing(8);
// Делаем следующую маленькую часть работы.
    stack->addWidget(proxyPage);
// Функция addScreenHint: выполняет свою часть работы.
    addScreenHint(proxyLayout,
// Делаем следующую маленькую часть работы.
                  "Перехваченные запросы слева; поправьте запрос или ответ справа и пропустите его.");

// Запоминаем значение «pg».
    auto* pg = group("Прокси", proxyPage);
// Запоминаем значение «pl».
    auto* pl = new QHBoxLayout(pg);
// Делаем следующую маленькую часть работы.
    listenHost_ = new QLineEdit("127.0.0.1", pg);
// Делаем следующую маленькую часть работы.
    listenHost_->setAccessibleName("Адрес прокси");
// Делаем следующую маленькую часть работы.
    listenPort_ = new QLineEdit("8080", pg);
// Делаем следующую маленькую часть работы.
    listenPort_->setAccessibleName("Порт прокси");
// Делаем следующую маленькую часть работы.
    startBtn_ = new QPushButton("Запустить", pg);
// Делаем следующую маленькую часть работы.
    startBtn_->setObjectName("primary");
// Делаем следующую маленькую часть работы.
    stopBtn_ = new QPushButton("Остановить", pg);
// Делаем следующую маленькую часть работы.
    stopBtn_->setObjectName("danger");
// Делаем следующую маленькую часть работы.
    stopBtn_->setEnabled(false);
// Делаем следующую маленькую часть работы.
    intercept_ = new QCheckBox("Intercept", pg);
// Делаем следующую маленькую часть работы.
    stats_ = new QLabel("Запросов: 0 · Перехвачено: 0", pg);
// Делаем следующую маленькую часть работы.
    pl->addWidget(new QLabel("Адрес", pg)); pl->addWidget(listenHost_);
// Делаем следующую маленькую часть работы.
    pl->addWidget(new QLabel("Порт", pg)); pl->addWidget(listenPort_);
// Делаем следующую маленькую часть работы.
    pl->addWidget(startBtn_); pl->addWidget(stopBtn_); pl->addWidget(intercept_);
// Делаем следующую маленькую часть работы.
    pl->addWidget(stats_, 1);
// Делаем следующую маленькую часть работы.
    proxyLayout->addWidget(pg);

// Функция connect: выполняет свою часть работы.
    connect(startBtn_, &QPushButton::clicked, this, &WebTab::onStartProxy);
// Функция connect: выполняет свою часть работы.
    connect(stopBtn_, &QPushButton::clicked, this, &WebTab::onStopProxy);
// Функция connect: выполняет свою часть работы.
    connect(intercept_, &QCheckBox::toggled, this, &WebTab::onIntercept);
// Функция connect: выполняет свою часть работы.
    connect(&proxy_, &pt::ProxyServer::logMessage, this,
// Делаем следующую маленькую часть работы.
            [this](const QString& text) { emit logMessage(0, text); });
// Функция connect: выполняет свою часть работы.
    connect(&proxy_, &pt::ProxyServer::requestCaptured, this, &WebTab::onCaptureRequest);
// Функция connect: выполняет свою часть работы.
    connect(&proxy_, &pt::ProxyServer::responseCaptured, this, &WebTab::onCaptureResponse);
// Функция connect: выполняет свою часть работы.
    connect(&proxy_, &pt::ProxyServer::statsChanged, this, [this](int total, int intercepted) {
// Делаем следующую маленькую часть работы.
        stats_->setText(QString("Запросов %1. Перехвачено %2").arg(total).arg(intercepted));
// На этом запись заканчивается.
    });
// Функция connect: выполняет свою часть работы.
    connect(&proxy_, &pt::ProxyServer::stateChanged, this, [this](bool running) {
// Делаем следующую маленькую часть работы.
        startBtn_->setEnabled(!running);
// Делаем следующую маленькую часть работы.
        stopBtn_->setEnabled(running);
// На этом запись заканчивается.
    });

    // Две колонки: список захвата и редакторы перехваченных запросов/ответов.
    auto* proxySplit = new QSplitter(Qt::Horizontal, proxyPage);
// Запоминаем значение «interceptGroup».
    auto* interceptGroup = group("Перехват", proxySplit);
// Запоминаем значение «il».
    auto* il = new QHBoxLayout(interceptGroup);
// Делаем следующую маленькую часть работы.
    il->setContentsMargins(0, 0, 0, 0);
// Делаем следующую маленькую часть работы.
    captured_ = new QListWidget(interceptGroup);
// Делаем следующую маленькую часть работы.
    il->addWidget(captured_, 1);
// Запоминаем значение «ib».
    auto* ib = new QVBoxLayout();
// Запоминаем значение «approve».
    auto* approve = new QPushButton("Пропустить запрос", interceptGroup);
// Делаем следующую маленькую часть работы.
    approve->setObjectName("primary");
// Делаем следующую маленькую часть работы.
    approve->setShortcut(QKeySequence(Qt::Key_Return));
// Запоминаем значение «drop».
    auto* drop = new QPushButton("Отклонить запрос", interceptGroup);
// Делаем следующую маленькую часть работы.
    drop->setObjectName("danger");
// Делаем следующую маленькую часть работы.
    drop->setShortcut(QKeySequence(Qt::Key_Escape));
// Функция connect: выполняет свою часть работы.
    connect(approve, &QPushButton::clicked, this, &WebTab::onApprove);
// Функция connect: выполняет свою часть работы.
    connect(drop, &QPushButton::clicked, this, &WebTab::onDrop);
// Делаем следующую маленькую часть работы.
    ib->addWidget(approve); ib->addWidget(drop); ib->addStretch();
// Делаем следующую маленькую часть работы.
    il->addLayout(ib);

// Запоминаем значение «editorColumn».
    auto* editorColumn = new QWidget(proxySplit);
// Запоминаем значение «ec».
    auto* ec = new QVBoxLayout(editorColumn);
// Делаем следующую маленькую часть работы.
    ec->setContentsMargins(0, 0, 0, 0);
// Запоминаем значение «editors».
    auto* editors = new QSplitter(Qt::Vertical, editorColumn);
// Запоминаем значение «interceptReqBox».
    auto* interceptReqBox = group("Запрос", editors);
// Запоминаем значение «interceptReqLayout».
    auto* interceptReqLayout = new QVBoxLayout(interceptReqBox);
// Делаем следующую маленькую часть работы.
    interceptReqLayout->setContentsMargins(0, 0, 0, 0);
// Делаем следующую маленькую часть работы.
    interceptRequest_ = new QPlainTextEdit(interceptReqBox);
// Делаем следующую маленькую часть работы.
    interceptRequest_->setPlaceholderText("Перехваченный запрос — можно изменить перед отправкой");
// Делаем следующую маленькую часть работы.
    interceptReqLayout->addWidget(interceptRequest_);
// Запоминаем значение «interceptRespBox».
    auto* interceptRespBox = group("Ответ", editors);
// Запоминаем значение «interceptRespLayout».
    auto* interceptRespLayout = new QVBoxLayout(interceptRespBox);
// Делаем следующую маленькую часть работы.
    interceptRespLayout->setContentsMargins(0, 0, 0, 0);
// Делаем следующую маленькую часть работы.
    interceptResponse_ = new QPlainTextEdit(interceptRespBox);
// Делаем следующую маленькую часть работы.
    interceptResponse_->setPlaceholderText("Перехваченный ответ — можно изменить перед возвратом клиенту");
// Делаем следующую маленькую часть работы.
    interceptRespLayout->addWidget(interceptResponse_);
// Делаем следующую маленькую часть работы.
    editors->addWidget(interceptReqBox);
// Делаем следующую маленькую часть работы.
    editors->addWidget(interceptRespBox);
// Делаем следующую маленькую часть работы.
    editors->setSizes({260, 260});
// Делаем следующую маленькую часть работы.
    ec->addWidget(editors, 1);

// Делаем следующую маленькую часть работы.
    proxySplit->addWidget(interceptGroup);
// Делаем следующую маленькую часть работы.
    proxySplit->addWidget(editorColumn);
// Делаем следующую маленькую часть работы.
    proxySplit->setSizes({300, 560});
// Делаем следующую маленькую часть работы.
    proxyLayout->addWidget(proxySplit, 1);

    // --- Экран 2: запросы и перебор. Редактор | ответ + перебор. ---
    auto* reqPage = new QWidget(stack);
// Запоминаем значение «reqPageLayout».
    auto* reqPageLayout = new QVBoxLayout(reqPage);
// Делаем следующую маленькую часть работы.
    reqPageLayout->setContentsMargins(0, 0, 0, 0);
// Делаем следующую маленькую часть работы.
    reqPageLayout->setSpacing(8);
// Делаем следующую маленькую часть работы.
    stack->addWidget(reqPage);
// Функция addScreenHint: выполняет свою часть работы.
    addScreenHint(reqPageLayout, "Слева — запрос и адрес назначения; справа — ответ и перебор нагрузок.");

// Запоминаем значение «split».
    auto* split = new QSplitter(Qt::Horizontal, reqPage);
// Запоминаем значение «left».
    auto* left = new QWidget(split);
// Запоминаем значение «ll».
    auto* ll = new QVBoxLayout(left);
// Делаем следующую маленькую часть работы.
    ll->setContentsMargins(0, 0, 0, 0);
// Запоминаем значение «reqEditorBox».
    auto* reqEditorBox = group("Редактор запроса", left);
// Запоминаем значение «reqEditorLayout».
    auto* reqEditorLayout = new QVBoxLayout(reqEditorBox);
// Делаем следующую маленькую часть работы.
    reqEditorLayout->setContentsMargins(0, 0, 0, 0);
// Делаем следующую маленькую часть работы.
    request_ = new QPlainTextEdit(reqEditorBox);
// Делаем следующую маленькую часть работы.
    request_->setPlainText("GET / HTTP/1.1\r\nHost: example.com\r\nUser-Agent: OrcaAudit\r\n\r\n");
// Делаем следующую маленькую часть работы.
    reqHost_ = new QLineEdit("example.com", reqEditorBox);
// Делаем следующую маленькую часть работы.
    reqPort_ = new QLineEdit("80", reqEditorBox);
// Запоминаем значение «hosts».
    auto* hosts = new QHBoxLayout();
// Делаем следующую маленькую часть работы.
    hosts->addWidget(new QLabel("Хост", reqEditorBox)); hosts->addWidget(reqHost_, 1);
// Делаем следующую маленькую часть работы.
    hosts->addWidget(new QLabel("Порт", reqEditorBox)); hosts->addWidget(reqPort_);
// Делаем следующую маленькую часть работы.
    reqEditorLayout->addLayout(hosts);
// Делаем следующую маленькую часть работы.
    reqEditorLayout->addWidget(request_, 1);
// Запоминаем значение «send».
    auto* send = new QPushButton("Отправить запрос", reqEditorBox);
// Делаем следующую маленькую часть работы.
    send->setObjectName("primary");
// Функция connect: выполняет свою часть работы.
    connect(send, &QPushButton::clicked, this, &WebTab::onSendRequest);
// Делаем следующую маленькую часть работы.
    reqEditorLayout->addWidget(send);
// Делаем следующую маленькую часть работы.
    ll->addWidget(reqEditorBox, 1);
// Делаем следующую маленькую часть работы.
    split->addWidget(left);

// Запоминаем значение «right».
    auto* right = new QWidget(split);
// Запоминаем значение «rl».
    auto* rl = new QVBoxLayout(right);
// Делаем следующую маленькую часть работы.
    rl->setContentsMargins(0, 0, 0, 0);
// Делаем следующую маленькую часть работы.
    rl->setSpacing(8);
// Запоминаем значение «responseBox».
    auto* responseBox = group("Ответ", right);
// Запоминаем значение «responseBoxLayout».
    auto* responseBoxLayout = new QVBoxLayout(responseBox);
// Делаем следующую маленькую часть работы.
    responseBoxLayout->setContentsMargins(0, 0, 0, 0);
// Делаем следующую маленькую часть работы.
    response_ = new QPlainTextEdit(responseBox);
// Делаем следующую маленькую часть работы.
    response_->setReadOnly(true);
// Делаем следующую маленькую часть работы.
    responseBoxLayout->addWidget(response_);
// Делаем следующую маленькую часть работы.
    rl->addWidget(responseBox, 1);
// Запоминаем значение «intruderGroup».
    auto* intruderGroup = group("Перебор", right);
// Запоминаем значение «intruderLayout».
    auto* intruderLayout = new QVBoxLayout(intruderGroup);
// Делаем следующую маленькую часть работы.
    marker_ = new QLineEdit("§", intruderGroup);
// Делаем следующую маленькую часть работы.
    payloads_ = new QLineEdit("admin,test,guest", intruderGroup);
// Запоминаем значение «runIntruder».
    auto* runIntruder = new QPushButton("Запустить перебор", intruderGroup);
// Делаем следующую маленькую часть работы.
    runIntruder->setObjectName("primary");
// Функция connect: выполняет свою часть работы.
    connect(runIntruder, &QPushButton::clicked, this, &WebTab::onRunIntruder);
// Запоминаем значение «mf».
    auto* mf = new QFormLayout();
// Делаем следующую маленькую часть работы.
    mf->addRow("Маркер", marker_);
// Делаем следующую маленькую часть работы.
    mf->addRow("Нагрузки", payloads_);
// Делаем следующую маленькую часть работы.
    intruderLayout->addLayout(mf);
// Делаем следующую маленькую часть работы.
    intruderLayout->addWidget(runIntruder);
// Делаем следующую маленькую часть работы.
    rl->addWidget(intruderGroup);
// Делаем следующую маленькую часть работы.
    split->addWidget(right);
// Делаем следующую маленькую часть работы.
    split->setSizes({420, 420});
// Делаем следующую маленькую часть работы.
    reqPageLayout->addWidget(split, 1);

    // --- Экран 3: декодер. Ввод | вывод. ---
    auto* decPage = new QWidget(stack);
// Запоминаем значение «decLayout».
    auto* decLayout = new QVBoxLayout(decPage);
// Делаем следующую маленькую часть работы.
    decLayout->setContentsMargins(0, 0, 0, 0);
// Делаем следующую маленькую часть работы.
    decLayout->setSpacing(8);
// Делаем следующую маленькую часть работы.
    stack->addWidget(decPage);
// Функция addScreenHint: выполняет свою часть работы.
    addScreenHint(decLayout, "Выберите направление преобразования: ввод слева, результат справа.");

// Запоминаем значение «dg».
    auto* dg = group("Декодер", decPage);
// Запоминаем значение «dl».
    auto* dl = new QVBoxLayout(dg);
// Делаем следующую маленькую часть работы.
    dl->setSpacing(8);
// Запоминаем значение «controls».
    auto* controls = new QHBoxLayout();
// Делаем следующую маленькую часть работы.
    decoderMode_ = new QComboBox(dg);
// Делаем следующую маленькую часть работы.
    decoderMode_->addItems({"Base64 →", "← Base64", "Hex →", "← Hex", "URL →", "← URL"});
// Делаем следующую маленькую часть работы.
    controls->addWidget(new QLabel("Операция", dg));
// Делаем следующую маленькую часть работы.
    controls->addWidget(decoderMode_);
// Делаем следующую маленькую часть работы.
    controls->addStretch();
// Запоминаем значение «decodeBtn».
    auto* decodeBtn = new QPushButton("Преобразовать", dg);
// Делаем следующую маленькую часть работы.
    decodeBtn->setObjectName("primary");
// Функция connect: выполняет свою часть работы.
    connect(decodeBtn, &QPushButton::clicked, this, &WebTab::onDecode);
// Делаем следующую маленькую часть работы.
    controls->addWidget(decodeBtn);
// Делаем следующую маленькую часть работы.
    dl->addLayout(controls);

// Запоминаем значение «decSplit».
    auto* decSplit = new QSplitter(Qt::Horizontal, dg);
// Запоминаем значение «inBox».
    auto* inBox = group("Ввод", decSplit);
// Запоминаем значение «inLayout».
    auto* inLayout = new QVBoxLayout(inBox);
// Делаем следующую маленькую часть работы.
    inLayout->setContentsMargins(0, 0, 0, 0);
// Делаем следующую маленькую часть работы.
    decodeIn_ = new QPlainTextEdit(inBox);
// Делаем следующую маленькую часть работы.
    inLayout->addWidget(decodeIn_);
// Запоминаем значение «outBox».
    auto* outBox = group("Вывод", decSplit);
// Запоминаем значение «outLayout».
    auto* outLayout = new QVBoxLayout(outBox);
// Делаем следующую маленькую часть работы.
    outLayout->setContentsMargins(0, 0, 0, 0);
// Делаем следующую маленькую часть работы.
    decodeOut_ = new QPlainTextEdit(outBox);
// Делаем следующую маленькую часть работы.
    decodeOut_->setReadOnly(true);
// Делаем следующую маленькую часть работы.
    outLayout->addWidget(decodeOut_);
// Делаем следующую маленькую часть работы.
    decSplit->addWidget(inBox);
// Делаем следующую маленькую часть работы.
    decSplit->addWidget(outBox);
// Делаем следующую маленькую часть работы.
    decSplit->setSizes({360, 360});
// Делаем следующую маленькую часть работы.
    dl->addWidget(decSplit, 1);
// Делаем следующую маленькую часть работы.
    decLayout->addWidget(dg, 1);

// Приготавливаем «select» для работы ниже.
    auto select = [=](int index) {
// Делаем следующую маленькую часть работы.
        bProxy->setChecked(index == 0);
// Делаем следующую маленькую часть работы.
        bReq->setChecked(index == 1);
// Делаем следующую маленькую часть работы.
        bDec->setChecked(index == 2);
// Делаем следующую маленькую часть работы.
        stack->setCurrentIndex(index);
// На этом описание заканчивается.
    };
// Функция connect: выполняет свою часть работы.
    connect(bProxy, &QPushButton::clicked, this, [=] { select(0); });
// Функция connect: выполняет свою часть работы.
    connect(bReq, &QPushButton::clicked, this, [=] { select(1); });
// Функция connect: выполняет свою часть работы.
    connect(bDec, &QPushButton::clicked, this, [=] { select(2); });
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
WebTab::~WebTab() {
// Функция if: выполняет свою часть работы.
    if (repeaterWatcher_) {
// Делаем следующую маленькую часть работы.
        repeaterWatcher_->waitForFinished();
// Удаляем ненужное, чтобы не занимать память.
        delete repeaterWatcher_;
// На этом блок заканчивается.
    }
// Функция if: выполняет свою часть работы.
    if (intruderWatcher_) {
// Делаем следующую маленькую часть работы.
        intruderWatcher_->waitForFinished();
// Удаляем ненужное, чтобы не занимать память.
        delete intruderWatcher_;
// На этом блок заканчивается.
    }
// Делаем следующую маленькую часть работы.
    proxy_.stop();
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void WebTab::onStartProxy() {
// Запоминаем значение «host».
    const QString host = listenHost_->text().trimmed();
// Запоминаем значение «loopback».
    const bool loopback = host == "127.0.0.1" || host.compare("localhost", Qt::CaseInsensitive) == 0 ||
// Делаем следующую маленькую часть работы.
                          host == "::1" || host.isEmpty();
// Функция if: выполняет свою часть работы.
    if (!loopback) {
// Приготавливаем «answer» для работы ниже.
        auto answer = QMessageBox::warning(this, "Внимание",
// Функция QString: выполняет свою часть работы.
            QString("Прокси будет слушать на %1 — это может сделать его доступным для других машин "
// Делаем следующую маленькую часть работы.
                    "(открытый прокси без аутентификации). Продолжить?").arg(host),
// Делаем следующую маленькую часть работы.
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
// Функция if: выполняет свою часть работы.
        if (answer != QMessageBox::Yes) return;
// Сообщаем остальным, что это случилось.
        emit logMessage(3, "Прокси запущен на не-локальном адресе: " + host);
// На этом блок заканчивается.
    }
// Запоминаем значение «err».
    QString err;
// Запоминаем значение «ok».
    bool ok = proxy_.start(host.isEmpty() ? QString("127.0.0.1") : host,
// Делаем следующую маленькую часть работы.
                           static_cast<quint16>(listenPort_->text().toUShort()), &err);
// Функция if: выполняет свою часть работы.
    if (!ok) emit logMessage(3, "Не удалось запустить прокси: " + err);
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void WebTab::onStopProxy() { proxy_.stop(); }
// Делаем следующую маленькую часть работы.
void WebTab::onIntercept(bool on) { proxy_.setIntercept(on); }

// Делаем следующую маленькую часть работы.
void WebTab::onCaptureRequest(quint64 id, const QByteArray& request) {
// Делаем следующую маленькую часть работы.
    pendingRequests_.insert(id, request);
// Запоминаем значение «item».
    auto* item = new QListWidgetItem(QString("#%1 ЗАПРОС  %2").arg(id).arg(
// Вызываем QString::fromLatin1 — делаем нужное действие.
        QString::fromLatin1(request.left(request.indexOf('\n')).trimmed())));
// Делаем следующую маленькую часть работы.
    item->setData(Qt::UserRole, QString("req:%1").arg(id));
// Делаем следующую маленькую часть работы.
    captured_->addItem(item);
// Делаем следующую маленькую часть работы.
    captured_->setCurrentItem(item); // иначе Пропустить запрос/Отклонить запрос молча ничего не делают
// Делаем следующую маленькую часть работы.
    interceptRequest_->setPlainText(QString::fromUtf8(request));
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void WebTab::onCaptureResponse(quint64 id, const QByteArray& response) {
// Делаем следующую маленькую часть работы.
    pendingResponses_.insert(id, response);
// Запоминаем значение «item».
    auto* item = new QListWidgetItem(QString("#%1 ОТВЕТ  %2 байт").arg(id).arg(response.size()));
// Делаем следующую маленькую часть работы.
    item->setData(Qt::UserRole, QString("resp:%1").arg(id));
// Делаем следующую маленькую часть работы.
    captured_->addItem(item);
// Делаем следующую маленькую часть работы.
    captured_->setCurrentItem(item);
// Делаем следующую маленькую часть работы.
    interceptResponse_->setPlainText(QString::fromUtf8(response));
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void WebTab::onApprove() {
// Запоминаем значение «item».
    auto* item = captured_->currentItem();
// Функция if: выполняет свою часть работы.
    if (!item) return;
// Запоминаем значение «key».
    QString key = item->data(Qt::UserRole).toString();
// Запоминаем значение «colon».
    int colon = key.indexOf(':');
// Запоминаем значение «type».
    QString type = key.left(colon);
// Запоминаем значение «id».
    quint64 id = key.mid(colon + 1).toULongLong();
// Функция if: выполняет свою часть работы.
    if (type == "req") proxy_.approveRequest(id, interceptRequest_->toPlainText().toUtf8());
// Проверяем условие и решаем, что делать дальше.
    else if (type == "resp") proxy_.approveResponse(id, interceptResponse_->toPlainText().toUtf8());
// Удаляем ненужное, чтобы не занимать память.
    delete item;
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void WebTab::onDrop() {
// Запоминаем значение «item».
    auto* item = captured_->currentItem();
// Функция if: выполняет свою часть работы.
    if (!item) return;
// Запоминаем значение «key».
    QString key = item->data(Qt::UserRole).toString();
// Запоминаем значение «colon».
    int colon = key.indexOf(':');
// Запоминаем значение «type».
    QString type = key.left(colon);
// Запоминаем значение «id».
    quint64 id = key.mid(colon + 1).toULongLong();
// Функция if: выполняет свою часть работы.
    if (type == "req") proxy_.dropRequest(id);
// Проверяем условие и решаем, что делать дальше.
    else if (type == "resp") proxy_.dropResponse(id);
// Удаляем ненужное, чтобы не занимать память.
    delete item;
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void WebTab::onSendRequest() {
// Запоминаем значение «host».
    const QString host = reqHost_->text();
// Запоминаем значение «port».
    const int port = reqPort_->text().toInt();
// Запоминаем значение «request».
    const QByteArray request = request_->toPlainText().toUtf8();
// Функция if: выполняет свою часть работы.
    if (repeaterWatcher_) {
// Функция disconnect: выполняет свою часть работы.
        disconnect(repeaterWatcher_, nullptr, this, nullptr);
// Делаем следующую маленькую часть работы.
        repeaterWatcher_->cancel();
// Делаем следующую маленькую часть работы.
        repeaterWatcher_->deleteLater();
// Делаем следующую маленькую часть работы.
        repeaterWatcher_ = nullptr;
// На этом блок заканчивается.
    }

    // Раньше sendRaw() вызывался прямо в GUI-потоке и замораживал окно до 3 секунд.
    auto* watcher = new QFutureWatcher<pt::http::Response>(this);
// Делаем следующую маленькую часть работы.
    repeaterWatcher_ = watcher;
// Функция connect: выполняет свою часть работы.
    connect(watcher, &QFutureWatcher<pt::http::Response>::finished, this, [this, watcher]() {
// Запоминаем значение «r».
        const pt::http::Response r = watcher->result();
// Функция if: выполняет свою часть работы.
        if (!r.ok()) emit logMessage(3, "HTTP-ошибка: " + r.error);
// Делаем следующую маленькую часть работы.
        else emit logMessage(1, QString("Получен ответ: %1 байт").arg(r.raw.size()));
// Делаем следующую маленькую часть работы.
        response_->setPlainText(QString::fromUtf8(r.raw));
// На этом запись заканчивается.
    });
// Делаем следующую маленькую часть работы.
    watcher->setFuture(QtConcurrent::run([host, port, request]() {
// Возвращаем результат тому, кто вызвал функцию.
        return pt::http::sendRaw(host, port, request, 3000);
// Делаем следующую маленькую часть работы.
    }));
// Сообщаем остальным, что это случилось.
    emit logMessage(0, "Repeater: запрос отправлен");
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void WebTab::onRunIntruder() {
// Функция if: выполняет свою часть работы.
    if (intruderWatcher_) {
// Функция disconnect: выполняет свою часть работы.
        disconnect(intruderWatcher_, nullptr, this, nullptr);
// Делаем следующую маленькую часть работы.
        intruderWatcher_->cancel();
// Делаем следующую маленькую часть работы.
        intruderWatcher_->deleteLater();
// Делаем следующую маленькую часть работы.
        intruderWatcher_ = nullptr;
// На этом блок заканчивается.
    }
// Запоминаем значение «tmpl».
    const QString tmpl = request_->toPlainText();
// Запоминаем значение «mark».
    const QString mark = marker_->text();
// Запоминаем значение «payloads».
    QStringList payloads = payloads_->text().split(',', Qt::SkipEmptyParts);
// Функция if: выполняет свою часть работы.
    if (mark.isEmpty() || payloads.isEmpty()) {
// Сообщаем остальным, что это случилось.
        emit logMessage(3, "Укажите маркер и нагрузки");
// Возвращаем результат тому, кто вызвал функцию.
        return;
// На этом блок заканчивается.
    }
// Запоминаем значение «host».
    const QString host = reqHost_->text();
// Запоминаем значение «port».
    const int port = reqPort_->text().toInt();
// Приготавливаем «watcher» для работы ниже.
    auto watcher = new QFutureWatcher<QStringList>(this);
// Делаем следующую маленькую часть работы.
    intruderWatcher_ = watcher;
// Функция connect: выполняет свою часть работы.
    connect(watcher, &QFutureWatcher<QStringList>::finished, this, &WebTab::onIntruderFinished);
// Делаем следующую маленькую часть работы.
    watcher->setFuture(QtConcurrent::run([tmpl, mark, payloads, host, port]() {
// Запоминаем значение «out».
        QStringList out;
// Функция for: выполняет свою часть работы.
        for (const QString& p : payloads) {
// Запоминаем значение «req».
            QByteArray req = QString(tmpl).replace(mark, p.trimmed()).toUtf8();
// Запоминаем значение «r».
            pt::http::Response r = pt::http::sendRaw(host, port, req, 3000);
// Делаем следующую маленькую часть работы.
            out += QString("=== %1 ===\n%2\n").arg(p.trimmed(),
// Вызываем QString::fromUtf8 — делаем нужное действие.
                     QString::fromUtf8(r.ok() ? r.raw.left(400) : r.error.toUtf8()));
// На этом блок заканчивается.
        }
// Возвращаем результат тому, кто вызвал функцию.
        return out;
// Делаем следующую маленькую часть работы.
    }));
// Сообщаем остальным, что это случилось.
    emit logMessage(0, QString("Intruder: %1 нагрузок").arg(payloads.size()));
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void WebTab::onIntruderFinished() {
// Функция if: выполняет свою часть работы.
    if (!intruderWatcher_) return;
// Запоминаем значение «out».
    QStringList out = intruderWatcher_->result();
// Делаем следующую маленькую часть работы.
    response_->setPlainText(out.join('\n'));
// Сообщаем остальным, что это случилось.
    emit logMessage(1, "Intruder завершён");
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void WebTab::onDecode() {
// Запоминаем значение «in».
    QByteArray in = decodeIn_->toPlainText().toUtf8();
// Запоминаем значение «out».
    QByteArray out;
// Функция switch: выполняет свою часть работы.
    switch (decoderMode_->currentIndex()) {
// Один из возможных вариантов.
    case 0: out = in.toBase64(); break;
// Один из возможных вариантов.
    case 1: out = QByteArray::fromBase64(in); break;
// Один из возможных вариантов.
    case 2: out = in.toHex(); break;
// Один из возможных вариантов.
    case 3: out = QByteArray::fromHex(in); break;
// Один из возможных вариантов.
    case 4: out = QUrl::toPercentEncoding(QString::fromUtf8(in)); break;
// Один из возможных вариантов.
    case 5: out = QUrl::fromPercentEncoding(in).toUtf8(); break;
// На этом блок заканчивается.
    }
// Делаем следующую маленькую часть работы.
    decodeOut_->setPlainText(QString::fromUtf8(out));
// На этом блок заканчивается.
}

// ------------------------------------------------------------------ Находки

// Вызываем FindingsTab::FindingsTab — делаем нужное действие.
FindingsTab::FindingsTab(QWidget* parent) : QWidget(parent) {
// Запоминаем значение «root».
    auto* root = new QVBoxLayout(this);
    // Таблица и детали всегда остаются в границах client-области вкладки.
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(8);
    // Верхняя строка: фильтр по важности и индикатор риска.
    auto* head = new QHBoxLayout();
    filter_ = new QComboBox(this);
    filter_->addItems({tr("Все уровни"), tr("Критический"), tr("Высокий"),
                       tr("Средний"), tr("Низкий"), tr("Инфо")});
    head->addWidget(filter_);
    head->addStretch();
    head->addWidget(new BarsWidget(this));
    root->addLayout(head);

    // Пустое состояние: значок, заголовок и понятное действие.
    empty_ = new QFrame(this);
    empty_->setObjectName("emptyState");
    auto* emptyBox = new QVBoxLayout(empty_);
    emptyBox->setAlignment(Qt::AlignCenter);
    emptyBox->setSpacing(10);
    auto* icon = new QLabel("◎", empty_);
    icon->setObjectName("emptyIcon");
    auto* title = new QLabel(tr("Находок пока нет"), empty_);
    title->setObjectName("pageTitle");
    auto* hint = new QLabel(tr("Запустите сканирование, чтобы увидеть риски и рекомендации"), empty_);
    hint->setObjectName("subtitle");
    auto* goScan = new QPushButton(tr("Перейти к сканированию"), empty_);
    goScan->setObjectName("primary");
    connect(goScan, &QPushButton::clicked, this, [this] { emit openSection(QStringLiteral("Сканирование")); });
    emptyBox->addWidget(icon);
    emptyBox->addWidget(title);
    emptyBox->addWidget(hint);
    emptyBox->addWidget(goScan, 0, Qt::AlignCenter);
    root->addWidget(empty_, 1);
    // Находки сгруппированы по уровню: группы сверху, находки внутри групп.
    tree_ = new QTreeWidget(this);
// Делаем следующую маленькую часть работы.
    tree_->setColumnCount(3);
// Делаем следующую маленькую часть работы.
    tree_->setHeaderLabels({"ID", "Название", "Хост"});
// Делаем следующую маленькую часть работы.
    tree_->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    tree_->header()->setSectionResizeMode(1, QHeaderView::Stretch);
    tree_->header()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    tree_->header()->setMinimumSectionSize(80);
    tree_->setMinimumWidth(0);
    tree_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
// Делаем следующую маленькую часть работы.
    tree_->setSelectionBehavior(QAbstractItemView::SelectRows);
// Делаем следующую маленькую часть работы.
    tree_->setEditTriggers(QAbstractItemView::NoEditTriggers);
// Делаем следующую маленькую часть работы.
    detail_ = new QTextEdit(this);
    // Пока данных нет, таблица и детали скрыты — видна только подсказка.
    tree_->hide();
    detail_->hide();
// Делаем следующую маленькую часть работы.
    detail_->setReadOnly(true);
// Запоминаем значение «split».
    auto* split = new QSplitter(Qt::Vertical, this);
// Делаем следующую маленькую часть работы.
    split->addWidget(tree_);
// Делаем следующую маленькую часть работы.
    split->addWidget(detail_);
// Делаем следующую маленькую часть работы.
    split->setSizes({400, 250});
// Делаем следующую маленькую часть работы.
    root->addWidget(split);
    connect(filter_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this] { applyFilter(); });
// Функция connect: выполняет свою часть работы.
    connect(tree_, &QTreeWidget::itemClicked, this, &FindingsTab::onItemClicked);
    // Клавиатурная навигация меняет currentItem, но не генерирует itemClicked —
    // подключаем обновление деталей и к нему, чтобы выбор стрелками работал так же.
    connect(tree_, &QTreeWidget::currentItemChanged, this,
// Делаем следующую маленькую часть работы.
            [this](QTreeWidgetItem* current, QTreeWidgetItem*) {
// Функция onItemClicked: выполняет свою часть работы.
                onItemClicked(current, 0);
// На этом запись заканчивается.
            });
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void FindingsTab::applyFilter() {
    if (!filter_) return;
    const QString wanted = filter_->currentText();
    const bool showAll = filter_->currentIndex() == 0;
    for (int i = 0; i < tree_->topLevelItemCount(); ++i) {
        QTreeWidgetItem* group = tree_->topLevelItem(i);
        // В группах записано название важности — фильтруем по нему.
        group->setHidden(!showAll && group->text(0) != wanted);
    }
}

void FindingsTab::setResult(const pt::ScanResult& r) {
// Делаем следующую маленькую часть работы.
    result_ = r;
    // Показываем плейсхолдер, пока находок нет.
    empty_->setVisible(r.findings.empty());
    tree_->setVisible(!r.findings.empty());
    detail_->setVisible(!r.findings.empty());
// Делаем следующую маленькую часть работы.
    tree_->clear();
    // Фиксированный порядок групп: от критических к информационным.
    const pt::Severity order[] = {pt::Severity::Critical, pt::Severity::High,
// Делаем следующую маленькую часть работы.
                                  pt::Severity::Medium, pt::Severity::Low,
// Делаем следующую маленькую часть работы.
                                  pt::Severity::Info};
// Функция for: выполняет свою часть работы.
    for (pt::Severity level : order) {
// Запоминаем значение «group».
        auto* group = new QTreeWidgetItem(tree_);
// Делаем следующую маленькую часть работы.
        group->setText(0, QString::fromUtf8(pt::severityName(level)));
// Делаем следующую маленькую часть работы.
        group->setForeground(0, QColor(severityColor(level)));
// Запоминаем значение «found».
        int found = 0;
// Функция for: выполняет свою часть работы.
        for (size_t i = 0; i < r.findings.size(); ++i) {
// Запоминаем значение «f».
            const auto& f = r.findings[i];
// Функция if: выполняет свою часть работы.
            if (f.severity != level) continue;
// Запоминаем значение «child».
            auto* child = new QTreeWidgetItem(group);
// Делаем следующую маленькую часть работы.
            child->setText(0, QString::fromStdString(f.id));
// Делаем следующую маленькую часть работы.
            child->setText(1, QString::fromStdString(f.title));
// Делаем следующую маленькую часть работы.
            child->setText(2, QString::fromStdString(f.host));
            // Индекс в result_.findings хранится в элементе, чтобы детали
            // соответствовали выбранной находке, а не номеру строки.
            child->setData(0, Qt::UserRole, static_cast<int>(i));
// Делаем следующую маленькую часть работы.
            ++found;
// На этом блок заканчивается.
        }
// Делаем следующую маленькую часть работы.
        group->setHidden(found == 0);
// На этом блок заканчивается.
    }
    // Применяем выбранный фильтр важности.
    applyFilter();
// Функция if: выполняет свою часть работы.
    if (r.findings.empty()) {
// Делаем следующую маленькую часть работы.
        detail_->setText("Находок нет — запустите сканирование");
// Возвращаем результат тому, кто вызвал функцию.
        return;
// На этом блок заканчивается.
    }
    // Раскрыть первую непустую группу и сразу показать её первую находку.
    for (int i = 0; i < tree_->topLevelItemCount(); ++i) {
// Запоминаем значение «group».
        auto* group = tree_->topLevelItem(i);
// Функция if: выполняет свою часть работы.
        if (!group || group->childCount() == 0) continue;
// Делаем следующую маленькую часть работы.
        tree_->expandItem(group);
// Запоминаем значение «first».
        auto* first = group->child(0);
// Делаем следующую маленькую часть работы.
        tree_->setCurrentItem(first, 0);
// Функция onItemClicked: выполняет свою часть работы.
        onItemClicked(first, 0);
// Прекращаем перебор и выходим.
        break;
// На этом блок заканчивается.
    }
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void FindingsTab::onItemClicked(QTreeWidgetItem* item, int) {
// Функция if: выполняет свою часть работы.
    if (!item || !item->parent()) return; // У групп нет собственных деталей.
// Запоминаем значение «index».
    const int index = item->data(0, Qt::UserRole).toInt();
// Функция if: выполняет свою часть работы.
    if (index < 0 || index >= static_cast<int>(result_.findings.size())) return;
// Запоминаем значение «f».
    const auto& f = result_.findings[static_cast<size_t>(index)];
// Делаем следующую маленькую часть работы.
    detail_->setText(QString("ID: %1\nУровень: %2\nХост: %3\n\n%4\n\nДоказательства:\n%5\n\nРекомендация:\n%6")
// Делаем следующую маленькую часть работы.
        .arg(QString::fromStdString(f.id), pt::severityName(f.severity), QString::fromStdString(f.host),
// Вызываем QString::fromStdString — делаем нужное действие.
             QString::fromStdString(f.title), QString::fromStdString(f.evidence),
// Вызываем QString::fromStdString — делаем нужное действие.
             QString::fromStdString(f.recommendation)));
// На этом блок заканчивается.
}

// ------------------------------------------------------------------ Протоколы

// Вызываем ProtocolTab::ProtocolTab — делаем нужное действие.
ProtocolTab::ProtocolTab(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(8);
    auto* head = new QHBoxLayout();
    head->addStretch();
    head->addWidget(new WaveWidget(this));
    root->addLayout(head);

    auto* tabs = new QTabWidget(this);
    root->addWidget(tabs);

    // Одно аккуратное описание протокола вместо дублирующих заголовков.
    auto addInfo = [](QVBoxLayout* layout, const QString& text) {
        auto* box = new QFrame();
        box->setObjectName("protoInfo");
        auto* boxLayout = new QHBoxLayout(box);
        boxLayout->setContentsMargins(14, 10, 14, 10);
        auto* label = new QLabel(text, box);
        label->setObjectName("subtitle");
        label->setWordWrap(true);
        boxLayout->addWidget(label);
        layout->addWidget(box);
    };

    // Панель запроса на всю ширину: поля в одну линию, кнопка справа.
    auto addRequestBar = [](QVBoxLayout* layout) {
        auto* bar = new QFrame();
        bar->setObjectName("protoRequestBar");
        auto* row = new QHBoxLayout(bar);
        row->setContentsMargins(14, 12, 14, 12);
        row->setSpacing(12);
        layout->addWidget(bar);
        return row;
    };

    auto addField = [](QHBoxLayout* row, const QString& labelText, QWidget* field) {
        auto* wrapper = new QWidget();
        auto* column = new QVBoxLayout(wrapper);
        column->setContentsMargins(0, 0, 0, 0);
        column->setSpacing(4);
        auto* label = new QLabel(labelText, wrapper);
        label->setObjectName("fieldLabel");
        column->addWidget(label);
        column->addWidget(field);
        if (qobject_cast<QComboBox*>(field)) field->setMinimumWidth(180);
        if (qobject_cast<QSpinBox*>(field)) field->setMinimumWidth(140);
        row->addWidget(wrapper, 1);
    };

    auto addBarButton = [](QHBoxLayout* row, const QString& text) {
        auto* button = new QPushButton(text);
        button->setObjectName("primary");
        button->setMinimumWidth(130);
        row->addWidget(button, 0, Qt::AlignBottom);
        return button;
    };

    // Панель результата с шапкой, кнопками и пустым состоянием.
    auto addOutput = [](QVBoxLayout* layout, const QString& title) {
        auto* frame = new QFrame();
        frame->setObjectName("protoResult");
        auto* box = new QVBoxLayout(frame);
        box->setContentsMargins(0, 0, 0, 0);
        box->setSpacing(0);

        auto* header = new QFrame(frame);
        header->setObjectName("protoResultHeader");
        auto* headerBox = new QHBoxLayout(header);
        headerBox->setContentsMargins(12, 8, 12, 8);
        headerBox->setSpacing(8);
        auto* caption = new QLabel(title, header);
        caption->setObjectName("sectionTitle");
        auto* copy = new QPushButton(tr("Копировать"), header);
        copy->setObjectName("ghost");
        auto* clear = new QPushButton(tr("Очистить"), header);
        clear->setObjectName("ghost");
        headerBox->addWidget(caption);
        headerBox->addStretch();
        headerBox->addWidget(copy);
        headerBox->addWidget(clear);

        auto* out = new QPlainTextEdit(frame);
        out->setObjectName("protoOutput");
        out->setReadOnly(true);
        out->setPlaceholderText(tr("Данных пока нет. Укажите параметры и запустите запрос"));
        connect(copy, &QPushButton::clicked, out, [out] {
            QApplication::clipboard()->setText(out->toPlainText());
        });
        connect(clear, &QPushButton::clicked, out, &QPlainTextEdit::clear);

        box->addWidget(header);
        box->addWidget(out, 1);
        layout->addWidget(frame, 1);
        return out;
    };

    // --- DNS ---
    auto* dnsPage = new QWidget(tabs);
    auto* dl = new QVBoxLayout(dnsPage);
    addInfo(dl, tr("Сырой UDP-пакет: задайте домен, тип записи и сервер — разбор ответа ниже."));
    auto* dnsRow = addRequestBar(dl);
    dnsDomain_ = new QLineEdit("example.com");
    dnsType_ = new QComboBox();
    dnsType_->addItems(pt::dns::supportedTypes());
    dnsServer_ = new QLineEdit("8.8.8.8");
    addField(dnsRow, tr("Домен"), dnsDomain_);
    addField(dnsRow, tr("Тип записи"), dnsType_);
    addField(dnsRow, tr("Сервер"), dnsServer_);
    auto* dnsBtn = addBarButton(dnsRow, tr("Запросить"));
    dnsOut_ = addOutput(dl, tr("Результат разбора"));
    connect(dnsBtn, &QPushButton::clicked, this, &ProtocolTab::onDnsQuery);
    tabs->addTab(dnsPage, "DNS");

    // --- SNMP ---
    auto* snmpPage = new QWidget(tabs);
    auto* sl = new QVBoxLayout(snmpPage);
    addInfo(sl, tr("SNMPv1 GET: OID перечисляются через запятую; BER-ответ разбирается вручную."));
    auto* snmpRow = addRequestBar(sl);
    snmpHost_ = new QLineEdit("127.0.0.1");
    snmpCommunity_ = new QLineEdit("public");
    snmpOids_ = new QLineEdit("1.3.6.1.2.1.1.1.0,1.3.6.1.2.1.1.5.0");
    addField(snmpRow, tr("Хост"), snmpHost_);
    addField(snmpRow, tr("Community"), snmpCommunity_);
    addField(snmpRow, tr("OID (через запятую)"), snmpOids_);
    auto* snmpBtn = addBarButton(snmpRow, tr("Запросить"));
    snmpOut_ = addOutput(sl, tr("Ответ SNMP"));
    connect(snmpBtn, &QPushButton::clicked, this, &ProtocolTab::onSnmpQuery);
    tabs->addTab(snmpPage, "SNMP");

    // --- SMB ---
    auto* smbPage = new QWidget(tabs);
    auto* ml = new QVBoxLayout(smbPage);
    addInfo(ml, tr("SMB NEGOTIATE: согласование диалекта; баннер и замечания появятся ниже."));
    auto* smbRow = addRequestBar(ml);
    smbHost_ = new QLineEdit("127.0.0.1");
    smbPort_ = new QLineEdit("445");
    addField(smbRow, tr("Хост"), smbHost_);
    addField(smbRow, tr("Порт"), smbPort_);
    auto* smbBtn = addBarButton(smbRow, tr("Согласовать диалект"));
    smbOut_ = addOutput(ml, tr("Результат согласования"));
    connect(smbBtn, &QPushButton::clicked, this, &ProtocolTab::onSmbNegotiate);
    tabs->addTab(smbPage, "SMB");

    // --- TLS ---
    auto* tlsPage = new QWidget(tabs);
    auto* tl = new QVBoxLayout(tlsPage);
    addInfo(tl, tr("TLS: только handshake и анализ сертификата — без MITM и перехвата трафика."));
    auto* tlsRow = addRequestBar(tl);
    tlsHost_ = new QLineEdit("example.com");
    tlsPort_ = new QLineEdit("443");
    addField(tlsRow, tr("Хост"), tlsHost_);
    addField(tlsRow, tr("Порт"), tlsPort_);
    auto* tlsBtn = addBarButton(tlsRow, tr("Проверить сертификат"));
    tlsOut_ = addOutput(tl, tr("Сертификат"));
    connect(tlsBtn, &QPushButton::clicked, this, &ProtocolTab::onTlsInspect);
    tabs->addTab(tlsPage, "TLS");

    // --- Traceroute ---
    auto* tracePage = new QWidget(tabs);
    auto* trl = new QVBoxLayout(tracePage);
    addInfo(trl, tr("Traceroute: ICMP TTL — текстовые ответы и карта маршрута ниже."));
    auto* traceRow = addRequestBar(trl);
    traceHost_ = new QLineEdit("8.8.8.8");
    traceHops_ = new QSpinBox();
    traceHops_->setRange(1, 64);
    traceHops_->setValue(20);
    addField(traceRow, tr("Хост"), traceHost_);
    addField(traceRow, tr("Максимум хопов"), traceHops_);
    auto* traceBtn = addBarButton(traceRow, tr("Трассировать"));

    // Результат: шапка, таблица хопов и карта маршрута под ней.
    auto* traceResult = new QFrame(tracePage);
    traceResult->setObjectName("protoResult");
    auto* traceResultBox = new QVBoxLayout(traceResult);
    traceResultBox->setContentsMargins(0, 0, 0, 0);
    traceResultBox->setSpacing(0);

    auto* traceHeader = new QFrame(traceResult);
    traceHeader->setObjectName("protoResultHeader");
    auto* traceHeaderBox = new QHBoxLayout(traceHeader);
    traceHeaderBox->setContentsMargins(12, 8, 12, 8);
    traceHeaderBox->setSpacing(8);
    traceCaption_ = new QLabel(tr("Маршрут"), traceHeader);
    traceCaption_->setObjectName("sectionTitle");
    traceStatus_ = new QLabel(traceHeader);
    traceStatus_->setObjectName("traceStatus");
    auto* traceCopy = new QPushButton(tr("Копировать"), traceHeader);
    traceCopy->setObjectName("ghost");
    auto* traceClear = new QPushButton(tr("Очистить"), traceHeader);
    traceClear->setObjectName("ghost");
    traceHeaderBox->addWidget(traceCaption_);
    traceHeaderBox->addWidget(traceStatus_);
    traceHeaderBox->addStretch();
    traceHeaderBox->addWidget(traceCopy);
    traceHeaderBox->addWidget(traceClear);
    traceResultBox->addWidget(traceHeader);

    traceTable_ = new TraceRouteTable(traceResult);
    traceResultBox->addWidget(traceTable_, 1);

    traceMap_ = new TraceMapWidget(traceResult);
    traceMap_->hide();
    traceResultBox->addWidget(traceMap_, 0);
    trl->addWidget(traceResult, 1);

    connect(traceCopy, &QPushButton::clicked, this, [this] {
        QApplication::clipboard()->setText(traceTable_->hopsToText());
    });
    connect(traceClear, &QPushButton::clicked, this, [this] {
        traceTable_->clearHops();
        traceMap_->setHops({});
        traceMap_->hide();
        traceCaption_->setText(tr("Маршрут"));
        traceStatus_->clear();
        traceStatus_->setStyleSheet(QString());
    });
    connect(traceBtn, &QPushButton::clicked, this, &ProtocolTab::onTrace);
    tabs->addTab(tracePage, "Traceroute");
}


void ProtocolTab::onDnsQuery() {
// Запоминаем значение «domain».
    const QString domain = dnsDomain_->text().trimmed();
// Запоминаем значение «type».
    const QString type = dnsType_->currentText();
// Запоминаем значение «server».
    const QString server = dnsServer_->text().trimmed();
// Функция if: выполняет свою часть работы.
    if (domain.isEmpty()) { emit logMessage(3, "Укажите домен"); return; }
// Делаем следующую маленькую часть работы.
    runAsync<pt::dns::DnsResult>(this,
// Делаем следующую маленькую часть работы.
        [domain, type, server] { return pt::dns::query(domain, type, server); },
// Делаем следующую маленькую часть работы.
        [this](const pt::dns::DnsResult& r) {
// Функция if: выполняет свою часть работы.
            if (!r.ok) { dnsOut_->setPlainText("Ошибка: " + r.error); emit logMessage(3, r.error); return; }
// Запоминаем значение «lines».
            QStringList lines;
// Функция for: выполняет свою часть работы.
            for (const auto& rec : r.records)
// Делаем следующую маленькую часть работы.
                lines += QString("%1  %2  TTL=%3  %4").arg(rec.type, rec.name)
// Делаем следующую маленькую часть работы.
                         .arg(rec.ttl).arg(rec.value);
// Делаем следующую маленькую часть работы.
            dnsOut_->setPlainText(lines.join('\n'));
// Сообщаем остальным, что это случилось.
            emit logMessage(1, QString("DNS: записей %1").arg(r.records.size()));
// На этом запись заканчивается.
        });
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void ProtocolTab::onSnmpQuery() {
// Запоминаем значение «host».
    const QString host = snmpHost_->text().trimmed();
// Запоминаем значение «community».
    const QString community = snmpCommunity_->text().trimmed();
// Запоминаем значение «oids».
    const QStringList oids = snmpOids_->text().split(',', Qt::SkipEmptyParts);
// Функция if: выполняет свою часть работы.
    if (host.isEmpty() || oids.isEmpty()) { emit logMessage(3, "Укажите хост и OID"); return; }
// Делаем следующую маленькую часть работы.
    runAsync<pt::snmp::SnmpResult>(this,
// Делаем следующую маленькую часть работы.
        [host, community, oids] { return pt::snmp::get(host, community, oids); },
// Делаем следующую маленькую часть работы.
        [this](const pt::snmp::SnmpResult& r) {
// Функция if: выполняет свою часть работы.
            if (!r.ok) { snmpOut_->setPlainText("Ошибка: " + r.error); emit logMessage(3, r.error); return; }
// Запоминаем значение «lines».
            QStringList lines;
// Функция for: выполняет свою часть работы.
            for (const auto& v : r.values)
// Делаем следующую маленькую часть работы.
                lines += QString("%1 [%2] = %3").arg(v.oid, v.type, v.value);
// Делаем следующую маленькую часть работы.
            snmpOut_->setPlainText(lines.join('\n'));
// Сообщаем остальным, что это случилось.
            emit logMessage(1, QString("SNMP: значений %1").arg(r.values.size()));
// На этом запись заканчивается.
        });
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void ProtocolTab::onSmbNegotiate() {
// Запоминаем значение «host».
    const QString host = smbHost_->text().trimmed();
// Запоминаем значение «port».
    const quint16 port = static_cast<quint16>(smbPort_->text().toUShort());
// Функция if: выполняет свою часть работы.
    if (host.isEmpty() || port == 0) { emit logMessage(3, "Укажите хост и порт"); return; }
// Делаем следующую маленькую часть работы.
    runAsync<pt::smb::SmbInfo>(this,
// Делаем следующую маленькую часть работы.
        [host, port] { return pt::smb::negotiate(host, port); },
// Делаем следующую маленькую часть работы.
        [this](const pt::smb::SmbInfo& info) {
// Функция if: выполняет свою часть работы.
            if (!info.ok) { smbOut_->setPlainText("Ошибка: " + info.error); emit logMessage(3, info.error); return; }
// Запоминаем значение «text».
            QString text = QString("Диалект: %1\nБаннер: %2\n").arg(info.dialect, info.banner);
// Функция if: выполняет свою часть работы.
            if (!info.issues.isEmpty()) text += "\nЗамечания:\n- " + info.issues.join("\n- ");
// Делаем следующую маленькую часть работы.
            smbOut_->setPlainText(text);
// Сообщаем остальным, что это случилось.
            emit logMessage(1, "SMB: диалект " + info.dialect);
// На этом запись заканчивается.
        });
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void ProtocolTab::onTlsInspect() {
// Запоминаем значение «host».
    const QString host = tlsHost_->text().trimmed();
// Запоминаем значение «port».
    const int port = tlsPort_->text().toInt();
// Функция if: выполняет свою часть работы.
    if (host.isEmpty() || port <= 0) { emit logMessage(3, "Укажите хост и порт"); return; }
// Делаем следующую маленькую часть работы.
    runAsync<pt::tls::TlsInfo>(this,
// Делаем следующую маленькую часть работы.
        [host, port] { return pt::tls::inspect(host, port); },
// Делаем следующую маленькую часть работы.
        [this](const pt::tls::TlsInfo& info) {
// Делаем следующую маленькую часть работы.
            tlsOut_->setPlainText(pt::tls::toText(info));
// Сообщаем остальным, что это случилось.
            emit logMessage(info.ok ? 1 : 3, info.ok ? "TLS: сертификат получен" : "TLS: " + info.error);
// На этом запись заканчивается.
        });
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void ProtocolTab::onTrace() {
    // Запоминаем значение «host».
    const QString host = traceHost_->text().trimmed();
    // Функция if: выполняет свою часть работы.
    if (host.isEmpty()) { emit logMessage(3, "Укажите хост"); return; }
    // Запоминаем значение «hops».
    const int hops = traceHops_->value();
    // Не даём запустить две трассировки одновременно.
    auto* button = qobject_cast<QPushButton*>(sender());
    if (button) button->setEnabled(false);

    // Готовим область результата к новому маршруту.
    traceTable_->clearHops();
    traceTable_->showEmptyState(false);
    traceMap_->setHops({});
    traceMap_->hide();
    traceCaption_->setText(tr("Маршрут → %1").arg(host));
    traceStatus_->setText(tr("Трассировка…"));
    traceStatus_->setStyleSheet(QString());

    // Прямой указатель на таблицу и карту живёт в потоке интерфейса.
    auto* table = traceTable_;
    auto* map = traceMap_;
    // Передаём события о хопах через объект в потоке интерфейса.
    auto* relay = new QObject(this);
    // Флаг не даёт задним событиям добавить строки после финальной сборки.
    auto finished = std::make_shared<bool>(false);
    // Вызывается из рабочего потока сразу после каждого хопа.
    auto onHop = [relay, table, map, finished](const pt::trace::Hop& hop) {
        // Перебрасываем хоп в поток интерфейса.
        QMetaObject::invokeMethod(relay, [table, map, hop, finished]() {
            // Проверяем, что результат уже собран целиком.
            if (*finished) return;
            // Добавляем строку с плавным появлением.
            table->appendHop(hop);
            // Обновляем карту маршрута только при наличии хопов.
            map->setHops(table->hops());
            map->show();
        }, Qt::QueuedConnection);
    };

    // Делаем следующую маленькую часть работы.
    runAsync<pt::trace::TraceResult>(this,
    // Делаем следующую маленькую часть работы.
        [host, hops, onHop] { return pt::trace::run(host, hops, 1000, nullptr, onHop); },
    // Делаем следующую маленькую часть работы.
        [this, button, table, map, relay, finished](const pt::trace::TraceResult& r) {
            // Отмечаем, что потоковых обновлений больше не будет.
            *finished = true;
            relay->deleteLater();
            // Кнопка снова доступна.
            if (button) button->setEnabled(true);
            // Функция if: выполняет свою часть работы.
            if (r.hops.isEmpty()) {
                // Сообщаем об ошибке в шапке результата.
                traceStatus_->setText(tr("Ошибка: %1").arg(r.error));
                traceStatus_->setStyleSheet(QStringLiteral("color:#F87171;"));
                table->showEmptyState(true);
                map->hide();
                emit logMessage(3, r.error);
                return;
            }
            // Собираем таблицу из полного результата на случай пропущенных событий.
            table->setHops(r.hops);
            map->setHops(r.hops);
            map->show();
            // Считаем таймауты для краткой сводки.
            int timeouts = 0;
            for (const auto& hop : r.hops)
                if (hop.timedOut) ++timeouts;
            // Показываем сводку в шапке.
            traceStatus_->setText(tr("Хопов: %1 · таймаутов: %2").arg(r.hops.size()).arg(timeouts));
            traceStatus_->setStyleSheet(r.ok ? QString() : QStringLiteral("color:#FBBF24;"));
            if (!r.ok && !r.error.isEmpty()) emit logMessage(3, r.error);
            // Сообщаем остальным, что это случилось.
            emit logMessage(1, QString("Traceroute: хопов %1").arg(r.hops.size()));
        });
// На этом блок заканчивается.
}

// ------------------------------------------------------------------ Лаборатория

// Вызываем LabTab::LabTab — делаем нужное действие.
LabTab::LabTab(QWidget* parent) : QWidget(parent) {
// Запоминаем значение «root».
    auto* root = new QVBoxLayout(this);
// Делаем следующую маленькую часть работы.
    root->setContentsMargins(0, 0, 0, 0);
// Делаем следующую маленькую часть работы.
    root->setSpacing(8);

    // Кнопки остаются в верхней строке; ниже — две колонки.
    auto* buttons = new QHBoxLayout();
// Запоминаем значение «save».
    auto* save = new QPushButton("Сохранить workspace", this);
// Запоминаем значение «load».
    auto* load = new QPushButton("Загрузить workspace", this);
// Запоминаем значение «check».
    auto* check = new QPushButton("Проверить задания", this);
// Запоминаем значение «addEv».
    auto* addEv = new QPushButton("Добавить доказательство", this);
// Делаем следующую маленькую часть работы.
    check->setObjectName("primary");
// Делаем следующую маленькую часть работы.
    buttons->addWidget(save); buttons->addWidget(load); buttons->addWidget(check); buttons->addWidget(addEv);
// Делаем следующую маленькую часть работы.
    buttons->addStretch();
    buttons->addWidget(new BubblesWidget(this));
// Делаем следующую маленькую часть работы.
    root->addLayout(buttons);
// Функция connect: выполняет свою часть работы.
    connect(save, &QPushButton::clicked, this, &LabTab::onSaveWorkspace);
// Функция connect: выполняет свою часть работы.
    connect(load, &QPushButton::clicked, this, &LabTab::onLoadWorkspace);
// Функция connect: выполняет свою часть работы.
    connect(check, &QPushButton::clicked, this, &LabTab::onCheckLabs);
// Функция connect: выполняет свою часть работы.
    connect(addEv, &QPushButton::clicked, this, &LabTab::onAddEvidence);

// Запоминаем значение «split».
    auto* split = new QSplitter(Qt::Horizontal, this);

    // Левая колонка: список заданий, прогресс и детали выбранного задания.
    auto* taskPane = new QWidget(split);
// Запоминаем значение «tp».
    auto* tp = new QVBoxLayout(taskPane);
// Делаем следующую маленькую часть работы.
    tp->setContentsMargins(0, 0, 0, 0);
// Запоминаем значение «taskGroup».
    auto* taskGroup = group("Задания и прогресс", taskPane);
// Запоминаем значение «tg».
    auto* tg = new QVBoxLayout(taskGroup);
// Делаем следующую маленькую часть работы.
    tg->setContentsMargins(0, 0, 0, 0);
// Делаем следующую маленькую часть работы.
    tg->setSpacing(6);
// Делаем следующую маленькую часть работы.
    progressLabel_ = new QLabel(tr("Задания: 0 из 0 выполнено"), taskGroup);
    progressLabel_->setObjectName("labCounter");
    tg->addWidget(progressLabel_);

    progressBar_ = new QProgressBar(taskGroup);
    progressBar_->setObjectName("labProgress");
    progressBar_->setRange(0, 100);
    progressBar_->setValue(0);
    progressBar_->setFixedHeight(10);
    progressBar_->setTextVisible(false);
    tg->addWidget(progressBar_);

    auto* taskSplit = new QSplitter(Qt::Vertical, taskGroup);

    labsList_ = new QListWidget(taskSplit);
    labsList_->setObjectName("labsList");
    labsList_->setSpacing(4);

    // Панель описания: заголовок, текст, подсказка и метаданные.
    labDetail_ = new QWidget(taskSplit);
    labDetail_->setObjectName("labDetail");
    auto* detailBox = new QVBoxLayout(labDetail_);
    detailBox->setContentsMargins(16, 14, 16, 14);
    detailBox->setSpacing(10);

    labTitle_ = new QLabel(labDetail_);
    labTitle_->setObjectName("labTaskTitle");
    labTitle_->setWordWrap(true);

    labDesc_ = new QLabel(labDetail_);
    labDesc_->setObjectName("labTaskDesc");
    labDesc_->setWordWrap(true);

    auto* hintBox = new QFrame(labDetail_);
    hintBox->setObjectName("labHintBox");
    auto* hintRow = new QHBoxLayout(hintBox);
    hintRow->setContentsMargins(12, 10, 12, 10);
    hintRow->setSpacing(10);
    auto* hintBar = new QFrame(hintBox);
    hintBar->setObjectName("labHintBar");
    hintBar->setFixedWidth(3);
    labHint_ = new QLabel(hintBox);
    labHint_->setObjectName("labHintText");
    labHint_->setWordWrap(true);
    hintRow->addWidget(hintBar);
    hintRow->addWidget(labHint_, 1);

    auto* findingRow = new QFrame(labDetail_);
    findingRow->setObjectName("labMetaRow");
    auto* findingBox = new QHBoxLayout(findingRow);
    findingBox->setContentsMargins(10, 8, 10, 8);
    auto* findingLabel = new QLabel(tr("Ожидаемая находка"), findingRow);
    findingLabel->setObjectName("subtitle");
    labFinding_ = new QLabel(findingRow);
    labFinding_->setObjectName("labFindingBadge");
    findingBox->addWidget(findingLabel, 1);
    findingBox->addWidget(labFinding_, 0, Qt::AlignRight);

    auto* statusRow = new QFrame(labDetail_);
    statusRow->setObjectName("labMetaRow");
    auto* statusBox = new QHBoxLayout(statusRow);
    statusBox->setContentsMargins(10, 8, 10, 8);
    auto* statusLabel = new QLabel(tr("Статус"), statusRow);
    statusLabel->setObjectName("subtitle");
    labStatus_ = new QLabel(statusRow);
    labStatus_->setObjectName("labStatusBadge");
    statusBox->addWidget(statusLabel, 1);
    statusBox->addWidget(labStatus_, 0, Qt::AlignRight);

    detailBox->addWidget(labTitle_);
    detailBox->addWidget(labDesc_);
    detailBox->addWidget(hintBox);
    detailBox->addStretch(1);
    detailBox->addWidget(findingRow);
    detailBox->addWidget(statusRow);

    taskSplit->addWidget(labsList_);
    taskSplit->addWidget(labDetail_);
    taskSplit->setSizes({240, 360});
// Делаем следующую маленькую часть работы.
    tg->addWidget(taskSplit, 1);
// Делаем следующую маленькую часть работы.
    tp->addWidget(taskGroup, 1);

    // Правая колонка: разрешение, заметки и доказательства.
    auto* workspacePane = new QWidget(split);
// Запоминаем значение «wp».
    auto* wp = new QVBoxLayout(workspacePane);
// Делаем следующую маленькую часть работы.
    wp->setContentsMargins(0, 0, 0, 0);
// Делаем следующую маленькую часть работы.
    wp->setSpacing(8);
// Запоминаем значение «info».
    auto* info = group("Рабочее пространство и разрешение", workspacePane);
// Запоминаем значение «form».
    auto* form = new QFormLayout(info);
// Делаем следующую маленькую часть работы.
    wsName_ = new QLineEdit(workspace_.name, info);
// Делаем следующую маленькую часть работы.
    wsAuth_ = new QLineEdit(workspace_.authorization, info);
// Делаем следующую маленькую часть работы.
    wsScope_ = new QLineEdit(workspace_.scope, info);
// Делаем следующую маленькую часть работы.
    wsNotes_ = new QPlainTextEdit(info);
// Делаем следующую маленькую часть работы.
    wsNotes_->setMaximumHeight(80);
// Делаем следующую маленькую часть работы.
    form->addRow("Название", wsName_);
// Делаем следующую маленькую часть работы.
    form->addRow("Кто разрешил тест", wsAuth_);
// Делаем следующую маленькую часть работы.
    form->addRow("Разрешённая область", wsScope_);
// Делаем следующую маленькую часть работы.
    form->addRow("Заметки", wsNotes_);
// Делаем следующую маленькую часть работы.
    wp->addWidget(info);

// Запоминаем значение «evidenceGroup».
    auto* evidenceGroup = group("Доказательства", workspacePane);
// Запоминаем значение «evl».
    auto* evl = new QVBoxLayout(evidenceGroup);
// Делаем следующую маленькую часть работы.
    evl->setContentsMargins(0, 0, 0, 0);
// Делаем следующую маленькую часть работы.
    evidence_ = new QTableWidget(0, 4, evidenceGroup);
// Делаем следующую маленькую часть работы.
    evidence_->setHorizontalHeaderLabels({"Finding", "Хост", "Тип", "Данные"});
// Делаем следующую маленькую часть работы.
    evidence_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
// Делаем следующую маленькую часть работы.
    evidence_->setEditTriggers(QAbstractItemView::NoEditTriggers);
// Делаем следующую маленькую часть работы.
    evidence_->setSelectionBehavior(QAbstractItemView::SelectRows);
// Делаем следующую маленькую часть работы.
    evidence_->setMinimumHeight(140);
// Делаем следующую маленькую часть работы.
    evl->addWidget(evidence_);
// Делаем следующую маленькую часть работы.
    wp->addWidget(evidenceGroup, 1);

// Делаем следующую маленькую часть работы.
    split->addWidget(taskPane);
// Делаем следующую маленькую часть работы.
    split->addWidget(workspacePane);
// Делаем следующую маленькую часть работы.
    split->setSizes({380, 620});
// Делаем следующую маленькую часть работы.
    root->addWidget(split, 1);

// Функция connect: выполняет свою часть работы.
    connect(labsList_, &QListWidget::currentRowChanged, this, [this](int row) { onLabSelected(row, 0); });

// Функция for: выполняет свою часть работы.
    for (const auto& lab : pt::labs::all()) {
// Запоминаем значение «item».
        auto* item = new QListWidgetItem(lab.title, labsList_);
// Делаем следующую маленькую часть работы.
        item->setData(Qt::UserRole, lab.id);
// На этом блок заканчивается.
    }
// Функция onCheckLabs: выполняет свою часть работы.
    onCheckLabs();
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void LabTab::setResult(const pt::ScanResult& result) {
// Делаем следующую маленькую часть работы.
    result_ = result;
// Вызываем pt::workspace::syncFromScan — делаем нужное действие.
    pt::workspace::syncFromScan(&workspace_, result_);
// Функция onCheckLabs: выполняет свою часть работы.
    onCheckLabs();
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void LabTab::onCheckLabs() {
// Запоминаем значение «labs».
    const auto labs = pt::labs::all();
// Делаем следующую маленькую часть работы.
    workspace_.name = wsName_->text();
// Делаем следующую маленькую часть работы.
    workspace_.authorization = wsAuth_->text();
// Делаем следующую маленькую часть работы.
    workspace_.scope = wsScope_->text();
// Делаем следующую маленькую часть работы.
    workspace_.notes = wsNotes_->toPlainText();
// Делаем следующую маленькую часть работы.
    workspace_.updatedAt = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
// Вызываем pt::workspace::syncFromScan — делаем нужное действие.
    pt::workspace::syncFromScan(&workspace_, result_);

// Запоминаем значение «done».
    int done = 0;
// Функция for: выполняет свою часть работы.
    for (int i = 0; i < labsList_->count() && i < labs.size(); ++i) {
// Запоминаем значение «res».
        const auto res = pt::labs::evaluate(labs[i], result_);
// Запоминаем значение «item».
        auto* item = labsList_->item(i);
// Делаем следующую маленькую часть работы.
        item->setData(Qt::UserRole, labs[i].id);
// Делаем следующую маленькую часть работы.
        item->setText(QString("%1 %2").arg(res.done ? QStringLiteral("✓") : QStringLiteral("○"), labs[i].title));
// Делаем следующую маленькую часть работы.
        item->setForeground(QColor(res.done ? theme::colorSuccess() : "#7A9AB0"));
// Запоминаем значение «progress».
        pt::workspace::LabProgress progress;
// Делаем следующую маленькую часть работы.
        progress.id = labs[i].id;
// Делаем следующую маленькую часть работы.
        progress.done = res.done;
// Функция for: выполняет свою часть работы.
        for (auto& p : workspace_.labs) {
// Функция if: выполняет свою часть работы.
            if (p.id == progress.id) { progress.note = p.note; break; }
// На этом блок заканчивается.
        }
// Функция for: выполняет свою часть работы.
        for (auto& p : workspace_.labs) {
// Функция if: выполняет свою часть работы.
            if (p.id == progress.id) { p = progress; break; }
// На этом блок заканчивается.
        }
// Функция if: выполняет свою часть работы.
        if (!std::any_of(workspace_.labs.begin(), workspace_.labs.end(),
// Делаем следующую маленькую часть работы.
                         [&](const pt::workspace::LabProgress& p) { return p.id == progress.id; }))
// Делаем следующую маленькую часть работы.
            workspace_.labs.push_back(progress);
// Функция if: выполняет свою часть работы.
        if (res.done) ++done;
// На этом блок заканчивается.
    }

// Делаем следующую маленькую часть работы.
    evidence_->setRowCount(0);
// Функция for: выполняет свою часть работы.
    for (const auto& e : workspace_.evidence) {
// Запоминаем значение «r».
        const int r = evidence_->rowCount();
// Делаем следующую маленькую часть работы.
        evidence_->insertRow(r);
// Делаем следующую маленькую часть работы.
        evidence_->setItem(r, 0, new QTableWidgetItem(e.findingId));
// Делаем следующую маленькую часть работы.
        evidence_->setItem(r, 1, new QTableWidgetItem(e.host));
// Делаем следующую маленькую часть работы.
        evidence_->setItem(r, 2, new QTableWidgetItem(e.kind));
// Делаем следующую маленькую часть работы.
        evidence_->setItem(r, 3, new QTableWidgetItem(e.data.left(240)));
// На этом блок заканчивается.
    }
// Функция if: выполняет свою часть работы.
    if (labsList_->currentRow() < 0) labsList_->setCurrentRow(0);
// Делаем следующую маленькую часть работы.
    progressLabel_->setText(QString("Задания: %1 из %2 выполнено").arg(done).arg(labs.size()));
    progressBar_->setRange(0, static_cast<int>(labs.size()));
    progressBar_->setValue(done);
    // После новой проверки обновляем статус выбранного задания.
    onLabSelected(labsList_->currentRow(), 0);
// Сообщаем остальным, что это случилось.
    emit logMessage(1, QString("Лаборатория: выполнено %1 из %2").arg(done).arg(labs.size()));
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void LabTab::onLabSelected(int row, int) {
// Запоминаем значение «labs».
    const auto labs = pt::labs::all();
// Функция if: выполняет свою часть работы.
    if (row < 0 || row >= labs.size()) return;
// Запоминаем значение «lab».
    const auto& lab = labs[static_cast<size_t>(row)];
// Запоминаем значение «res».
    const auto res = pt::labs::evaluate(lab, result_);
// Делаем следующую маленькую часть работы.
    labTitle_->setText(lab.title);
    labDesc_->setText(lab.description);
    labHint_->setText(tr("Подсказка: %1").arg(lab.hint));
    labFinding_->setText(lab.findingId);
    labStatus_->setText(res.done ? tr("Выполнено") : tr("Пока не найдено"));
    labStatus_->setStyleSheet(res.done
        ? QStringLiteral("background:#134E4A; color:#6EE7B7; border-radius:6px; padding:3px 8px;")
        : QStringLiteral("background:#3B2A18; color:#FCD34D; border-radius:6px; padding:3px 8px;"));
    labStatus_->setToolTip(res.message);
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void LabTab::onSaveWorkspace() {
// Запоминаем значение «path».
    const QString path = QFileDialog::getSaveFileName(this, "Сохранить workspace",
// Вызываем pt::workspace::defaultPath — делаем нужное действие.
        pt::workspace::defaultPath(), "JSON (*.json)");
// Функция if: выполняет свою часть работы.
    if (path.isEmpty()) return;
// Делаем следующую маленькую часть работы.
    workspace_.name = wsName_->text();
// Делаем следующую маленькую часть работы.
    workspace_.authorization = wsAuth_->text();
// Делаем следующую маленькую часть работы.
    workspace_.scope = wsScope_->text();
// Делаем следующую маленькую часть работы.
    workspace_.notes = wsNotes_->toPlainText();
// Делаем следующую маленькую часть работы.
    workspace_.updatedAt = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
// Запоминаем значение «error».
    QString error;
// Функция if: выполняет свою часть работы.
    if (!pt::workspace::save(workspace_, path, &error)) {
// Вызываем QMessageBox::warning — делаем нужное действие.
        QMessageBox::warning(this, "Workspace", error);
// Сообщаем остальным, что это случилось.
        emit logMessage(3, error);
// Возвращаем результат тому, кто вызвал функцию.
        return;
// На этом блок заканчивается.
    }
// Сообщаем остальным, что это случилось.
    emit logMessage(1, "Workspace сохранён: " + path);
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void LabTab::onLoadWorkspace() {
// Запоминаем значение «path».
    const QString path = QFileDialog::getOpenFileName(this, "Загрузить workspace",
// Вызываем pt::workspace::defaultPath — делаем нужное действие.
        pt::workspace::defaultPath(), "JSON (*.json)");
// Функция if: выполняет свою часть работы.
    if (path.isEmpty()) return;
// Запоминаем значение «error».
    QString error;
// Функция if: выполняет свою часть работы.
    if (!pt::workspace::load(path, &workspace_, &error)) {
// Вызываем QMessageBox::warning — делаем нужное действие.
        QMessageBox::warning(this, "Workspace", error);
// Сообщаем остальным, что это случилось.
        emit logMessage(3, error);
// Возвращаем результат тому, кто вызвал функцию.
        return;
// На этом блок заканчивается.
    }
// Делаем следующую маленькую часть работы.
    wsName_->setText(workspace_.name);
// Делаем следующую маленькую часть работы.
    wsAuth_->setText(workspace_.authorization);
// Делаем следующую маленькую часть работы.
    wsScope_->setText(workspace_.scope);
// Делаем следующую маленькую часть работы.
    wsNotes_->setPlainText(workspace_.notes);
// Функция onCheckLabs: выполняет свою часть работы.
    onCheckLabs();
// Сообщаем остальным, что это случилось.
    emit logMessage(1, "Workspace загружен: " + path);
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void LabTab::onAddEvidence() {
// Запоминаем значение «ok».
    bool ok = false;
// Запоминаем значение «id».
    const QString id = QInputDialog::getText(this, "Доказательство", "ID находки:",
// Делаем следующую маленькую часть работы.
                                             QLineEdit::Normal, QString(), &ok);
// Функция if: выполняет свою часть работы.
    if (!ok || id.trimmed().isEmpty()) return;
// Запоминаем значение «data».
    const QString data = QInputDialog::getText(this, "Доказательство", "Текст:",
// Делаем следующую маленькую часть работы.
                                               QLineEdit::Normal, QString(), &ok);
// Функция if: выполняет свою часть работы.
    if (!ok) return;
// Запоминаем значение «e».
    pt::workspace::Evidence e;
// Делаем следующую маленькую часть работы.
    e.findingId = id.trimmed();
// Делаем следующую маленькую часть работы.
    e.host = QString::fromStdString(result_.hosts.empty() ? std::string("") : result_.hosts.front().host);
// Делаем следующую маленькую часть работы.
    e.kind = QStringLiteral("manual");
// Делаем следующую маленькую часть работы.
    e.data = data;
// Делаем следующую маленькую часть работы.
    workspace_.evidence.push_back(e);
// Функция onCheckLabs: выполняет свою часть работы.
    onCheckLabs();
// На этом блок заканчивается.
}

// ------------------------------------------------------------------ Правила

// Вызываем RulesTab::RulesTab — делаем нужное действие.
RulesTab::RulesTab(QWidget* parent) : QWidget(parent) {
// Запоминаем значение «root».
    auto* root = new QVBoxLayout(this);
// Делаем следующую маленькую часть работы.
    root->setContentsMargins(0, 0, 0, 0);
// Делаем следующую маленькую часть работы.
    root->setSpacing(8);

// Запоминаем значение «bar».
    auto* bar = new QHBoxLayout();
// Запоминаем значение «builtin».
    auto* builtin = new QPushButton("Встроенные правила", this);
// Запоминаем значение «load».
    auto* load = new QPushButton("Загрузить JSON", this);
// Запоминаем значение «save».
    auto* save = new QPushButton("Сохранить JSON", this);
// Запоминаем значение «apply».
    auto* apply = new QPushButton("Применить к скану", this);
// Делаем следующую маленькую часть работы.
    apply->setObjectName("primary");
// Делаем следующую маленькую часть работы.
    bar->addWidget(builtin); bar->addWidget(load); bar->addWidget(save); bar->addWidget(apply); bar->addStretch();
    bar->addWidget(new GearWidget(this));
// Делаем следующую маленькую часть работы.
    root->addLayout(bar);
// Функция connect: выполняет свою часть работы.
    connect(builtin, &QPushButton::clicked, this, &RulesTab::onUseBuiltin);
// Функция connect: выполняет свою часть работы.
    connect(load, &QPushButton::clicked, this, &RulesTab::onLoadRules);
// Функция connect: выполняет свою часть работы.
    connect(save, &QPushButton::clicked, this, &RulesTab::onSaveRules);
// Функция connect: выполняет свою часть работы.
    connect(apply, &QPushButton::clicked, this, &RulesTab::onApplyRules);

    // Таблица слева; редактор правила и JSON-предпросмотр справа.
    auto* split = new QSplitter(Qt::Horizontal, this);
// Запоминаем значение «tablePane».
    auto* tablePane = new QWidget(split);
// Запоминаем значение «tp».
    auto* tp = new QVBoxLayout(tablePane);
// Делаем следующую маленькую часть работы.
    tp->setContentsMargins(0, 0, 0, 0);
// Запоминаем значение «tableGroup».
    auto* tableGroup = group("Правила", tablePane);
// Запоминаем значение «tableGroupLayout».
    auto* tableGroupLayout = new QVBoxLayout(tableGroup);
// Делаем следующую маленькую часть работы.
    tableGroupLayout->setContentsMargins(0, 0, 0, 0);
// Делаем следующую маленькую часть работы.
    table_ = new QTableWidget(0, 6, tableGroup);
// Делаем следующую маленькую часть работы.
    table_->setHorizontalHeaderLabels({"ID", "Название", "Уровень", "Порт", "Регекс", "Активно"});
// Делаем следующую маленькую часть работы.
    // Название и регекс делят свободную ширину, остальные — по содержимому.
    table_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    table_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Fixed);
    table_->setColumnWidth(2, 90);
    table_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Stretch);
    table_->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Fixed);
    table_->setColumnWidth(5, 60);
    table_->horizontalHeader()->setMinimumSectionSize(60);
    table_->setWordWrap(false);
// Делаем следующую маленькую часть работы.
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
// Делаем следующую маленькую часть работы.
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
// Делаем следующую маленькую часть работы.
    tableGroupLayout->addWidget(table_);
// Делаем следующую маленькую часть работы.
    tp->addWidget(tableGroup, 1);

// Запоминаем значение «editor».
    auto* editor = new QWidget(split);
// Запоминаем значение «editorPane».
    auto* editorPane = new QVBoxLayout(editor);
// Делаем следующую маленькую часть работы.
    editorPane->setContentsMargins(0, 0, 0, 0);
// Запоминаем значение «editorGroup».
    auto* editorGroup = group("Редактор правила", editor);
    auto* el = new QVBoxLayout(editorGroup);
    el->setContentsMargins(0, 0, 0, 0);
    el->setSpacing(8);

    // Короткие поля — две компактные строки вместо длинной формы.
    auto* shortGrid = new QGridLayout();
    shortGrid->setHorizontalSpacing(12);
    shortGrid->setVerticalSpacing(6);
    id_ = new QLineEdit(editorGroup);
    severity_ = new QComboBox(editorGroup);
    severity_->addItems({"info", "low", "medium", "high", "critical"});
    port_ = new QLineEdit(editorGroup);
    active_ = new QCheckBox("Активно", editorGroup);
    active_->setChecked(true);
    shortGrid->addWidget(new QLabel(tr("ID"), editorGroup), 0, 0);
    shortGrid->addWidget(id_, 0, 1);
    shortGrid->addWidget(new QLabel(tr("Уровень"), editorGroup), 0, 2);
    shortGrid->addWidget(severity_, 0, 3);
    shortGrid->addWidget(new QLabel(tr("Порты"), editorGroup), 1, 0);
    shortGrid->addWidget(port_, 1, 1);
    shortGrid->addWidget(active_, 1, 2, 1, 2);
    el->addLayout(shortGrid);

    auto* longForm = new QFormLayout();
    longForm->setHorizontalSpacing(12);
    longForm->setVerticalSpacing(6);
    title_ = new QLineEdit(editorGroup);
    regex_ = new QLineEdit(editorGroup);
    recommendation_ = new QLineEdit(editorGroup);
    evidence_ = new QLineEdit(editorGroup);
    longForm->addRow(tr("Название"), title_);
    longForm->addRow(tr("Баннер-регекс"), regex_);
    longForm->addRow(tr("Рекомендация"), recommendation_);
    longForm->addRow(tr("Доказательство"), evidence_);
    el->addLayout(longForm);

    auto* editButtons = new QHBoxLayout();
    auto* add = new QPushButton(tr("Добавить / обновить"), editorGroup);
    auto* del = new QPushButton(tr("Удалить"), editorGroup);
    auto* preview = new QPushButton(tr("Обновить JSON"), editorGroup);
    preview->setToolTip(tr("Пересобрать JSON из текущих правил и полей редактора"));
    editButtons->addWidget(add);
    editButtons->addWidget(del);
    editButtons->addWidget(preview);
    editButtons->addStretch();
    el->addLayout(editButtons);

    // JSON редактируется напрямую: правки сразу применяются к правилам.
    preview_ = new QPlainTextEdit(editorGroup);
    preview_->setObjectName("jsonPreview");
    preview_->setMinimumHeight(160);
    preview_->setToolTip(tr("Отредактируйте JSON — таблица и форма обновятся автоматически"));

    // Отложенный разбор: не дёргаем проверку на каждую нажатую клавишу.
    jsonTimer_ = new QTimer(this);
    jsonTimer_->setSingleShot(true);
    jsonTimer_->setInterval(250);
    connect(jsonTimer_, &QTimer::timeout, this, [this] { applyJsonText(); });
    connect(preview_, &QPlainTextEdit::textChanged, this, &RulesTab::onJsonEdited);

    auto* jsonHeader = new QFrame(editorGroup);
    jsonHeader->setObjectName("jsonHeader");
    auto* jsonHeaderBox = new QHBoxLayout(jsonHeader);
    jsonHeaderBox->setContentsMargins(10, 6, 10, 6);
    auto* jsonCaption = new QLabel(tr("Редактор JSON"), jsonHeader);
    jsonCaption->setObjectName("sectionTitle");
    autoSave_ = new QCheckBox(tr("Автосохранение"), jsonHeader);
    autoSave_->setObjectName("jsonAutoSave");
    autoSave_->setToolTip(tr("Записывать корректный JSON в последний выбранный файл"));
    auto* copyJson = new QPushButton(tr("Копировать JSON"), jsonHeader);
    copyJson->setObjectName("ghost");
    connect(copyJson, &QPushButton::clicked, this, [this] {
        QApplication::clipboard()->setText(preview_->toPlainText());
    });
    jsonHeaderBox->addWidget(jsonCaption);
    jsonHeaderBox->addStretch();
    jsonHeaderBox->addWidget(autoSave_);
    jsonHeaderBox->addWidget(copyJson);
    el->addWidget(jsonHeader);

    // Состояние разбора видно сразу: зелёный — правила применены, красный — ошибка.
    jsonStatus_ = new QLabel(editorGroup);
    jsonStatus_->setObjectName("jsonStatus");
    jsonStatus_->setWordWrap(true);
    el->addWidget(jsonStatus_);
    el->addWidget(preview_, 1);
// Делаем следующую маленькую часть работы.
    editorPane->addWidget(editorGroup);
// Делаем следующую маленькую часть работы.
    split->addWidget(tablePane);
// Делаем следующую маленькую часть работы.
    split->addWidget(editor);
// Делаем следующую маленькую часть работы.
    split->setSizes({420, 480});
// Делаем следующую маленькую часть работы.
    root->addWidget(split, 1);
// Функция connect: выполняет свою часть работы.
    connect(table_, &QTableWidget::cellClicked, this, &RulesTab::onRuleSelected);
// Функция connect: выполняет свою часть работы.
    connect(add, &QPushButton::clicked, this, &RulesTab::onAddRule);
// Функция connect: выполняет свою часть работы.
    connect(del, &QPushButton::clicked, this, &RulesTab::onDeleteRule);
// Функция connect: выполняет свою часть работы.
    connect(preview, &QPushButton::clicked, this, &RulesTab::onPreview);
    connect(autoSave_, &QCheckBox::toggled, this, [this](bool enabled) {
        // Включаем запись файла только для корректного JSON с известным путём.
        if (enabled && rulesPath_.isEmpty()) {
            setJsonStatus(tr("Автосохранение: сначала сохраните правила в файл"), false);
        } else if (enabled) {
            applyJsonText();
        } else if (lastJsonError_.isEmpty()) {
            setJsonStatus(tr("JSON корректен · %1 правил").arg(rules_.size()), true);
        } else {
            setJsonStatus(tr("JSON: %1").arg(lastJsonError_), false);
        }
    });

// Делаем следующую маленькую часть работы.
    rules_ = pt::checkrules::builtin();
// Функция onPreview: выполняет свою часть работы.
    onPreview();
    // Таблицу заполняем через onUseBuiltin — один путь для всех источников.
    onUseBuiltin();
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void RulesTab::setResult(const pt::ScanResult& result) { result_ = result; }

// Делаем следующую маленькую часть работы.
void RulesTab::refreshTable() {
// Делаем следующую маленькую часть работы.
    table_->setRowCount(rules_.size());
// Функция for: выполняет свою часть работы.
    for (int i = 0; i < rules_.size(); ++i) {
// Запоминаем значение «r».
        const auto& r = rules_[i];
// Делаем следующую маленькую часть работы.
        const QString cells[] = { r.id, r.title, r.severity, r.port, r.bannerRegex,
// Делаем следующую маленькую часть работы.
                                  r.active ? QStringLiteral("да") : QStringLiteral("нет") };
// Функция for: выполняет свою часть работы.
        for (int c = 0; c < 6; ++c) table_->setItem(i, c, new QTableWidgetItem(cells[c]));
        // Уровень важности выделяем семантическим цветом.
        // Бейдж важности: цветной фон и контрастный текст в ячейке.
        table_->item(i, 2)->setBackground(severityBadgeBackground(r.severity));
        table_->item(i, 2)->setForeground(severityColorByCode(r.severity));
        // Полное название доступно по наведению, даже если колонка узкая.
        table_->item(i, 1)->setToolTip(r.title);
// На этом блок заканчивается.
    }
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void RulesTab::onUseBuiltin() {
// Делаем следующую маленькую часть работы.
    rules_ = pt::checkrules::builtin();
// Встроенные правила не привязаны к файлу: автосохранение пока некуда писать.
    rulesPath_.clear();
// Функция refreshTable: выполняет свою часть работы.
    refreshTable();
// Функция onPreview: выполняет свою часть работы.
    onPreview();
// Сообщаем остальным, что это случилось.
    emit logMessage(1, QString("Загружено встроенных правил: %1").arg(rules_.size()));
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void RulesTab::onLoadRules() {
// Запоминаем значение «path».
    const QString path = QFileDialog::getOpenFileName(this, "Правила проверок", QString(),
// Делаем следующую маленькую часть работы.
                                                      "JSON (*.json)");
// Функция if: выполняет свою часть работы.
    if (path.isEmpty()) return;
// Запоминаем значение «error».
    QString error;
// Запоминаем значение «loaded».
    pt::checkrules::Rules loaded;
// Функция if: выполняет свою часть работы.
    if (!pt::checkrules::load(path, &loaded, &error)) {
// Вызываем QMessageBox::warning — делаем нужное действие.
        QMessageBox::warning(this, "Правила", error);
// Сообщаем остальным, что это случилось.
        emit logMessage(3, error);
// Возвращаем результат тому, кто вызвал функцию.
        return;
// На этом блок заканчивается.
    }
// Делаем следующую маленькую часть работы.
    rules_ = loaded;
// Запоминаем файл: дальше правки JSON могут сохраняться прямо в него.
    rulesPath_ = path;
// Функция refreshTable: выполняет свою часть работы.
    refreshTable();
// Функция onPreview: выполняет свою часть работы.
    onPreview();
// Сообщаем остальным, что это случилось.
    emit logMessage(1, QString("Загружено правил: %1").arg(rules_.size()));
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void RulesTab::onSaveRules() {
// Запоминаем значение «path».
    const QString path = QFileDialog::getSaveFileName(this, "Сохранить правила", "orcaaudit_rules.json",
// Делаем следующую маленькую часть работы.
                                                      "JSON (*.json)");
// Функция if: выполняет свою часть работы.
    if (path.isEmpty()) return;
// Запоминаем значение «error».
    QString error;
// Перед записью берём правила из редактора, а не из устаревшей копии.
    pt::checkrules::Rules parsed;
    if (!pt::checkrules::fromJson(preview_->toPlainText().toUtf8(), &parsed, &error) ||
        !pt::checkrules::validate(parsed, &error)) {
// Вызываем QMessageBox::warning — делаем нужное действие.
        QMessageBox::warning(this, "Правила", error);
// Сообщаем остальным, что это случилось.
        emit logMessage(3, error);
// Возвращаем результат тому, кто вызвал функцию.
        return;
    }
    rules_ = parsed;
// Функция if: выполняет свою часть работы.
    if (!pt::checkrules::save(path, rules_, &error)) {
// Вызываем QMessageBox::warning — делаем нужное действие.
        QMessageBox::warning(this, "Правила", error);
// Сообщаем остальным, что это случилось.
        emit logMessage(3, error);
// Возвращаем результат тому, кто вызвал функцию.
        return;
// На этом блок заканчивается.
    }
// С этого файла правки JSON сохраняются автоматически, если включён флажок.
    rulesPath_ = path;
// Сообщаем остальным, что это случилось.
    emit logMessage(1, "Правила сохранены: " + path);
    setJsonStatus(tr("Сохранено: %1").arg(path), true);
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void RulesTab::onAddRule() {
// Запоминаем значение «r».
    pt::checkrules::Rule r;
// Делаем следующую маленькую часть работы.
    r.id = id_->text().trimmed();
// Делаем следующую маленькую часть работы.
    r.title = title_->text().trimmed();
// Делаем следующую маленькую часть работы.
    r.severity = severityComboName(severity_->currentText());
// Делаем следующую маленькую часть работы.
    r.port = port_->text().trimmed();
// Делаем следующую маленькую часть работы.
    r.bannerRegex = regex_->text().trimmed();
// Делаем следующую маленькую часть работы.
    r.recommendation = recommendation_->text().trimmed();
// Делаем следующую маленькую часть работы.
    r.evidence = evidence_->text().trimmed();
// Делаем следующую маленькую часть работы.
    r.active = active_->isChecked();
// Запоминаем значение «one».
    pt::checkrules::Rules one;
// Делаем следующую маленькую часть работы.
    one.push_back(r);
// Запоминаем значение «error».
    QString error;
// Функция if: выполняет свою часть работы.
    if (!pt::checkrules::validate(one, &error)) {
// Вызываем QMessageBox::warning — делаем нужное действие.
        QMessageBox::warning(this, "Правила", error);
// Сообщаем остальным, что это случилось.
        emit logMessage(3, error);
// Возвращаем результат тому, кто вызвал функцию.
        return;
// На этом блок заканчивается.
    }
// Запоминаем значение «replaced».
    bool replaced = false;
// Функция for: выполняет свою часть работы.
    for (auto& existing : rules_) {
// Функция if: выполняет свою часть работы.
        if (existing.id == r.id) { existing = r; replaced = true; break; }
// На этом блок заканчивается.
    }
// Функция if: выполняет свою часть работы.
    if (!replaced) rules_.push_back(r);
// Функция refreshTable: выполняет свою часть работы.
    refreshTable();
// Функция onPreview: выполняет свою часть работы.
    onPreview();
// Сообщаем остальным, что это случилось.
    emit logMessage(1, replaced ? "Правило обновлено: " + r.id : "Правило добавлено: " + r.id);
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void RulesTab::onDeleteRule() {
// Запоминаем значение «row».
    const int row = table_->currentRow();
// Функция if: выполняет свою часть работы.
    if (row < 0 || row >= rules_.size()) return;
// Запоминаем значение «id».
    const QString id = rules_[row].id;
// Делаем следующую маленькую часть работы.
    rules_.remove(row);
// Функция refreshTable: выполняет свою часть работы.
    refreshTable();
// Функция onPreview: выполняет свою часть работы.
    onPreview();
// Сообщаем остальным, что это случилось.
    emit logMessage(1, "Правило удалено: " + id);
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void RulesTab::onApplyRules() {
// Берём самые свежие правила прямо из редактора JSON.
    if (!applyJsonText()) {
        QMessageBox::warning(this, "Правила", tr("Исправьте ошибку в JSON перед применением"));
        return;
    }
// Приготавливаем «found» для работы ниже.
    auto found = pt::checkrules::evaluate(result_, rules_, false);
// Сообщаем остальным, что это случилось.
    emit findingsReady(found);
// Сообщаем остальным, что это случилось.
    emit logMessage(1, QString("Правила: найдено %1").arg(found.size()));
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void RulesTab::onRuleSelected(int row, int) {
// Функция if: выполняет свою часть работы.
    if (row < 0 || row >= rules_.size()) return;
// Запоминаем значение «r».
    const auto& r = rules_[row];
// Делаем следующую маленькую часть работы.
    id_->setText(r.id);
// Делаем следующую маленькую часть работы.
    title_->setText(r.title);
// Запоминаем значение «sev».
    const int sev = severity_->findText(r.severity);
// Делаем следующую маленькую часть работы.
    severity_->setCurrentIndex(sev < 0 ? 0 : sev);
// Делаем следующую маленькую часть работы.
    port_->setText(r.port);
// Делаем следующую маленькую часть работы.
    regex_->setText(r.bannerRegex);
// Делаем следующую маленькую часть работы.
    recommendation_->setText(r.recommendation);
// Делаем следующую маленькую часть работы.
    evidence_->setText(r.evidence);
// Делаем следующую маленькую часть работы.
    active_->setChecked(r.active);
// На этом блок заканчивается.
}

// Пересобираем JSON из текущих правил без обратной связи в редакторе.
void RulesTab::onPreview() {
    if (syncingJson_) return;
    jsonTimer_->stop();
    syncingJson_ = true;
    preview_->setPlainText(pt::checkrules::toJson(rules_));
    syncingJson_ = false;
    lastJsonError_.clear();
    setJsonStatus(tr("JSON сформирован из правил · %1").arg(rules_.size()), true);
}

// Правка введённого JSON: даём пользователю дописать строку, затем применяем.
void RulesTab::onJsonEdited() {
    if (syncingJson_) return;
    jsonTimer_->start();
}

// Разбираем JSON из редактора и сразу обновляем таблицу и форму.
bool RulesTab::applyJsonText() {
    if (syncingJson_) return true;
    QString error;
    pt::checkrules::Rules parsed;
    const QByteArray data = preview_->toPlainText().toUtf8();
    if (!pt::checkrules::fromJson(data, &parsed, &error) ||
        !pt::checkrules::validate(parsed, &error)) {
        // В журнал пишем только новую ошибку, а не каждое срабатывание таймера.
        const bool firstError = (lastJsonError_ != error);
        lastJsonError_ = error;
        setJsonStatus(tr("JSON: %1").arg(error), false);
        if (firstError) emit logMessage(3, tr("JSON: %1").arg(error));
        return false;
    }
    lastJsonError_.clear();
    rules_ = parsed;
    refreshTable();
    // Если выбранное правило осталось в списке — показываем его свежие поля.
    const int row = table_->currentRow();
    if (row >= 0 && row < rules_.size()) onRuleSelected(row, 0);
    setJsonStatus(tr("JSON корректен · %1 правил").arg(rules_.size()), true);
    if (autoSave_->isChecked()) autoSaveJson();
    return true;
}

// Подпись под редактором: зелёная при успехе, красная при ошибке разбора.
void RulesTab::setJsonStatus(const QString& text, bool ok) {
    if (!jsonStatus_) return;
    jsonStatus_->setText(text);
    jsonStatus_->setToolTip(text);
    jsonStatus_->setStyleSheet(ok ? QStringLiteral("color:#34D399;")
                                  : QStringLiteral("color:#F87171;"));
}

// Пишем корректный JSON в файл, который был загружен или сохранён ранее.
void RulesTab::autoSaveJson() {
    if (!autoSave_ || !autoSave_->isChecked()) return;
    if (rulesPath_.isEmpty()) {
        setJsonStatus(tr("Автосохранение: сначала сохраните правила в файл"), false);
        return;
    }
    QString error;
    if (!pt::checkrules::save(rulesPath_, rules_, &error)) {
        setJsonStatus(tr("Не удалось автосохранить: %1").arg(error), false);
        emit logMessage(3, error);
        return;
    }
    setJsonStatus(tr("JSON корректен · %1 правил · сохранено").arg(rules_.size()), true);
}

// ------------------------------------------------------------------ Плагины

// Вызываем PluginTab::PluginTab — делаем нужное действие.
PluginTab::PluginTab(QWidget* parent) : QWidget(parent) {
// Запоминаем значение «root».
    auto* root = new QVBoxLayout(this);
// Делаем следующую маленькую часть работы.
    root->setContentsMargins(0, 0, 0, 0);
// Делаем следующую маленькую часть работы.
    root->setSpacing(8);
// Запоминаем значение «bar».
    auto* bar = new QHBoxLayout();
// Запоминаем значение «load».
    auto* load = new QPushButton("Загрузить плагины", this);
// Запоминаем значение «run».
    auto* run = new QPushButton("Применить к скану", this);
// Делаем следующую маленькую часть работы.
    run->setObjectName("primary");
// Делаем следующую маленькую часть работы.
    bar->addWidget(load); bar->addWidget(run); bar->addStretch();
    bar->addWidget(new OrbitWidget(this));
// Делаем следующую маленькую часть работы.
    root->addLayout(bar);
// Функция connect: выполняет свою часть работы.
    connect(load, &QPushButton::clicked, this, &PluginTab::onLoadPlugins);
// Функция connect: выполняет свою часть работы.
    connect(run, &QPushButton::clicked, this, &PluginTab::onRunPlugins);

// Запоминаем значение «pluginsDir».
    QString pluginsDir = QDir(QCoreApplication::applicationDirPath()).filePath("plugins");
    // Если рядом с программой писать нельзя (Program Files, /usr/bin), берём папку
    // данных пользователя — туда плагины можно класть без прав администратора.
    if (!QFileInfo(pluginsDir).isWritable()) {
        pluginsDir = QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation))
                         .filePath("plugins");
    }
    QDir().mkpath(pluginsDir);

    // Компактная плашка пути к папке плагинов.
    auto* pathBar = new QFrame(this);
    pathBar->setObjectName("pluginsPathBar");
    auto* pathBox = new QHBoxLayout(pathBar);
    pathBox->setContentsMargins(12, 8, 12, 8);
    pathBox->setSpacing(10);
    auto* folderIcon = new QLabel("▣", pathBar);
    folderIcon->setObjectName("pluginsFolderIcon");
    auto* pathText = new QLabel(QDir::toNativeSeparators(pluginsDir), pathBar);
    pathText->setObjectName("pluginsPathText");
    pathText->setWordWrap(true);
    auto* openFolder = new QPushButton(tr("Открыть папку"), pathBar);
    openFolder->setObjectName("ghost");
    auto* copyPath = new QPushButton(tr("Скопировать путь"), pathBar);
    copyPath->setObjectName("ghost");
    connect(openFolder, &QPushButton::clicked, this, [pluginsDir] {
        QDesktopServices::openUrl(QUrl::fromLocalFile(pluginsDir));
    });
    connect(copyPath, &QPushButton::clicked, this, [pluginsDir] {
        QApplication::clipboard()->setText(pluginsDir);
    });
    pathBox->addWidget(folderIcon);
    pathBox->addWidget(pathText, 1);
    pathBox->addWidget(openFolder);
    pathBox->addWidget(copyPath);
    root->addWidget(pathBar);

    // Таблица проверок слева, лог и подсказка справа.
    auto* split = new QSplitter(Qt::Horizontal, this);
    auto* listGroup = group(tr("Плагины"), split);
    auto* listLayout = new QVBoxLayout(listGroup);
    listLayout->setContentsMargins(0, 0, 0, 0);

    list_ = new QTableWidget(0, 4, listGroup);
    list_->setObjectName("pluginsTable");
    list_->setHorizontalHeaderLabels({tr("Статус"), tr("ID плагина"), tr("Описание"), tr("Тип")});
    list_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    list_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    list_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    list_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    list_->setSelectionBehavior(QAbstractItemView::SelectRows);
    list_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    list_->verticalHeader()->setVisible(false);
    connect(list_, &QTableWidget::currentCellChanged, this,
            [this](int currentRow, int, int, int) { showPluginInfo(currentRow); });

    empty_ = new QLabel(tr("Данных пока нет. Загрузите плагины или проверьте встроенные"), listGroup);
    empty_->setObjectName("subtitle");
    empty_->setAlignment(Qt::AlignCenter);
    listLayout->addWidget(empty_, 1);
    listLayout->addWidget(list_, 1);

    auto* outputGroup = group(tr("Вывод"), split);
    auto* outputLayout = new QVBoxLayout(outputGroup);
    outputLayout->setContentsMargins(0, 0, 0, 0);
    outputLayout->setSpacing(8);

    auto* outputHeader = new QFrame(outputGroup);
    outputHeader->setObjectName("pluginsLogHeader");
    auto* outputHeaderBox = new QHBoxLayout(outputHeader);
    outputHeaderBox->setContentsMargins(12, 8, 12, 8);
    auto* outputTitle = new QLabel(tr("Лог загрузки и информация о плагине"), outputHeader);
    outputTitle->setObjectName("sectionTitle");
    outputHeaderBox->addWidget(outputTitle);

    auto* hintBox = new QFrame(outputGroup);
    hintBox->setObjectName("pluginHintBox");
    auto* hintBoxLayout = new QHBoxLayout(hintBox);
    hintBoxLayout->setContentsMargins(12, 10, 12, 10);
    auto* hintText = new QLabel(
#ifdef Q_OS_WIN
        tr("Плагины расширяют проверки через интерфейс CheckPluginInterface. "
           "Достаточно реализовать id(), title() и check(ScanResult). "
           "Пример: examples/plugin — examplecheck.dll."),
#else
        tr("Плагины расширяют проверки через интерфейс CheckPluginInterface. "
           "Достаточно реализовать id(), title() и check(ScanResult). "
           "Пример: examples/ — libexamplecheck.so."),
#endif
        hintBox);
    hintText->setObjectName("subtitle");
    hintText->setWordWrap(true);
    hintBoxLayout->addWidget(hintText);

    output_ = new QPlainTextEdit(outputGroup);
    output_->setObjectName("pluginsLog");
    output_->setReadOnly(true);
    outputLayout->addWidget(outputHeader);
    outputLayout->addWidget(hintBox);
    outputLayout->addWidget(output_, 1);

    split->addWidget(listGroup);
    split->addWidget(outputGroup);
    split->setSizes({420, 440});
    root->addWidget(split, 1);

    // Встроенные проверки видны сразу после открытия раздела.
    plugins_ = pt::plugins::builtinAll();
    refreshPluginList();
}

// Обновляем таблицу плагинов и встроенных проверок.
void PluginTab::refreshPluginList(const QStringList& errors) {
    list_->setRowCount(0);
    empty_->setVisible(plugins_.isEmpty());
    list_->setVisible(!plugins_.isEmpty());
    for (const auto& p : plugins_) {
        const int row = list_->rowCount();
        list_->insertRow(row);

        // Кликабельный бейдж: состояние хранится прямо в модели плагина.
        auto* badge = new QPushButton(p.enabled ? tr("● Включен") : tr("○ Выключен"), list_);
        badge->setObjectName("pluginBadge");
        badge->setCheckable(true);
        badge->setChecked(p.enabled);
        badge->setEnabled(p.valid());
        connect(badge, &QPushButton::toggled, this, [this, row, badge](bool on) {
            if (row < 0 || row >= plugins_.size()) return;
            plugins_[row].enabled = on;
            badge->setText(on ? tr("● Включен") : tr("○ Выключен"));
            showPluginInfo(row);
        });
        list_->setCellWidget(row, 0, badge);

        const QString id = p.valid() ? p.iface->id() : QFileInfo(p.path).fileName();
        auto* idItem = new QTableWidgetItem(id);
        idItem->setForeground(QColor("#93C5FD"));
        list_->setItem(row, 1, idItem);

        const QString description = p.valid()
            ? p.iface->title()
            : (p.error.isEmpty() ? tr("неизвестная ошибка") : p.error);
        list_->setItem(row, 2, new QTableWidgetItem(description));
        list_->setItem(row, 3, new QTableWidgetItem(
            p.path.startsWith(QStringLiteral("builtin:")) ? tr("Встроенный") : pluginKindLabel()));
        list_->item(row, 1)->setToolTip(QDir::toNativeSeparators(p.path));
    }
    for (const auto& e : errors) emit logMessage(3, e);
    emit logMessage(1, QString("Проверок доступно: %1").arg(plugins_.size()));
}

// Показываем подробности выбранного плагина в правой панели.
void PluginTab::showPluginInfo(int row) {
    if (!output_ || row < 0 || row >= plugins_.size()) return;
    const auto& p = plugins_[row];
    QStringList lines;
    lines << tr("ID: %1").arg(p.valid() ? p.iface->id() : QFileInfo(p.path).fileName());
    lines << tr("Описание: %1").arg(p.valid() ? p.iface->title() : p.error);
    lines << tr("Тип: %1").arg(p.path.startsWith(QStringLiteral("builtin:")) ? tr("Встроенный") : pluginKindLabel());
    lines << tr("Путь: %1").arg(QDir::toNativeSeparators(p.path));
    lines << tr("Статус: %1").arg(p.enabled ? tr("Включен") : tr("Выключен"));
    if (!p.error.isEmpty()) lines << tr("Ошибка: %1").arg(p.error);
    output_->setPlainText(lines.join("\n"));
}


void PluginTab::setResult(const pt::ScanResult& result) { result_ = result; }

// Делаем следующую маленькую часть работы.
void PluginTab::onLoadPlugins() {
// Запоминаем значение «def».
    const QString def = QDir(QCoreApplication::applicationDirPath()).filePath("plugins");
// Запоминаем значение «dir».
    const QString dir = QFileDialog::getExistingDirectory(this, "Папка плагинов", def);
// Функция if: выполняет свою часть работы.
    if (dir.isEmpty()) return;
// Запоминаем значение «errors».
    QStringList errors;
// Делаем следующую маленькую часть работы.
    // Встроенные проверки сохраняем, внешние плагины добавляем к ним.
    QVector<pt::plugins::Loaded> combined;
    for (const auto& p : plugins_) {
        if (p.path.startsWith(QStringLiteral("builtin:"))) combined.push_back(p);
    }
    combined += pt::plugins::loadAll(dir, &errors);
    plugins_ = combined;
    refreshPluginList(errors);
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void PluginTab::onRunPlugins() {
// Приготавливаем «found» для работы ниже.
    auto found = pt::plugins::runAll(plugins_, result_);
// Запоминаем значение «lines».
    QStringList lines;
// Функция for: выполняет свою часть работы.
    for (const auto& f : found)
// Делаем следующую маленькую часть работы.
        lines += QString("[%1] %2 — %3").arg(pt::severityName(f.severity),
// Вызываем QString::fromStdString — делаем нужное действие.
                   QString::fromStdString(f.id), QString::fromStdString(f.title));
// Делаем следующую маленькую часть работы.
    output_->setPlainText(lines.isEmpty() ? "Плагины не создали находок" : lines.join('\n'));
// Сообщаем остальным, что это случилось.
    emit findingsReady(found);
// Сообщаем остальным, что это случилось.
    emit logMessage(1, QString("Плагины: находок %1").arg(found.size()));
// На этом блок заканчивается.
}

// ------------------------------------------------------- Wi-Fi / Bluetooth

namespace {

// Результат одного фонового сканирования: список плюс текст ошибки.
struct WifiScanResult {
    QVector<pt::wireless::WifiNetwork> networks;
    QString error;
};

// То же для Bluetooth-устройств.
struct BluetoothScanResult {
    QVector<pt::wireless::BluetoothDevice> devices;
    QString error;
};

} // namespace

// Вызываем WirelessTab::WirelessTab — делаем нужное действие.
WirelessTab::WirelessTab(QWidget* parent) : QWidget(parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(8);

    // Пояснение и кнопка запуска в одной строке.
    auto* head = new QHBoxLayout();
    auto* note = new QLabel(
        tr("Обзор рядом работающих сетей: Wi-Fi и Bluetooth. Скрытые (приватные) "
           "сети видны по запросу адаптера и сохранённым профилям."), this);
    note->setObjectName("subtitle");
    note->setWordWrap(true);
    head->addWidget(note, 1);
    // Своя анимация: антенна и Bluetooth, а не волна из «Протоколов».
    head->addWidget(new AirWidget(this));
    scanBtn_ = new QPushButton(tr("Сканировать"), this);
    scanBtn_->setObjectName("ghost");
    scanBtn_->setMinimumWidth(150);
    head->addWidget(scanBtn_);
    root->addLayout(head);

    // Управление и итог сканирования.
    auto* controls = new QFrame(this);
    controls->setObjectName("scanCard");
    auto* controlsBox = new QHBoxLayout(controls);
    controlsBox->setContentsMargins(12, 8, 12, 8);
    controlsBox->setSpacing(12);
    hidden_ = new QCheckBox(tr("Показывать приватные (скрытые) сети"), controls);
    hidden_->setChecked(true);
    hidden_->setToolTip(tr("Сети, которые не передают своё имя в эфир"));
    controlsBox->addWidget(hidden_);
    status_ = new QLabel(tr("Нажмите «Сканировать», чтобы увидеть сети рядом"), controls);
    status_->setObjectName("subtitle");
    controlsBox->addWidget(status_, 1);
    root->addWidget(controls);

    // Две таблицы рядом: Wi-Fi слева, Bluetooth справа.
    auto* splitter = new QSplitter(this);
    splitter->setOrientation(Qt::Horizontal);
    root->addWidget(splitter, 1);

    auto addPanel = [this, splitter](const QString& title,
                                     const QStringList& headers,
                                     QTableWidget*& table, QLabel*& hint) {
        auto* panel = new QFrame(splitter);
        panel->setObjectName("protoResult");
        auto* box = new QVBoxLayout(panel);
        box->setContentsMargins(12, 10, 12, 10);
        box->setSpacing(8);
        auto* caption = new QLabel(title, panel);
        caption->setObjectName("sectionTitle");
        box->addWidget(caption);

        table = new QTableWidget(panel);
        table->setObjectName("traceTable");
        table->setColumnCount(headers.size());
        table->setHorizontalHeaderLabels(headers);
        table->verticalHeader()->setVisible(false);
        table->setSelectionBehavior(QAbstractItemView::SelectRows);
        table->setSelectionMode(QAbstractItemView::SingleSelection);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table->setAlternatingRowColors(true);
        table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
        table->horizontalHeader()->setStretchLastSection(true);
        box->addWidget(table, 1);

        hint = new QLabel(panel);
        hint->setObjectName("subtitle");
        hint->setWordWrap(true);
        box->addWidget(hint);
        splitter->addWidget(panel);
    };

    addPanel(tr("Активные Wi-Fi сети"),
             { tr("SSID"), tr("BSSID"), tr("Сигнал"), tr("Канал"),
               tr("Защита"), tr("Режим"), tr("Приватная"), tr("Адаптер") },
             wifiTable_, wifiHint_);
    addPanel(tr("Активные Bluetooth устройства"),
             { tr("Имя"), tr("Адрес"), tr("Класс"), tr("Источник"),
               tr("Связь"), tr("RSSI") },
             bluetoothTable_, bluetoothHint_);
    splitter->setSizes({ 620, 560 });

    connect(scanBtn_, &QPushButton::clicked, this, &WirelessTab::onScan);
    connect(hidden_, &QCheckBox::toggled, this, &WirelessTab::onHiddenToggled);
    fillWifiTable();
    fillBluetoothTable();
}

// Показываем экран в первый раз — сразу собираем список сетей.
void WirelessTab::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    if (scannedOnce_) return;
    scannedOnce_ = true;
    QTimer::singleShot(0, this, &WirelessTab::onScan);
}

// Запускаем Wi-Fi и Bluetooth в независимых фоновых задачах.
void WirelessTab::onScan() {
    // Кнопка остаётся активной: повторное нажатие начинает свежий замер.
    // Устаревшие ответы предыдущих запусков не попадут в таблицы.
    const quint64 generation = ++scanGeneration_;
    wifiRunning_ = true;
    bluetoothRunning_ = true;
    wifiError_.clear();
    bluetoothError_.clear();
    status_->setText(tr("Сканирование..."));
    emit logMessage(0, tr("Поиск Wi-Fi и Bluetooth устройств"));

    // Всегда запрашиваем скрытые сети, а флажок лишь управляет показом.
    runAsync<WifiScanResult>(this, [] {
        WifiScanResult result;
        result.networks = pt::wireless::scanWifi(true, true, &result.error);
        return result;
    }, [this, generation](const WifiScanResult& result) {
        if (generation != scanGeneration_) return; // результат старого запуска
        wifiRunning_ = false;
        wifi_ = result.networks;
        wifiError_ = result.error;
        fillWifiTable();
        updateStatus();
        emit logMessage(result.error.isEmpty() ? 1 : 2,
                        result.error.isEmpty()
                            ? tr("Wi-Fi: найдено сетей %1").arg(wifi_.size())
                            : tr("Wi-Fi: %1").arg(result.error));
    });

    runAsync<BluetoothScanResult>(this, [] {
        BluetoothScanResult result;
        result.devices = pt::wireless::scanBluetooth(&result.error);
        return result;
    }, [this, generation](const BluetoothScanResult& result) {
        if (generation != scanGeneration_) return; // результат старого запуска
        bluetoothRunning_ = false;
        bluetooth_ = result.devices;
        bluetoothError_ = result.error;
        fillBluetoothTable();
        updateStatus();
        emit logMessage(result.error.isEmpty() ? 1 : 2,
                        result.error.isEmpty()
                            ? tr("Bluetooth: найдено устройств %1").arg(bluetooth_.size())
                            : tr("Bluetooth: %1").arg(result.error));
    });
}

// Флажок приватных сетей меняет только отображение, не повторяя запрос.
void WirelessTab::onHiddenToggled() {
    fillWifiTable();
    updateStatus();
}

// Заполняем таблицу найденных точек доступа.
void WirelessTab::fillWifiTable() {
    if (!wifiTable_) return;
    wifiTable_->setRowCount(0);
    int shown = 0;
    for (const auto& net : wifi_) {
        if (net.hidden && !hidden_->isChecked()) continue;
        const int row = wifiTable_->rowCount();
        wifiTable_->insertRow(row);
        auto put = [this, row](int column, const QString& text) {
            auto* item = new QTableWidgetItem(text);
            wifiTable_->setItem(row, column, item);
            return item;
        };

        auto* ssid = put(0, net.ssid.isEmpty() ? tr("Скрытая сеть") : net.ssid);
        ssid->setToolTip(net.hidden ? tr("Имя сети не передаётся в эфир") : net.ssid);
        if (net.hidden) ssid->setForeground(QBrush(QColor(theme::colorWarn())));
        put(1, net.bssid.isEmpty() ? QStringLiteral("—") : net.bssid);
        auto* signal = put(2, net.bssid.isEmpty()
                                   ? QStringLiteral("—")
                                   : tr("%1% (%2 дБм)").arg(net.signal).arg(net.rssi));
        // Зелёный — хороший сигнал, жёлтый — средний, красный — слабый.
        if (!net.bssid.isEmpty()) {
            const QColor strength = net.signal >= 60 ? QColor("#143D2A")
                                    : net.signal >= 30 ? QColor("#3B3518")
                                                       : QColor("#3B1D24");
            signal->setBackground(QBrush(strength));
        }
        put(3, net.channel > 0 ? tr("%1 · %2 ГГц").arg(net.channel).arg(net.band)
                               : QStringLiteral("—"));
        put(4, securityText(net.security));
        put(5, modeText(net.mode));
        if (net.hidden) {
            auto* privateMark = put(6, tr("Да"));
            privateMark->setForeground(QBrush(QColor(theme::colorWarn())));
        } else {
            put(6, QStringLiteral("—"));
        }
        put(7, net.adapter);
        ++shown;
    }
    wifiTable_->resizeRowsToContents();
    wifiHint_->setText(wifiError_.isEmpty()
                           ? tr("Показано сетей: %1").arg(shown)
                           : tr("Ошибка: %1").arg(wifiError_));
}

// Заполняем таблицу найденных Bluetooth-устройств.
void WirelessTab::fillBluetoothTable() {
    if (!bluetoothTable_) return;
    bluetoothTable_->setRowCount(0);
    for (const auto& device : bluetooth_) {
        const int row = bluetoothTable_->rowCount();
        bluetoothTable_->insertRow(row);
        auto put = [this, row](int column, const QString& text) {
            auto* item = new QTableWidgetItem(text);
            bluetoothTable_->setItem(row, column, item);
            return item;
        };
        put(0, device.name.isEmpty() ? tr("Без имени") : device.name);
        put(1, device.address);
        put(2, deviceClassText(device.deviceClass));
        const QString source = device.source == QStringLiteral("paired")
                                   ? tr("Спарённое")
                                   : device.source == QStringLiteral("both")
                                         ? tr("Оба источника") : tr("Запрос");
        put(3, source);
        const QString link = device.connected ? tr("Подключено")
                             : device.paired ? tr("Спарено") : QStringLiteral("—");
        put(4, link);
        put(5, device.rssi > 0 ? tr("%1 дБм").arg(device.rssi) : QStringLiteral("—"));
    }
    bluetoothTable_->resizeRowsToContents();
    bluetoothHint_->setText(bluetoothError_.isEmpty()
                                ? tr("Найдено устройств: %1").arg(bluetooth_.size())
                                : tr("Ошибка: %1").arg(bluetoothError_));
}

// Показываем, идёт ли поиск и что удалось найти.
void WirelessTab::updateStatus() {
    if (!status_) return;
    if (wifiRunning_ || bluetoothRunning_) {
        status_->setText(tr("Сканирование..."));
        return;
    }
    status_->setText(tr("Готово · Wi-Fi: %1 · Bluetooth: %2")
                         .arg(wifi_.size()).arg(bluetooth_.size()));
}

// Человекочитаемое название защиты Wi-Fi.
QString WirelessTab::securityText(const QString& code) const {
    if (code == QStringLiteral("open")) return tr("Открытая");
    if (code == QStringLiteral("wep")) return tr("WEP");
    if (code == QStringLiteral("wpa")) return tr("WPA");
    if (code == QStringLiteral("wpa2")) return tr("WPA2");
    if (code == QStringLiteral("wpa3")) return tr("WPA3");
    if (code == QStringLiteral("enterprise")) return tr("Enterprise");
    return tr("Неизвестно");
}

// Человекочитаемый режим сети.
QString WirelessTab::modeText(const QString& code) const {
    if (code == QStringLiteral("adhoc")) return tr("Ad hoc");
    if (code == QStringLiteral("profile")) return tr("Сохранённый профиль");
    if (code == QStringLiteral("infra")) return tr("Инфраструктура");
    return QStringLiteral("—");
}

// Человекочитаемый класс Bluetooth-устройства.
QString WirelessTab::deviceClassText(const QString& code) const {
    if (code == QStringLiteral("computer")) return tr("Компьютер");
    if (code == QStringLiteral("phone")) return tr("Телефон");
    if (code == QStringLiteral("lan")) return tr("Сеть");
    if (code == QStringLiteral("audio")) return tr("Аудио");
    if (code == QStringLiteral("peripheral")) return tr("Периферия");
    if (code == QStringLiteral("imaging")) return tr("Камера");
    if (code == QStringLiteral("wearable")) return tr("Носимое");
    if (code == QStringLiteral("toy")) return tr("Игрушка");
    if (code == QStringLiteral("health")) return tr("Здоровье");
    return tr("Другое");
}

// На этом группа заканчивается.
} // namespace ui
