#pragma once

#include <QHash>
#include <QMainWindow>
#include <QShortcut>
#include <QSystemTrayIcon>
#include <QTabWidget>
#include <QVector>
#include <memory>
#include "providers/telegram/telegram_provider.h"
#include "providers/ai/ai_provider.h"
#include "providers/steam/steam_provider.h"
#include "providers/discord/discord_provider.h"
#include "sync/sync_service.h"
#include "search/search_provider.h"

namespace fasthub::ui {

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

    /// @brief Points the Workspace tab at @p path (from onboarding/settings).
    void setInitialWorkspacePath(const QString &path);

private slots:
    void openGlobalSearch();
    void openDeveloperMode();
    void openCommandPalette();
    void openDiagnostics();
    void openThemeEditor();
    void openShortcutEditor();
    void openBackup();

private:
    void setupUi();
    void setupTray();
    void rebuildShortcuts();
    void applySectionVisibility();
    QIcon providerIcon(const QString &resource, const QColor &color) const;

    QTabWidget *m_topTabs = nullptr;
    class WorkspaceWidget *m_workspaceWidget = nullptr;
    class AIWidget *m_aiWidget = nullptr;

    std::shared_ptr<providers::telegram::TelegramProvider> m_telegramProvider;
    std::shared_ptr<providers::ai::AIProvider> m_aiProvider;
    std::shared_ptr<providers::steam::SteamProvider> m_steamProvider;
    std::shared_ptr<providers::discord::DiscordProvider> m_discordProvider;
    std::shared_ptr<search::SearchProvider> m_searchProvider;
    std::unique_ptr<sync::SyncService> m_syncService;
    QSystemTrayIcon *m_tray = nullptr;
    QAction *m_trayDiagnostics = nullptr;
    QVector<QShortcut *> m_shortcuts;
    QHash<QString, QWidget *> m_sectionWidgets;
};

} // namespace fasthub::ui
