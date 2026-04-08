#include "SidebarExplorer.h"

#include <QComboBox>
#include <QDir>
#include <QFileInfo>
#include <QFileSystemModel>
#include <QHeaderView>
#include <QTreeView>
#include <QVBoxLayout>

SidebarExplorer::SidebarExplorer(QSettings *settings, QWidget *parent)
    : QWidget(parent),
      m_settings(settings),
      m_sortCombo(nullptr),
      m_treeView(nullptr),
      m_fileModel(nullptr)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(4, 4, 4, 4);
    layout->setSpacing(4);

    m_sortCombo = new QComboBox(this);
    m_sortCombo->addItem(QStringLiteral("Name (A-Z)"));
    m_sortCombo->addItem(QStringLiteral("Name (Z-A)"));
    m_sortCombo->addItem(QStringLiteral("Mod Date (Newest)"));
    m_sortCombo->addItem(QStringLiteral("Mod Date (Oldest)"));
    
    int savedSort = m_settings->value(QStringLiteral("ExplorerSortMode"), 0).toInt();
    m_sortCombo->setCurrentIndex(savedSort);
    handleSortModeChanged(savedSort);
    
    layout->addWidget(m_sortCombo);

    m_fileModel = new QFileSystemModel(this);
    m_fileModel->setReadOnly(true);
    m_fileModel->setFilter(QDir::AllDirs | QDir::NoDotAndDotDot | QDir::Files);
    m_fileModel->setNameFilters(QStringList() << QStringLiteral("*.md"));
    m_fileModel->setNameFilterDisables(false);

    m_treeView = new QTreeView(this);
    m_treeView->setModel(m_fileModel);
    m_treeView->setHeaderHidden(true);
    m_treeView->header()->hide();
    m_treeView->setRootIsDecorated(true);
    m_treeView->setExpandsOnDoubleClick(true);
    m_treeView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_treeView->hideColumn(1);
    m_treeView->hideColumn(2);
    m_treeView->hideColumn(3);
    layout->addWidget(m_treeView);

    connect(m_treeView, &QTreeView::clicked,
            this, &SidebarExplorer::handleItemClicked);
    connect(m_sortCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &SidebarExplorer::handleSortModeChanged);
}

void SidebarExplorer::setRootPath(const QString &path)
{
    const QModelIndex rootIndex = m_fileModel->setRootPath(path);
    m_treeView->setRootIndex(rootIndex);
    m_treeView->expand(rootIndex);
}

QString SidebarExplorer::rootPath() const
{
    return m_fileModel->rootPath();
}

void SidebarExplorer::handleItemClicked(const QModelIndex &index)
{
    if (!index.isValid()) {
        return;
    }

    const QFileInfo info = m_fileModel->fileInfo(index);
    if (info.isDir()) {
        if (m_treeView->isExpanded(index)) {
            m_treeView->collapse(index);
        } else {
            m_treeView->expand(index);
        }
        return;
    }

    if (info.suffix().compare(QStringLiteral("md"), Qt::CaseInsensitive) != 0) {
        return;
    }

    emit fileSelected(info.absoluteFilePath());
}

void SidebarExplorer::handleSortModeChanged(int index)
{
    // 0: Name (A-Z)          -> column 0, ascending
    // 1: Name (Z-A)          -> column 0, descending
    // 2: Mod Date (Newest)   -> column 3, descending
    // 3: Mod Date (Oldest)   -> column 3, ascending

    Qt::SortOrder order = Qt::AscendingOrder;
    int column = 0;

    switch (index) {
    case 0:
        column = 0;
        order = Qt::AscendingOrder;
        break;
    case 1:
        column = 0;
        order = Qt::DescendingOrder;
        break;
    case 2:
        column = 3;
        order = Qt::DescendingOrder;
        break;
    case 3:
        column = 3;
        order = Qt::AscendingOrder;
        break;
    default:
        column = 0;
        order = Qt::AscendingOrder;
        break;
    }

    m_treeView->sortByColumn(column, order);
    m_settings->setValue(QStringLiteral("ExplorerSortMode"), index);
}

