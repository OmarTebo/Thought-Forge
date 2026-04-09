#include "VaultEngine.h"

#include <QBuffer>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QImage>
#include <QImageWriter>
#include <QPainter>
#include <QRegularExpression>
#include <QUrl>

#include <latex.h>
#include <platform/qt/graphic_qt.h>

VaultEngine::VaultEngine()
{
    QDir resDir(QCoreApplication::applicationDirPath() + QStringLiteral("/res"));
    tex::LaTeX::init(resDir.absolutePath().toStdString());
}

void VaultEngine::buildVaultIndex(const QString &vaultRoot)
{
    m_vaultIndex.clear();

    QDir vaultDir(vaultRoot);
    if (!vaultDir.exists()) {
        return;
    }

    QDirIterator it(vaultRoot,
                    QDir::Filter::Files | QDir::Filter::NoSymLinks,
                    QDirIterator::IteratorFlag::Subdirectories);
    while (it.hasNext()) {
        it.next();
        const QFileInfo info = it.fileInfo();
        const QString absPath = info.absoluteFilePath();
        const QString fileName = info.fileName();

        m_vaultIndex.insert(fileName, absPath);

        if (info.suffix().compare(QStringLiteral("md"), Qt::CaseSensitivity::CaseInsensitive) == 0) {
            const QString baseName = info.completeBaseName();
            m_vaultIndex.insert(baseName, absPath);
        }
    }
}

QString VaultEngine::processObsidianLinks(const QString &rawText) const
{
    QString text = rawText;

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

            result += text.mid(lastPos, start - lastPos);

            const QString targetPath = m_vaultIndex.value(inner);
            if (targetPath.isEmpty()) {
                result += match.captured(0);
            } else {
                const QUrl url = QUrl::fromLocalFile(targetPath);
                const QString urlString = url.toString().replace(QStringLiteral(" "), QStringLiteral("%20"));
                result += QStringLiteral("![%1](%2)").arg(inner).arg(urlString);
            }
            lastPos = end;
        }

        if (!result.isEmpty()) {
            result += text.mid(lastPos);
            text = result;
        }
    }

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

            result += text.mid(lastPos, start - lastPos);

            QString targetName;
            QString alias;

            const int pipeIndex = inner.indexOf(QLatin1Char('|'));
            if (pipeIndex >= 0) {
                targetName = inner.left(pipeIndex).trimmed();
                alias = inner.mid(pipeIndex + 1).trimmed();
            } else {
                targetName = inner;
                alias = inner;
            }

            const QString targetPath = m_vaultIndex.value(targetName);
            if (targetPath.isEmpty()) {
                result += match.captured(0);
            } else {
                const QUrl url = QUrl::fromLocalFile(targetPath);
                const QString urlString = url.toString().replace(QStringLiteral(" "), QStringLiteral("%20"));
                result += QStringLiteral("[%1](%2)").arg(alias).arg(urlString);
            }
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
        if (path.endsWith(QStringLiteral(".md"), Qt::CaseSensitivity::CaseInsensitive)) {
            QFileInfo info(path);
            names.append(info.completeBaseName());
        }
    }
    names.sort(Qt::CaseSensitivity::CaseInsensitive);
    return names;
}

QByteArray VaultEngine::renderLatexToBase64Png(const QString &latex, bool displayMode) const
{
    std::wstring wtex = latex.toStdWString();

    tex::TeXRender *render = tex::LaTeX::parse(
        wtex,
        displayMode ? 600 : 300,
        displayMode ? 24.0f : 16.0f,
        displayMode ? 8.0f : 4.0f,
        0xffe0e0e0);

    if (!render) {
        return QByteArray();
    }

    int w = render->getWidth() + 20;
    int h = render->getHeight() + 20;

    QImage image(w, h, QImage::Format::Format_ARGB32);
    image.fill(Qt::GlobalColor::transparent);

    QPainter painter(&image);
    painter.setRenderHint(QPainter::RenderHint::Antialiasing);
    painter.setRenderHint(QPainter::RenderHint::TextAntialiasing);

    tex::Graphics2D_qt g2(&painter);
    render->draw(g2, 10, 10);

    delete render;

    QByteArray ba;
    QBuffer buffer(&ba);
    buffer.open(QIODevice::OpenModeFlag::WriteOnly);
    QImageWriter writer(&buffer, "PNG");
    writer.write(image);

    return ba.toBase64();
}

QString VaultEngine::processLatexMath(const QString &text) const
{
    QString result = text;

    {
        QRegularExpression blockRegex(QStringLiteral(R"(\$\$(.+?)\$\$)"));
        QRegularExpressionMatchIterator it = blockRegex.globalMatch(result);

        QString out;
        int lastPos = 0;

        while (it.hasNext()) {
            QRegularExpressionMatch match = it.next();
            int start = match.capturedStart(0);
            int end = match.capturedEnd(0);
            QString math = match.captured(1).trimmed();

            out += result.mid(lastPos, start - lastPos);

            QByteArray pngData = renderLatexToBase64Png(math, true);
            if (!pngData.isEmpty()) {
                out += QStringLiteral("<div style=\"text-align:center;margin:12px 0;\"><img src=\"data:image/png;base64,");
                out += QString::fromLatin1(pngData);
                out += QStringLiteral("\" /></div>");
            } else {
                out += QStringLiteral("<div style=\"background:#2d2d4d;padding:8px;border-radius:4px;margin:8px 0;color:#ff6b6b;\">[LaTeX Error: ");
                out += math.toHtmlEscaped();
                out += QStringLiteral("]</div>");
            }

            lastPos = end;
        }

        if (!out.isEmpty()) {
            out += result.mid(lastPos);
            result = out;
        }
    }

    {
        QRegularExpression inlineRegex(QStringLiteral(R"(\$(.+?)\$)"));
        QRegularExpressionMatchIterator it = inlineRegex.globalMatch(result);

        QString out;
        int lastPos = 0;

        while (it.hasNext()) {
            QRegularExpressionMatch match = it.next();
            int start = match.capturedStart(0);
            int end = match.capturedEnd(0);
            QString math = match.captured(1).trimmed();

            out += result.mid(lastPos, start - lastPos);

            QByteArray pngData = renderLatexToBase64Png(math, false);
            if (!pngData.isEmpty()) {
                out += QStringLiteral("<img src=\"data:image/png;base64,");
                out += QString::fromLatin1(pngData);
                out += QStringLiteral("\" style=\"vertical-align:middle;\" />");
            } else {
                out += QStringLiteral("<span style=\"background:#2d2d4d;padding:1px 6px;border-radius:3px;color:#ff6b6b;\">[LaTeX Error: ");
                out += math.toHtmlEscaped();
                out += QStringLiteral("]</span>");
            }

            lastPos = end;
        }

        if (!out.isEmpty()) {
            out += result.mid(lastPos);
            result = out;
        }
    }

    return result;
}
