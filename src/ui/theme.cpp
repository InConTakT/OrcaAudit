// Подключаем описание оформления.
#include "theme.h"

// Подключаем эффект прозрачности для анимаций.
#include <QGraphicsOpacityEffect>
// Подключаем метку.
#include <QLabel>
// Подключаем точку.
#include <QPoint>
// Подключаем анимацию свойства.
#include <QPropertyAnimation>
// Подключаем анимацию значения.
#include <QVariantAnimation>

namespace ui::theme {

// Основной брендовый синий.
const char* colorAccent() { return "#3B82F6"; }
// Опасные действия и критический уровень.
const char* colorDanger() { return "#EF4444"; }
// Успешные проверки.
const char* colorSuccess() { return "#10B981"; }
// Предупреждения.
const char* colorWarn() { return "#EAB308"; }

QString styleSheet() {
    return QStringLiteral(R"(
        /* Основа: сам виджет прозрачен. Фон задают только окно, карточки, поля и кнопки. */
        QWidget {
            background:transparent;
            color:#E2E8F0;
            font-family:'Segoe UI','Noto Sans','Cantarell','DejaVu Sans','Liberation Sans','Inter',sans-serif;
            font-size:13px;
        }
        QMainWindow, QDialog { background:#0B0F19; }
        /* Разделитель док-панели: заметная полоса захвата мышью. */
        QMainWindow::separator { background:#1E293B; width:6px; height:6px; }
        QMainWindow::separator:hover { background:#3B82F6; }
        /* Текст всегда лежит прямо на фоне родителя — без чёрных подложек. */
        QLabel { background:transparent; border:none; }
        QToolTip { background:#111827; border:1px solid #1E293B; color:#E2E8F0; padding:6px; }

        /* Типографика. */
        QLabel#title { font-size:17px; font-weight:600; color:#F1F5F9; }
        QLabel#pageTitle { font-size:24px; font-weight:600; color:#F1F5F9; }
        QLabel#sectionTitle { font-size:14px; font-weight:600; color:#0EA5E9; }
        QLabel#groupTitle { font-size:13px; font-weight:600; color:#94A3B8; margin-top:14px; }
        QLabel#subtitle { color:#94A3B8; font-size:12px; }
        QFrame#hero QLabel { background:transparent; }

        /* Верхняя навигация: активная вкладка — пилюля с нижним индикатором. */
        QFrame#topBar { background:#111827; border-bottom:1px solid #1E293B; }
        QFrame#brand { background:transparent; border:none; }
        QLabel#brandName { color:#F1F5F9; font-size:13px; font-weight:600; }
        QToolButton#navButton {
            background:transparent; border:1px solid transparent;
            border-bottom:2px solid transparent;
            padding:8px 10px; color:#94A3B8;
        }
        QToolButton#navButton:hover { color:#E2E8F0; }
        QToolButton#navButton:checked {
            background:#1E293B; border:1px solid #334155;
            border-bottom:2px solid #3B82F6;
            border-radius:8px; color:#F1F5F9;
        }
        QToolButton#menuButton, QToolButton#homeButton {
            background:#111827; border:1px solid #1E293B;
            padding:6px 12px; color:#94A3B8; border-radius:8px;
        }
        QToolButton#menuButton:hover, QToolButton#homeButton:hover { border-color:#3B82F6; color:#E2E8F0; }
        /* Текст и стрелка «Меню» по вертикальному центру. */
        QToolButton#menuButton { padding:6px 24px 6px 12px; }
        QToolButton#menuButton::menu-indicator {
            image:none; width:8px; height:8px;
            subcontrol-origin:padding;
            subcontrol-position:right center;
            right:10px;
            border-right:2px solid #94A3B8;
            border-bottom:2px solid #94A3B8;
        }
        QStackedWidget#pages { background:#0B0F19; border:none; }

        /* Выпадающее меню в стиле карточек приложения. */
        QMenu {
            background:#111827;
            border:1px solid #1E293B;
            border-radius:8px;
            padding:6px;
            color:#E2E8F0;
        }
        QMenu::item {
            padding:8px 28px 8px 14px;
            border-radius:6px;
            color:#E2E8F0;
        }
        QMenu::item:selected { background:rgba(59,130,246,0.2); color:#60A5FA; }
        QMenu::item:disabled { color:#64748B; }
        QMenu::separator { height:1px; background:#1E293B; margin:4px 8px; }
        QMenu::right-arrow {
            image:none; width:7px; height:7px;
            right:8px;
            border-right:2px solid #94A3B8;
            border-top:2px solid #94A3B8;
        }
        QMenu::left-arrow { image:none; width:7px; height:7px; }

        /* Hero и KPI. */
        QFrame#hero { background:#111827; border:1px solid #1E293B; border-radius:12px; }
        QFrame#readout { background:#111827; border:1px solid #1E293B; border-radius:12px; }
        QFrame#kpiCard { background:#111827; border:1px solid #1E293B; border-radius:10px; }
        QFrame#scanCard { background:#111827; border:none; border-bottom:1px solid #1E293B; }
        QLabel#metric {
            font-family:'JetBrains Mono','Noto Sans Mono','DejaVu Sans Mono','Liberation Mono','Consolas',monospace;
            font-size:26px; font-weight:600; color:#3B82F6;
        }
        QLabel#metricCaption { color:#94A3B8; font-size:11px; }
        QProgressBar#riskBar {
            background:#1E293B; border:none; border-radius:4px; height:6px; text-align:center; color:transparent;
        }
        QProgressBar#riskBar::chunk { background:#3B82F6; border-radius:4px; }
        QWidget#radar, QWidget#anim, QWidget#brandMark { background:transparent; }
        QFrame#previewPanel { background:#111827; border:1px solid #1E293B; border-radius:10px; }
        QLabel#previewText {
            font-family:'JetBrains Mono','Noto Sans Mono','DejaVu Sans Mono','Liberation Mono','Consolas',monospace;
            font-size:12px; color:#CBD5E1;
        }
        QLabel#readyStatus { font-size:12px; font-weight:600; }
        QPlainTextEdit#previewCommand {
            background:#0B0F19; border:1px solid #1E293B;
            border-radius:8px; padding:10px;
            font-family:'JetBrains Mono','Noto Sans Mono','DejaVu Sans Mono','Liberation Mono','Consolas',monospace; font-size:12px;
        }
        QLabel#previewText { font-size:12px; }

        /* Лаборатория: прогресс, список заданий и структурированное описание. */
        QLabel#labCounter { font-size:15px; font-weight:600; color:#F1F5F9; }
        QProgressBar#labProgress {
            background:#1E293B; border:none; border-radius:5px; height:10px; color:transparent;
        }
        QProgressBar#labProgress::chunk { background:#3B82F6; border-radius:5px; }
        QListWidget#labsList { background:transparent; border:none; }
        QListWidget#labsList::item {
            background:#111827; border:1px solid #1E293B;
            border-radius:6px; padding:10px 12px; color:#CBD5E1;
        }
        QListWidget#labsList::item:hover { background:#16233A; border-color:#3B82F6; }
        QListWidget#labsList::item:selected {
            background:rgba(59,130,246,0.15);
            border:1px solid rgba(59,130,246,0.5);
            border-left:3px solid #3B82F6;
            color:#F1F5F9;
        }
        QFrame#labDetail { background:#111827; border:1px solid #1E293B; border-radius:10px; }
        QLabel#labTaskTitle { font-size:16px; font-weight:600; color:#F8FAFC; }
        QLabel#labTaskDesc { color:#CBD5E1; font-size:13px; line-height:150%; }
        QFrame#labHintBox { background:#13233B; border:1px solid #1E3A8A; border-radius:8px; }
        QFrame#labHintBar { background:#3B82F6; border:none; }
        QLabel#labHintText { color:#DBEAFE; font-size:13px; }
        QFrame#labMetaRow { background:#0F172A; border:1px solid #1E293B; border-radius:8px; }
        QLabel#labFindingBadge {
            font-family:'JetBrains Mono','Noto Sans Mono','DejaVu Sans Mono','Liberation Mono','Consolas',monospace;
            background:#1E293B; color:#93C5FD;
            padding:3px 8px; border-radius:4px;
        }

        /* Протоколы: поисковая панель и область результата. */
        QFrame#protoInfo {
            background:#111827; border:1px solid #1E293B;
            border-left:3px solid #0EA5E9; border-radius:8px;
        }
        QFrame#protoRequestBar { background:#111827; border:1px solid #1E293B; border-radius:10px; }
        QLabel#fieldLabel { color:#94A3B8; font-size:11px; font-weight:600; }
        QFrame#protoResult { background:#111827; border:1px solid #1E293B; border-radius:10px; }
        QFrame#protoResultHeader { background:#0F172A; border-bottom:1px solid #1E293B; }
        QPushButton#ghost { background:transparent; border:1px solid #1E293B; color:#94A3B8; }
        QPushButton#ghost:hover { border-color:#3B82F6; color:#E2E8F0; }
        QPlainTextEdit#protoOutput { background:#0B0F19; border:none; }

        /* Traceroute: таблица хопов и подсказка в пустом состоянии. */
        QLabel#traceStatus { color:#94A3B8; font-size:11px; }
        QTableWidget#traceTable { background:#0B0F19; border:none; }
        QTableWidget#traceTable::item { padding:5px 8px; border-bottom:1px solid #162335; }
        QTableWidget#traceTable::item:selected {
            background:rgba(59,130,246,0.16); color:#E2E8F0;
        }
        QWidget#traceEmptyOverlay { background:transparent; }
        QFrame#traceEmptyCard {
            background:#111827; border:1px solid #1E293B;
            border-radius:12px;
        }
        QWidget#traceEmptyIcon { background:transparent; }
        QLabel#traceEmptyTitle { font-size:15px; font-weight:600; color:#F1F5F9; }
        QLabel#traceEmptySubtitle { font-size:12px; color:#94A3B8; }

        /* Плагины: путь, таблица и лог. */
        QFrame#pluginsPathBar { background:#111827; border:1px solid #1E293B; border-radius:10px; }
        QLabel#pluginsFolderIcon { font-size:20px; color:#0EA5E9; }
        QLabel#pluginsPathText {
            font-family:'JetBrains Mono','Noto Sans Mono','DejaVu Sans Mono','Liberation Mono','Consolas',monospace;
            font-size:11px; color:#94A3B8;
        }
        QTableWidget#pluginsTable { background:#0B0F19; border:none; }
        QFrame#pluginsLogHeader { background:#0F172A; border-bottom:1px solid #1E293B; border-radius:8px; }
        QFrame#pluginHintBox {
            background:#13233B; border:1px solid #1E3A8A;
            border-left:3px solid #3B82F6; border-radius:8px;
        }
        QPlainTextEdit#pluginsLog { background:#0B0F19; border:none; }
        QPushButton#pluginBadge {
            background:rgba(100,116,139,0.2);
            border:1px solid #475569; border-radius:10px;
            padding:3px 10px; color:#94A3B8; font-weight:bold;
        }
        QPushButton#pluginBadge:checked {
            background:rgba(16,185,129,0.2);
            border:1px solid #10B981; color:#34D399;
        }
        QTableWidget#pluginsTable::item:selected {
            background:rgba(59,130,246,0.15); color:#E2E8F0;
        }

        /* Правила: JSON-превью на всю ширину правой колонки. */
        QFrame#jsonHeader { background:#0F172A; border-bottom:1px solid #1E293B; border-radius:8px; }
        QPlainTextEdit#jsonPreview {
            background:#0B0F19; border:1px solid #1E293B;
            margin:0; padding:8px; border-radius:8px;
            font-family:'JetBrains Mono','Noto Sans Mono','DejaVu Sans Mono','Liberation Mono','Consolas',monospace;
            font-size:12px; color:#CBD5E1;
        }
        QPlainTextEdit#jsonPreview:focus { border-color:#3B82F6; }
        QLabel#jsonStatus { font-size:11px; }
        QCheckBox#jsonAutoSave { color:#94A3B8; font-size:11px; }
        QFrame#emptyState { background:#111827; border:1px solid #1E293B; border-radius:12px; }
        QLabel#emptyIcon { font-size:56px; color:#3B82F6; }

        /* Сетка модулей. */
        QFrame#moduleCard { background:#111827; border:1px solid #1E293B; border-radius:10px; min-height:76px; }
        QFrame#moduleCard:hover { border-color:#3B82F6; background:#16233A; }
        QLabel#moduleIcon { font-size:22px; color:#0EA5E9; }
        QLabel#moduleTitle { font-size:14px; font-weight:600; color:#F1F5F9; }
        QPushButton#menuOpen {
            min-width:90px; background:transparent;
            border:1px solid #1E293B; padding:7px 14px; color:#94A3B8; border-radius:8px;
        }
        QPushButton#menuOpen:hover {
            background:rgba(59,130,246,0.15);
            border-color:#3B82F6; color:#E2E8F0;
        }

        /* Контейнеры и таблицы. */
        QGroupBox {
            border:1px solid #1E293B; background:#111827;
            margin-top:20px; padding:14px 12px 12px 12px; color:#94A3B8; border-radius:8px;
        }
        QGroupBox::title {
            subcontrol-origin:margin; subcontrol-position:top left;
            left:12px; top:0; padding:0 6px; background:#111827;
        }
        QTabWidget::pane { border:1px solid #1E293B; background:#111827; border-radius:8px; top:-1px; }
        QTabBar::tab {
            background:#111827; color:#94A3B8;
            padding:8px 14px; border:1px solid #1E293B; border-bottom:none;
            border-top-left-radius:8px; border-top-right-radius:8px;
        }
        QTabBar::tab:selected { color:#3B82F6; background:#1E293B; border-bottom:2px solid #3B82F6; }

        QLineEdit, QPlainTextEdit, QTextEdit, QSpinBox, QDoubleSpinBox,
        QComboBox, QListWidget, QTableWidget, QTreeWidget {
            background:#0F172A; border:1px solid #1E293B;
            padding:6px; border-radius:6px;
            selection-background-color:#1D4ED8; selection-color:#FFFFFF;
        }
        QLineEdit:focus, QPlainTextEdit:focus, QTextEdit:focus,
        QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus { border:1px solid #3B82F6; }
        QPlainTextEdit, QTextEdit {
            font-family:'JetBrains Mono','Noto Sans Mono','DejaVu Sans Mono','Liberation Mono','Consolas',monospace; font-size:12px;
        }
        QComboBox::drop-down { border:none; width:18px; }
        QComboBox::down-arrow {
            image:none; border-left:4px solid transparent;
            border-right:4px solid transparent; border-top:6px solid #3B82F6;
        }

        /* Кнопки. */
        QPushButton {
            background:#111827; border:1px solid #1E293B;
            padding:7px 13px; color:#E2E8F0; border-radius:8px;
        }
        QPushButton:hover { border-color:#3B82F6; color:#F1F5F9; }
        QPushButton:pressed { background:#1E3A8A; }
        QPushButton:checked { background:#1E293B; border-color:#3B82F6; color:#F1F5F9; }
        QPushButton:disabled { color:#52627A; border-color:#162032; }
        QPushButton#primary {
            background:#3B82F6; border:1px solid #3B82F6;
            color:#F8FAFC; font-weight:600;
        }
        QPushButton#primary:hover { background:#0EA5E9; border-color:#0EA5E9; color:#F8FAFC; }
        QPushButton#danger { border-color:#EF4444; color:#FCA5A5; }
        QPushButton#danger:hover { background:#3B1D24; }
        QPushButton#primary:disabled, QPushButton#danger:disabled {
            background:#111827; border-color:#1E293B; color:#52627A;
        }
        QPushButton#wizardBack { border-color:#1E293B; color:#94A3B8; }

        QCheckBox { spacing:8px; }
        QCheckBox::indicator {
            width:15px; height:15px; border:1px solid #1E293B;
            border-radius:4px; background:#0F172A;
        }
        QCheckBox::indicator:checked { background:#3B82F6; border-color:#3B82F6; }
        QCheckBox:disabled { color:#52627A; }

        QTableWidget { gridline-color:#1E293B; }
        QTableWidget::item:selected, QListWidget::item:selected,
        QTreeWidget::item:selected { background:#1D4ED8; color:#FFFFFF; }
        QHeaderView::section {
            background:#111827; color:#94A3B8;
            border:none; border-bottom:1px solid #1E293B;
            padding:6px; font-weight:600;
        }

        QProgressBar {
            background:#0F172A; border:1px solid #1E293B;
            border-radius:6px; text-align:center; color:#E2E8F0;
        }
        QProgressBar::chunk { background:#3B82F6; border-radius:4px; }
        QSplitter::handle { background:#1E293B; }
        QSplitter::handle:horizontal { height:5px; }
        QSplitter::handle:vertical { width:5px; }
        QScrollBar:vertical { background:#0B0F19; width:9px; }
        QScrollBar::handle:vertical { background:#1E293B; border-radius:4px; min-height:22px; }
        QScrollBar::handle:vertical:hover { background:#3B82F6; }
        QScrollBar:add-line:vertical, QScrollBar::sub-line:vertical { height:0; }
        QScrollBar:horizontal { background:#0B0F19; height:9px; }
        QScrollBar::handle:horizontal { background:#1E293B; border-radius:4px; min-width:22px; }
        QScrollBar::handle:horizontal:hover { background:#3B82F6; }
        QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width:0; }

        QStatusBar { color:#94A3B8; background:#111827; border-top:1px solid #1E293B; }
        QDockWidget#logDock { background:#0B0F19; border:none; }
        QDockWidget#logDock::title { color:#E2E8F0; background:#111827; padding:6px 12px; }
        QFrame#logToolbar { background:#111827; border-bottom:1px solid #1E293B; }
        QLabel#logTitle { font-size:14px; font-weight:600; color:#F1F5F9; padding-right:6px; }
        QPushButton#logClose, QPushButton#logFloat {
            background:transparent; border:1px solid #1E293B;
            border-radius:6px; color:#94A3B8; padding:0;
        }
        QPushButton#logClose:hover { border-color:#EF4444; color:#FCA5A5; }
        QPushButton#logFloat:hover { border-color:#3B82F6; color:#93C5FD; }
        QPlainTextEdit#logView { background:#0B0F19; border:none; padding:8px 12px; }
        QDockWidget#logDock QPlainTextEdit {
            font-family:'JetBrains Mono','Noto Sans Mono','DejaVu Sans Mono','Liberation Mono','Consolas',monospace;
            font-size:12px; background:#0B0F19; border:none;
        }
        QDockWidget#logDock QLineEdit {
            font-family:'Segoe UI',sans-serif; background:#0F172A;
        }
    )");
}

} // namespace ui::theme

namespace ui::motion {

namespace {
QGraphicsOpacityEffect* opacityFor(QWidget* widget) {
    auto* effect = qobject_cast<QGraphicsOpacityEffect*>(widget->graphicsEffect());
    if (!effect) {
        effect = new QGraphicsOpacityEffect(widget);
        widget->setGraphicsEffect(effect);
    }
    return effect;
}
} // namespace

void fadeIn(QWidget* widget, int duration, int dx) {
    Q_UNUSED(dx)
    if (!widget) return;
    auto* effect = opacityFor(widget);
    if (auto* old = effect->findChild<QPropertyAnimation*>(QStringLiteral("fadeOpacity"))) {
        old->stop();
        old->deleteLater();
    }
    auto* fade = new QPropertyAnimation(effect, "opacity", effect);
    fade->setObjectName(QStringLiteral("fadeOpacity"));
    fade->setStartValue(0.0);
    fade->setEndValue(1.0);
    fade->setDuration(duration);
    fade->setEasingCurve(QEasingCurve::OutCubic);
    fade->start(QAbstractAnimation::DeleteWhenStopped);
}

void pulse(QWidget* widget, int duration) {
    if (!widget) return;
    auto* effect = opacityFor(widget);
    if (effect->findChild<QPropertyAnimation*>(QStringLiteral("pulseOpacity"))) return;
    auto* anim = new QPropertyAnimation(effect, "opacity", effect);
    anim->setObjectName(QStringLiteral("pulseOpacity"));
    anim->setStartValue(1.0);
    anim->setEndValue(0.45);
    anim->setDuration(duration);
    anim->setEasingCurve(QEasingCurve::InOutSine);
    anim->setLoopCount(-1);
    anim->start();
}

void stopPulse(QWidget* widget) {
    if (!widget) return;
    auto* effect = qobject_cast<QGraphicsOpacityEffect*>(widget->graphicsEffect());
    if (!effect) return;
    if (auto* anim = effect->findChild<QPropertyAnimation*>(QStringLiteral("pulseOpacity"))) {
        anim->stop();
        anim->deleteLater();
    }
    effect->setOpacity(1.0);
}

void moveMarker(QFrame* marker, const QRect& rect, int duration) {
    if (!marker) return;
    if (auto* old = marker->findChild<QVariantAnimation*>(QStringLiteral("markerMove"))) {
        old->stop();
        old->deleteLater();
    }
    auto* anim = new QVariantAnimation(marker);
    anim->setObjectName(QStringLiteral("markerMove"));
    anim->setStartValue(marker->geometry());
    anim->setEndValue(rect);
    anim->setDuration(duration);
    anim->setEasingCurve(QEasingCurve::OutCubic);
    QObject::connect(anim, &QVariantAnimation::valueChanged, marker,
                     [marker](const QVariant& value) { marker->setGeometry(value.toRect()); });
    anim->start(QAbstractAnimation::DeleteWhenStopped);
}

void countTo(QLabel* label, int value, const QString& suffix) {
    if (!label) return;
    if (auto* old = label->findChild<QVariantAnimation*>(QStringLiteral("counter"))) {
        old->stop();
        old->deleteLater();
    }
    int from = label->property("countValue").toInt();
    if (!from && !label->text().isEmpty()) from = label->text().section('/', 0, 0).toInt();
    label->setProperty("countValue", value);
    auto* anim = new QVariantAnimation(label);
    anim->setObjectName(QStringLiteral("counter"));
    anim->setStartValue(from);
    anim->setEndValue(value);
    anim->setDuration(520);
    anim->setEasingCurve(QEasingCurve::OutCubic);
    QObject::connect(anim, &QVariantAnimation::valueChanged, label,
                     [label, suffix](const QVariant& v) {
                         label->setText(QString::number(v.toInt()) + suffix);
                     });
    anim->start(QAbstractAnimation::DeleteWhenStopped);
}

} // namespace ui::motion
