#pragma once

#include <QWidget>
#include <QWebEngineView>
#include <QString>

namespace fasthub::ui {

/// @brief Embedded provider web client (owner-approved exception to the
///        "no browser engine" rule - see AGENTS.md §11 amendment).
///
/// Each instance uses a PERSISTENT Chromium profile stored under
/// AppData/FastHubTeam/FastHub/webprofiles/<name>: the user logs into the
/// provider's real web app once and the session survives restarts.
/// Chrome-less by design: no navigation buttons - the provider's own UI
/// is the interface.
class WebEmbedWidget : public QWidget {
    Q_OBJECT
public:
    /// @param name Unique profile id ("discord", "steam", "telegram-web").
    /// @param homeUrl First page loaded (login or app start page).
    WebEmbedWidget(const QString &name, const QString &homeUrl, QWidget *parent = nullptr);

    /// @brief Navigates back to the home URL.
    void goHome();

    /// @brief Last device counts seen by any web client ("audioinput=N,...").
    static QString lastMediaDeviceSummary();

private slots:
    void onUrlChanged(const QUrl &url);

private:
    /// @brief Ask for mic permission once so enumerateDevices() sees real devices.
    void ensureMediaAccess();
    /// @brief Logs device COUNTS only (never names) for support diagnostics.
    void logMediaDeviceState();

    QString m_name;
    QString m_homeUrl;
    QWebEngineView *m_view = nullptr;
    bool m_mediaAccessRequested = false;
    static QString s_lastMediaSummary;
};

} // namespace fasthub::ui
