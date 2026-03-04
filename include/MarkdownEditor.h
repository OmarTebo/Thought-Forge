#ifndef MARKDOWNEDITOR_H
#define MARKDOWNEDITOR_H

#include <QMainWindow>
#include <QHash>
#include <QString>

class QSplitter;
class QTextEdit;
class QTextBrowser;
class QFileSystemModel;
class QTreeView;
class QComboBox;
class QVBoxLayout;
class QSettings;
class QModelIndex;
class QUrl;
class QAction;
class QCloseEvent;

class MarkdownEditor : public QMainWindow
{
    Q_OBJECT

public:
    explicit MarkdownEditor(QWidget *parent = nullptr);
    ~MarkdownEditor() override;

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    // File actions
    void newFile();
    void openFile();
    void saveFile();
    void saveFileAs();
    void openFolder();

    // Edit actions
    void undo();
    void redo();
    void cut();
    void copy();
    void paste();
    void selectAll();

    // View actions
    void setEditorOnlyView();
    void setViewerOnlyView();
    void setSplitView();
    void toggleSplitOrientation();
    void toggleExplorerVisibility();

    // Sidebar and sorting
    void onSidebarItemClicked(const QModelIndex &index);
    void onSortModeChanged(int index);

    // Preview and navigation
    void updatePreview();
    void handleLinkClicked(const QUrl &link);

private:
    // UI construction
    void createUi();
    void createMenus();
    void createConnections();

    // File and state helpers
    bool maybeSave();
    bool saveToFile(const QString &filePath);
    void loadFile(const QString &filePath);
    void loadInitialVault();
    void setVaultRoot(const QString &vaultRootPath);
    void updateWindowTitle();

    // Vault engine
    void buildVaultIndex(const QString &vaultRoot);
    QString processObsidianLinks(const QString &rawText) const;

    // UI members
    QSplitter *m_mainSplitter;
    QWidget *m_sidebarWidget;
    QVBoxLayout *m_sidebarLayout;
    QComboBox *m_sortCombo;
    QTreeView *m_treeView;
    QFileSystemModel *m_fileModel;

    QSplitter *m_workspaceSplitter;
    QTextEdit *m_mdEditor;
    QTextBrowser *m_mdViewer;

    // State
    QString m_currentFilePath;
    QString m_currentVaultRoot;
    QSettings *m_settings;
    QHash<QString, QString> m_vaultIndex;
    bool m_explorerVisible;

    // Actions
    QAction *m_actionNew;
    QAction *m_actionOpen;
    QAction *m_actionSave;
    QAction *m_actionSaveAs;
    QAction *m_actionOpenFolder;

    QAction *m_actionUndo;
    QAction *m_actionRedo;
    QAction *m_actionCut;
    QAction *m_actionCopy;
    QAction *m_actionPaste;
    QAction *m_actionSelectAll;

    QAction *m_actionEditorOnly;
    QAction *m_actionViewerOnly;
    QAction *m_actionSplitView;
    QAction *m_actionSwitchSplitOrientation;
    QAction *m_actionToggleExplorer;
};

#endif // MARKDOWNEDITOR_H

