#ifndef WIKILINKCOMPLETER_H
#define WIKILINKCOMPLETER_H

#include <QFrame>
#include <QList>
#include <QListWidget>
#include <QString>
#include <QTextEdit>
#include <QWidget>

class WikiLinkCompleter : public QFrame
{
    Q_OBJECT

public:
    explicit WikiLinkCompleter(QWidget *parent = nullptr);
    ~WikiLinkCompleter();

    void setVaultFiles(const QList<QString> &files);
    void showForPosition(const QPoint &pos, const QString &currentText);
    void hide();

signals:
    void linkSelected(const QString &linkText);

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private slots:
    void onItemClicked(QListWidgetItem *item);

private:
    void updateList(const QString &filter);
    void insertSelectedItem();

    QTextEdit *m_editor;
    QListWidget *m_listWidget;
    QList<QString> m_vaultFiles;
    QString m_currentLink;
};

#endif
