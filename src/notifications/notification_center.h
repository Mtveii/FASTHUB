#pragma once

#include <QObject>
#include <QDateTime>
#include <QString>
#include <QVector>

namespace fasthub::notifications {

/// @brief In-process notification bus shared by all providers and the UI.
/// No network and no disk I/O: notifications are UI events, not messages.
class NotificationCenter : public QObject {
    Q_OBJECT
public:
    struct Entry {
        QString category;
        QString title;
        QString message;
        QDateTime time;
    };

    static NotificationCenter &instance();

    /// @brief Posts a notification and keeps it in a bounded history.
    void notify(const QString &category, const QString &title, const QString &message);

    /// @brief Recent notifications, newest last (max 100).
    const QVector<Entry> &history() const { return m_history; }

signals:
    void notificationPosted(const QString &title, const QString &message);

private:
    NotificationCenter() = default;

    QVector<Entry> m_history;
};

} // namespace fasthub::notifications
