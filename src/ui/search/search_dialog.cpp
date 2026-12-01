#include "search_dialog.h"

#include <QVBoxLayout>
#include <QListWidgetItem>
#include <QLabel>
#include <QKeyEvent>
#include <QtConcurrent>

namespace fasthub::ui {

SearchDialog::SearchDialog(std::shared_ptr<core::ISearchProvider> searchProvider, QWidget *parent)
    : QDialog(parent), m_searchProvider(searchProvider) {
    setupUi();
    connect(&m_searchWatcher, &QFutureWatcher<std::vector<core::SearchResult>>::finished, this,
            &SearchDialog::showResults);
}

void SearchDialog::setupUi() {
    setWindowTitle("Quick Switcher");
    resize(640, 420);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(16, 16, 16, 16);
    mainLayout->setSpacing(12);

    auto *container = new QWidget(this);
    auto *layout = new QVBoxLayout(container);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(12);

    auto *headerLabel = new QLabel("Введите имя файла для создания или перехода...", container);
    headerLabel->setStyleSheet("font-size: 14px; font-weight: 500; color: palette(text);");
    layout->addWidget(headerLabel);

    m_searchLineEdit = new QLineEdit(container);
    m_searchLineEdit->setPlaceholderText("Введите имя файла для создания или перехода...");
    m_searchLineEdit->setStyleSheet(
        "QLineEdit { font-size: 15px; padding: 8px; border-radius: 6px; background-color: "
        "palette(base); color: palette(text); border: 1px solid palette(mid); }");
    // QLineEdit consumes Return/arrows unless the dialog filters them;
    // the footer explicitly promises this navigation to the user.
    m_searchLineEdit->installEventFilter(this);

    m_debounceTimer = new QTimer(this);
    m_debounceTimer->setSingleShot(true);
    m_debounceTimer->setInterval(250);
    connect(m_debounceTimer, &QTimer::timeout, this, &SearchDialog::runSearch);
    connect(m_searchLineEdit, &QLineEdit::textChanged, this, &SearchDialog::onSearchTextChanged);
    layout->addWidget(m_searchLineEdit);

    m_resultsListWidget = new QListWidget(container);
    m_resultsListWidget->setStyleSheet(
        "QListWidget { background-color: palette(base); border: 1px solid palette(mid); "
        "border-radius: 6px; outline: 0; }"
        "QListWidget::item { padding: 8px 12px; border-radius: 4px; }"
        "QListWidget::item:selected { background-color: palette(highlight); color: "
        "palette(highlighted-text); }");
    layout->addWidget(m_resultsListWidget, 1);

    auto *footerLabel =
        new QLabel("↑↓ навигация    ↵ открыть    ctrl ↵ открыть в новой вкладке    ctrl alt "
                   "открыть в области справа    shift ↵ создать    esc отмена",
                   container);
    footerLabel->setStyleSheet("font-size: 11px; color: palette(placeholder-text);");
    layout->addWidget(footerLabel);

    mainLayout->addWidget(container);

    m_searchLineEdit->setFocus();
}

bool SearchDialog::eventFilter(QObject *obj, QEvent *event) {
    if (obj == m_searchLineEdit && event->type() == QEvent::KeyPress) {
        auto *key = static_cast<QKeyEvent *>(event);
        const int count = m_resultsListWidget->count();
        switch (key->key()) {
        case Qt::Key_Down:
            if (count > 0) {
                m_resultsListWidget->setCurrentRow(qMin(m_resultsListWidget->currentRow() + 1,
                                                        count - 1));
                return true;
            }
            break;
        case Qt::Key_Up:
            if (count > 0) {
                m_resultsListWidget->setCurrentRow(qMax(m_resultsListWidget->currentRow() - 1, 0));
                return true;
            }
            break;
        case Qt::Key_Return:
        case Qt::Key_Enter:
            if (count > 0) {
                if (m_resultsListWidget->currentRow() < 0) {
                    m_resultsListWidget->setCurrentRow(0);
                }
                accept();
                return true;
            }
            break;
        case Qt::Key_Escape:
            reject();
            return true;
        default:
            break;
        }
    }
    return QDialog::eventFilter(obj, event);
}

void SearchDialog::onSearchTextChanged(const QString &text) {
    Q_UNUSED(text);
    m_debounceTimer->stop();
    m_debounceTimer->start();
}

void SearchDialog::runSearch() {
    const QString text = m_searchLineEdit->text();
    m_resultsListWidget->clear();
    if (!m_searchProvider || text.trimmed().isEmpty()) {
        return;
    }

    const std::string query = text.trimmed().toStdString();
    const auto provider = m_searchProvider;
    // FTS query must not run on the UI thread; the watcher delivers the
    // result back through the event loop.
    m_searchWatcher.future().cancel();
    m_searchWatcher.setFuture(
        QtConcurrent::run([provider, query]() { return provider->search(query); }));
}

void SearchDialog::showResults() {
    if (!m_resultsListWidget) {
        return;
    }
    m_resultsListWidget->clear();
    const auto results = m_searchWatcher.future().result();
    for (const auto &res : results) {
        QString itemText =
            QString("%1  [%2]")
                .arg(QString::fromStdString(res.title), QString::fromStdString(res.source));
        QListWidgetItem *item = new QListWidgetItem(itemText, m_resultsListWidget);
        item->setData(Qt::UserRole, QString::fromStdString(res.internalId));
    }
}

} // namespace fasthub::ui
