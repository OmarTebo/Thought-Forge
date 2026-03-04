#include "MarkdownEditor.h"

#include <QApplication>
#include <QCloseEvent>
#include <QComboBox>
#include <QDesktopServices>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFileSystemModel>
#include <QHeaderView>
#include <QKeySequence>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QRegularExpression>
#include <QSettings>
#include <QSplitter>
#include <QTextBrowser>
#include <QTextEdit>
#include <QTextStream>
#include <QStringConverter>
#include <QTreeView>
#include <QUrl>
#include <QVBoxLayout>

MarkdownEditor::MarkdownEditor(QWidget *parent)
    : QMainWindow(parent),
      m_mainSplitter(nullptr),
      m_sidebarWidget(nullptr),
      m_sidebarLayout(nullptr),
      m_sortCombo(nullptr),
      m_treeView(nullptr),
      m_fileModel(nullptr),
      m_workspaceSplitter(nullptr),
      m_mdEditor(nullptr),
      m_mdViewer(nullptr),
      m_settings(nullptr),
      m_explorerVisible(true)
{
    m_settings = new QSettings("ThoughtForgeApp", "ThoughtForge", this);

    setMinimumSize(1000, 600);

    createUi();
    createMenus();
    createConnections();
    loadInitialVault();
    updatePreview();
    updateWindowTitle();
}

MarkdownEditor::~MarkdownEditor() = default;

void MarkdownEditor::createUi()
{
    m_mainSplitter = new QSplitter(Qt::Horizontal, this);
    setCentralWidget(m_mainSplitter);

    // Sidebar with layout and sort combo + tree view
    m_sidebarWidget = new QWidget(m_mainSplitter);
    m_sidebarLayout = new QVBoxLayout;
    m_sidebarLayout->setContentsMargins(4, 4, 4, 4);
    m_sidebarLayout->setSpacing(4);
    m_sidebarWidget->setLayout(m_sidebarLayout);

    m_sortCombo = new QComboBox(m_sidebarWidget);
    m_sortCombo->addItem("Name (A-Z)");
    m_sortCombo->addItem("Name (Z-A)");
    m_sortCombo->addItem("Mod Date (Newest)");
    m_sortCombo->addItem("Mod Date (Oldest)");
    m_sidebarLayout->addWidget(m_sortCombo);

    m_fileModel = new QFileSystemModel(this);
    m_fileModel->setReadOnly(true);
    m_fileModel->setFilter(QDir::AllDirs | QDir::NoDotAndDotDot | QDir::Files);
    m_fileModel->setNameFilters(QStringList() << "*.md");
    m_fileModel->setNameFilterDisables(false);

    m_treeView = new QTreeView(m_sidebarWidget);
    m_treeView->setModel(m_fileModel);
    m_treeView->setHeaderHidden(true);
    m_treeView->header()->hide();
    m_treeView->setRootIsDecorated(true);
    m_treeView->setExpandsOnDoubleClick(true);
    m_treeView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_treeView->hideColumn(1);
    m_treeView->hideColumn(2);
    m_treeView->hideColumn(3);
    m_sidebarLayout->addWidget(m_treeView);

    // Workspace splitter with editor and viewer
    m_workspaceSplitter = new QSplitter(Qt::Horizontal, m_mainSplitter);
    m_mdEditor = new QTextEdit(m_workspaceSplitter);
    m_mdViewer = new QTextBrowser(m_workspaceSplitter);

    m_mdViewer->setOpenExternalLinks(false);
    m_mdViewer->setOpenLinks(false);

    QList<int> mainSizes;
    mainSizes << 250 << 750;
    m_mainSplitter->setSizes(mainSizes);

    QList<int> workspaceSizes;
    workspaceSizes << 500 << 500;
    m_workspaceSplitter->setSizes(workspaceSizes);
}

void MarkdownEditor::createMenus()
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

void MarkdownEditor::createConnections()
{
    // File
    connect(m_actionNew, &QAction::triggered, this, &MarkdownEditor::newFile);
    connect(m_actionOpen, &QAction::triggered, this, &MarkdownEditor::openFile);
    connect(m_actionSave, &QAction::triggered, this, &MarkdownEditor::saveFile);
    connect(m_actionSaveAs, &QAction::triggered, this, &MarkdownEditor::saveFileAs);
    connect(m_actionOpenFolder, &QAction::triggered, this, &MarkdownEditor::openFolder);

    // Edit
    connect(m_actionUndo, &QAction::triggered, this, &MarkdownEditor::undo);
    connect(m_actionRedo, &QAction::triggered, this, &MarkdownEditor::redo);
    connect(m_actionCut, &QAction::triggered, this, &MarkdownEditor::cut);
    connect(m_actionCopy, &QAction::triggered, this, &MarkdownEditor::copy);
    connect(m_actionPaste, &QAction::triggered, this, &MarkdownEditor::paste);
    connect(m_actionSelectAll, &QAction::triggered, this, &MarkdownEditor::selectAll);

    // View
    connect(m_actionEditorOnly, &QAction::triggered, this, &MarkdownEditor::setEditorOnlyView);
    connect(m_actionViewerOnly, &QAction::triggered, this, &MarkdownEditor::setViewerOnlyView);
    connect(m_actionSplitView, &QAction::triggered, this, &MarkdownEditor::setSplitView);
    connect(m_actionSwitchSplitOrientation, &QAction::triggered, this, &MarkdownEditor::toggleSplitOrientation);
    connect(m_actionToggleExplorer, &QAction::triggered, this, &MarkdownEditor::toggleExplorerVisibility);

    // Sidebar and sorting
    connect(m_treeView, &QTreeView::clicked, this, &MarkdownEditor::onSidebarItemClicked);
    connect(m_sortCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MarkdownEditor::onSortModeChanged);

    // Live preview
    connect(m_mdEditor, &QTextEdit::textChanged, this, &MarkdownEditor::updatePreview);

    // Navigation from viewer
    connect(m_mdViewer, &QTextBrowser::anchorClicked,
            this, &MarkdownEditor::handleLinkClicked);
}

void MarkdownEditor::loadInitialVault()
{
    QString lastFolder = m_settings->value("LastOpenedFolder").toString();
    if (lastFolder.isEmpty() || !QDir(lastFolder).exists()) {
        lastFolder = QDir::homePath();
    }
    setVaultRoot(lastFolder);
}

void MarkdownEditor::setVaultRoot(const QString &vaultRootPath)
{
    m_currentVaultRoot = vaultRootPath;

    QModelIndex rootIndex = m_fileModel->setRootPath(m_currentVaultRoot);
    m_treeView->setRootIndex(rootIndex);
    m_treeView->expand(rootIndex);

    m_settings->setValue("LastOpenedFolder", m_currentVaultRoot);

    buildVaultIndex(m_currentVaultRoot);
}

void MarkdownEditor::buildVaultIndex(const QString &vaultRoot)
{
    m_vaultIndex.clear();

    QDirIterator it(vaultRoot,
                    QDir::Files | QDir::NoSymLinks,
                    QDirIterator::Subdirectories);
    while (it.hasNext()) {
        it.next();
        const QFileInfo info = it.fileInfo();
        const QString absPath = info.absoluteFilePath();
        const QString fileName = info.fileName();

        // Map full file name
        m_vaultIndex.insert(fileName, absPath);

        // Map base name for .md files
        if (info.suffix().compare("md", Qt::CaseInsensitive) == 0) {
            const QString baseName = info.completeBaseName();
            m_vaultIndex.insert(baseName, absPath);
        }
    }
}

QString MarkdownEditor::processObsidianLinks(const QString &rawText) const
{
    QString text = rawText;

    // Images: ![[target]]
    {
        QRegularExpression imageRegex(QStringLiteral("!\\[\\[(.*?)\\]\\]"));
        QRegularExpressionMatchIterator it = imageRegex.globalMatch(text);

        QString result;
        int lastPos = 0;

        while (it.hasNext()) {
            QRegularExpressionMatch match = it.next();
            int start = match.capturedStart(0);
            int end = match.capturedEnd(0);
            QString inner = match.captured(1).trimmed();

            QString targetPath = m_vaultIndex.value(inner);
            if (targetPath.isEmpty()) {
                continue;
            }

            QUrl url = QUrl::fromLocalFile(targetPath);
            QString markdownImage = QStringLiteral("![%1](%2)").arg(inner, url.toString().replace(" ", "%20"));

            result += text.mid(lastPos, start - lastPos);
            result += markdownImage;
            lastPos = end;
        }

        if (lastPos > 0) {
            result += text.mid(lastPos);
            text = result;
        }
    }

    // Notes: [[Note]] or [[Note|Alias]], ignoring images via negative lookbehind
    {
        QRegularExpression noteRegex(QStringLiteral("(?<!!)\\[\\[(.*?)\\]\\]"));
        QRegularExpressionMatchIterator it = noteRegex.globalMatch(text);

        QString result;
        int lastPos = 0;

        while (it.hasNext()) {
            QRegularExpressionMatch match = it.next();
            int start = match.capturedStart(0);
            int end = match.capturedEnd(0);
            QString inner = match.captured(1).trimmed();

            QString targetName;
            QString alias;

            const int pipeIndex = inner.indexOf('|');
            if (pipeIndex >= 0) {
                targetName = inner.left(pipeIndex).trimmed();
                alias = inner.mid(pipeIndex + 1).trimmed();
            } else {
                targetName = inner;
                alias = inner;
            }

            QString targetPath = m_vaultIndex.value(targetName);
            if (targetPath.isEmpty()) {
                continue;
            }

            QUrl url = QUrl::fromLocalFile(targetPath);
            QString markdownLink = QStringLiteral("[%1](%2)").arg(alias, url.toString().replace(" ", "%20"));

            result += text.mid(lastPos, start - lastPos);
            result += markdownLink;
            lastPos = end;
        }

        if (lastPos > 0) {
            result += text.mid(lastPos);
            text = result;
        }
    }

    return text;
}

void MarkdownEditor::updatePreview()
{
    const QString rawText = m_mdEditor->toPlainText();
    const QString processed = processObsidianLinks(rawText);
    m_mdViewer->setMarkdown(processed);
}

void MarkdownEditor::handleLinkClicked(const QUrl &link)
{
    if (link.isLocalFile()) {
        const QString localPath = link.toLocalFile();
        QFileInfo info(localPath);
        if (info.suffix().compare("md", Qt::CaseInsensitive) == 0) {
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

bool MarkdownEditor::maybeSave()
{
    if (!m_mdEditor->document()->isModified()) {
        return true;
    }

    QMessageBox::StandardButton ret = QMessageBox::warning(
        this,
        tr("Unsaved Changes"),
        tr("The document has been modified.\nDo you want to save your changes?"),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,
        QMessageBox::Save);

    if (ret == QMessageBox::Save) {
        saveFile();
        return !m_mdEditor->document()->isModified();
    } else if (ret == QMessageBox::Cancel) {
        return false;
    }

    return true;
}

void MarkdownEditor::newFile()
{
    if (!maybeSave()) {
        return;
    }

    m_mdEditor->clear();
    m_mdEditor->document()->setModified(false);
    m_currentFilePath.clear();
    updatePreview();
    updateWindowTitle();
}

void MarkdownEditor::openFile()
{
    if (!maybeSave()) {
        return;
    }

    QString startDir = m_currentVaultRoot.isEmpty()
                           ? QDir::homePath()
                           : m_currentVaultRoot;

    QString filePath = QFileDialog::getOpenFileName(
        this,
        tr("Open Markdown File"),
        startDir,
        tr("Markdown Files (*.md);;All Files (*)"));

    if (filePath.isEmpty()) {
        return;
    }

    loadFile(filePath);
}

void MarkdownEditor::saveFile()
{
    if (m_currentFilePath.isEmpty()) {
        saveFileAs();
        return;
    }

    saveToFile(m_currentFilePath);
}

void MarkdownEditor::saveFileAs()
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

    if (!filePath.endsWith(".md", Qt::CaseInsensitive)) {
        filePath += ".md";
    }

    if (saveToFile(filePath)) {
        m_currentFilePath = filePath;
        updateWindowTitle();

        if (!m_currentVaultRoot.isEmpty() &&
            filePath.startsWith(m_currentVaultRoot)) {
            buildVaultIndex(m_currentVaultRoot);
        }
    }
}

bool MarkdownEditor::saveToFile(const QString &filePath)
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
    out << m_mdEditor->toPlainText();
    file.close();

    m_mdEditor->document()->setModified(false);
    return true;
}

void MarkdownEditor::loadFile(const QString &filePath)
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

    m_mdEditor->setPlainText(text);
    m_mdEditor->document()->setModified(false);
    m_currentFilePath = filePath;
    updatePreview();
    updateWindowTitle();
}

void MarkdownEditor::openFolder()
{
    if (!maybeSave()) {
        return;
    }

    QString startDir = m_currentVaultRoot.isEmpty()
                           ? QDir::homePath()
                           : m_currentVaultRoot;

    QString dirPath = QFileDialog::getExistingDirectory(
        this,
        tr("Open Folder"),
        startDir,
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);

    if (dirPath.isEmpty()) {
        return;
    }

    setVaultRoot(dirPath);
}

void MarkdownEditor::undo()
{
    m_mdEditor->undo();
}

void MarkdownEditor::redo()
{
    m_mdEditor->redo();
}

void MarkdownEditor::cut()
{
    m_mdEditor->cut();
}

void MarkdownEditor::copy()
{
    m_mdEditor->copy();
}

void MarkdownEditor::paste()
{
    m_mdEditor->paste();
}

void MarkdownEditor::selectAll()
{
    m_mdEditor->selectAll();
}

void MarkdownEditor::setEditorOnlyView()
{
    m_mdEditor->show();
    m_mdViewer->hide();
}

void MarkdownEditor::setViewerOnlyView()
{
    m_mdEditor->hide();
    m_mdViewer->show();
}

void MarkdownEditor::setSplitView()
{
    m_mdEditor->show();
    m_mdViewer->show();
}

void MarkdownEditor::toggleSplitOrientation()
{
    if (m_workspaceSplitter->orientation() == Qt::Horizontal) {
        m_workspaceSplitter->setOrientation(Qt::Vertical);
    } else {
        m_workspaceSplitter->setOrientation(Qt::Horizontal);
    }
}

void MarkdownEditor::toggleExplorerVisibility()
{
    m_explorerVisible = !m_explorerVisible;
    m_sidebarWidget->setVisible(m_explorerVisible);
}

void MarkdownEditor::onSidebarItemClicked(const QModelIndex &index)
{
    if (!index.isValid()) {
        return;
    }

    QFileInfo info = m_fileModel->fileInfo(index);
    if (info.isDir()) {
        if (m_treeView->isExpanded(index)) {
            m_treeView->collapse(index);
        } else {
            m_treeView->expand(index);
        }
        return;
    }

    if (info.suffix().compare("md", Qt::CaseInsensitive) != 0) {
        return;
    }

    if (!maybeSave()) {
        return;
    }

    loadFile(info.absoluteFilePath());
}

void MarkdownEditor::onSortModeChanged(int index)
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
}

void MarkdownEditor::updateWindowTitle()
{
    QString title = "ThoughtForge";
    if (!m_currentFilePath.isEmpty()) {
        QFileInfo info(m_currentFilePath);
        title = info.fileName() + " - " + title;
    }
    if (m_mdEditor->document()->isModified()) {
        title = "*" + title;
    }
    setWindowTitle(title);
}

void MarkdownEditor::closeEvent(QCloseEvent *event)
{
    if (maybeSave()) {
        event->accept();
    } else {
        event->ignore();
    }
}
