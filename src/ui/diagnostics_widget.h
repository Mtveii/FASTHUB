#pragma once

#include <QDialog>
#include <QFutureWatcher>
#include <QVector>
#include <memory>

class QLabel;
class QTableWidget;
class QTextBrowser;

namespace fasthub::sync {
class SyncService;
}
namespace fasthub::providers::telegram {
class TelegramProvider;
}
namespace fasthub::providers::steam {
class SteamProvider;
}
namespace fasthub::providers::discord {
class DiscordProvider;
}

namespace fasthub::ui {

/// @brief Health dashboard: provider statuses, runtime, logs and storage.
class DiagnosticsWidget : public QDialog {
    Q_OBJECT
public:
    DiagnosticsWidget(std::shared_ptr<providers::telegram::TelegramProvider> telegram,
                      std::shared_ptr<providers::steam::SteamProvider> steam,
                      std::shared_ptr<providers::discord::DiscordProvider> discord,
                      sync::SyncService *syncService, const QString &workspacePath,
                      QWidget *parent = nullptr);

private slots:
    void refresh();
    void clearWebCache();

private:
    void buildOverview();
    void buildProviders();
    void buildLogs();
    void buildStorage();

    std::shared_ptr<providers::telegram::TelegramProvider> m_telegram;
    std::shared_ptr<providers::steam::SteamProvider> m_steam;
    std::shared_ptr<providers::discord::DiscordProvider> m_discord;
    sync::SyncService *m_sync = nullptr;
    QString m_workspacePath;

    QLabel *m_overview = nullptr;
    QTableWidget *m_providersTable = nullptr;
    QTextBrowser *m_logView = nullptr;
    QLabel *m_storage = nullptr;
    /// Background workers; parented to this dialog so they never outlive it.
    QFutureWatcher<QVector<qint64>> *m_storageWatcher = nullptr;
    QFutureWatcher<int> *m_cacheWatcher = nullptr;
};

} // namespace fasthub::ui
