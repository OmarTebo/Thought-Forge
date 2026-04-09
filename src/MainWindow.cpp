#include "MainWindow.h"

#include "SidebarExplorer.h"
#include "VaultEngine.h"
#include "WorkspaceArea.h"

#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QKeySequence>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QSettings>
#include <QSplitter>
#include <QTextBrowser>
#include <QTextDocument>
#include <QTextEdit>
#include <QTextStream>
#include <QStringConverter>
#include <QToolBar>
#include <QUrl>
#include <QIcon>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
      m_mainSplitter(nullptr),
      m_sidebar(nullptr),
      m_workspace(nullptr),
      m_vaultEngine(new VaultEngine),
      m_settings(new QSettings(QStringLiteral("ThoughtForgeApp"),
                               QStringLiteral("ThoughtForge"),
                               this)),
      m_explorerVisible(true),
      m_navIndex(-1),
      m_actionNew(nullptr),
      m_actionOpen(nullptr),
      m_actionSave(nullptr),
      m_actionSaveAs(nullptr),
      m_actionOpenFolder(nullptr),
      m_actionUndo(nullptr),
      m_actionRedo(nullptr),
      m_actionCut(nullptr),
      m_actionCopy(nullptr),
      m_actionPaste(nullptr),
      m_actionSelectAll(nullptr),
      m_actionEditorOnly(nullptr),
      m_actionViewerOnly(nullptr),
      m_actionSplitView(nullptr),
      m_actionSwitchSplitOrientation(nullptr),
      m_actionToggleExplorer(nullptr),
      m_actionBack(nullptr),
      m_actionForward(nullptr)
{
    setMinimumSize(1000, 600);

    createUi();
    createMenus();
    createConnections();
    loadInitialVault();
    updatePreview();
    updateWindowTitle();
    updateNavigationButtons();
    setWindowIcon(QIcon(QStringLiteral("thoughtforge.ico")));
}

MainWindow::~MainWindow()
{
    delete m_vaultEngine;
}

void MainWindow::createUi()
{
    m_mainSplitter = new QSplitter(Qt::Horizontal, this);
    setCentralWidget(m_mainSplitter);

    m_sidebar = new SidebarExplorer(m_settings, m_mainSplitter);
    m_workspace = new WorkspaceArea(Qt::Horizontal, m_mainSplitter);
    m_workspace->setTitles(tr("Editor"), tr("Preview"));
    m_workspace->setFileTitles(QStringLiteral("Untitled"));

    QList<int> sizes;
    sizes << 250 << 750;
    m_mainSplitter->setSizes(sizes);

    QToolBar *navBar = addToolBar(tr("Navigation"));
    navBar->setMovable(false);
    navBar->setIconSize(QSize(20, 20));

    m_actionBack = navBar->addAction(tr("<- Back"));
    m_actionBack->setShortcut(QKeySequence(Qt::ALT | Qt::Key_Left));
    m_actionBack->setEnabled(false);

    m_actionForward = navBar->addAction(tr("Forward ->"));
    m_actionForward->setShortcut(QKeySequence(Qt::ALT | Qt::Key_Right));
    m_actionForward->setEnabled(false);
}

void MainWindow::createMenus()
{
    QMenuBar *bar = menuBar();

    // File menu
    QMenu *fileMenu = bar->addMenu(tr("&File"));

    m_actionNew = fileMenu->addAction(tr("&New"));
    m_actionNew->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_N));

    m_actionOpen = fileMenu->addAction(tr("&Open..."));
    m_actionOpen->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_O));

    m_actionSave = fileMenu->addAction(tr("&Save"));
    m_actionSave->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_S));

    m_actionSaveAs = fileMenu->addAction(tr("Save &As..."));
    m_actionSaveAs->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_S));

    fileMenu->addSeparator();

    m_actionOpenFolder = fileMenu->addAction(tr("Open &Folder..."));
    m_actionOpenFolder->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_O));

    // Edit menu
    QMenu *editMenu = bar->addMenu(tr("&Edit"));

    m_actionUndo = editMenu->addAction(tr("&Undo"));
    m_actionUndo->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_Z));

    m_actionRedo = editMenu->addAction(tr("&Redo"));
    m_actionRedo->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Z));

    editMenu->addSeparator();

    m_actionCut = editMenu->addAction(tr("Cu&t"));
    m_actionCut->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_X));

    m_actionCopy = editMenu->addAction(tr("&Copy"));
    m_actionCopy->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_C));

    m_actionPaste = editMenu->addAction(tr("&Paste"));
    m_actionPaste->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_V));

    editMenu->addSeparator();

    m_actionSelectAll = editMenu->addAction(tr("Select &All"));
    m_actionSelectAll->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_A));

    // View menu
    QMenu *viewMenu = bar->addMenu(tr("&View"));

    m_actionEditorOnly = viewMenu->addAction(tr("Editor Only"));
    m_actionEditorOnly->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_1));

    m_actionViewerOnly = viewMenu->addAction(tr("Viewer Only"));
    m_actionViewerOnly->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_2));

    m_actionSplitView = viewMenu->addAction(tr("Split View"));
    m_actionSplitView->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_3));

    viewMenu->addSeparator();

    m_actionSwitchSplitOrientation = viewMenu->addAction(tr("Switch Split Orientation"));
    m_actionSwitchSplitOrientation->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_R));

    m_actionToggleExplorer = viewMenu->addAction(tr("Toggle Explorer"));
    m_actionToggleExplorer->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_E));
}

void MainWindow::createConnections()
{
    // File
    connect(m_actionNew, &QAction::triggered, this, &MainWindow::newFile);
    connect(m_actionOpen, &QAction::triggered, this, &MainWindow::openFile);
    connect(m_actionSave, &QAction::triggered, this, &MainWindow::saveFile);
    connect(m_actionSaveAs, &QAction::triggered, this, &MainWindow::saveFileAs);
    connect(m_actionOpenFolder, &QAction::triggered, this, &MainWindow::openFolder);

    // Edit
    connect(m_actionUndo, &QAction::triggered, this, &MainWindow::undo);
    connect(m_actionRedo, &QAction::triggered, this, &MainWindow::redo);
    connect(m_actionCut, &QAction::triggered, this, &MainWindow::cut);
    connect(m_actionCopy, &QAction::triggered, this, &MainWindow::copy);
    connect(m_actionPaste, &QAction::triggered, this, &MainWindow::paste);
    connect(m_actionSelectAll, &QAction::triggered, this, &MainWindow::selectAll);

    // View
    connect(m_actionEditorOnly, &QAction::triggered, this, &MainWindow::setEditorOnlyView);
    connect(m_actionViewerOnly, &QAction::triggered, this, &MainWindow::setViewerOnlyView);
    connect(m_actionSplitView, &QAction::triggered, this, &MainWindow::setSplitView);
    connect(m_actionSwitchSplitOrientation, &QAction::triggered, this, &MainWindow::toggleSplitOrientation);
    connect(m_actionToggleExplorer, &QAction::triggered, this, &MainWindow::toggleExplorerVisibility);

    // Modules
    connect(m_sidebar, &SidebarExplorer::fileSelected,
            this, &MainWindow::onFileSelected);
    connect(m_workspace, &WorkspaceArea::editorTextChanged,
            this, &MainWindow::onEditorTextChanged);
    connect(m_workspace, &WorkspaceArea::linkClicked,
            this, &MainWindow::handleLinkClicked);

    // Navigation
    connect(m_actionBack, &QAction::triggered, this, &MainWindow::navigateBack);
    connect(m_actionForward, &QAction::triggered, this, &MainWindow::navigateForward);
}

void MainWindow::loadInitialVault()
{
    QString lastFolder = m_settings->value(QStringLiteral("LastOpenedFolder")).toString();
    if (lastFolder.isEmpty() || !QDir(lastFolder).exists()) {
        lastFolder = QDir::homePath();
    }
    setVaultRoot(lastFolder);
}

void MainWindow::setVaultRoot(const QString &vaultRootPath)
{
    m_currentVaultRoot = vaultRootPath;
    m_sidebar->setRootPath(m_currentVaultRoot);

    m_settings->setValue(QStringLiteral("LastOpenedFolder"), m_currentVaultRoot);

    m_vaultEngine->buildVaultIndex(m_currentVaultRoot);
    m_workspace->setVaultFiles(m_vaultEngine->noteNames());
}

void MainWindow::updatePreview()
{
    const QString rawText = m_workspace->editorText();
    const QString withLinks = m_vaultEngine->processObsidianLinks(rawText);
    const QString withMath = m_vaultEngine->processLatexMath(withLinks);
    m_workspace->setProcessedMarkdown(withMath);
}

void MainWindow::updateWindowTitle()
{
    QString title = QStringLiteral("ThoughtForge");
    if (!m_currentFilePath.isEmpty()) {
        QFileInfo info(m_currentFilePath);
        title = info.fileName() + QStringLiteral(" - ") + title;
    }
    if (m_workspace->editor()->document()->isModified()) {
        title = QStringLiteral("*") + title;
    }
    setWindowTitle(title);
}

bool MainWindow::maybeSave()
{
    if (!m_workspace->editor()->document()->isModified()) {
        return true;
    }

    const QMessageBox::StandardButton ret = QMessageBox::warning(
        this,
        tr("Unsaved Changes"),
        tr("The document has been modified.\nDo you want to save your changes?"),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,
        QMessageBox::Save);

    if (ret == QMessageBox::Save) {
        saveFile();
        return !m_workspace->editor()->document()->isModified();
    }
    if (ret == QMessageBox::Cancel) {
        return false;
    }

    return true;
}

void MainWindow::newFile()
{
    if (!maybeSave()) {
        return;
    }

    m_workspace->clearEditor();
    m_workspace->editor()->document()->setModified(false);
    m_currentFilePath.clear();
    m_workspace->setFileTitles(QStringLiteral("Untitled"));
    updatePreview();
    updateWindowTitle();
}

void MainWindow::openFile()
{
    if (!maybeSave()) {
        return;
    }

    const QString startDir = m_currentVaultRoot.isEmpty()
                                 ? QDir::homePath()
                                 : m_currentVaultRoot;

    const QString filePath = QFileDialog::getOpenFileName(
        this,
        tr("Open Markdown File"),
        startDir,
        tr("Markdown Files (*.md);;All Files (*)"));

    if (filePath.isEmpty()) {
        return;
    }

    loadFile(filePath);
}

void MainWindow::saveFile()
{
    if (m_currentFilePath.isEmpty()) {
        saveFileAs();
        return;
    }

    if (saveToFile(m_currentFilePath)) {
        updateWindowTitle();
    }
}

void MainWindow::saveFileAs()
{
    QString startDir;
    if (!m_currentFilePath.isEmpty()) {
        startDir = QFileInfo(m_currentFilePath).absolutePath();
    } else if (!m_currentVaultRoot.isEmpty()) {
        startDir = m_currentVaultRoot;
    } else {
        startDir = QDir::homePath();
    }

    QString filePath = QFileDialog::getSaveFileName(
        this,
        tr("Save Markdown File As"),
        startDir,
        tr("Markdown Files (*.md);;All Files (*)"));

    if (filePath.isEmpty()) {
        return;
    }

    if (!filePath.endsWith(QStringLiteral(".md"), Qt::CaseInsensitive)) {
        filePath += QStringLiteral(".md");
    }

    if (saveToFile(filePath)) {
        m_currentFilePath = filePath;
        const QFileInfo info(filePath);
        m_workspace->setFileTitles(info.fileName());
        updateWindowTitle();

        if (!m_currentVaultRoot.isEmpty() &&
            filePath.startsWith(m_currentVaultRoot)) {
            m_vaultEngine->buildVaultIndex(m_currentVaultRoot);
        }
    }
}

bool MainWindow::saveToFile(const QString &filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        QMessageBox::warning(this,
                             tr("Error"),
                             tr("Cannot write file:\n%1").arg(filePath));
        return false;
    }

    QTextStream out(&file);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    out.setEncoding(QStringConverter::Utf8);
#else
    out.setCodec("UTF-8");
#endif
    out << m_workspace->editorText();
    file.close();

    m_workspace->editor()->document()->setModified(false);
    return true;
}

void MainWindow::loadFile(const QString &filePath)
{
    if (filePath.isEmpty()) {
        return;
    }

    if (!m_currentFilePath.isEmpty()) {
        m_navHistory.resize(m_navIndex + 1);
        m_navHistory.append(filePath);
        m_navIndex = m_navHistory.size() - 1;
    } else {
        m_navHistory.clear();
        m_navHistory.append(filePath);
        m_navIndex = 0;
    }
    updateNavigationButtons();

    internalLoadFile(filePath);
}

void MainWindow::internalLoadFile(const QString &filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this,
                             tr("Error"),
                             tr("Cannot read file:\n%1").arg(filePath));
        return;
    }

    QTextStream in(&file);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    in.setEncoding(QStringConverter::Utf8);
#else
    in.setCodec("UTF-8");
#endif
    const QString text = in.readAll();
    file.close();

    m_workspace->setEditorText(text);
    m_workspace->editor()->document()->setModified(false);
    m_currentFilePath = filePath;
    const QFileInfo info(filePath);
    m_workspace->setFileTitles(info.fileName());
    updatePreview();
    updateWindowTitle();
}

void MainWindow::openFolder()
{
    if (!maybeSave()) {
        return;
    }

    const QString startDir = m_currentVaultRoot.isEmpty()
                                 ? QDir::homePath()
                                 : m_currentVaultRoot;

    const QString dirPath = QFileDialog::getExistingDirectory(
        this,
        tr("Open Folder"),
        startDir,
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);

    if (dirPath.isEmpty()) {
        return;
    }

    setVaultRoot(dirPath);
}

void MainWindow::undo()
{
    m_workspace->editor()->undo();
}

void MainWindow::redo()
{
    m_workspace->editor()->redo();
}

void MainWindow::cut()
{
    m_workspace->editor()->cut();
}

void MainWindow::copy()
{
    m_workspace->editor()->copy();
}

void MainWindow::paste()
{
    m_workspace->editor()->paste();
}

void MainWindow::selectAll()
{
    m_workspace->editor()->selectAll();
}

void MainWindow::setEditorOnlyView()
{
    m_workspace->showEditorOnly();
}

void MainWindow::setViewerOnlyView()
{
    m_workspace->showViewerOnly();
}

void MainWindow::setSplitView()
{
    m_workspace->showSplitView();
}

void MainWindow::toggleSplitOrientation()
{
    if (m_workspace->orientation() == Qt::Horizontal) {
        m_workspace->setOrientation(Qt::Vertical);
    } else {
        m_workspace->setOrientation(Qt::Horizontal);
    }
}

void MainWindow::toggleExplorerVisibility()
{
    m_explorerVisible = !m_explorerVisible;
    m_sidebar->setVisible(m_explorerVisible);
}

void MainWindow::onFileSelected(const QString &filePath)
{
    if (!maybeSave()) {
        return;
    }

    loadFile(filePath);
}

void MainWindow::navigateBack()
{
    if (m_navIndex > 0) {
        m_navIndex--;
        internalLoadFile(m_navHistory.at(m_navIndex));
        updateNavigationButtons();
    }
}

void MainWindow::navigateForward()
{
    if (m_navIndex < m_navHistory.size() - 1) {
        m_navIndex++;
        internalLoadFile(m_navHistory.at(m_navIndex));
        updateNavigationButtons();
    }
}

void MainWindow::updateNavigationButtons()
{
    m_actionBack->setEnabled(m_navIndex > 0);
    m_actionForward->setEnabled(m_navIndex < m_navHistory.size() - 1);
}

void MainWindow::onEditorTextChanged()
{
    updatePreview();
    updateWindowTitle();
}

void MainWindow::handleLinkClicked(const QUrl &link)
{
    if (link.isLocalFile()) {
        const QString localPath = link.toLocalFile();
        const QFileInfo info(localPath);
        if (info.suffix().compare(QStringLiteral("md"), Qt::CaseInsensitive) == 0) {
            if (!maybeSave()) {
                return;
            }
            loadFile(localPath);
            return;
        }

        QDesktopServices::openUrl(link);
        return;
    }

    QDesktopServices::openUrl(link);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (maybeSave()) {
        event->accept();
    } else {
        event->ignore();
    }
}

