#include "WikiLinkCompleter.h"

#include <QKeyEvent>
#include <QListWidgetItem>
#include <QTextEdit>
#include <QVBoxLayout>

WikiLinkCompleter::WikiLinkCompleter(QWidget *parent)
    : QFrame(parent),
      m_editor(nullptr)
{
    setWindowFlags(Qt::Tool | Qt::FramelessWindowHint);
    setAttribute(Qt::WA_DeleteOnClose);
    setFocusPolicy(Qt::NoFocus);
    setMinimumWidth(200);
    setMaximumWidth(300);
    setAttribute(Qt::WA_DeleteOnClose);
    setFocusPolicy(Qt::NoFocus);

    m_listWidget = new QListWidget(this);
    m_listWidget->setFocusPolicy(Qt::NoFocus);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_listWidget);

    setStyleSheet(
        "QFrame { background: #2d2d2d; border: 1px solid #444; border-radius: 4px; }"
        "QListWidget { background: transparent; border: none; outline: none; }"
        "QListWidget::item { padding: 6px 12px; color: #dcddde; }"
        "QListWidget::item:selected { background: #3d3d3d; }"
        "QListWidget::item:hover { background: #383838; }"
    );

    connect(m_listWidget, &QListWidget::itemClicked, this, &WikiLinkCompleter::onItemClicked);
}

WikiLinkCompleter::~WikiLinkCompleter()
{
}

void WikiLinkCompleter::setVaultFiles(const QList<QString> &files)
{
    m_vaultFiles = files;
}

void WikiLinkCompleter::showForPosition(const QPoint &pos, const QString &currentText)
{
    m_currentLink = currentText;
    updateList(currentText);

    if (m_listWidget->count() == 0) {
        hide();
        return;
    }

    m_listWidget->setCurrentRow(0);
    adjustSize();
    move(pos);
    show();
}

void WikiLinkCompleter::hide()
{
    QFrame::hide();
}

void WikiLinkCompleter::onItemClicked(QListWidgetItem *item)
{
    Q_UNUSED(item);
    insertSelectedItem();
}

void WikiLinkCompleter::updateList(const QString &filter)
{
    m_listWidget->clear();
    QString filterLower = filter.toLower();

    for (const QString &file : m_vaultFiles) {
        if (file.toLower().contains(filterLower)) {
            auto *item = new QListWidgetItem(file, m_listWidget);
            item->setData(Qt::UserRole, QVariant(file));
        }
    }
}

void WikiLinkCompleter::insertSelectedItem()
{
    QListWidgetItem *currentItem = m_listWidget->currentItem();
    if (currentItem) {
        QString selectedFile = currentItem->data(Qt::UserRole).toString();
        emit linkSelected(selectedFile);
    }
    hide();
}

bool WikiLinkCompleter::eventFilter(QObject *obj, QEvent *event)
{
    if (event->type() == QEvent::KeyPress) {
        auto *keyEvent = static_cast<QKeyEvent *>(event);
        
        if (keyEvent->key() == Qt::Key_Escape) {
            hide();
            return true;
        }
        
        if (keyEvent->key() == Qt::Key_Enter || keyEvent->key() == Qt::Key_Return) {
            insertSelectedItem();
            return true;
        }
        
        if (keyEvent->key() == Qt::Key_Tab) {
            if (m_listWidget->count() > 0) {
                insertSelectedItem();
            }
            return true;
        }
        
        if (keyEvent->key() == Qt::Key_Down) {
            int row = m_listWidget->currentRow();
            if (row < m_listWidget->count() - 1) {
                m_listWidget->setCurrentRow(row + 1);
            }
            return true;
        }
        
        if (keyEvent->key() == Qt::Key_Up) {
            int row = m_listWidget->currentRow();
            if (row > 0) {
                m_listWidget->setCurrentRow(row - 1);
            }
            return true;
        }
    }
    return QFrame::eventFilter(obj, event);
}

void WikiLinkCompleter::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape) {
        hide();
        return;
    }
    QFrame::keyPressEvent(event);
}
