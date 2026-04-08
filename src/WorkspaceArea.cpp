#include "WorkspaceArea.h"

#include "WikiLinkCompleter.h"

#include <QFont>
#include <QKeyEvent>
#include <QLabel>
#include <QPoint>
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
      m_viewer(nullptr),
      m_completer(nullptr)
{
    QFont baseFont(QStringLiteral("Segoe UI"), 11);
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

    // Typography and padding for viewer (Obsidian-style)
    m_viewer->document()->setDefaultStyleSheet(
        "body { font-family: 'Segoe UI', sans-serif; font-size: 11pt; color: #dcddde; line-height: 1.6; }"
        "p { margin-top: 0; margin-bottom: 8px; }"
        "li { margin-bottom: 4px; }"
        "h1 { font-size: 1.8em; color: #ffffff; margin-top: 32px; margin-bottom: 16px; font-weight: bold; border-bottom: 1px solid #333; padding-bottom: 8px; }"
        "h2 { font-size: 1.5em; color: #ffffff; margin-top: 28px; margin-bottom: 12px; font-weight: bold; }"
        "h3 { font-size: 1.2em; color: #ffffff; margin-top: 24px; margin-bottom: 10px; font-weight: bold; }"
        "h4, h5, h6 { color: #ffffff; margin-top: 20px; margin-bottom: 8px; font-weight: bold; }"
        "a { color: #58a6ff; text-decoration: none; }"
        "a:hover { text-decoration: underline; }"
        "blockquote { margin: 16px 0; padding: 0 16px; border-left: 3px solid #444; color: #999; }"
        "code { font-family: 'Consolas', 'Courier New', monospace; background: #2d2d2d; padding: 2px 4px; border-radius: 3px; font-size: 0.9em; }"
        "pre { background: #2d2d2d; padding: 16px; border-radius: 4px; overflow-x: auto; margin: 12px 0; }"
        "pre code { background: none; padding: 0; }"
        "hr { border: none; border-top: 1px solid #333; margin: 24px 0; }"
        "table { border-collapse: collapse; width: 100%; margin: 12px 0; }"
        "table th, table td { border: 1px solid #444; padding: 8px; text-align: left; }"
        "table th { background: #2d2d2d; }"
        "img { max-width: 100%; border-radius: 4px; }"
    );
    m_viewer->setStyleSheet(QStringLiteral("QTextBrowser { padding: 24px 32px; border: none; background: #1e1e1e; }"));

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
    connect(m_viewer, &QTextBrowser::anchorClicked,
            this, &WorkspaceArea::linkClicked);
    connect(m_completer, &WikiLinkCompleter::linkSelected,
            this, &WorkspaceArea::onLinkSelected);
}

WorkspaceArea::~WorkspaceArea()
{
    // m_completer is child of m_editor, Qt handles deletion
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
    fmt.setLineHeight(120, QTextBlockFormat::ProportionalHeight);
    fmt.setBottomMargin(4);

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

void WorkspaceArea::setVaultFiles(const QList<QString> &files)
{
    m_completer->setVaultFiles(files);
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
    if (obj == m_editor && event->type() == QEvent::KeyPress) {
        auto *keyEvent = static_cast<QKeyEvent *>(event);
        
        if (keyEvent->key() == Qt::Key_BracketLeft && keyEvent->modifiers() == Qt::NoModifier) {
            QTextCursor cursor = m_editor->textCursor();
            int pos = cursor.position();
            QString text = m_editor->toPlainText();
            
            if (pos > 0 && text[pos - 1] == QChar('[')) {
                cursor.insertText(QStringLiteral("["));
                
                QTextCursor checkCursor = m_editor->textCursor();
                checkCursor.setPosition(pos - 1);
                QRect cursorRect = m_editor->cursorRect(checkCursor);
                QPoint popupPos = QPoint(cursorRect.left(), cursorRect.bottom() + 2);
                m_completer->showForPosition(popupPos, QString());
                
                return true;
            }
        }
        
        if (m_completer->isVisible()) {
            if (keyEvent->key() == Qt::Key_BracketRight && keyEvent->modifiers() == Qt::NoModifier) {
                if (m_completer->isVisible() && m_completer->findChild<QListWidget*>()->count() > 0) {
                    m_completer->findChild<QListWidget*>()->setCurrentRow(0);
                    QString selected = m_completer->findChild<QListWidget*>()->currentItem()->data(Qt::UserRole).toString();
                    m_completer->hide();
                    
                    QTextCursor cursor = m_editor->textCursor();
                    int pos = cursor.position();
                    QString text = m_editor->toPlainText();
                    
                    int bracketStart = -1;
                    for (int i = pos - 1; i >= 0; --i) {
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
                        cursor.setPosition(pos, QTextCursor::KeepAnchor);
                        cursor.insertText(QStringLiteral("[[") + selected + QStringLiteral("]]"));
                    }
                    return true;
                }
            }
            
            if (keyEvent->key() == Qt::Key_Escape) {
                m_completer->hide();
                return true;
            }
        }
    }
    return QSplitter::eventFilter(obj, event);
}