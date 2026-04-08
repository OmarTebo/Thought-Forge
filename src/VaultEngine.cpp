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

            result += text.mid(lastPos, start - lastPos);

            const QString targetPath = m_vaultIndex.value(inner);
            if (targetPath.isEmpty()) {
                result += match.captured(0);
            } else {
                const QUrl url = QUrl::fromLocalFile(targetPath);
                const QString urlString = url.toString().replace(QStringLiteral(" "), QStringLiteral("%20"));
                result += QStringLiteral("![%1](%2)").arg(inner, urlString);
            }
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

            result += text.mid(lastPos, start - lastPos);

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
                result += match.captured(0);
            } else {
                const QUrl url = QUrl::fromLocalFile(targetPath);
                const QString urlString = url.toString().replace(QStringLiteral(" "), QStringLiteral("%20"));
                result += QStringLiteral("[%1](%2)").arg(alias, urlString);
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
        if (path.endsWith(QStringLiteral(".md"), Qt::CaseInsensitive)) {
            QFileInfo info(path);
            names.append(info.completeBaseName());
        }
    }
    names.sort(Qt::CaseInsensitive);
    return names;
}

QString VaultEngine::processLatexMath(const QString &text) const
{
    QString result = text;

    // Block math: $$...$$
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
            
            QString html = convertLatexToHtml(math, true);
            out += QStringLiteral("<pre style=\"background:#1a1a2e;border:1px solid #333;border-radius:6px;padding:16px 20px;margin:16px 0;text-align:center;font-family:'Cambria Math','STIX Two Math',serif;font-size:1.1em;color:#e0e0e0;\">") + html + QStringLiteral("</pre>");
            
            lastPos = end;
        }
        
        if (!out.isEmpty()) {
            out += result.mid(lastPos);
            result = out;
        }
    }
    
    // Inline math: $...$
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
            
            QString html = convertLatexToHtml(math, false);
            out += QStringLiteral("<code style=\"background:#2d2d4d;padding:2px 6px;border-radius:4px;font-family:'Cambria Math','STIX Two Math',serif;color:#a0a0ff;\">") + html + QStringLiteral("</code>");
            
            lastPos = end;
        }
        
        if (!out.isEmpty()) {
            out += result.mid(lastPos);
            result = out;
        }
    }
    
    return result;
}

QString VaultEngine::convertLatexToHtml(const QString &latex, bool isBlock) const
{
    QString result = latex;
    
    // Common Greek letters
    result.replace(QStringLiteral(R"(\alpha)"), QStringLiteral("α"));
    result.replace(QStringLiteral(R"(\beta)"), QStringLiteral("β"));
    result.replace(QStringLiteral(R"(\gamma)"), QStringLiteral("γ"));
    result.replace(QStringLiteral(R"(\delta)"), QStringLiteral("δ"));
    result.replace(QStringLiteral(R"(\epsilon)"), QStringLiteral("ε"));
    result.replace(QStringLiteral(R"(\zeta)"), QStringLiteral("ζ"));
    result.replace(QStringLiteral(R"(\eta)"), QStringLiteral("η"));
    result.replace(QStringLiteral(R"(\theta)"), QStringLiteral("θ"));
    result.replace(QStringLiteral(R"(\iota)"), QStringLiteral("ι"));
    result.replace(QStringLiteral(R"(\kappa)"), QStringLiteral("κ"));
    result.replace(QStringLiteral(R"(\lambda)"), QStringLiteral("λ"));
    result.replace(QStringLiteral(R"(\mu)"), QStringLiteral("μ"));
    result.replace(QStringLiteral(R"(\nu)"), QStringLiteral("ν"));
    result.replace(QStringLiteral(R"(\xi)"), QStringLiteral("ξ"));
    result.replace(QStringLiteral(R"(\pi)"), QStringLiteral("π"));
    result.replace(QStringLiteral(R"(\rho)"), QStringLiteral("ρ"));
    result.replace(QStringLiteral(R"(\sigma)"), QStringLiteral("σ"));
    result.replace(QStringLiteral(R"(\tau)"), QStringLiteral("τ"));
    result.replace(QStringLiteral(R"(\upsilon)"), QStringLiteral("υ"));
    result.replace(QStringLiteral(R"(\phi)"), QStringLiteral("φ"));
    result.replace(QStringLiteral(R"(\chi)"), QStringLiteral("χ"));
    result.replace(QStringLiteral(R"(\psi)"), QStringLiteral("ψ"));
    result.replace(QStringLiteral(R"(\omega)"), QStringLiteral("ω"));
    result.replace(QStringLiteral(R"(\Gamma)"), QStringLiteral("Γ"));
    result.replace(QStringLiteral(R"(\Delta)"), QStringLiteral("Δ"));
    result.replace(QStringLiteral(R"(\Theta)"), QStringLiteral("Θ"));
    result.replace(QStringLiteral(R"(\Lambda)"), QStringLiteral("Λ"));
    result.replace(QStringLiteral(R"(\Xi)"), QStringLiteral("Ξ"));
    result.replace(QStringLiteral(R"(\Pi)"), QStringLiteral("Π"));
    result.replace(QStringLiteral(R"(\Sigma)"), QStringLiteral("Σ"));
    result.replace(QStringLiteral(R"(\Phi)"), QStringLiteral("Φ"));
    result.replace(QStringLiteral(R"(\Psi)"), QStringLiteral("Ψ"));
    result.replace(QStringLiteral(R"(\Omega)"), QStringLiteral("Ω"));
    
    // Common symbols
    result.replace(QStringLiteral(R"(\infty)"), QStringLiteral("∞"));
    result.replace(QStringLiteral(R"(\pm)"), QStringLiteral("±"));
    result.replace(QStringLiteral(R"(\mp)"), QStringLiteral("∓"));
    result.replace(QStringLiteral(R"(\times)"), QStringLiteral("×"));
    result.replace(QStringLiteral(R"(\div)"), QStringLiteral("÷"));
    result.replace(QStringLiteral(R"(\cdot)"), QStringLiteral("·"));
    result.replace(QStringLiteral(R"(\leq)"), QStringLiteral("≤"));
    result.replace(QStringLiteral(R"(\geq)"), QStringLiteral("≥"));
    result.replace(QStringLiteral(R"(\neq)"), QStringLiteral("≠"));
    result.replace(QStringLiteral(R"(\approx)"), QStringLiteral("≈"));
    result.replace(QStringLiteral(R"(\equiv)"), QStringLiteral("≡"));
    result.replace(QStringLiteral(R"(\propto)"), QStringLiteral("∝"));
    result.replace(QStringLiteral(R"(\partial)"), QStringLiteral("∂"));
    result.replace(QStringLiteral(R"(\nabla)"), QStringLiteral("∇"));
    result.replace(QStringLiteral(R"(\sum)"), QStringLiteral("∑"));
    result.replace(QStringLiteral(R"(\prod)"), QStringLiteral("∏"));
    result.replace(QStringLiteral(R"(\int)"), QStringLiteral("∫"));
    result.replace(QStringLiteral(R"(\oint)"), QStringLiteral("∮"));
    result.replace(QStringLiteral(R"(\forall)"), QStringLiteral("∀"));
    result.replace(QStringLiteral(R"(\exists)"), QStringLiteral("∃"));
    result.replace(QStringLiteral(R"(\in)"), QStringLiteral("∈"));
    result.replace(QStringLiteral(R"(\notin)"), QStringLiteral("∉"));
    result.replace(QStringLiteral(R"(\subset)"), QStringLiteral("⊂"));
    result.replace(QStringLiteral(R"(\supset)"), QStringLiteral("⊃"));
    result.replace(QStringLiteral(R"(\cup)"), QStringLiteral("∪"));
    result.replace(QStringLiteral(R"(\cap)"), QStringLiteral("∩"));
    result.replace(QStringLiteral(R"(\emptyset)"), QStringLiteral("∅"));
    result.replace(QStringLiteral(R"(\land)"), QStringLiteral("∧"));
    result.replace(QStringLiteral(R"(\lor)"), QStringLiteral("∨"));
    result.replace(QStringLiteral(R"(\neg)"), QStringLiteral("¬"));
    result.replace(QStringLiteral(R"(\to)"), QStringLiteral("→"));
    result.replace(QStringLiteral(R"(\rightarrow)"), QStringLiteral("→"));
    result.replace(QStringLiteral(R"(\leftarrow)"), QStringLiteral("←"));
    result.replace(QStringLiteral(R"(\Rightarrow)"), QStringLiteral("⇒"));
    result.replace(QStringLiteral(R"(\Leftarrow)"), QStringLiteral("⇐"));
    result.replace(QStringLiteral(R"(\leftrightarrow)"), QStringLiteral("↔"));
    result.replace(QStringLiteral(R"(\therefore)"), QStringLiteral("∴"));
    result.replace(QStringLiteral(R"(\because)"), QStringLiteral("∵"));
    result.replace(QStringLiteral(R"(\ldots)"), QStringLiteral("…"));
    result.replace(QStringLiteral(R"(\cdots)"), QStringLiteral("⋯"));
    
    // Superscripts and subscripts (basic)
    result.replace(QStringLiteral(R"(^{2})"), QStringLiteral("²"));
    result.replace(QStringLiteral(R"(^{3})"), QStringLiteral("³"));
    result.replace(QStringLiteral(R"(^{n})"), QStringLiteral("ⁿ"));
    result.replace(QStringLiteral(R"(_{0})"), QStringLiteral("₀"));
    result.replace(QStringLiteral(R"(_{1})"), QStringLiteral("₁"));
    result.replace(QStringLiteral(R"(_{2})"), QStringLiteral("₂"));
    result.replace(QStringLiteral(R"(_{n})"), QStringLiteral("ₙ"));
    
    // Fractions
    result.replace(QStringLiteral(R"(\frac{a}{b})"), QStringLiteral("ᵃ⁄ᵇ"));
    result.replace(QStringLiteral(R"(\frac{1}{2})"), QStringLiteral("½"));
    result.replace(QStringLiteral(R"(\frac{1}{3})"), QStringLiteral("⅓"));
    result.replace(QStringLiteral(R"(\frac{1}{4})"), QStringLiteral("¼"));
    result.replace(QStringLiteral(R"(\frac{3}{4})"), QStringLiteral("¾"));
    
    // Square root
    result.replace(QStringLiteral(R"(\sqrt{x})"), QStringLiteral("√x"));
    result.replace(QStringLiteral(R"(\sqrt{2})"), QStringLiteral("√2"));
    result.replace(QStringLiteral(R"(\sqrt{3})"), QStringLiteral("√3"));
    
    // Clean up remaining backslashes for escaped chars
    result.replace(QStringLiteral("\\ "), QStringLiteral(" "));
    
    // Escape HTML
    result.replace(QStringLiteral("&"), QStringLiteral("&amp;"));
    result.replace(QStringLiteral("<"), QStringLiteral("&lt;"));
    result.replace(QStringLiteral(">"), QStringLiteral("&gt;"));
    
    return result;
}

