#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>

class QCloseEvent;
class QAction;
class QSettings;
class QSplitter;
class QUrl;

class SidebarExplorer;
class WorkspaceArea;
class VaultEngine;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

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

    // Reactions
    void onFileSelected(const QString &filePath);
    void onEditorTextChanged();
    void handleLinkClicked(const QUrl &link);

private:
    void createUi();
    void createMenus();
    void createConnections();

    bool maybeSave();
    bool saveToFile(const QString &filePath);
    void loadFile(const QString &filePath);

    void loadInitialVault();
    void setVaultRoot(const QString &vaultRootPath);
    void updatePreview();
    void updateWindowTitle();

    QSplitter *m_mainSplitter;
    SidebarExplorer *m_sidebar;
    WorkspaceArea *m_workspace;

    VaultEngine *m_vaultEngine;
    QSettings *m_settings;

    QString m_currentFilePath;
    QString m_currentVaultRoot;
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

#endif // MAINWINDOW_H

