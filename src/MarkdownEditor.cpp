#include "MarkdownEditor.h"
#include <QApplication>
#include <QSplitter>
#include <QTreeView>
#include <QFileSystemModel>
#include <QTextEdit>
#include <QTextBrowser>
#include <QMenuBar>
#include <QStatusBar>
#include <QFileDialog>
#include <QMessageBox>
#include <QFile>
#include <QTextStream>
#include <QStringConverter> // For Qt6 UTF-8 encoding
#include <QDir>
#include <QIcon>
#include <QKeySequence>

MarkdownEditor::MarkdownEditor(QWidget *parent) : QMainWindow(parent) {
    setMinimumSize(1000, 600);
    setWindowIcon(QIcon("thoughtForge.ico"));
    setWindowTitle("Untitled - ThoughtForge");
    setStyleSheet("QWidget { font-size: 18px; }");

    initUI();
    initConfigSignals();
}

void MarkdownEditor::initUI() {
    // Main Splitter acts as the central widget
    mainSplitter = new QSplitter(Qt::Horizontal, this);
    setCentralWidget(mainSplitter);

    // File Explorer
    fileExplorer = new QTreeView(mainSplitter);
    fileModel = new QFileSystemModel(this);
    
    // Start directory logic
    QString currentDir = QCoreApplication::applicationDirPath();
    fileModel->setRootPath(currentDir);
    fileExplorer->setModel(fileModel);
    fileExplorer->setRootIndex(fileModel->index(currentDir));
    fileExplorer->setColumnWidth(0, 250);
    fileExplorer->setStyleSheet("QTreeView { font-size: 14px; }");

    // Filter to show only .md files
    fileModel->setNameFilters(QStringList() << "*.md");
    fileModel->setNameFilterDisables(false);

    // Editor & Viewer Splitter
    editorViewerSplitter = new QSplitter(Qt::Horizontal, mainSplitter);
    mdEditor = new QTextEdit(editorViewerSplitter);
    mdViewer = new QTextBrowser(editorViewerSplitter);
    mdViewer->setOpenExternalLinks(true);

    mainSplitter->addWidget(fileExplorer);
    mainSplitter->addWidget(editorViewerSplitter);

    // Set Initial Splitter Sizes
    mainSplitter->setSizes({200, 800});
    editorViewerSplitter->setSizes({500, 500});

    // Menu Bar & Status Bar Setup
    QMenuBar *menuBar = this->menuBar();
    menuBar->setStyleSheet("QWidget { font-size: 9pt; }");
    statusBar()->setStyleSheet("QWidget { font-size: 9pt; }");

    // === File Menu ===
    QMenu *menuFile = menuBar->addMenu("File");
    
    actionNew = menuFile->addAction("New");
    actionNew->setStatusTip("Create a new entry");
    actionNew->setShortcut(QKeySequence("Ctrl+N"));

    actionOpen = menuFile->addAction("Open");
    actionOpen->setStatusTip("Open an existing entry");
    actionOpen->setShortcut(QKeySequence("Ctrl+O"));

    actionSave = menuFile->addAction("Save");
    actionSave->setStatusTip("Save entry");
    actionSave->setShortcut(QKeySequence("Ctrl+S"));

    actionSaveAs = menuFile->addAction("Save As");
    actionSaveAs->setStatusTip("Save entry as...");
    actionSaveAs->setShortcut(QKeySequence("Ctrl+Shift+S"));

    menuFile->addSeparator();

    actionOpenFolder = menuFile->addAction("Open Folder");
    actionOpenFolder->setStatusTip("Open a new folder in the file explorer");
    actionOpenFolder->setShortcut(QKeySequence("Ctrl+Shift+O"));

    // === View Menu ===
    QMenu *menuView = menuBar->addMenu("View");
    
    actionEditorOnly = menuView->addAction("Editor Only");
    actionEditorOnly->setStatusTip("View Editor Only");
    actionEditorOnly->setShortcut(QKeySequence("Ctrl+1"));

    actionViewerOnly = menuView->addAction("Viewer Only");
    actionViewerOnly->setStatusTip("Viewer Only");
    actionViewerOnly->setShortcut(QKeySequence("Ctrl+2"));

    actionSplitView = menuView->addAction("Split View");
    actionSplitView->setStatusTip("Vertical Split Between Editor and Viewer");
    actionSplitView->setShortcut(QKeySequence("Ctrl+3"));

    actionToggleLayout = menuView->addAction("Switch to Vertical Split");
    actionToggleLayout->setStatusTip("Toggle between horizontal and vertical layouts");
    actionToggleLayout->setShortcut(QKeySequence("Ctrl+R"));

    menuView->addSeparator();

    toggleExplorerAction = menuView->addAction("Toggle Explorer");
    toggleExplorerAction->setShortcut(QKeySequence("Ctrl+E"));

    // === Edit Menu ===
    QMenu *menuEdit = menuBar->addMenu("Edit");
    
    actionUndo = menuEdit->addAction("Undo");
    actionUndo->setShortcut(QKeySequence("Ctrl+Z"));

    actionRedo = menuEdit->addAction("Redo");
    actionRedo->setShortcut(QKeySequence("Ctrl+Shift+Z"));

    menuEdit->addSeparator();

    actionCut = menuEdit->addAction("Cut");
    actionCut->setShortcut(QKeySequence("Ctrl+X"));

    actionCopy = menuEdit->addAction("Copy");
    actionCopy->setShortcut(QKeySequence("Ctrl+C"));

    actionPaste = menuEdit->addAction("Paste");
    actionPaste->setShortcut(QKeySequence("Ctrl+V"));

    menuEdit->addSeparator();

    actionSelectAll = menuEdit->addAction("Select All");
    actionSelectAll->setShortcut(QKeySequence("Ctrl+A"));
}

void MarkdownEditor::initConfigSignals() {
    // Markdown dynamic rendering
    connect(mdEditor, &QTextEdit::textChanged, this, &MarkdownEditor::markdownUpdate);

    // File Actions
    connect(actionNew, &QAction::triggered, this, &MarkdownEditor::newFile);
    connect(actionSave, &QAction::triggered, this, &MarkdownEditor::saveFile);
    connect(actionSaveAs, &QAction::triggered, this, &MarkdownEditor::saveAsFile);
    connect(actionOpen, &QAction::triggered, this, &MarkdownEditor::openFile);
    connect(actionOpenFolder, &QAction::triggered, this, &MarkdownEditor::openFolder);

    // Edit Actions (Connecting directly to QTextEdit built-in slots)
    connect(actionUndo, &QAction::triggered, mdEditor, &QTextEdit::undo);
    connect(actionRedo, &QAction::triggered, mdEditor, &QTextEdit::redo);
    connect(actionCut, &QAction::triggered, mdEditor, &QTextEdit::cut);
    connect(actionCopy, &QAction::triggered, mdEditor, &QTextEdit::copy);
    connect(actionPaste, &QAction::triggered, mdEditor, &QTextEdit::paste);
    connect(actionSelectAll, &QAction::triggered, mdEditor, &QTextEdit::selectAll);

    // View Actions
    connect(actionEditorOnly, &QAction::triggered, this, &MarkdownEditor::showEditorOnly);
    connect(actionViewerOnly, &QAction::triggered, this, &MarkdownEditor::showViewerOnly);
    connect(actionSplitView, &QAction::triggered, this, &MarkdownEditor::showSplitView);
    connect(toggleExplorerAction, &QAction::triggered, this, &MarkdownEditor::toggleFileExplorer);
    connect(actionToggleLayout, &QAction::triggered, this, &MarkdownEditor::toggleLayout);

    // Explorer interaction
    connect(fileExplorer, &QTreeView::doubleClicked, this, &MarkdownEditor::openFileFromExplorer);
}

void MarkdownEditor::toggleLayout() {
    if (editorViewerSplitter->orientation() == Qt::Horizontal) {
        editorViewerSplitter->setOrientation(Qt::Vertical);
        actionToggleLayout->setText("Switch to Horizontal Split");
    } else {
        editorViewerSplitter->setOrientation(Qt::Horizontal);
        actionToggleLayout->setText("Switch to Vertical Split");
    }
    // Re-adjust sizes to 50/50 balance
    editorViewerSplitter->setSizes({500, 500});
}

void MarkdownEditor::openFolder() {
    QString folderPath = QFileDialog::getExistingDirectory(this, "Select Folder", QCoreApplication::applicationDirPath());
    if (!folderPath.isEmpty()) {
        fileModel->setRootPath(folderPath);
        fileExplorer->setRootIndex(fileModel->index(folderPath));
    }
}

void MarkdownEditor::toggleFileExplorer() {
    fileExplorer->setVisible(!fileExplorer->isVisible());
}

void MarkdownEditor::markdownUpdate() {
    // Renders the raw text into the Markdown viewer
    mdViewer->setMarkdown(mdEditor->toPlainText());
}

void MarkdownEditor::newFile() {
    mdEditor->clear();
    mdViewer->clear();
    currentFilePath.clear();
    setWindowTitle("Untitled - ThoughtForge");
}

void MarkdownEditor::saveFile() {
    if (!currentFilePath.isEmpty()) {
        QFile file(currentFilePath);
        if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QTextStream out(&file);
            out.setEncoding(QStringConverter::Utf8);
            out << mdEditor->toPlainText();
            file.close();
            statusBar()->showMessage(QString("File saved: %1").arg(currentFilePath), 3000);
        } else {
            QMessageBox::critical(this, "Error", QString("Failed to save file: %1").arg(file.errorString()));
        }
    } else {
        saveAsFile();
    }
}

void MarkdownEditor::saveAsFile() {
    QString fileName = QFileDialog::getSaveFileName(this, "Save Markdown File", "", "Markdown Files (*.md);;All Files (*)");
    if (!fileName.isEmpty()) {
        if (!fileName.endsWith(".md")) {
            fileName += ".md";
        }
        
        QFile file(fileName);
        if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QTextStream out(&file);
            out.setEncoding(QStringConverter::Utf8);
            out << mdEditor->toPlainText();
            file.close();

            currentFilePath = fileName;
            setWindowTitle(QString("%1 - ThoughtForge").arg(fileName));
            statusBar()->showMessage(QString("File saved successfully: %1").arg(fileName), 3000);
        } else {
            QMessageBox::critical(this, "Error", QString("Failed to save file: %1").arg(file.errorString()));
        }
    }
}

void MarkdownEditor::openFile() {
    QString fileName = QFileDialog::getOpenFileName(this, "Open Markdown File", "", "Markdown Files (*.md);;All Files (*)");
    if (!fileName.isEmpty()) {
        loadFile(fileName);
    }
}

void MarkdownEditor::openFileFromExplorer(const QModelIndex &index) {
    QString filePath = fileModel->filePath(index);
    if (filePath.endsWith(".md")) {
        loadFile(filePath);
    }
}

void MarkdownEditor::loadFile(const QString &filePath) {
    QFile file(filePath);
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&file);
        in.setEncoding(QStringConverter::Utf8);
        QString content = in.readAll();
        file.close();

        mdEditor->setPlainText(content);
        currentFilePath = filePath;
        setWindowTitle(QString("%1 - ThoughtForge").arg(filePath));
        statusBar()->showMessage(QString("File opened: %1").arg(filePath), 3000);
    } else {
        QMessageBox::critical(this, "Error", QString("Failed to open file: %1").arg(file.errorString()));
    }
}

void MarkdownEditor::showEditorOnly() {
    mdEditor->show();
    mdViewer->hide();
}

void MarkdownEditor::showViewerOnly() {
    mdEditor->hide();
    mdViewer->show();
}

void MarkdownEditor::showSplitView() {
    mdEditor->show();
    mdViewer->show();
}