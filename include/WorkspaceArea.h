#ifndef WORKSPACEAREA_H
#define WORKSPACEAREA_H

#include <QList>
#include <QSplitter>

class QLabel;
class QTextEdit;
class QUrl;
class QWebEngineView;
class WikiLinkCompleter;

class WorkspaceArea : public QSplitter
{
    Q_OBJECT

public:
    explicit WorkspaceArea(Qt::Orientation orientation, QWidget *parent = nullptr);
    ~WorkspaceArea() override;

    QString editorText() const;
    void setEditorText(const QString &text);

    void setTitles(const QString &editorTitle, const QString &viewerTitle);
    void setFileTitles(const QString &fileName);
    void clearEditor();
    void setHtmlContent(const QString &html);

    QTextEdit *editor() const;
    QWebEngineView *viewer() const;

    void showEditorOnly();
    void showViewerOnly();
    void showSplitView();

    void setVaultFiles(const QList<QString> &files);

signals:
    void editorTextChanged();
    void linkClicked(const QUrl &link);

private slots:
    void onLinkSelected(const QString &linkText);
    void onViewLoadFinished(bool ok);

private:
    bool eventFilter(QObject *obj, QEvent *event) override;
    void updateHtml();

    QLabel *m_editorLabel;
    QLabel *m_viewerLabel;
    QLabel *m_editorTitle;
    QLabel *m_viewerTitle;
    QTextEdit *m_editor;
    QWebEngineView *m_viewer;
    WikiLinkCompleter *m_completer;
    QString m_pendingHtml;
};

#endif // WORKSPACEAREA_H

