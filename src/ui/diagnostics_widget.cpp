#include "diagnostics_widget.h"

#include <QApplication>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QStandardPaths>
#include <QTabWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTextBrowser>
#include <QTextStream>
#include <QtConcurrent>
#include <QVBoxLayout>
#include <QWebEngineProfile>

#include "providers/telegram/telegram_provider.h"
#include "providers/steam/steam_provider.h"
#include "providers/discord/discord_provider.h"
#include "sync/sync_service.h"
#include "web_embed_widget.h"
#include "backup_dialog.h"
#include "infrastructure/logger.h"

namespace fasthub::ui {

namespace {

QString statusText(core::ProviderStatus status) {
    switch (status) {
    case core::ProviderStatus::Available:
        return QStringLiteral("Available");
    case core::ProviderStatus::Connecting:
        return QStringLiteral("Connecting");
    case core::ProviderStatus::Unavailable:
        return QStringLiteral("Unavailable");
    case core::ProviderStatus::AuthenticationRequired:
        return QStringLiteral("Authentication required");
    }
    return QStringLiteral("Unknown");
}

qint64 directorySize(const QString &path) {
    if (!QDir(path).exists()) {
        return 0;
    }
    qint64 total = 0;
    QDirIterator it(path, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        total += QFileInfo(it.next()).size();
    }
    return total;
}

QString logPath() {
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) +
           QStringLiteral("/app.log");
}

} // namespace

DiagnosticsWidget::DiagnosticsWidget(
    std::shared_ptr<providers::telegram::TelegramProvider> telegram,
    std::shared_ptr<providers::steam::SteamProvider> steam,
    std::shared_ptr<providers::discord::DiscordProvider> discord, sync::SyncService *syncService,
    const QString &workspacePath, QWidget *parent)
    : QDialog(parent), m_telegram(telegram), m_steam(steam), m_discord(discord),
      m_sync(syncService), m_workspacePath(workspacePath) {
    setWindowTitle(QStringLiteral("Diagnostics"));
    resize(760, 560);

    auto *layout = new QVBoxLayout(this);
    auto *tabs = new QTabWidget(this);
    layout->addWidget(tabs);

    auto *overviewPage = new QWidget(tabs);
    buildOverview();
    auto *overviewLayout = new QVBoxLayout(overviewPage);
    overviewLayout->addWidget(m_overview);
    tabs->addTab(overviewPage, QStringLiteral("Overview"));

    auto *providersPage = new QWidget(tabs);
    buildProviders();
    auto *providersLayout = new QVBoxLayout(providersPage);
    providersLayout->addWidget(m_providersTable);
    auto *refreshButton = new QPushButton(QStringLiteral("Refresh now"), providersPage);
    connect(refreshButton, &QPushButton::clicked, this, &DiagnosticsWidget::refresh);
    providersLayout->addWidget(refreshButton);
    tabs->addTab(providersPage, QStringLiteral("Providers"));

    auto *logsPage = new QWidget(tabs);
    buildLogs();
    auto *logsLayout = new QVBoxLayout(logsPage);
    logsLayout->addWidget(m_logView);
    auto *logsRefresh = new QPushButton(QStringLiteral("Reload log"), logsPage);
    connect(logsRefresh, &QPushButton::clicked, this, &DiagnosticsWidget::refresh);
    logsLayout->addWidget(logsRefresh);
    tabs->addTab(logsPage, QStringLiteral("Logs"));

    auto *storagePage = new QWidget(tabs);
    buildStorage();
    auto *storageLayout = new QVBoxLayout(storagePage);
    storageLayout->addWidget(m_storage);
    auto *clearCache = new QPushButton(QStringLiteral("Clear web cache"), storagePage);
    connect(clearCache, &QPushButton::clicked, this, &DiagnosticsWidget::clearWebCache);
    auto *backup = new QPushButton(QStringLiteral("Backup & Restore..."), storagePage);
    connect(backup, &QPushButton::clicked, this, [this]() {
        BackupDialog dialog(m_workspacePath, this);
        dialog.exec();
    });
    storageLayout->addWidget(clearCache);
    storageLayout->addWidget(backup);
    storageLayout->addStretch();
    tabs->addTab(storagePage, QStringLiteral("Storage"));

    refresh();
}

void DiagnosticsWidget::buildOverview() {
    m_overview = new QLabel(this);
    m_overview->setWordWrap(true);
    m_overview->setTextInteractionFlags(Qt::TextSelectableByMouse);
}

void DiagnosticsWidget::buildProviders() {
    m_providersTable = new QTableWidget(5, 3, this);
    m_providersTable->setHorizontalHeaderLabels(
        {QStringLiteral("Provider"), QStringLiteral("Status"), QStringLiteral("Detail")});
    m_providersTable->verticalHeader()->setVisible(false);
    m_providersTable->horizontalHeader()->setStretchLastSection(true);
    m_providersTable->setAlternatingRowColors(true);
    m_providersTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    const QStringList names = {QStringLiteral("Telegram"), QStringLiteral("Discord"),
                               QStringLiteral("Steam"), QStringLiteral("AI"),
                               QStringLiteral("Sync")};
    for (int row = 0; row < names.size(); ++row) {
        m_providersTable->setItem(row, 0, new QTableWidgetItem(names[row]));
        m_providersTable->setItem(row, 1, new QTableWidgetItem());
        m_providersTable->setItem(row, 2, new QTableWidgetItem());
    }
}

void DiagnosticsWidget::buildLogs() {
    m_logView = new QTextBrowser(this);
    m_logView->setReadOnly(true);
}

void DiagnosticsWidget::buildStorage() {
    m_storage = new QLabel(this);
    m_storage->setWordWrap(true);
}

void DiagnosticsWidget::refresh() {
    const QString appData = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QString crashDump = appData + QStringLiteral("/crash.dmp");
    m_overview->setText(
        QStringLiteral("FastHub diagnostics<br>Qt: %1<br>WebEngine UA: %2<br>Media devices: %3"
                       "<br>Crash dump: %4<br>Log: %5")
            .arg(QString::fromLatin1(qVersion()),
                 QWebEngineProfile::defaultProfile()
                     ? QWebEngineProfile::defaultProfile()->httpUserAgent()
                     : QStringLiteral("WebEngine unavailable"),
                 WebEmbedWidget::lastMediaDeviceSummary(),
                 QFileInfo::exists(crashDump) ? QStringLiteral("present") : QStringLiteral("none"),
                 logPath()));

    const auto setRow = [this](int row, const QString &status, const QString &detail) {
        m_providersTable->item(row, 1)->setText(status);
        m_providersTable->item(row, 2)->setText(detail);
    };
    setRow(0, m_telegram ? statusText(m_telegram->getStatus()) : QStringLiteral("Not loaded"),
           QStringLiteral("AyuGram separate process"));
    setRow(1, m_discord ? statusText(m_discord->getStatus()) : QStringLiteral("Not loaded"),
           QStringLiteral("Official web client"));
    setRow(2, m_steam ? statusText(m_steam->getStatus()) : QStringLiteral("Not loaded"),
           m_steam ? m_steam->lastPollStatus() : QString());
    setRow(3, QStringLiteral("Local"), QStringLiteral("AI HTTP integration pending"));
    setRow(4,
           m_sync && m_sync->isSyncInProgress() ? QStringLiteral("Running")
                                                : QStringLiteral("Idle"),
           QStringLiteral("Local SQLite cache"));

    QFile file(logPath());
    QString tail = QStringLiteral("(no log yet)");
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        const QStringList lines = QString::fromUtf8(file.readAll()).split('\n');
        const int from = qMax(0, lines.size() - 200);
        tail = lines.mid(from).join('\n');
    }
    m_logView->setPlainText(tail);

    // Directory sizes can take seconds on a large vault: never walk the disk
    // on the UI thread (AGENTS.md §7). Cancel a previous scan and restart.
    if (m_storageWatcher) {
        m_storageWatcher->future().cancel();
    } else {
        m_storageWatcher = new QFutureWatcher<QVector<qint64>>(this);
        connect(m_storageWatcher, &QFutureWatcher<QVector<qint64>>::finished, this, [this]() {
            if (!m_storage || !m_storageWatcher) {
                return;
            }
            const QVector<qint64> sizes = m_storageWatcher->future().result();
            if (sizes.size() < 3) {
                return;
            }
            m_storage->setText(
                QStringLiteral("Vault: %1 (%2)<br>Web profiles cache: %3<br>Backups: %4")
                    .arg(m_workspacePath,
                         QString::number(sizes.at(0) / (1024 * 1024)) + QStringLiteral(" MB"),
                         QString::number(sizes.at(1) / (1024 * 1024)) + QStringLiteral(" MB"),
                         QString::number(sizes.at(2) / (1024 * 1024)) + QStringLiteral(" MB")));
        });
    }
    m_storage->setText(QStringLiteral("Calculating folder sizes..."));
    const QString webProfiles = appData + QStringLiteral("/webprofiles");
    const QString backups = appData + QStringLiteral("/backups");
    m_storageWatcher->setFuture(
        QtConcurrent::run([workspacePath = m_workspacePath, webProfiles, backups]() {
            return QVector<qint64>{directorySize(workspacePath), directorySize(webProfiles),
                                   directorySize(backups)};
        }));
}

void DiagnosticsWidget::clearWebCache() {
    const QString root = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) +
                         QStringLiteral("/webprofiles");
    if (m_cacheWatcher) {
        return; // already running
    }
    m_cacheWatcher = new QFutureWatcher<int>(this);
    connect(m_cacheWatcher, &QFutureWatcher<int>::finished, this, [this]() {
        const int removed = m_cacheWatcher->future().result();
        m_cacheWatcher->deleteLater();
        m_cacheWatcher = nullptr;
        infrastructure::Logger::instance().info(
            "Diagnostics", QStringLiteral("Removed %1 web cache folders").arg(removed));
        QMessageBox::information(this, QStringLiteral("Web cache"),
                                 QStringLiteral("Removed %1 cache folders.").arg(removed));
        refresh();
    });
    m_cacheWatcher->setFuture(QtConcurrent::run([root]() {
        int removed = 0;
        QDirIterator it(root,
                        QStringList() << QStringLiteral("Cache") << QStringLiteral("Code Cache"),
                        QDir::Dirs | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            if (QDir(it.next()).removeRecursively()) {
                ++removed;
            }
        }
        return removed;
    }));
}

} // namespace fasthub::ui
