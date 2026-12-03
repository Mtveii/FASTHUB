#include "main_window.h"
#include "workspace_widget.h"
#include "search/search_dialog.h"
#include "ai/ai_widget.h"
#include "plugins/plugins_widget.h"
#include "developer/developer_dialog.h"
#include "web_embed_widget.h"
#if defined(Q_OS_WIN)
#include "telegram/ayugram_embed_widget.h"
#include "obsidian/obsidian_embed_widget.h"
#endif
#include "icon_util.h"
#include "interface_settings.h"
#include "context_broker.h"
#include "backup_dialog.h"
#include "command_palette_dialog.h"
#include "diagnostics_widget.h"
#include "shortcut_editor_dialog.h"
#include "theme_editor_dialog.h"
#include "notifications/notification_center.h"
#include "animation_util.h"
#include "style_tokens.h"

#include <QApplication>
#include <QLabel>
#include <QMenu>
#include <QShortcut>
#include <QKeySequence>
#include <QGraphicsOpacityEffect>
#include <QPropertyAnimation>

namespace fasthub::ui {

namespace {

struct TabEntry {
    const char *iconResource;
    const char *title;
    QColor accent;
};

// Design-spec accents: one brand color per integration.
const TabEntry kTabs[] = {
    {":/icons/rail-workspace.svg", "Workspace", QColor("#6E7BFF")},
    {":/icons/rail-telegram.svg", "Telegram", QColor("#2AABEE")},
    {":/icons/rail-discord.svg", "Discord", QColor("#5865F2")},
    {":/icons/rail-steam.svg", "Steam", QColor("#66C0F0")},
    {":/icons/rail-ai.svg", "AI", QColor("#B388FF")},
    {":/icons/rail-plugins.svg", "Plugins", QColor("#8A93A6")},
};

} // namespace

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    // Initialize services
    m_telegramProvider = std::make_shared<providers::telegram::TelegramProvider>();
    m_searchProvider = std::make_shared<search::SearchProvider>();
    m_aiProvider = std::make_shared<providers::ai::AIProvider>(core::AIProviderType::OpenAI);
    m_steamProvider = std::make_shared<providers::steam::SteamProvider>();
    m_discordProvider = std::make_shared<providers::discord::DiscordProvider>();
    m_syncService = std::make_unique<sync::SyncService>(m_telegramProvider, this);
    m_syncService->startSync(30000);

    setWindowIcon(IconUtil::logoIcon());

    // Editable interface metrics (persisted).
    InterfaceSettings::instance().initialize();
    QFont windowFont = font();
    windowFont.setPointSize(InterfaceSettings::instance().fontSize());
    setFont(windowFont);

    setupUi();

    rebuildShortcuts();
    connect(&InterfaceSettings::instance(), &InterfaceSettings::shortcutsChanged, this,
            &MainWindow::rebuildShortcuts);
    setupTray();

    auto &center = notifications::NotificationCenter::instance();
    connect(&center, &notifications::NotificationCenter::notificationPosted, this,
            [this](const QString &title, const QString &message) {
                if (m_tray && m_tray->isVisible()) {
                    m_tray->showMessage(title, message, QSystemTrayIcon::Information, 5000);
                }
            });
    connect(m_steamProvider.get(), &providers::steam::SteamProvider::presenceUpdated, this,
            [&center](const QString &status) {
                if (status.startsWith(QStringLiteral("degraded"), Qt::CaseInsensitive)) {
                    center.notify(QStringLiteral("Steam"), QStringLiteral("Steam unavailable"),
                                  status);
                }
            });
    connect(m_telegramProvider.get(), &providers::telegram::TelegramProvider::qrLoginStateChanged,
            this, [&center](const QString &state, const QString &, const QString &details) {
                if (state == QStringLiteral("ready") || state == QStringLiteral("error") ||
                    state == QStringLiteral("unavailable")) {
                    center.notify(QStringLiteral("Telegram"), QStringLiteral("Telegram login"),
                                  details.isEmpty() ? state : details);
                }
            });
}

void MainWindow::rebuildShortcuts() {
    for (auto *shortcut : m_shortcuts) {
        delete shortcut;
    }
    m_shortcuts.clear();

    auto &settings = InterfaceSettings::instance();
    auto add = [this](const QString &action, const auto &slot) {
        auto *shortcut = new QShortcut(InterfaceSettings::instance().shortcut(action), this);
        connect(shortcut, &QShortcut::activated, this, slot);
        m_shortcuts.append(shortcut);
    };
    add(QStringLiteral("search"), &MainWindow::openGlobalSearch);
    add(QStringLiteral("commandPalette"), &MainWindow::openCommandPalette);
    add(QStringLiteral("developer"), &MainWindow::openDeveloperMode);
    for (int i = 0; i < 6; ++i) {
        auto *shortcut = new QShortcut(settings.shortcut(QStringLiteral("tab%1").arg(i + 1)), this);
        const int target = i;
        connect(shortcut, &QShortcut::activated, this, [this, target]() {
            if (target < m_topTabs->count()) {
                m_topTabs->setCurrentIndex(target);
            }
        });
        m_shortcuts.append(shortcut);
    }
}

void MainWindow::setupTray() {
    if (!QSystemTrayIcon::isSystemTrayAvailable()) {
        return;
    }
    m_tray = new QSystemTrayIcon(IconUtil::logoIcon(), this);
    auto *menu = new QMenu(this);
    menu->addAction(QStringLiteral("Show FastHub"), this, [this]() {
        showNormal();
        raise();
    });
    menu->addAction(QStringLiteral("Global search"), this, &MainWindow::openGlobalSearch);
    m_trayDiagnostics =
        menu->addAction(QStringLiteral("Diagnostics"), this, &MainWindow::openDiagnostics);
    menu->addSeparator();
    menu->addAction(QStringLiteral("Quit"), qApp, &QCoreApplication::quit);
    m_tray->setContextMenu(menu);
    m_tray->show();
}

QIcon MainWindow::providerIcon(const QString &resource, const QColor &color) const {
    return IconUtil::tintedIcon(resource, color, InterfaceSettings::instance().tabIconSize());
}

void MainWindow::setupUi() {
    setWindowTitle("FastHub");
    resize(1200, 800);

    // Browser-style top tabs (owner request: "переключение страниц наверху
    // как в браузерах"). Icon + title per provider.
    m_topTabs = new QTabWidget(this);
    m_topTabs->setDocumentMode(true);
    m_topTabs->setTabPosition(QTabWidget::North);
    m_topTabs->setMovable(false);

    m_workspaceWidget = new WorkspaceWidget(this);
    m_topTabs->addTab(m_workspaceWidget, providerIcon(kTabs[0].iconResource, kTabs[0].accent),
                      kTabs[0].title);

#if defined(Q_OS_WIN)
    // Telegram: the full AyuGram desktop client embedded into the tab
    // (separate process + HWND capture = mere aggregation; GPL stays with
    // AyuGram). Official web client is the in-tab fallback.
    m_topTabs->addTab(new AyuGramEmbedWidget(this),
                      providerIcon(kTabs[1].iconResource, kTabs[1].accent), kTabs[1].title);
#else
    // No HWND capture outside Windows: use the official web client instead.
    m_topTabs->addTab(new WebEmbedWidget(QStringLiteral("telegram-web"),
                                         QStringLiteral("https://web.telegram.org/a/"), this),
                      providerIcon(kTabs[1].iconResource, kTabs[1].accent), kTabs[1].title);
#endif

    // Discord: embedded official web app. Login once - session persists.
    m_topTabs->addTab(new WebEmbedWidget(QStringLiteral("discord"),
                                         QStringLiteral("https://discord.com/app"), this),
                      providerIcon(kTabs[2].iconResource, kTabs[2].accent), kTabs[2].title);

#if defined(Q_OS_WIN)
    // Obsidian: native desktop client embedded (separate process + HWND capture).
    m_topTabs->addTab(new ObsidianEmbedWidget(this),
                      providerIcon(kTabs[0].iconResource, kTabs[0].accent),
                      QStringLiteral("Obsidian"));
#else
    auto *obsidianPlaceholder =
        new QLabel(QStringLiteral("Obsidian window embedding requires Windows.\n"
                                  "Your vault files remain available in the Workspace tab."),
                   this);
    obsidianPlaceholder->setAlignment(Qt::AlignCenter);
    m_topTabs->addTab(obsidianPlaceholder, providerIcon(kTabs[0].iconResource, kTabs[0].accent),
                      QStringLiteral("Obsidian"));
#endif

    // Steam: embedded web chat (friends + chat after one login).
    m_topTabs->addTab(new WebEmbedWidget(QStringLiteral("steam"),
                                         QStringLiteral("https://steamcommunity.com/chat"), this),
                      providerIcon(kTabs[3].iconResource, kTabs[3].accent), kTabs[3].title);

    // AI Assistant: pulls cross-module context on entry.
    m_aiWidget = new AIWidget(m_aiProvider, this);
    m_topTabs->addTab(m_aiWidget, providerIcon(kTabs[4].iconResource, kTabs[4].accent),
                      kTabs[4].title);

    PluginsWidget *pluginsWidget = new PluginsWidget(this);
    m_topTabs->addTab(pluginsWidget, providerIcon(kTabs[5].iconResource, kTabs[5].accent),
                      kTabs[5].title);

    connect(m_topTabs, &QTabWidget::currentChanged, this, [this](int index) {
        if (m_aiWidget && index == m_topTabs->indexOf(m_aiWidget)) {
            m_aiWidget->pullContext();
        }
    });

    connect(
        &InterfaceSettings::instance(), &InterfaceSettings::fontSizeChanged, this,
        [this](int pt) {
            QFont f = font();
            f.setPointSize(pt);
            setFont(f);
        },
        Qt::UniqueConnection);

    connect(
        &InterfaceSettings::instance(), &InterfaceSettings::tabIconSizeChanged, this,
        [this](int px) {
            // Tab order includes Obsidian (index 3) and has 7 entries while
            // kTabs has 6 - index kTabs directly would read past the array.
            const int tabIconIndex[] = {0, 1, 2, 0, 3, 4, 5};
            for (int i = 0; i < m_topTabs->count() &&
                            i < static_cast<int>(sizeof(tabIconIndex) / sizeof(tabIconIndex[0]));
                 ++i) {
                const TabEntry &entry = kTabs[tabIconIndex[i]];
                m_topTabs->setTabIcon(i,
                                      IconUtil::tintedIcon(entry.iconResource, entry.accent, px));
            }
        },
        Qt::UniqueConnection);

    // Stable id -> widget map for persisted visibility (indices stay valid
    // because QTabWidget::setTabVisible() does not remove tabs).
    m_sectionWidgets.insert(QStringLiteral("workspace"), m_topTabs->widget(0));
    m_sectionWidgets.insert(QStringLiteral("telegram"), m_topTabs->widget(1));
    m_sectionWidgets.insert(QStringLiteral("discord"), m_topTabs->widget(2));
    m_sectionWidgets.insert(QStringLiteral("obsidian"), m_topTabs->widget(3));
    m_sectionWidgets.insert(QStringLiteral("steam"), m_topTabs->widget(4));
    m_sectionWidgets.insert(QStringLiteral("ai"), m_topTabs->widget(5));
    m_sectionWidgets.insert(QStringLiteral("plugins"), m_topTabs->widget(6));
    applySectionVisibility();

    connect(&InterfaceSettings::instance(), &InterfaceSettings::sectionVisibilityChanged, this,
            &MainWindow::applySectionVisibility);

    setCentralWidget(m_topTabs);
}

void MainWindow::applySectionVisibility() {
    auto &settings = InterfaceSettings::instance();
    for (auto it = m_sectionWidgets.constBegin(); it != m_sectionWidgets.constEnd(); ++it) {
        const int index = m_topTabs->indexOf(it.value());
        if (index >= 0) {
            m_topTabs->setTabVisible(index, settings.isSectionVisible(it.key()));
        }
    }
    // A hidden current tab cannot stay selected: move to the first visible one.
    if (!m_topTabs->isTabVisible(m_topTabs->currentIndex())) {
        for (int i = 0; i < m_topTabs->count(); ++i) {
            if (m_topTabs->isTabVisible(i)) {
                m_topTabs->setCurrentIndex(i);
                break;
            }
        }
    }
    if (m_trayDiagnostics) {
        m_trayDiagnostics->setVisible(settings.isSectionVisible(QStringLiteral("diagnostics")));
    }
}

void MainWindow::setInitialWorkspacePath(const QString &path) {
    if (m_workspaceWidget && !path.isEmpty()) {
        m_workspaceWidget->openWorkspacePath(path);
    }
}

void MainWindow::openGlobalSearch() {
    SearchDialog dialog(m_searchProvider, this);
    dialog.exec();
}

void MainWindow::openDeveloperMode() {
    DeveloperDialog dialog(this);
    dialog.exec();
}

void MainWindow::openCommandPalette() {
    QVector<CommandAction> actions;
    auto &settings = InterfaceSettings::instance();
    for (const QString &id : InterfaceSettings::sectionIds()) {
        QWidget *widget = m_sectionWidgets.value(id, nullptr);
        if (!widget || !settings.isSectionVisible(id)) {
            continue;
        }
        const int index = m_topTabs->indexOf(widget);
        if (index < 0) {
            continue;
        }
        actions.append({QStringLiteral("Open ") + settings.sectionLabel(id),
                        QStringLiteral("Switch to this tab"),
                        [this, index]() { m_topTabs->setCurrentIndex(index); }});
    }
    actions.append({QStringLiteral("Global search"), QStringLiteral("Ctrl+K style quick switcher"),
                    [this]() { openGlobalSearch(); }});
    if (settings.isSectionVisible(QStringLiteral("diagnostics"))) {
        actions.append({QStringLiteral("Diagnostics"),
                        QStringLiteral("Health and provider statuses"),
                        [this]() { openDiagnostics(); }});
    }
    if (settings.isSectionVisible(QStringLiteral("themeEditor"))) {
        actions.append({QStringLiteral("Theme editor"), QStringLiteral("Create a custom palette"),
                        [this]() { openThemeEditor(); }});
    }
    if (settings.isSectionVisible(QStringLiteral("shortcutEditor"))) {
        actions.append({QStringLiteral("Keyboard shortcuts"), QStringLiteral("Edit global hotkeys"),
                        [this]() { openShortcutEditor(); }});
    }
    if (settings.isSectionVisible(QStringLiteral("backup"))) {
        actions.append({QStringLiteral("Backup & Restore"),
                        QStringLiteral("Vault backup with checksums"), [this]() { openBackup(); }});
    }
    actions.append({QStringLiteral("Developer mode"), QStringLiteral("Internal tools"),
                    [this]() { openDeveloperMode(); }});

    CommandPaletteDialog dialog(actions, this);
    dialog.exec();
}

void MainWindow::openDiagnostics() {
    DiagnosticsWidget widget(
        m_telegramProvider, m_steamProvider, m_discordProvider, m_syncService.get(),
        m_workspaceWidget ? m_workspaceWidget->workspacePath() : QString(), this);
    widget.setWindowModality(Qt::WindowModal);
    widget.exec();
}

void MainWindow::openThemeEditor() {
    ThemeEditorDialog dialog(this);
    dialog.exec();
}

void MainWindow::openShortcutEditor() {
    ShortcutEditorDialog dialog(this);
    dialog.exec();
}

void MainWindow::openBackup() {
    BackupDialog dialog(m_workspaceWidget ? m_workspaceWidget->workspacePath() : QString(), this);
    dialog.exec();
}

} // namespace fasthub::ui
