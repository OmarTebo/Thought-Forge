#include "WorkspaceArea.h"

#include "WikiLinkCompleter.h"

#include <QApplication>
#include <QDir>
#include <QFont>
#include <QKeyEvent>
#include <QLabel>
#include <QPoint>
#include <QSignalBlocker>
#include <QTextBlock>
#include <QTextEdit>
#include <QTextCursor>
#include <QVBoxLayout>
#include <QTextBrowser>

namespace {
qreal scrollPos = 0;
}

WorkspaceArea::WorkspaceArea(Qt::Orientation orientation, QWidget *parent)
    : QSplitter(orientation, parent),
      m_editorLabel(nullptr),
      m_viewerLabel(nullptr),
      m_editorTitle(nullptr),
      m_viewerTitle(nullptr),
      m_editor(nullptr),
      m_viewer(nullptr),
      m_completer(nullptr)
{
    QFont baseFont(QStringLiteral("Segoe UI"), 11);

    auto *editorContainer = new QWidget(this);
    auto *editorLayout = new QVBoxLayout(editorContainer);
    editorLayout->setContentsMargins(4, 4, 4, 4);
    editorLayout->setSpacing(4);

    m_editorLabel = new QLabel(tr("Editor"), editorContainer);
    m_editorTitle = new QLabel(QStringLiteral("Untitled"), editorContainer);
    m_editorTitle->setStyleSheet(
        QStringLiteral("font-size: 16px; font-weight: bold; color: #888; padding: 5px 10px;"));

    m_editor = new QTextEdit(editorContainer);
    m_editor->setFont(baseFont);
    m_editor->setStyleSheet(
        QStringLiteral("QTextEdit { padding: 5px; border: none; color: #dcddde; }"));

    editorLayout->addWidget(m_editorLabel);
    editorLayout->addWidget(m_editorTitle);
    editorLayout->addWidget(m_editor);

    auto *viewerContainer = new QWidget(this);
    auto *viewerLayout = new QVBoxLayout(viewerContainer);
    viewerLayout->setContentsMargins(4, 4, 4, 4);
    viewerLayout->setSpacing(4);

    m_viewerLabel = new QLabel(tr("Preview"), viewerContainer);
    m_viewerTitle = new QLabel(QStringLiteral("Untitled"), viewerContainer);
    m_viewerTitle->setStyleSheet(
        QStringLiteral("font-size: 16px; font-weight: bold; color: #888; padding: 5px 10px;"));

    m_viewer = new QTextBrowser(viewerContainer);
    m_viewer->setMinimumSize(200, 200);
    m_viewer->setStyleSheet(
        QStringLiteral("QTextBrowser { padding: 10px; background: #1e1e1e; color: #dcddde; }"));
    m_viewer->setOpenExternalLinks(true);

    viewerLayout->addWidget(m_viewerLabel);
    viewerLayout->addWidget(m_viewerTitle);
    viewerLayout->addWidget(m_viewer);

    addWidget(editorContainer);
    addWidget(viewerContainer);

    QList<int> sizes;
    sizes << 500 << 500;
    setSizes(sizes);

    m_completer = new WikiLinkCompleter(nullptr);
    m_editor->installEventFilter(this);

    connect(m_editor, &QTextEdit::textChanged,
            this, &WorkspaceArea::editorTextChanged);
    connect(m_completer, &WikiLinkCompleter::linkSelected,
            this, &WorkspaceArea::onLinkSelected);
}

WorkspaceArea::~WorkspaceArea()
{
    delete m_completer;
}

QString WorkspaceArea::editorText() const
{
    return m_editor->toPlainText();
}

void WorkspaceArea::setEditorText(const QString &text)
{
    const QSignalBlocker blocker(m_editor);
    m_editor->setPlainText(text);

    QTextCursor cursor(m_editor->document());
    cursor.beginEditBlock();

    QTextBlockFormat fmt;
    fmt.setLineHeight(120, QTextBlockFormat::ProportionalHeight);
    fmt.setBottomMargin(4);

    QTextDocument *doc = m_editor->document();
    for (QTextBlock block = doc->begin(); block != doc->end(); block = block.next()) {
        QTextCursor blockCursor(block);
        blockCursor.setBlockFormat(fmt);
    }

    cursor.endEditBlock();
}

void WorkspaceArea::setTitles(const QString &editorTitle, const QString &viewerTitle)
{
    m_editorLabel->setText(editorTitle);
    m_viewerLabel->setText(viewerTitle);
}

void WorkspaceArea::setFileTitles(const QString &fileName)
{
    if (m_editorTitle) {
        m_editorTitle->setText(fileName);
    }
    if (m_viewerTitle) {
        m_viewerTitle->setText(fileName);
    }
}

void WorkspaceArea::setProcessedMarkdown(const QString &markdown)
{
    if (m_viewer) {
        m_viewer->setMarkdown(markdown);
    }
}

QTextEdit *WorkspaceArea::editor() const
{
    return m_editor;
}

QTextBrowser *WorkspaceArea::viewer() const
{
    return m_viewer;
}

void WorkspaceArea::clearEditor()
{
    setEditorText(QString());
}

void WorkspaceArea::showEditorOnly()
{
    if (QWidget *editorContainer = widget(0)) {
        editorContainer->show();
    }
    if (QWidget *viewerContainer = widget(1)) {
        viewerContainer->hide();
    }
}

void WorkspaceArea::showViewerOnly()
{
    if (QWidget *editorContainer = widget(0)) {
        editorContainer->hide();
    }
    if (QWidget *viewerContainer = widget(1)) {
        viewerContainer->show();
    }
}

void WorkspaceArea::showSplitView()
{
    if (QWidget *editorContainer = widget(0)) {
        editorContainer->show();
    }
    if (QWidget *viewerContainer = widget(1)) {
        viewerContainer->show();
    }
}

void WorkspaceArea::setVaultFiles(const QList<QString> &files)
{
    if (m_completer) {
        m_completer->setVaultFiles(files);
    }
}

void WorkspaceArea::onLinkSelected(const QString &linkText)
{
    QTextCursor cursor = m_editor->textCursor();
    QString text = m_editor->toPlainText();
    int cursorPos = cursor.position();

    int bracketStart = -1;
    for (int i = cursorPos - 1; i >= 0; --i) {
        if (text[i] == QChar('[')) {
            if (i > 0 && text[i - 1] == QChar('[')) {
                bracketStart = i - 1;
                break;
            }
        }
        if (text[i] == QChar(']')) {
            break;
        }
    }

    if (bracketStart >= 0) {
        cursor.setPosition(bracketStart);
        cursor.setPosition(cursorPos, QTextCursor::KeepAnchor);
        cursor.insertText(linkText + QStringLiteral("]]"));
    }
}

bool WorkspaceArea::eventFilter(QObject *obj, QEvent *event)
{
    return QSplitter::eventFilter(obj, event);
}
