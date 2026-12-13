// Подключаем описание главного окна.
#include "mainwindow.h"
// Подключаем описание панели журнала.
#include "logpanel.h"
// Подключаем описание разделов меню.
#include "navmodel.h"
// Подключаем цвета оформления.
#include "theme.h"

// Подключаем подготовку отчётов.
#include "core/report.h"
// Подключаем разные мелкие функции.
#include "core/utils.h"
// Подключаем рабочее пространство сканирования.
#include "core/workspace.h"

// Берём готовый код из другого файла.
#include <QAction>
// Берём готовый код из другого файла.
#include <QActionGroup>
// Берём готовый код из другого файла.
#include <QCheckBox>
// Берём готовый код из другого файла.
#include <QComboBox>
// Берём готовый код из другого файла.
#include <QDateTime>
// Берём готовый код из другого файла.
#include <QDialog>
// Берём готовый код из другого файла.
#include <QDialogButtonBox>
// Берём готовый код из другого файла.
#include <QDockWidget>
// Берём готовый код из другого файла.
#include <QDir>
// Берём готовый код из другого файла.
#include <QFile>
// Берём готовый код из другого файла.
#include <QFormLayout>
// Берём готовый код из другого файла.
#include <QHeaderView>
// Берём готовый код из другого файла.
#include <QStandardPaths>
// Берём готовый код из другого файла.
#include <QFileDialog>
// Берём готовый код из другого файла.
#include <QFrame>
// Берём готовый код из другого файла.
#include <QHBoxLayout>
// Берём готовый код из другого файла.
#include <QIcon>
// Берём готовый код из другого файла.
#include <QLabel>
// Берём готовый код из другого файла.
#include <QLineEdit>
// Берём готовый код из другого файла.
#include <QListWidget>
// Берём готовый код из другого файла.
#include <QListWidgetItem>
// Берём готовый код из другого файла.
#include <QMenu>
// Берём готовый код из другого файла.
#include <QMenuBar>
// Берём готовый код из другого файла.
#include <QMessageBox>
// Берём готовый код из другого файла.
#include <QPainter>
// Берём готовый код из другого файла.
#include <QPainterPath>
// Берём готовый код из другого файла.
#include <QPixmap>
// Берём готовый код из другого файла.
#include <QPushButton>
// Подключаем политики изменения размера кнопок навигации.
#include <QSizePolicy>
// Подключаем ручки разделителей док-областей.
#include <QSplitterHandle>
// Берём готовый код из другого файла.
#include <QSpinBox>
// Берём готовый код из другого файла.
#include <QStackedWidget>
// Берём готовый код из другого файла.
#include <QStatusBar>
// Берём готовый код из другого файла.
#include <QTimer>
// Берём готовый код из другого файла.
#include <QTableWidget>
// Берём готовый код из другого файла.
#include <QThread>
// Берём готовый код из другого файла.
#include <QToolButton>
// Берём готовый код из другого файла.
#include <QTranslator>
// Берём готовый код из другого файла.
#include <QVBoxLayout>
// Берём готовый код из другого файла.
#include <unordered_set>

// Собираем этот код в одну группу.
namespace ui {
// Собираем этот код в одну группу.
namespace {

// Порядок и иконки приходят из ui::navGroups() — единой модели навигации.
// Здесь только перевод подписей: литералы остаются видимыми для lupdate,
// а модель задаёт порядок, в том числе и для страниц QStackedWidget.
QHash<QString, QString> navLabelTranslations() {
// Возвращаем результат тому, кто вызвал функцию.
    return {
// Делаем следующую маленькую часть работы.
        { QStringLiteral("Главное меню"), MainWindow::tr("Главное меню") },
// Делаем следующую маленькую часть работы.
        { QStringLiteral("Инструменты"), MainWindow::tr("Инструменты") },
// Делаем следующую маленькую часть работы.
        { QStringLiteral("Сканирование"), MainWindow::tr("Сканирование") },
// Делаем следующую маленькую часть работы.
        { QStringLiteral("Протоколы"), MainWindow::tr("Протоколы") },
// Делаем следующую маленькую часть работы.
        { QStringLiteral("Web"), MainWindow::tr("Web") },
// Делаем следующую маленькую часть работы.
        { QStringLiteral("Wi-Fi / BT"), MainWindow::tr("Wi-Fi / BT") },
// Делаем следующую маленькую часть работы.
        { QStringLiteral("Обучение"), MainWindow::tr("Обучение") },
// Делаем следующую маленькую часть работы.
        { QStringLiteral("Лаборатория"), MainWindow::tr("Лаборатория") },
// Делаем следующую маленькую часть работы.
        { QStringLiteral("Правила"), MainWindow::tr("Правила") },
// Делаем следующую маленькую часть работы.
        { QStringLiteral("Плагины"), MainWindow::tr("Плагины") },
// Делаем следующую маленькую часть работы.
        { QStringLiteral("Итог"), MainWindow::tr("Итог") },
// Делаем следующую маленькую часть работы.
        { QStringLiteral("Находки"), MainWindow::tr("Находки") },
// На этом описание заканчивается.
    };
// На этом блок заканчивается.
}

// Запоминаем значение «navIcon».
QIcon navIcon(int kind) {
// Запоминаем значение «pm».
    QPixmap pm(24, 24);
// Делаем следующую маленькую часть работы.
    pm.fill(Qt::transparent);
// Запоминаем значение «p».
    QPainter p(&pm);
// Делаем следующую маленькую часть работы.
    p.setRenderHint(QPainter::Antialiasing);
// Делаем следующую маленькую часть работы.
    p.setPen(QPen(QColor(theme::colorAccent()), 2));
// Делаем следующую маленькую часть работы.
    p.setBrush(Qt::NoBrush);
// Функция switch: выполняет свою часть работы.
    switch (kind) {
// Один из возможных вариантов.
    case 0: // обзор
// Делаем следующую маленькую часть работы.
        p.drawRect(3, 3, 7, 7); p.drawRect(14, 3, 7, 7);
// Делаем следующую маленькую часть работы.
        p.drawRect(3, 14, 7, 7); p.drawRect(14, 14, 7, 7);
// Прекращаем перебор и выходим.
        break;
// Один из возможных вариантов.
    case 1: // чужая система: эта машина и удалённая цель
// Делаем следующую маленькую часть работы.
        p.drawRect(2, 9, 7, 6); p.drawRect(15, 9, 7, 6);
// Делаем следующую маленькую часть работы.
        p.drawLine(9, 12, 15, 12);
// Прекращаем перебор и выходим.
        break;
// Один из возможных вариантов.
    case 2: // web
// Делаем следующую маленькую часть работы.
        p.drawEllipse(3, 3, 18, 18);
// Делаем следующую маленькую часть работы.
        p.drawLine(3, 12, 21, 12);
// Делаем следующую маленькую часть работы.
        p.drawArc(QRect(7, 3, 10, 18), 0, 5760);
// Прекращаем перебор и выходим.
        break;
// Один из возможных вариантов.
    case 3: { // находки
// Делаем следующую маленькую часть работы.
        p.drawLine(6, 22, 6, 2);
// Запоминаем значение «flag».
        QPolygon flag; flag << QPoint(6, 3) << QPoint(19, 7) << QPoint(6, 11);
// Делаем следующую маленькую часть работы.
        p.drawPolygon(flag);
// Прекращаем перебор и выходим.
        break;
// На этом блок заканчивается.
    }
// Один из возможных вариантов.
    case 4: // протоколы
// Делаем следующую маленькую часть работы.
        p.drawEllipse(4, 8, 5, 5); p.drawEllipse(15, 3, 5, 5); p.drawEllipse(15, 16, 5, 5);
// Делаем следующую маленькую часть работы.
        p.drawLine(9, 11, 15, 6); p.drawLine(9, 13, 15, 18);
// Прекращаем перебор и выходим.
        break;
// Один из возможных вариантов.
    case 5: // лаборатория
// Делаем следующую маленькую часть работы.
        p.drawLine(9, 2, 9, 9); p.drawLine(15, 2, 15, 9);
// Делаем следующую маленькую часть работы.
        p.drawLine(7, 2, 17, 2); p.drawLine(7, 9, 17, 9);
// Делаем следующую маленькую часть работы.
        p.drawLine(9, 9, 6, 21); p.drawLine(15, 9, 18, 21); p.drawLine(6, 21, 18, 21);
// Прекращаем перебор и выходим.
        break;
// Один из возможных вариантов.
    case 6: // правила
// Делаем следующую маленькую часть работы.
        p.drawLine(6, 5, 18, 5); p.drawLine(6, 12, 18, 12); p.drawLine(6, 19, 14, 19);
// Прекращаем перебор и выходим.
        break;
// Один из возможных вариантов.
    case 7: // плагины
// Делаем следующую маленькую часть работы.
        p.drawRect(3, 7, 8, 10); p.drawRect(14, 7, 7, 10);
// Делаем следующую маленькую часть работы.
        p.drawLine(11, 9, 14, 9); p.drawLine(11, 15, 14, 15);
// Прекращаем перебор и выходим.
        break;
// Один из возможных вариантов.
    case 9: { // Wi-Fi / Bluetooth: радиоволны
        // Три дуги antennas и точка в центре.
        p.drawArc(QRect(2, 6, 20, 12), 180 * 16, 180 * 16);
        p.drawArc(QRect(6, 10, 12, 8), 180 * 16, 180 * 16);
        p.drawEllipse(QRect(10, 17, 4, 4));
        // Прекращаем перебор и выходим.
        break;
    }
// Если не подошёл ни один вариант.
    default: // своя система (8): монитор
// Делаем следующую маленькую часть работы.
        p.drawRect(3, 4, 18, 12);
// Делаем следующую маленькую часть работы.
        p.drawLine(9, 20, 15, 20); p.drawLine(12, 16, 12, 20);
// Прекращаем перебор и выходим.
        break;
// На этом блок заканчивается.
    }
// Делаем следующую маленькую часть работы.
    p.end();
// Возвращаем результат тому, кто вызвал функцию.
    return QIcon(pm);
// На этом блок заканчивается.
}

// Анимированная касатка в боковой панели: та же, что на иконке программы.
class OrcaMark : public QWidget {
public:
    explicit OrcaMark(QWidget* parent = nullptr) : QWidget(parent) {
        setFixedSize(44, 44);
        setObjectName("brandMark");
        auto* timer = new QTimer(this);
        timer->setInterval(45);
        connect(timer, &QTimer::timeout, this, [this] {
            phase_ = (phase_ + 3) % 360;
            update();
        });
        timer->start();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.scale(width() / 100.0, height() / 100.0);

        // Синий знак с закруглёнными краями — как на иконке в папках и трее.
        QPainterPath bg;
        bg.addRoundedRect(QRectF(0, 0, 100, 100), 20, 20);
        QLinearGradient grad(0, 0, 100, 100);
        grad.setColorAt(0, QColor("#123A5E"));
        grad.setColorAt(1, QColor("#0B0F19"));
        p.fillPath(bg, grad);
        p.setPen(QPen(QColor("#4A9EFF"), 2));
        p.drawPath(bg);

        // Касатка плывет влево-вправо и покачивается.
        p.save();
        p.translate(qSin(qDegreesToRadians(phase_ * 0.5)) * 6.0,
                    qSin(qDegreesToRadians(phase_)) * 4.0);

        const QColor light("#DCEBFF");
        const QColor dark("#061521");

        // Корпус.
        p.save();
        p.translate(45, 53);
        p.rotate(-12);
        p.setPen(Qt::NoPen);
        p.setBrush(light);
        p.drawEllipse(QRectF(-32, -13, 64, 27));
        p.setBrush(dark);
        p.drawEllipse(QRectF(-20, 1, 46, 14));
        p.restore();

        // Спинной плавник.
        p.setBrush(light);
        QPolygon fin;
        fin << QPoint(45, 43) << QPoint(55, 19) << QPoint(65, 42);
        p.drawPolygon(fin);

        // Хвост качается отдельно от корпуса.
        p.save();
        p.translate(70, 52);
        p.rotate(qSin(qDegreesToRadians(phase_)) * 25);
        QPolygon upper;
        upper << QPoint(0, -2) << QPoint(23, -18) << QPoint(17, -1);
        QPolygon lower;
        lower << QPoint(0, 3) << QPoint(23, 20) << QPoint(17, 3);
        p.drawPolygon(upper);
        p.drawPolygon(lower);
        p.restore();

        // Пятно у глаза и сам глаз; изредка касатка мигает.
        p.setBrush(dark);
        p.drawEllipse(QRectF(27, 42, 12, 9));
        const bool blink = phase_ > 168 && phase_ < 192;
        if (blink) {
            p.setPen(QPen(QColor("#4A9EFF"), 2));
            p.drawLine(QLineF(31, 47, 35, 47));
        } else {
            p.setPen(Qt::NoPen);
            p.setBrush(QColor("#4A9EFF"));
            p.drawEllipse(QRectF(31, 45, 4, 4));
        }
        p.restore();

        // Бегущая волна под касаткой.
        p.setPen(QPen(QColor(74, 158, 255, 150), 1.5));
        p.setBrush(Qt::NoBrush);
        const qreal shift = qSin(qDegreesToRadians(phase_)) * 6;
        p.drawArc(QRectF(9 + shift, 72, 82, 20), 195 * 16, 150 * 16);
    }

private:
    int phase_ = 0;
};

// На этом группа заканчивается.
} // namespace

// Вызываем MainWindow::MainWindow — делаем нужное действие.
MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
// Функция setWindowTitle: выполняет свою часть работы.
    setWindowTitle("OrcaAudit");
// Функция setWindowIcon: выполняет свою часть работы.
    setWindowIcon(QIcon(":/icon.png"));
// Функция setMinimumSize: выполняет свою часть работы.
    setMinimumSize(1180, 760);
// Функция resize: выполняет свою часть работы.
    resize(1440, 900);

// Запоминаем значение «central».
    auto* central = new QWidget(this);
    setCentralWidget(central);
    auto* root = new QVBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // --- Верхняя панель: бренд, горизонтальная навигация и действия ---
    auto* topBar = new QFrame(central);
    topBar->setObjectName("topBar");
    auto* topBox = new QHBoxLayout(topBar);
    topBox->setContentsMargins(12, 8, 12, 8);
    topBox->setSpacing(8);

    auto* brand = new QFrame(topBar);
    brand->setObjectName("brand");
    auto* brandBox = new QHBoxLayout(brand);
    brandBox->setContentsMargins(0, 0, 0, 0);
    brandBox->setSpacing(8);
    auto* brandMark = new OrcaMark(brand);
    brandMark->setObjectName("brandMark");
    auto* brandText = new QVBoxLayout();
    auto* brandName = new QLabel("OrcaAudit", brand);
    brandName->setObjectName("brandName");
    brandText->addWidget(brandName);
    brandBox->addWidget(brandMark);
    brandBox->addLayout(brandText);
    topBox->addWidget(brand);

    auto* navRow = new QFrame(topBar);
    navRow->setObjectName("navRow");
    auto* navBox = new QHBoxLayout(navRow);
    navBox->setContentsMargins(0, 0, 0, 0);
    navBox->setSpacing(2);

    const auto labels = navLabelTranslations();
    int pageIndex = 0;
    for (const auto& group : ui::navGroups()) {
        for (const auto& item : group.items) {
            // Настоящая кнопка, а не элемент списка: текст и иконка рисуются целиком.
            auto* button = new QToolButton(navRow);
            button->setObjectName("navButton");
            button->setText(labels.value(item.label, item.label));
            button->setIcon(navIcon(item.iconKind));
            button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
            button->setCheckable(true);
            button->setFixedHeight(44);
            button->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
            button->adjustSize();
            // Минимальная ширина равна ширине текста — названия не обрезаются.
            button->setMinimumWidth(button->sizeHint().width());
            navButtons_.push_back(button);
            pageByLabel_.insert(item.label, pageIndex);
            const QString groupName = labels.value(group.title, group.title);
            const QString pageName = labels.value(item.label, item.label);
            breadcrumbByPage_.insert(pageIndex, group.title == QStringLiteral("Главное меню")
                                                    ? pageName : groupName + QStringLiteral(" / ") + pageName);
            connect(button, &QToolButton::clicked, this, [this, pageIndex] {
                setNavCurrent(pageIndex);
            });
            navBox->addWidget(button);
            pageIndex++;
        }
    }
    navBox->addStretch(1);
    topBox->addWidget(navRow, 1);

    menuBar()->hide();
    auto* menuBtn = new QToolButton(topBar);
    menuBtn->setObjectName("menuButton");
    menuBtn->setText(tr("Меню"));
    menuBtn->setToolTip(tr("Меню"));
    menuBtn->setToolButtonStyle(Qt::ToolButtonTextOnly);
    menuBtn->setPopupMode(QToolButton::InstantPopup);
    menuBtn->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    auto* appMenu = new QMenu(menuBtn);
    appMenu->setAttribute(Qt::WA_TranslucentBackground);
    menuBtn->setMenu(appMenu);
    topBox->addWidget(menuBtn);

    auto* exportBtn = new QPushButton(tr("Экспорт отчёта"), topBar);
    exportBtn->setObjectName("primary");
    exportBtn->setMinimumWidth(160);
    exportBtn->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    connect(exportBtn, &QPushButton::clicked, this, &MainWindow::exportReport);
    topBox->addWidget(exportBtn);
    root->addWidget(topBar);

    // --- Рабочая область: хлебные крошки и страницы ---
    auto* work = new QWidget(central);
    auto* workBox = new QVBoxLayout(work);
    workBox->setContentsMargins(14, 10, 14, 8);
    workBox->setSpacing(8);

    breadcrumb_ = new QLabel("OrcaAudit / Главное меню", work);
    breadcrumb_->setObjectName("title");
    workBox->addWidget(breadcrumb_);

    pages_ = new QStackedWidget(work);
    pages_->setObjectName("pages");
    dashboard_ = new DashboardTab(pages_);
    scanTab_ = new ScanTab(pages_);
    protocolTab_ = new ProtocolTab(pages_);
    webTab_ = new WebTab(pages_);
    // Беспроводные сети: сканеры Wi-Fi и Bluetooth в одной вкладке.
    wirelessTab_ = new WirelessTab(pages_);
    labTab_ = new LabTab(pages_);
    rulesTab_ = new RulesTab(pages_);
    pluginTab_ = new PluginTab(pages_);
    findingsTab_ = new FindingsTab(pages_);
    pages_->addWidget(dashboard_);
    pages_->addWidget(scanTab_);
    pages_->addWidget(protocolTab_);
    pages_->addWidget(webTab_);
    pages_->addWidget(wirelessTab_);
    pages_->addWidget(labTab_);
    pages_->addWidget(rulesTab_);
    pages_->addWidget(pluginTab_);
    pages_->addWidget(findingsTab_);
    Q_ASSERT(pages_->count() == ui::navPageCount());
    workBox->addWidget(pages_, 1);
    root->addWidget(work, 1);

// Функция connect: выполняет свою часть работы.
    // Показываем главный экран и отмечаем его кнопку.
    setNavCurrent(0);

    // --- Журнал: док строго снизу, по умолчанию скрыт ---
    logDock_ = new QDockWidget(tr("Журнал"), this);
    logDock_->setObjectName("logDock");
    logDock_->setAllowedAreas(Qt::BottomDockWidgetArea);
    logDock_->setFeatures(QDockWidget::DockWidgetClosable |
                          QDockWidget::DockWidgetMovable |
                          QDockWidget::DockWidgetFloatable);
    // Только минимальная высота: разделитель можно тянуть мышью вверх и вниз.
    logDock_->setMinimumHeight(120);
    logDock_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    log_ = new LogPanel(logDock_);
    log_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    connect(log_, &LogPanel::closeRequested, this, [this] { logDock_->hide(); });
    connect(log_, &LogPanel::floatRequested, this, [this] {
        // Кнопка ⧉ переключает режим: док ↔ отдельное окно.
        const bool makeFloating = !logDock_->isFloating();
        logDock_->setFloating(makeFloating);
        logDock_->show();
        if (makeFloating) {
            logDock_->raise();
            logDock_->activateWindow();
        }
    });
    connect(logDock_, &QDockWidget::topLevelChanged, this, [this](bool floating) {
        if (floating) {
            // Откреплённый журнал — полноценное окно с системными кнопками.
            logDock_->resize(900, 450);
            logDock_->setWindowFlags(Qt::Window);
            logDock_->show();
        } else {
            logDock_->setWindowFlags(Qt::Widget);
            logDock_->show();
        }
    });
    logDock_->setWidget(log_);
    addDockWidget(Qt::BottomDockWidgetArea, logDock_);
    logDock_->setVisible(false);

    // Курсор изменения размера на ручках разделителей док-областей.
    for (QSplitterHandle* handle : findChildren<QSplitterHandle*>()) {
        handle->setCursor(handle->orientation() == Qt::Horizontal
                              ? Qt::SizeVerCursor : Qt::SizeHorCursor);
    }

// Делаем следующую маленькую часть работы.
    statusLabel_ = new QLabel(this);
// Функция statusBar: выполняет свою часть работы.
    statusBar()->addWidget(statusLabel_, 1);
// Делаем следующую маленькую часть работы.
    statusLogBtn_ = new QPushButton(tr("Журнал"), this);
// Делаем следующую маленькую часть работы.
    statusLogBtn_->setObjectName("statusLog");
// Делаем следующую маленькую часть работы.
    statusLogBtn_->setFlat(true);
// Делаем следующую маленькую часть работы.
    statusLogBtn_->setCheckable(true);
// Функция statusBar: выполняет свою часть работы.
    statusBar()->addPermanentWidget(statusLogBtn_);

// Запоминаем значение «file».
    auto* file = appMenu->addMenu(tr("Файл"));
// Запоминаем значение «exportAct».
    QAction* exportAct = file->addAction(tr("Экспортировать отчёт"));
// Функция connect: выполняет свою часть работы.
    connect(exportAct, &QAction::triggered, this, &MainWindow::exportReport);
// Запоминаем значение «historyAct».
    QAction* historyAct = file->addAction(tr("История сканирований"));
// Функция connect: выполняет свою часть работы.
    connect(historyAct, &QAction::triggered, this, &MainWindow::showHistory);
// Запоминаем значение «saveWsAct».
    QAction* saveWsAct = file->addAction(tr("Сохранить workspace"));
// Функция connect: выполняет свою часть работы.
    connect(saveWsAct, &QAction::triggered, this, [this] {
// Вызываем QMetaObject::invokeMethod — делаем нужное действие.
        QMetaObject::invokeMethod(labTab_, "onSaveWorkspace");
// На этом запись заканчивается.
    });
// Делаем следующую маленькую часть работы.
    file->addSeparator();
// Запоминаем значение «quitAct».
    QAction* quitAct = file->addAction(tr("Выход"));
// Функция connect: выполняет свою часть работы.
    connect(quitAct, &QAction::triggered, this, &QWidget::close);

// Запоминаем значение «view».
    auto* view = appMenu->addMenu(tr("Вид"));
    // Действие дока само хранит состояние видимости: и кнопка в статус-баре,
    // и пункт меню просто синхронизируются с ним в обе стороны.
    QAction* logAct = logDock_->toggleViewAction();
// Делаем следующую маленькую часть работы.
    logAct->setText(tr("Показать журнал"));
// Делаем следующую маленькую часть работы.
    view->addAction(logAct);
    // Док слушает именно triggered(), а не setChecked(), поэтому кнопка
    // вызывает trigger(); состояние кнопки, наоборот, берётся из действия.
    // Кнопка в статус-баре всегда показывает или скрывает журнал.
    connect(statusLogBtn_, &QPushButton::toggled, this, [this](bool on) {
        logDock_->setVisible(on);
        if (on) {
            logDock_->raise();
            if (logDock_->isFloating()) logDock_->activateWindow();
        }
    });
    // Состояние кнопки берётся из реальной видимости дока.
    connect(logDock_, &QDockWidget::visibilityChanged, statusLogBtn_, &QPushButton::setChecked);

// Запоминаем значение «settings».
    auto* settings = appMenu->addMenu(tr("Настройки"));
// Запоминаем значение «paramsAct».
    QAction* paramsAct = settings->addAction(tr("Параметры..."));
// Функция connect: выполняет свою часть работы.
    connect(paramsAct, &QAction::triggered, this, &MainWindow::showSettings);
// Делаем следующую маленькую часть работы.
    settings->addSeparator();
// Запоминаем значение «langGroup».
    auto* langGroup = new QActionGroup(this);
// Запоминаем значение «ruAct».
    QAction* ruAct = settings->addAction("Отчёт: русский");
// Делаем следующую маленькую часть работы.
    ruAct->setCheckable(true);
// Делаем следующую маленькую часть работы.
    ruAct->setChecked(true);
// Запоминаем значение «enAct».
    QAction* enAct = settings->addAction("Report: English");
// Делаем следующую маленькую часть работы.
    enAct->setCheckable(true);
// Делаем следующую маленькую часть работы.
    langGroup->addAction(ruAct);
// Делаем следующую маленькую часть работы.
    langGroup->addAction(enAct);
// Функция connect: выполняет свою часть работы.
    connect(ruAct, &QAction::triggered, this, [this] { switchLanguage(false); });
// Функция connect: выполняет свою часть работы.
    connect(enAct, &QAction::triggered, this, [this] { switchLanguage(true); });

// Запоминаем значение «help».
    auto* help = appMenu->addMenu(tr("Справка"));
// Запоминаем значение «aboutAct».
    QAction* aboutAct = help->addAction(tr("О программе"));
// Функция connect: выполняет свою часть работы.
    connect(aboutAct, &QAction::triggered, this, &MainWindow::about);

    // Переходы дашборда ищут страницу по названию раздела модели, а не по
    // фиксированному индексу: порядок страниц задаёт ui::navGroups().
    auto goTo = [this](const QString& section) {
// Запоминаем значение «page».
        const int page = pageByLabel_.value(section, -1);
// Функция if: выполняет свою часть работы.
        if (page < 0 || page >= pages_->count()) return;
        setNavCurrent(page);
// На этом описание заканчивается.
    };
    // Меню присылает только название раздела — переход делает это окно.
    connect(dashboard_, &DashboardTab::openSection, this,
// Делаем следующую маленькую часть работы.
            [goTo](const QString& section) { goTo(section); });
    connect(findingsTab_, &FindingsTab::openSection, this,
            [goTo](const QString& section) { goTo(section); });

// Функция connect: выполняет свою часть работы.
    connect(scanTab_, &ScanTab::scanRequested, this,
            [this](const pt::ScanOptions& options) { beginScan(options); });
// Функция connect: выполняет свою часть работы.
    connect(scanTab_, &ScanTab::cancelRequested, this, &MainWindow::cancelScan);
// Функция connect: выполняет свою часть работы.
    connect(scanTab_, &ScanTab::logMessage, this, &MainWindow::onLog);
// Функция connect: выполняет свою часть работы.
    connect(webTab_, &WebTab::logMessage, this, &MainWindow::onLog);
// Функция connect: выполняет свою часть работы.
    connect(wirelessTab_, &WirelessTab::logMessage, this, &MainWindow::onLog);
// Функция connect: выполняет свою часть работы.
    connect(protocolTab_, &ProtocolTab::logMessage, this, &MainWindow::onLog);
// Функция connect: выполняет свою часть работы.
    connect(labTab_, &LabTab::logMessage, this, &MainWindow::onLog);
// Функция connect: выполняет свою часть работы.
    connect(rulesTab_, &RulesTab::logMessage, this, &MainWindow::onLog);
// Функция connect: выполняет свою часть работы.
    connect(rulesTab_, &RulesTab::findingsReady, this, &MainWindow::mergeFindings);
// Функция connect: выполняет свою часть работы.
    connect(pluginTab_, &PluginTab::logMessage, this, &MainWindow::onLog);
// Функция connect: выполняет свою часть работы.
    connect(pluginTab_, &PluginTab::findingsReady, this, &MainWindow::mergeFindings);

// Делаем следующую маленькую часть работы.
    workerThread_ = new QThread(this);
// Делаем следующую маленькую часть работы.
    worker_ = new ScanWorker();
// Делаем следующую маленькую часть работы.
    worker_->moveToThread(workerThread_);
// Функция connect: выполняет свою часть работы.
    connect(workerThread_, &QThread::finished, worker_, &QObject::deleteLater);
// Функция connect: выполняет свою часть работы.
    connect(this, &MainWindow::startWorker, worker_, &ScanWorker::start);
// Функция connect: выполняет свою часть работы.
    connect(worker_, &ScanWorker::logMessage, this, &MainWindow::onWorkerLog);
// Функция connect: выполняет свою часть работы.
    connect(worker_, &ScanWorker::progress, this, [this](int value) {
// Функция if: выполняет свою часть работы.
        if (scanTab_) scanTab_->setProgress(value);
// На этом запись заканчивается.
    });
// Функция connect: выполняет свою часть работы.
    connect(worker_, &ScanWorker::finished, this, &MainWindow::onScanFinished);
// Делаем следующую маленькую часть работы.
    workerThread_->start();

// Запоминаем значение «dataDir».
    const QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
// Функция QDir: выполняет свою часть работы.
    QDir().mkpath(dataDir);
// Делаем следующую маленькую часть работы.
    storage_ = new pt::storage::Storage(QDir(dataDir).filePath(QStringLiteral("orcaaudit.db")));
// Запоминаем значение «dbError».
    QString dbError;
// Функция if: выполняет свою часть работы.
    if (!storage_->open(&dbError)) {
// Функция onLog: выполняет свою часть работы.
        onLog(3, "История недоступна: " + dbError);
// На этом блок заканчивается.
    }

// Функция onLog: выполняет свою часть работы.
    onLog(0, "OrcaAudit готов. Выберите раздел и укажите цель.");
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
// Обновляем хлебные крошки в шапке при смене страницы.
void MainWindow::setNavCurrent(int page) {
    if (page < 0 || page >= pages_->count()) return;
    pages_->setCurrentIndex(page);
    updateBreadcrumb(page);
    for (int i = 0; i < navButtons_.size(); i++) {
        navButtons_[i]->setChecked(i == page);
    }
}

void MainWindow::updateBreadcrumb(int page) {
    if (!breadcrumb_) return;
    const QString section = breadcrumbByPage_.value(page);
    breadcrumb_->setText(section.isEmpty() ? QStringLiteral("OrcaAudit")
                                           : QStringLiteral("OrcaAudit / ") + section);
}

MainWindow::~MainWindow() {
// Удаляем ненужное, чтобы не занимать память.
    delete storage_;
// Делаем следующую маленькую часть работы.
    storage_ = nullptr;
// Функция if: выполняет свою часть работы.
    if (worker_) worker_->cancel();
// Функция if: выполняет свою часть работы.
    if (workerThread_) {
// Делаем следующую маленькую часть работы.
        workerThread_->quit();
// Делаем следующую маленькую часть работы.
        workerThread_->wait(3000);
// На этом блок заканчивается.
    }
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void MainWindow::beginScan(const pt::ScanOptions& options) {
// Функция if: выполняет свою часть работы.
    if (scanning_) {
// Функция onLog: выполняет свою часть работы.
        onLog(3, "Дождитесь окончания текущего сканирования или остановите его");
// Возвращаем результат тому, кто вызвал функцию.
        return;
// На этом блок заканчивается.
    }
// Делаем следующую маленькую часть работы.
    scanning_ = true;
    scanTab_->setRunning(true);
// Делаем следующую маленькую часть работы.
    statusLabel_->setText("Сканирование...");
// Делаем следующую маленькую часть работы.
    log_->setContext(QString::fromStdString("pending"));
// Функция onLog: выполняет свою часть работы.
    onLog(0, QString("Запуск сканирования: %1").arg(
        QString::fromStdString(options.targets.empty() ? std::string("?") : options.targets.front())));
// Сообщаем остальным, что это случилось.
    emit startWorker(options);
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void MainWindow::cancelScan() {
// Функция if: выполняет свою часть работы.
    if (worker_) worker_->cancel();
// Делаем следующую маленькую часть работы.
    statusLabel_->setText("Остановка сканирования...");
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void MainWindow::onWorkerLog(int level, const QString& text) {
// Функция onLog: выполняет свою часть работы.
    onLog(level, text);
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void MainWindow::onScanFinished(const pt::ScanResult& result) {
// Делаем следующую маленькую часть работы.
    result_ = result;
// Делаем следующую маленькую часть работы.
    log_->setContext(QString::fromStdString(result.id));
// Функция if: выполняет свою часть работы.
    if (storage_) {
// Запоминаем значение «dbError».
        QString dbError;
// Функция if: выполняет свою часть работы.
        if (!storage_->saveScan(result, &dbError))
// Функция onLog: выполняет свою часть работы.
            onLog(3, "Не удалось сохранить скан в историю: " + dbError);
// На этом блок заканчивается.
    }
// Функция for: выполняет свою часть работы.
    for (const auto& f : result.findings) {
// Запоминаем значение «level».
        const int level = (static_cast<int>(f.severity) >= static_cast<int>(pt::Severity::Medium)) ? 2 : 1;
// Функция onLog: выполняет свою часть работы.
        onLog(level, QString("[%1] %2 — %3 (%4)")
// Делаем следующую маленькую часть работы.
            .arg(pt::severityName(f.severity),
// Вызываем QString::fromStdString — делаем нужное действие.
                 QString::fromStdString(f.title),
// Вызываем QString::fromStdString — делаем нужное действие.
                 QString::fromStdString(f.host),
// Вызываем QString::fromStdString — делаем нужное действие.
                 QString::fromStdString(f.id)));
// На этом блок заканчивается.
    }
// Функция if: выполняет свою часть работы.
    scanTab_->setResult(result);
// Делаем следующую маленькую часть работы.
    dashboard_->setResult(result);
// Делаем следующую маленькую часть работы.
    findingsTab_->setResult(result);
// Делаем следующую маленькую часть работы.
    labTab_->setResult(result);
// Делаем следующую маленькую часть работы.
    rulesTab_->setResult(result);
// Делаем следующую маленькую часть работы.
    pluginTab_->setResult(result);
// Функция if: выполняет свою часть работы.
    scanTab_->setProgress(100);
// Делаем следующую маленькую часть работы.
    scanning_ = false;
    scanTab_->setRunning(false);
// Запоминаем значение «risk».
    const int risk = pt::riskScore(result);
// Делаем следующую маленькую часть работы.
    statusLabel_->setText(QString("Готово. Хостов: %1, портов: %2, находок: %3. Риск %4/100 (%5)")
// Делаем следующую маленькую часть работы.
        .arg(result.hosts.size()).arg(result.ports.size()).arg(result.findings.size())
// Делаем следующую маленькую часть работы.
        .arg(risk).arg(QString::fromUtf8(pt::riskLevel(risk))));
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void MainWindow::onLog(int level, const QString& text) { log_->append(level, text); }

// Делаем следующую маленькую часть работы.
void MainWindow::exportReport() {
// Функция if: выполняет свою часть работы.
    if (result_.hosts.empty() && result_.ports.empty()) {
// Вызываем QMessageBox::information — делаем нужное действие.
        QMessageBox::information(this, "Экспорт", "Сначала выполните сканирование");
// Возвращаем результат тому, кто вызвал функцию.
        return;
// На этом блок заканчивается.
    }
// Запоминаем значение «stamp».
    const QString stamp = QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss");
// Запоминаем значение «path».
    QString path = QFileDialog::getSaveFileName(this, "Сохранить отчёт", "orcaaudit_report_" + stamp + ".html",
// Делаем следующую маленькую часть работы.
        "HTML (*.html);;Текст (*.txt);;JSON (*.json)");
// Функция if: выполняет свою часть работы.
    if (path.isEmpty()) return;
    // Рабочее пространство (разрешение, область, доказательства) уходит в отчёт вместе со сканом.
    const pt::workspace::Workspace* ws = &labTab_->workspace();
// Запоминаем значение «data».
    std::string data;
// Функция if: выполняет свою часть работы.
    if (path.endsWith(".json", Qt::CaseInsensitive)) data = pt::report::makeJson(result_, ws);
// Проверяем условие и решаем, что делать дальше.
    else if (path.endsWith(".txt", Qt::CaseInsensitive)) data = pt::report::makeText(result_, ws);
// Запоминаем значение «data».
    else data = pt::report::makeHtml(result_, ws);
// Запоминаем значение «file».
    QFile file(path);
// Функция if: выполняет свою часть работы.
    if (!file.open(QIODevice::WriteOnly) || file.write(data.data(), static_cast<qint64>(data.size())) < 0)
// Вызываем QMessageBox::warning — делаем нужное действие.
        QMessageBox::warning(this, "Экспорт", "Не удалось записать файл: " + file.errorString());
// Запоминаем значение «onLog».
    else onLog(1, "Отчёт сохранён: " + path);
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void MainWindow::showHistory() {
// Функция if: выполняет свою часть работы.
    if (!storage_) return;
// Запоминаем значение «dialog».
    QDialog dialog(this);
// Делаем следующую маленькую часть работы.
    dialog.setWindowTitle("История сканирований");
// Делаем следующую маленькую часть работы.
    dialog.resize(820, 420);
// Запоминаем значение «layout».
    auto* layout = new QVBoxLayout(&dialog);
// Запоминаем значение «table».
    auto* table = new QTableWidget(0, 6, &dialog);
// Делаем следующую маленькую часть работы.
    table->setHorizontalHeaderLabels({"ID", "Начало", "Конец", "Хосты", "Порты", "Риск"});
// Делаем следующую маленькую часть работы.
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
// Делаем следующую маленькую часть работы.
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
// Делаем следующую маленькую часть работы.
    table->horizontalHeader()->setStretchLastSection(true);
// Делаем следующую маленькую часть работы.
    layout->addWidget(table, 1);

// Приготавливаем «refresh» для работы ниже.
    auto refresh = [&]() {
// Делаем следующую маленькую часть работы.
        table->setRowCount(0);
// Функция for: выполняет свою часть работы.
        for (const auto& row : storage_->listScans(100)) {
// Запоминаем значение «r».
            const int r = table->rowCount();
// Делаем следующую маленькую часть работы.
            table->insertRow(r);
// Делаем следующую маленькую часть работы.
            const QString cells[] = { row.id, row.startedAt, row.finishedAt,
// Вызываем QString::number — делаем нужное действие.
                                      QString::number(row.hosts), QString::number(row.ports),
// Вызываем QString::number — делаем нужное действие.
                                      QString::number(row.risk) };
// Функция for: выполняет свою часть работы.
            for (int c = 0; c < 6; ++c) table->setItem(r, c, new QTableWidgetItem(cells[c]));
// На этом блок заканчивается.
        }
// На этом описание заканчивается.
    };
// Функция refresh: выполняет свою часть работы.
    refresh();

// Запоминаем значение «buttons».
    auto* buttons = new QHBoxLayout();
// Запоминаем значение «loadBtn».
    auto* loadBtn = new QPushButton("Загрузить", &dialog);
// Запоминаем значение «deleteBtn».
    auto* deleteBtn = new QPushButton("Удалить", &dialog);
// Запоминаем значение «closeBtn».
    auto* closeBtn = new QPushButton("Закрыть", &dialog);
// Делаем следующую маленькую часть работы.
    buttons->addWidget(loadBtn); buttons->addWidget(deleteBtn); buttons->addStretch(); buttons->addWidget(closeBtn);
// Делаем следующую маленькую часть работы.
    layout->addLayout(buttons);

// Функция connect: выполняет свою часть работы.
    connect(loadBtn, &QPushButton::clicked, &dialog, [&]() {
// Запоминаем значение «row».
        const int row = table->currentRow();
// Функция if: выполняет свою часть работы.
        if (row < 0) return;
// Запоминаем значение «loaded».
        pt::ScanResult loaded;
// Запоминаем значение «error».
        QString error;
// Функция if: выполняет свою часть работы.
        if (!storage_->loadScan(table->item(row, 0)->text(), &loaded, &error)) {
// Вызываем QMessageBox::warning — делаем нужное действие.
            QMessageBox::warning(&dialog, "История", error);
// Возвращаем результат тому, кто вызвал функцию.
            return;
// На этом блок заканчивается.
        }
// Делаем следующую маленькую часть работы.
        result_ = loaded;
        // История всегда загружается в единый раздел сканирования.
        scanTab_->setResult(result_);
// Делаем следующую маленькую часть работы.
        dashboard_->setResult(result_);
// Делаем следующую маленькую часть работы.
        findingsTab_->setResult(result_);
// Делаем следующую маленькую часть работы.
        labTab_->setResult(result_);
// Делаем следующую маленькую часть работы.
        rulesTab_->setResult(result_);
// Делаем следующую маленькую часть работы.
        pluginTab_->setResult(result_);
// Делаем следующую маленькую часть работы.
        log_->setContext(QString::fromStdString(result_.id));
// Делаем следующую маленькую часть работы.
        dialog.accept();
// На этом запись заканчивается.
    });
// Функция connect: выполняет свою часть работы.
    connect(deleteBtn, &QPushButton::clicked, &dialog, [&]() {
// Запоминаем значение «row».
        const int row = table->currentRow();
// Функция if: выполняет свою часть работы.
        if (row < 0) return;
// Делаем следующую маленькую часть работы.
        storage_->deleteScan(table->item(row, 0)->text());
// Функция refresh: выполняет свою часть работы.
        refresh();
// На этом запись заканчивается.
    });
// Функция connect: выполняет свою часть работы.
    connect(closeBtn, &QPushButton::clicked, &dialog, &QDialog::reject);
// Делаем следующую маленькую часть работы.
    dialog.exec();
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void MainWindow::showSettings() {
// Запоминаем значение «dialog».
    QDialog dialog(this);
// Делаем следующую маленькую часть работы.
    dialog.setWindowTitle(tr("Параметры"));
// Делаем следующую маленькую часть работы.
    dialog.resize(430, 250);
// Запоминаем значение «layout».
    auto* layout = new QVBoxLayout(&dialog);
// Запоминаем значение «form».
    auto* form = new QFormLayout();

// Запоминаем значение «current».
    const ScanDefaults current = scanTab_->defaults();
// Запоминаем значение «ports».
    auto* ports = new QLineEdit(current.ports, &dialog);
// Запоминаем значение «timeout».
    auto* timeout = new QSpinBox(&dialog);
// Делаем следующую маленькую часть работы.
    timeout->setRange(50, 10000);
// Делаем следующую маленькую часть работы.
    timeout->setSuffix(" мс");
// Делаем следующую маленькую часть работы.
    timeout->setValue(current.timeoutMs);
// Запоминаем значение «threads».
    auto* threads = new QSpinBox(&dialog);
// Делаем следующую маленькую часть работы.
    threads->setRange(1, 256);
// Делаем следующую маленькую часть работы.
    threads->setValue(current.threads);
// Запоминаем значение «safe».
    auto* safe = new QCheckBox(tr("Безопасный режим по умолчанию"), &dialog);
// Делаем следующую маленькую часть работы.
    safe->setChecked(current.safeMode);
// Делаем следующую маленькую часть работы.
    safe->setToolTip(tr("Только TCP connect и ICMP: без SYN/UDP, баннеров и активных проверок"));
// Запоминаем значение «language».
    auto* language = new QComboBox(&dialog);
// Делаем следующую маленькую часть работы.
    language->addItems({tr("Русский"), QStringLiteral("English")});
// Делаем следующую маленькую часть работы.
    language->setCurrentIndex(pt::report::language() == QStringLiteral("en") ? 1 : 0);

// Делаем следующую маленькую часть работы.
    form->addRow(tr("Порты по умолчанию"), ports);
// Делаем следующую маленькую часть работы.
    form->addRow(tr("Таймаут"), timeout);
// Делаем следующую маленькую часть работы.
    form->addRow(tr("Потоки"), threads);
// Делаем следующую маленькую часть работы.
    form->addRow(QString(), safe);
// Делаем следующую маленькую часть работы.
    form->addRow(tr("Язык отчёта"), language);
// Делаем следующую маленькую часть работы.
    layout->addLayout(form);

// Запоминаем значение «buttons».
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
// Делаем следующую маленькую часть работы.
    layout->addWidget(buttons);
// Функция connect: выполняет свою часть работы.
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
// Функция connect: выполняет свою часть работы.
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

// Функция if: выполняет свою часть работы.
    if (dialog.exec() != QDialog::Accepted) return;
// Запоминаем значение «next».
    ScanDefaults next;
// Делаем следующую маленькую часть работы.
    next.ports = ports->text().trimmed();
// Функция if: выполняет свою часть работы.
    if (next.ports.isEmpty()) next.ports = QStringLiteral("top100");
// Делаем следующую маленькую часть работы.
    next.timeoutMs = timeout->value();
// Делаем следующую маленькую часть работы.
    next.threads = threads->value();
// Делаем следующую маленькую часть работы.
    next.safeMode = safe->isChecked();
// Делаем следующую маленькую часть работы.
    scanTab_->setDefaults(next);
// Функция switchLanguage: выполняет свою часть работы.
    switchLanguage(language->currentIndex() == 1);
// Функция onLog: выполняет свою часть работы.
    onLog(1, tr("Настройки сохранены"));
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void MainWindow::switchLanguage(bool english) {
// Функция if: выполняет свою часть работы.
    if (translator_) {
// Делаем следующую маленькую часть работы.
        qApp->removeTranslator(translator_);
// Удаляем ненужное, чтобы не занимать память.
        delete translator_;
// Делаем следующую маленькую часть работы.
        translator_ = nullptr;
// На этом блок заканчивается.
    }
// Функция if: выполняет свою часть работы.
    if (english) {
// Делаем следующую маленькую часть работы.
        translator_ = new QTranslator(this);
// Функция if: выполняет свою часть работы.
        if (!translator_->load(QStringLiteral(":/translations/orcaaudit_en.qm")))
// Функция onLog: выполняет свою часть работы.
            onLog(3, "Не найден файл перевода orcaaudit_en.qm");
// Если условие не подошло, делаем другое.
        else
// Делаем следующую маленькую часть работы.
            qApp->installTranslator(translator_);
// На этом блок заканчивается.
    }
// Вызываем pt::report::setLanguage — делаем нужное действие.
    pt::report::setLanguage(english ? "en" : "ru");
// Функция onLog: выполняет свою часть работы.
    onLog(1, english ? "Report language: English. Restart the app for the full UI translation."
// Делаем следующую маленькую часть работы.
                     : "Язык отчёта: русский. Для полного перевода интерфейса перезапустите приложение.");
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void MainWindow::mergeFindings(const std::vector<pt::Finding>& findings) {
// Функция if: выполняет свою часть работы.
    if (findings.empty()) return;
// Запоминаем значение «seen».
    std::unordered_set<std::string> seen;
// Функция for: выполняет свою часть работы.
    for (const auto& f : result_.findings) seen.insert(f.host + "|" + f.id);
// Запоминаем значение «added».
    int added = 0;
// Функция for: выполняет свою часть работы.
    for (const auto& f : findings) {
// Функция if: выполняет свою часть работы.
        if (seen.insert(f.host + "|" + f.id).second) {
// Делаем следующую маленькую часть работы.
            result_.findings.push_back(f);
// Делаем следующую маленькую часть работы.
            ++added;
// На этом блок заканчивается.
        }
// На этом блок заканчивается.
    }
// Функция if: выполняет свою часть работы.
    if (!added) return;
// Делаем следующую маленькую часть работы.
    findingsTab_->setResult(result_);
// Делаем следующую маленькую часть работы.
    dashboard_->setResult(result_);
// Функция onLog: выполняет свою часть работы.
    onLog(1, QString("Добавлено находок из правил/плагинов: %1").arg(added));
// На этом блок заканчивается.
}

// Делаем следующую маленькую часть работы.
void MainWindow::about() {
// Вызываем QMessageBox::about — делаем нужное действие.
    QMessageBox::about(this, "О программе",
// Делаем следующую маленькую часть работы.
        "OrcaAudit\n\n"
// Делаем следующую маленькую часть работы.
        "Сканирование сетей, HTTP-прокси с перехватом, проверки, протоколы и отчёты.\n"
// Делаем следующую маленькую часть работы.
        "Собственное C++-ядро на Qt 6.");
// На этом блок заканчивается.
}

// На этом группа заканчивается.
} // namespace ui