#include "VaultEngine.h"

#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QRegularExpression>
#include <QUrl>

void VaultEngine::buildVaultIndex(const QString &vaultRoot)
{
    m_vaultIndex.clear();

    QDir vaultDir(vaultRoot);
    if (!vaultDir.exists()) {
        return;
    }

    QDirIterator it(vaultRoot,
                    QDir::Files | QDir::NoSymLinks,
                    QDirIterator::Subdirectories);
    while (it.hasNext()) {
        it.next();
        const QFileInfo info = it.fileInfo();
        const QString absPath = info.absoluteFilePath();
        const QString fileName = info.fileName();

        // Map full file name (e.g. "image.png")
        m_vaultIndex.insert(fileName, absPath);

        // For .md files, also map the base name (e.g. "My Note")
        if (info.suffix().compare(QStringLiteral("md"), Qt::CaseInsensitive) == 0) {
            const QString baseName = info.completeBaseName();
            m_vaultIndex.insert(baseName, absPath);
        }
    }
}

QString VaultEngine::processObsidianLinks(const QString &rawText) const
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

            const QString targetPath = m_vaultIndex.value(inner);
            if (targetPath.isEmpty()) {
                continue;
            }

            const QUrl url = QUrl::fromLocalFile(targetPath);
            const QString urlString = url.toString().replace(QStringLiteral(" "), QStringLiteral("%20"));
            const QString markdownImage = QStringLiteral("![%1](%2)").arg(inner, urlString);

            result += text.mid(lastPos, start - lastPos);
            result += markdownImage;
            lastPos = end;
        }

        if (!result.isEmpty()) {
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

            const QString targetPath = m_vaultIndex.value(targetName);
            if (targetPath.isEmpty()) {
                continue;
            }

            const QUrl url = QUrl::fromLocalFile(targetPath);
            const QString urlString = url.toString().replace(QStringLiteral(" "), QStringLiteral("%20"));
            const QString markdownLink = QStringLiteral("[%1](%2)").arg(alias, urlString);

            result += text.mid(lastPos, start - lastPos);
            result += markdownLink;
            lastPos = end;
        }

        if (!result.isEmpty()) {
            result += text.mid(lastPos);
            text = result;
        }
    }

    return text;
}

QList<QString> VaultEngine::noteNames() const
{
    QList<QString> names;
    for (auto it = m_vaultIndex.begin(); it != m_vaultIndex.end(); ++it) {
        QString path = it.value();
        if (path.endsWith(QStringLiteral(".md"), Qt::CaseInsensitive)) {
            QFileInfo info(path);
            names.append(info.completeBaseName());
        }
    }
    names.sort(Qt::CaseInsensitive);
    return names;
}

