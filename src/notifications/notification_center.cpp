#include "notification_center.h"

namespace fasthub::notifications {

NotificationCenter &NotificationCenter::instance() {
    static NotificationCenter s_instance;
    return s_instance;
}

void NotificationCenter::notify(const QString &category, const QString &title,
                                const QString &message) {
    if (title.isEmpty() && message.isEmpty()) {
        return;
    }
    Entry entry;
    entry.category = category;
    entry.title = title;
    entry.message = message.left(300);
    entry.time = QDateTime::currentDateTime();
    m_history.append(entry);
    if (m_history.size() > 100) {
        m_history.removeFirst();
    }
    emit notificationPosted(entry.title, entry.message);
}

} // namespace fasthub::notifications
