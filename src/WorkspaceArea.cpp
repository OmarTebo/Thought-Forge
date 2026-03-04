#include "WorkspaceArea.h"

#include <QLabel>
#include <QScrollBar>
#include <QTextBrowser>
#include <QTextDocument>
#include <QTextEdit>
#include <QVBoxLayout>

WorkspaceArea::WorkspaceArea(Qt::Orientation orientation, QWidget *parent)
    : QSplitter(orientation, parent),
      m_editorLabel(nullptr),
      m_viewerLabel(nullptr),
      m_editor(nullptr),
      m_viewer(nullptr)
{
    // Editor container
    auto *editorContainer = new QWidget(this);
    auto *editorLayout = new QVBoxLayout(editorContainer);
    editorLayout->setContentsMargins(4, 4, 4, 4);
    editorLayout->setSpacing(4);

    m_editorLabel = new QLabel(tr("Editor"), editorContainer);
    m_editor = new QTextEdit(editorContainer);

    // Typography for editor
    m_editor->document()->setDefaultStyleSheet(
        QStringLiteral("p { line-height: 150%; margin-top: 6px; margin-bottom: 6px; }"));

    editorLayout->addWidget(m_editorLabel);
    editorLayout->addWidget(m_editor);

    // Viewer container
    auto *viewerContainer = new QWidget(this);
    auto *viewerLayout = new QVBoxLayout(viewerContainer);
    viewerLayout->setContentsMargins(4, 4, 4, 4);
    viewerLayout->setSpacing(4);

    m_viewerLabel = new QLabel(tr("Preview"), viewerContainer);
    m_viewer = new QTextBrowser(viewerContainer);
    m_viewer->setOpenExternalLinks(false);
    m_viewer->setOpenLinks(false);

    // Typography for viewer
    m_viewer->document()->setDefaultStyleSheet(
        QStringLiteral("p, li { line-height: 150%; margin-top: 10px; margin-bottom: 10px; } "
                       "h1, h2, h3 { margin-top: 20px; margin-bottom: 10px; }"));

    viewerLayout->addWidget(m_viewerLabel);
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
    m_editor->setPlainText(text);
}

void WorkspaceArea::setTitles(const QString &editorTitle, const QString &viewerTitle)
{
    m_editorLabel->setText(editorTitle);
    m_viewerLabel->setText(viewerTitle);
}

void WorkspaceArea::setProcessedMarkdown(const QString &markdown)
{
    QScrollBar *bar = m_viewer->verticalScrollBar();
    const int value = bar->value();
    m_viewer->setMarkdown(markdown);
    bar->setValue(value);
}

QTextEdit *WorkspaceArea::editor() const
{
    return m_editor;
}

QTextBrowser *WorkspaceArea::viewer() const
{
    return m_viewer;
}

