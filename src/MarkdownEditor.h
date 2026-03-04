#pragma once

#include <QMainWindow>
#include <QString>

// Forward declarations to speed up compilation
class QTextEdit;
class QTextBrowser;
class QTreeView;
class QFileSystemModel;
class QSplitter;
class QAction;

class MarkdownEditor : public QMainWindow {
    Q_OBJECT

public:
    explicit MarkdownEditor(QWidget *parent = nullptr);
    ~MarkdownEditor() = default;

private slots:
    void initUI();
    void initConfigSignals();
    
    // Layout and View Slots
    void toggleLayout();
    void openFolder();
    void toggleFileExplorer();
    void markdownUpdate();
    void showEditorOnly();
    void showViewerOnly();
    void showSplitView();

    // File Operations
    void newFile();
    void saveFile();
    void saveAsFile();
    void openFile();
    void openFileFromExplorer(const QModelIndex &index);
    void loadFile(const QString &filePath);

private:
    QString currentFilePath;

    // UI Elements
    QSplitter *mainSplitter;
    QSplitter *editorViewerSplitter;
    QTreeView *fileExplorer;
    QFileSystemModel *fileModel;
    QTextEdit *mdEditor;
    QTextBrowser *mdViewer;

    // Actions
    QAction *actionNew;
    QAction *actionOpen;
    QAction *actionSave;
    QAction *actionSaveAs;
    QAction *actionOpenFolder;

    QAction *actionEditorOnly;
    QAction *actionViewerOnly;
    QAction *actionSplitView;
    QAction *toggleExplorerAction;
    QAction *actionToggleLayout;

    QAction *actionUndo;
    QAction *actionRedo;
    QAction *actionCut;
    QAction *actionCopy;
    QAction *actionPaste;
    QAction *actionSelectAll;
};