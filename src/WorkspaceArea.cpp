#include "WorkspaceArea.h"

#include <QFont>
#include <QLabel>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QTextBrowser>
#include <QTextBlock>
#include <QTextBlockFormat>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextEdit>
#include <QVBoxLayout>

WorkspaceArea::WorkspaceArea(Qt::Orientation orientation, QWidget *parent)
    : QSplitter(orientation, parent),
      m_editorLabel(nullptr),
      m_viewerLabel(nullptr),
      m_editorTitle(nullptr),
      m_viewerTitle(nullptr),
      m_editor(nullptr),
      m_viewer(nullptr)
{
    QFont baseFont(QStringLiteral("Segoe UI"), 11); // 11pt is approx 15px
    // Editor container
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

    // Viewer container
    auto *viewerContainer = new QWidget(this);
    auto *viewerLayout = new QVBoxLayout(viewerContainer);
    viewerLayout->setContentsMargins(4, 4, 4, 4);
    viewerLayout->setSpacing(4);

    m_viewerLabel = new QLabel(tr("Preview"), viewerContainer);
    m_viewerTitle = new QLabel(QStringLiteral("Untitled"), viewerContainer);
    m_viewerTitle->setStyleSheet(
        QStringLiteral("font-size: 16px; font-weight: bold; color: #888; padding: 5px 10px;"));

    m_viewer = new QTextBrowser(viewerContainer);
    m_viewer->setOpenExternalLinks(false);
    m_viewer->setOpenLinks(false);
    m_viewer->setFont(baseFont);

    // Typography and padding for viewer
    m_viewer->document()->setDefaultStyleSheet(
        "body { font-family: 'Segoe UI', sans-serif; font-size: 11pt; color: #dcddde; }"
        "p { margin-top: 0px; margin-bottom: 12px; }"
        "li { margin-bottom: 4px; }"
        "h1 { font-size: 1.8em; color: #ffffff; margin-top: 24px; margin-bottom: 12px; font-weight: bold; }"
        "h2 { font-size: 1.5em; color: #ffffff; margin-top: 20px; margin-bottom: 10px; font-weight: bold; }"
        "h3 { font-size: 1.2em; color: #ffffff; margin-top: 16px; margin-bottom: 8px; font-weight: bold; }"
        "a { color: #58a6ff; text-decoration: none; }"
        "blockquote { margin-left: 16px; padding-left: 12px; border-left: 3px solid #444; color: #999; }"
        "code { font-family: 'Consolas', 'Courier New', monospace; background: #2d2d2d; padding: 2px 4px; border-radius: 3px; }"
        "pre { background: #2d2d2d; padding: 12px; border-radius: 4px; overflow-x: auto; }"
        "pre code { background: none; padding: 0; }"
    );
    m_viewer->setStyleSheet(QStringLiteral("QTextBrowser { padding: 10px; border: none; }"));

    viewerLayout->addWidget(m_viewerLabel);
    viewerLayout->addWidget(m_viewerTitle);
    viewerLayout->addWidget(m_viewer);

    addWidget(editorContainer);
    addWidget(viewerContainer);

    QList<int> sizes;
    sizes << 500 << 500;
    setSizes(sizes);

    connect(m_editor, &QTextEdit::textChanged,
            this, &WorkspaceArea::editorTextChanged);
    connect(m_viewer, &QTextBrowser::anchorClicked,
            this, &WorkspaceArea::linkClicked);
}

QString WorkspaceArea::editorText() const
{
    return m_editor->toPlainText();
}

void WorkspaceArea::setEditorText(const QString &text)
{
    // 1. Mute the editor so it doesn't trigger 1,000 live-preview updates while loading
    const QSignalBlocker blocker(m_editor);

    m_editor->setPlainText(text);

    // 2. Group the formatting into a single layout operation for maximum performance
    QTextCursor cursor(m_editor->document());
    cursor.beginEditBlock();

    QTextBlockFormat fmt;
    fmt.setLineHeight(140, QTextBlockFormat::ProportionalHeight);
    fmt.setBottomMargin(12);

    // 3. Apply the format (now lightning fast because signals and rendering are paused)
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
    QScrollBar *bar = m_viewer->verticalScrollBar();
    bool atBottom = (bar->value() >= bar->maximum());
    int value = bar->value();

    m_viewer->setMarkdown(markdown);

    if (atBottom) {
        bar->setValue(bar->maximum());
    } else {
        bar->setValue(value);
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