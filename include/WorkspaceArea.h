#ifndef WORKSPACEAREA_H
#define WORKSPACEAREA_H

#include <QSplitter>

class QLabel;
class QTextEdit;
class QTextBrowser;
class QUrl;

class WorkspaceArea : public QSplitter
{
    Q_OBJECT

public:
    explicit WorkspaceArea(Qt::Orientation orientation, QWidget *parent = nullptr);
    ~WorkspaceArea() override = default;

    QString editorText() const;
    void setEditorText(const QString &text);

    void setTitles(const QString &editorTitle, const QString &viewerTitle);
    void setFileTitles(const QString &fileName);
    void clearEditor();
    void setProcessedMarkdown(const QString &markdown);

    QTextEdit *editor() const;
    QTextBrowser *viewer() const;

    void showEditorOnly();
    void showViewerOnly();
    void showSplitView();

signals:
    void editorTextChanged();
    void linkClicked(const QUrl &link);

private:
    QLabel *m_editorLabel;
    QLabel *m_viewerLabel;
    QLabel *m_editorTitle;
    QLabel *m_viewerTitle;
    QTextEdit *m_editor;
    QTextBrowser *m_viewer;
};

#endif // WORKSPACEAREA_H

