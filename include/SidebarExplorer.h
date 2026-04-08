#ifndef SIDEBAR_EXPLORER_H
#define SIDEBAR_EXPLORER_H

#include <QSettings>
#include <QWidget>

class QComboBox;
class QTreeView;
class QFileSystemModel;
class QModelIndex;

class SidebarExplorer : public QWidget
{
    Q_OBJECT

public:
    explicit SidebarExplorer(QSettings *settings, QWidget *parent = nullptr);
    ~SidebarExplorer() override = default;

    void setRootPath(const QString &path);
    QString rootPath() const;

signals:
    void fileSelected(const QString &filePath);

private slots:
    void handleItemClicked(const QModelIndex &index);
    void handleSortModeChanged(int index);

private:
    QSettings *m_settings;
    QComboBox *m_sortCombo;
    QTreeView *m_treeView;
    QFileSystemModel *m_fileModel;
};

#endif // SIDEBAR_EXPLORER_H

