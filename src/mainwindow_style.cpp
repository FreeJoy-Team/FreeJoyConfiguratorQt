#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "version.h"
#include "global.h"
#include "widgets/pins/pincombobox.h"
#include <QActionGroup>
#include <QFile>
#include <QMenu>
#include <QPainter>
#include <QScrollArea>
#include <QSvgRenderer>
#include <QTabBar>


#include <QDebug>
#include <QToolTip>

#include "windowbar.h"
#include "infolabel.h"

namespace {
// The first palette is the default. Keep the existing dark/white INI keys.
struct Theme {
    const char *key;
    const char *name;
    QColor window, surface, field, line, text, secondary, muted;
    QColor accent, danger, hover, tint, inverse, gold, blue, violet, highlight, indicator;
};

const Theme themes[] = {
    {"charcoal", "Charcoal",
     "#202124", "#292a2d", "#333539", "#3e4045", "#f0f1f3", "#ced1d6", "#a3a9b2",
     "#a9c8fb", "#ff9397", "#414348", "#354155", "#182b47", "#f0c384", "#8ed5d1", "#c4b2eb", "#405b81", "#41444a"},
    {"dark", "Midnight",
     "#0d1017", "#151a24", "#202736", "#2b3446", "#edf3fd", "#a8b5ca", "#7988a2",
     "#43efd1", "#ff8398", "#2a3447", "#143737", "#082222", "#ffc278", "#94c3ff", "#c4abff", "#216765", "#2d3a4f"},
    {"white", "Arctic",
     "#eef2f8", "#ffffff", "#f4f7fc", "#d4ddea", "#17253c", "#485b73", "#68788f",
     "#007866", "#b62346", "#e4ecf7", "#d3f6ed", "#ffffff", "#954b04", "#285aa2", "#6e4aa4", "#007866", "#d5e1f0"}
};

QIcon themePreview(const Theme &theme)
{
    QPixmap sample(64, 40);
    sample.setDevicePixelRatio(2);
    sample.fill(Qt::transparent);
    QPainter p(&sample);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(theme.line);
    p.setBrush(theme.window);
    p.drawRoundedRect(QRectF(.5, .5, 31, 19), 3, 3);
    p.fillRect(2, 2, 7, 16, theme.field);
    p.fillRect(12, 4, 17, 3, theme.accent);
    p.fillRect(12, 10, 17, 6, theme.line);
    p.end();
    return QIcon(sample);
}

// The icons share a 24 x 24 grid. Render both states explicitly so that
// Fusion doesn't desaturate the active navigation item or disabled actions.
QPixmap symbol(const QByteArray &path, const QColor &color, int size = 20)
{
    QSvgRenderer svg("<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 24 24'>"
                     "<path fill='none' stroke='" + color.name().toLatin1() +
                     "' stroke-width='1.8' stroke-linejoin='round' stroke-linecap='round' d='"
                     + path + "'/></svg>");
    QPixmap pix(size * 3, size * 3);
    pix.fill(Qt::transparent);
    pix.setDevicePixelRatio(3);
    QPainter painter(&pix);
    svg.render(&painter, QRectF(0, 0, size, size));
    return pix;
}

const char *const sectionIcons[] = {
    "M5 5h14v14H5z M9 9h6v6H9z M9 2v3m6-3v3m-6 14v3m6-3v3M2 9h3m-3 6h3m14-6h3m-3 6h3",
    "M12 2a3 3 0 1 1 0 6a3 3 0 1 1 0-6M12 16a3 3 0 1 1 0 6a3 3 0 1 1 0-6M5 9a3 3 0 1 1 0 6a3 3 0 1 1 0-6M19 9a3 3 0 1 1 0 6a3 3 0 1 1 0-6",
    "M12 2v20M2 12h20M9 5l3-3 3 3M5 9l-3 3 3 3M9 19l3 3 3-3M19 9l3 3-3 3",
    "M3 3v18h18M6 17C15 17 10 5 21 5",
    "M3 5h18v6H3z M3 15h18v4H3z M9 5v6m6-6v6M7 15v4m6-4v4",
    "M12 3a9 9 0 1 1 0 18a9 9 0 1 1 0-18M12 12l4-4M7 12h.2M12 7v.2M12 17v.2M17 12h.2",
    "M9 17h6c0-4 4-4 4-9a7 7 0 1 0-14 0c0 5 4 5 4 9zM10 21h4M10 9l2 2 2-2m-2 2v6",
    "M3 6h4m4 0h10M3 12h10m4 0h4M3 18h4m4 0h10M7 4h4v4H7zM13 10h4v4h-4zM7 16h4v4H7z",
    "M3 5h18v14H3zM7 9l3 3-3 3m6 0h4"
};
}

QIcon InfoProxyStyle::standardIcon(StandardPixmap icon, const QStyleOption *option,
                                    const QWidget *widget) const
{
    const auto palette = qApp->palette();
    const bool dark = palette.window().color().lightness() < 128;
    const auto ink = palette.buttonText().color();
    switch (icon) {
    case SP_MessageBoxQuestion:
        return QIcon(symbol("M12 2a10 10 0 1 1 0 20 10 10 0 1 1 0-20 M9 9a3 3 0 1 1 4.5 2.6Q12 12 12 14M12 17h.1",
                            palette.accent().color(), 36));
    case SP_MessageBoxWarning:
        return QIcon(symbol("M10.4 4a1.8 1.8 0 0 1 3.2 0L22 18a1.8 1.8 0 0 1-1.6 2.7H3.6A1.8 1.8 0 0 1 2 18zM12 9v5m0 3h.1",
                            QColor(dark ? "#ffc278" : "#954b04"), 36));
    case SP_ArrowBack: return QIcon(symbol("M19 12H5m7-7-7 7 7 7", ink));
    case SP_ArrowForward: return QIcon(symbol("M5 12h14m-7-7 7 7-7 7", ink));
    case SP_FileDialogToParent: return QIcon(symbol("M12 20V4m-7 7 7-7 7 7", ink));
    case SP_FileDialogNewFolder: return QIcon(symbol("M3 5h7l2 2h9v12H3z M9 13h6m-3-3v6", ink));
    case SP_FileDialogListView: return QIcon(symbol("M4 6h.2M8 6h12M4 12h.2M8 12h12M4 18h.2M8 18h12", ink));
    case SP_FileDialogDetailedView: return QIcon(symbol("M3 4h18v16H3zM3 9h18M3 14h18M14 4v16", ink));
    default: return QProxyStyle::standardIcon(icon, option, widget);
    }
}

void MainWindow::setupNavigation()
{
    ui->sidebarLayout->setStretchFactor(ui->navigation, 1);
    auto *tabs = ui->tabWidget;
    tabs->setDocumentMode(true);
    tabs->tabBar()->hide();
    ui->version->setText("v" APP_VERSION);
    setDeviceStatus(DeviceState::Offline);
    ui->comboBox_Configs->setMinimumContentsLength(8);
    ui->comboBox_HidDeviceList->setMinimumContentsLength(14);
    for (auto *combo : {ui->comboBox_Configs, ui->comboBox_HidDeviceList}) {
        combo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        combo->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
        connect(combo, &QComboBox::currentTextChanged, combo, &QWidget::setToolTip);
    }
    for (int i = 0; i < tabs->count(); ++i) {
        auto *button = new QPushButton(ui->sidebar);
        button->setProperty("section", true);
        button->setCheckable(true);
        button->setAutoExclusive(true);
        button->setIconSize(QSize(20, 20));
        button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        button->setCursor(Qt::PointingHandCursor);
        ui->navigation->addWidget(button, 1);
        connect(button, &QPushButton::clicked, this, [tabs, i] { tabs->setCurrentIndex(i); });

        auto *layout = tabs->widget(i)->layout();
        if (!layout)
            continue;
        layout->setContentsMargins(18, 0, 18, 16);
        // The plot and its presets scale together to fit the available space.
        if (tabs->widget(i) == ui->tab_AxesCurves)
            continue;
        auto *area = new QScrollArea(tabs->widget(i));
        area->setFrameShape(QFrame::NoFrame);
        area->setWidgetResizable(true);
        auto *content = layout->itemAt(0)->widget();
        layout->removeWidget(content);
        area->setWidget(content);
        area->viewport()->setAutoFillBackground(false);
        content->setAutoFillBackground(false);
        layout->addWidget(area);
    }
    connect(tabs, &QTabWidget::currentChanged, this, &MainWindow::updateNavigation);
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    updateActions();
}

void MainWindow::updateSectionTitles()
{
    const int size = qMax(11, QApplication::font().pointSize() + 1);
    m_encoderConfig->setStyleSheet(QStringLiteral("QGroupBox { font-size: %1pt; }").arg(size));
    m_buttonConfig->setStyleSheet(QStringLiteral("#groupBox_PhysicalButtons, #logicalTitle { font-size: %1pt; }").arg(size));
}

void MainWindow::updateActions()
{
    const auto read = tr("Read from device");
    const auto write = tr("Write to device");
    const int labels = ui->pushButton_ReadConfig->fontMetrics().horizontalAdvance(read + write);
    // Keep the device buttons in the same position when switching sections.
    int titleWidth = 0;
    const auto metrics = ui->pageTitle->fontMetrics();
    for (int i = 0; i < ui->tabWidget->count(); ++i)
        titleWidth = qMax(titleWidth, metrics.horizontalAdvance(ui->tabWidget->tabText(i).trimmed()));
    const int required = ui->sidebar->sizeHint().width() + titleWidth
                         + ui->label_DeviceStatus->sizeHint().width() + labels + 330
                         + (ui->cloneBadge->isHidden() ? 0 : ui->cloneBadge->sizeHint().width() + 8);
    const bool compact = width() < required;
    auto updateAction = [compact](QPushButton *button, const QString &label, const QString &shortLabel) {
        button->setToolTip(label);
        button->setAccessibleName(label);
        if (button->styleSheet().isEmpty())
            button->setText(compact ? shortLabel : label);
    };
    updateAction(ui->pushButton_ReadConfig, read, tr("Read"));
    updateAction(ui->pushButton_WriteConfig, write, tr("Write"));
    for (auto *button : {ui->pushButton_ShowDebug, ui->pushButton_Wiki})
        button->setAccessibleName(button->toolTip());
    ui->toolButton_ConfigsDir->setAccessibleName(ui->toolButton_ConfigsDir->toolTip());
    ui->pushButton_LoadFromFile->setShortcut(QKeySequence::Open);
    ui->pushButton_SaveToFile->setShortcut(QKeySequence::Save);
}

void MainWindow::updateNavigation()
{
    const auto themeTitle = QCoreApplication::translate("AdvancedSettings", "Theme")
            + QStringLiteral(" · ") + m_advSettings->themeSelector()->currentText();
    ui->pushButton_Theme->setToolTip(themeTitle);
    ui->pushButton_Theme->setAccessibleName(themeTitle);
    for (int i = 0; i < ui->navigation->count(); ++i) {
        auto *button = qobject_cast<QPushButton *>(ui->navigation->itemAt(i)->widget());
        const auto label = ui->tabWidget->tabText(i).trimmed();
        button->setText("  " + label);
        button->setMinimumWidth(button->fontMetrics().horizontalAdvance(label) + 60);
        button->setShortcut(QKeySequence(QString("Alt+%1").arg(i + 1)));
        button->setToolTip(label + "  ·  " + button->shortcut().toString(QKeySequence::NativeText));
        if (i == ui->tabWidget->currentIndex()) {
            ui->pageTitle->setText(label);
            button->setChecked(true);
        }
    }
    updateActions();
}

void MainWindow::setDeviceStatus(DeviceState state, const QString &version)
{
    if (state != DeviceState::Ready && m_deviceState == DeviceState::Ready)
        forgetDeviceSettings();
    m_deviceState = state;
    m_firmwareVersion = version;
    QString message;
    QString tone;
    switch (state) {
    case DeviceState::Offline:
        message = tr("Disconnected");
        tone = "offline";
        break;
    case DeviceState::Incompatible:
        message = tr("Incompatible Firmware");
        tone = "warning";
        break;
    case DeviceState::Flasher:
    case DeviceState::Ready:
        message = version.isEmpty() ? tr("Connected") : tr("Device firmware") + " " + version;
        tone = "online";
        break;
    }
    if (state != DeviceState::Ready) {
        m_hasHwInfo = false;
        m_hwCpuid = 0;
    }
    auto *badge = ui->cloneBadge;
    const bool showBadge = (state == DeviceState::Ready) && m_hasHwInfo;
    badge->setVisible(showBadge);
    if (showBadge) {
        const bool probableClone = m_hwCpuid == 0x412FC230u;
        badge->setProperty("state", probableClone ? "warning" : "online");
        if (probableClone) {
            badge->setText(QStringLiteral("\u26a0"));
            const auto warning = tr("This board reports Cortex-M3 r2p0 (CPUID 0x412FC230). It is likely a clone; full functionality is not guaranteed.");
            badge->setToolTip(QStringLiteral("<p>%1</p>").arg(warning.toHtmlEscaped()));
            badge->setAccessibleDescription(warning);
        } else {
            badge->setText(QStringLiteral("\u2714"));
            const QString hex = QStringLiteral("0x%1").arg(m_hwCpuid, 8, 16, QLatin1Char('0')).toUpper();
            const QString tip = (m_hwCpuid == 0x411FC231u)
                    ? tr("Core: Cortex-M3 r1p1 (CPUID %1)").arg(hex)
                    : tr("CPUID %1").arg(hex);
            badge->setToolTip(QStringLiteral("<p>%1</p>").arg(tip.toHtmlEscaped()));
            badge->setAccessibleDescription(tip);
        }
        badge->style()->unpolish(badge);
        badge->style()->polish(badge);
        badge->update();
    } else {
        badge->setToolTip({});
        badge->setAccessibleDescription({});
    }
    auto *label = ui->label_DeviceStatus;
    label->setProperty("state", tone);
    label->setText(QStringLiteral("●\u00a0\u00a0") + message);
    label->style()->unpolish(label);
    label->style()->polish(label);
    label->update();
    updateActions();
}

void MainWindow::updateWriteIcon()
{
    auto *button = ui->pushButton_WriteConfig;
    const auto palette = qApp->palette();
    const QColor ink = button->property("pending").toBool()
            ? themes[m_advSettings->themeSelector()->currentIndex()].inverse : palette.buttonText().color();
    const char *path = "M12 15V3m-5 5 5-5 5 5M4 15v5h16v-5";
    QIcon icon(symbol(path, ink));
    icon.addPixmap(symbol(path, palette.color(QPalette::Disabled, QPalette::ButtonText)), QIcon::Disabled);
    button->setIcon(icon);
}

void MainWindow::setupThemes()
{
    auto *combo = m_advSettings->themeSelector();
    combo->setIconSize(QSize(32, 20));
    auto *menu = new QMenu(ui->pushButton_Theme);
    menu->setObjectName(QStringLiteral("themeMenu"));
    auto *group = new QActionGroup(menu);
    ui->pushButton_Theme->setMenu(menu);
    for (const auto &theme : themes) {
        const auto preview = themePreview(theme);
        const int index = combo->count();
        combo->addItem(preview, theme.name, theme.key);
        auto *action = menu->addAction(preview, theme.name);
        action->setCheckable(true);
        group->addAction(action);
        connect(action, &QAction::triggered, combo, [combo, index] { combo->setCurrentIndex(index); });
    }

    const auto key = QStringLiteral("StyleSettings/StyleSheet");
    combo->setCurrentIndex(qMax(0, combo->findData(gEnv.pAppSettings->value(key))));
    connect(combo, &QComboBox::currentIndexChanged, this, [this, combo, key](int index) {
        if (index < 0) return;
        gEnv.pAppSettings->setValue(key, combo->currentData());
        applyTheme(index);
    });
    applyTheme(combo->currentIndex());
}

void MainWindow::applyTheme(int index)
{
    ui->pushButton_Theme->menu()->actions().at(index)->setChecked(true);
    const auto &theme = themes[index];
    const bool dark = theme.window.lightness() < 128;
    const auto &window = theme.window;
    const auto &field = theme.field;
    const auto &surface = theme.surface;
    const auto &line = theme.line;
    const auto &text = theme.text;
    const auto &secondary = theme.secondary;
    const auto &muted = theme.muted;
    const auto &accent = theme.accent;
    const auto &danger = theme.danger;

    QPalette pal;
    pal.setColor(QPalette::Window, window);
    pal.setColor(QPalette::Button, field);
    pal.setColor(QPalette::Base, surface);
    pal.setColor(QPalette::AlternateBase, field);
    pal.setColor(QPalette::ToolTipBase, field);
    pal.setColor(QPalette::ToolTipText, text);
    pal.setColor(QPalette::Dark, line);
    pal.setColor(QPalette::Light, line);
    pal.setColor(QPalette::Mid, line);
    pal.setColor(QPalette::Midlight, theme.indicator);
    pal.setColor(QPalette::Shadow, window);
    pal.setColor(QPalette::Link, accent);
    pal.setColor(QPalette::Highlight, theme.highlight);
    pal.setColor(QPalette::HighlightedText, Qt::white);
    pal.setColor(QPalette::PlaceholderText, secondary);
    pal.setColor(QPalette::Accent, accent);
    for (auto role : {QPalette::Text, QPalette::WindowText, QPalette::ButtonText}) {
        pal.setColor(role, text);
        pal.setColor(QPalette::Disabled, role, muted);
    }
    pal.setColor(QPalette::Disabled, QPalette::Button, surface);
    pal.setColor(QPalette::Disabled, QPalette::Base, surface);
    qApp->setPalette(pal);
    QToolTip::setPalette(pal);

    QFile file(":/styles/default.qss");
    if (file.open(QFile::ReadOnly)) {
        auto sheet = QString::fromUtf8(file.readAll());
        sheet.replace("@surface", surface.name()).replace("@field", field.name())
             .replace("@line", line.name()).replace("@ink", text.name())
             .replace("@muted", muted.name()).replace("@secondary", secondary.name())
             .replace("@accent", accent.name()).replace("@danger", danger.name())
             .replace("@hover", theme.hover.name()).replace("@tint", theme.tint.name())
             .replace("@inverse", theme.inverse.name()).replace("@gold", theme.gold.name())
             .replace("@blue", theme.blue.name()).replace("@violet", theme.violet.name())
             .replace("@indicator", theme.indicator.name());
        setStyleSheet(sheet);
    }

    for (auto *pin : m_pinConfig->findChildren<PinComboBox *>())
        pin->updateColors(dark);

    updateNavigation();
    auto icon = [&](const char *path, QColor color) {
        QIcon result(symbol(path, color));
        result.addPixmap(symbol(path, muted), QIcon::Disabled);
        result.addPixmap(symbol(path, accent), QIcon::Normal, QIcon::On);
        return result;
    };
    for (int i = 0; i < ui->navigation->count(); ++i)
        qobject_cast<QPushButton *>(ui->navigation->itemAt(i)->widget())->setIcon(icon(sectionIcons[i], secondary));

    m_windowBar->setTheme(dark, symbol("M9 6h6c5-3 6 3 7 10 1 6-4 3-6 0H8c-2 3-7 6-6 0C3 9 4 3 9 6zM6 11h4m-2-2v4m7-1h.3m2-2h.3", accent, 28));
    ui->pushButton_ReadConfig->setIcon(icon("M12 3v12m-5-5 5 5 5-5M4 15v5h16v-5", text));
    updateWriteIcon();
    ui->pushButton_ShowDebug->setIcon(icon(sectionIcons[8], secondary));
    ui->pushButton_Theme->setIcon(icon("M12 2a10 10 0 1 0 0 20c2.4 0 3-2 2-3.5S13.7 15 16 15h2a4 4 0 0 0 4-4c0-5-4.8-9-10-9ZM6.5 12h.2M9 7.5h.2M14 6.8h.2M17.5 10h.2", secondary));
    ui->pushButton_Wiki->setIcon(icon("M12 6Q7 3 2 5v14q5-2 10 1 5-3 10-1V5q-5-2-10 1v14", secondary));
    ui->toolButton_ConfigsDir->setIcon(icon("M3 6h6l2 2h10v12H3zM3 11h18", secondary));
    ui->pushButton_LoadFromFile->setIcon(icon("M13 4h7v16h-7M3 12h12m-5-5 5 5-5 5", text));
    ui->pushButton_SaveToFile->setIcon(icon("M4 3h12l5 5v13H3V3z M8 3v6h7V3M7 21v-8h10v8", text));
    ui->pushButton_ResetAllPins->setIcon(icon("M3 4v6h6M3 10a9 9 0 1 1 2 8", danger));
}
