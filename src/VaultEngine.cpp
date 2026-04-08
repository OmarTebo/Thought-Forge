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
            
            // Use Qt's HTML with styled div
            out += QStringLiteral("<div style=\"background:#1e1e2e;border:1px solid #3d3d5c;border-radius:6px;padding:12px 16px;margin:12px 0;text-align:center;font-family:'Segoe UI Symbol','Segoe UI',sans-serif;font-size:12pt;color:#e0e0e0;\">") 
                + convertLatexToQtHtml(math) 
                + QStringLiteral("</div>");
            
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
            
            // Inline styled span
            out += QStringLiteral("<span style=\"background:#2d2d4d;padding:1px 6px;border-radius:3px;font-family:'Segoe UI Symbol','Segoe UI',sans-serif;color:#a0a0ff;\">") 
                + convertLatexToQtHtml(math) 
                + QStringLiteral("</span>");
            
            lastPos = end;
        }
        
        if (!out.isEmpty()) {
            out += result.mid(lastPos);
            result = out;
        }
    }
    
    return result;
}

QString VaultEngine::convertLatexToQtHtml(const QString &latex) const
{
    QString result = latex;
    
    // Superscripts with <sup>
    {
        QRegularExpression supRegex(QStringLiteral(R"(\^{([^}]+)})"));
        result.replace(supRegex, QStringLiteral("<sup>\\1</sup>"));
    }
    
    // Subscripts with <sub>
    {
        QRegularExpression subRegex(QStringLiteral(R"(\_{([^}]+)})"));
        result.replace(subRegex, QStringLiteral("<sub>\\1</sub>"));
    }
    
    // Common Greek letters
    result.replace(QStringLiteral("\\alpha"), QStringLiteral("α"));
    result.replace(QStringLiteral("\\beta"), QStringLiteral("β"));
    result.replace(QStringLiteral("\\gamma"), QStringLiteral("γ"));
    result.replace(QStringLiteral("\\delta"), QStringLiteral("δ"));
    result.replace(QStringLiteral("\\epsilon"), QStringLiteral("ε"));
    result.replace(QStringLiteral("\\varepsilon"), QStringLiteral("ε"));
    result.replace(QStringLiteral("\\zeta"), QStringLiteral("ζ"));
    result.replace(QStringLiteral("\\eta"), QStringLiteral("η"));
    result.replace(QStringLiteral("\\theta"), QStringLiteral("θ"));
    result.replace(QStringLiteral("\\iota"), QStringLiteral("ι"));
    result.replace(QStringLiteral("\\kappa"), QStringLiteral("κ"));
    result.replace(QStringLiteral("\\lambda"), QStringLiteral("λ"));
    result.replace(QStringLiteral("\\mu"), QStringLiteral("μ"));
    result.replace(QStringLiteral("\\nu"), QStringLiteral("ν"));
    result.replace(QStringLiteral("\\xi"), QStringLiteral("ξ"));
    result.replace(QStringLiteral("\\pi"), QStringLiteral("π"));
    result.replace(QStringLiteral("\\rho"), QStringLiteral("ρ"));
    result.replace(QStringLiteral("\\sigma"), QStringLiteral("σ"));
    result.replace(QStringLiteral("\\tau"), QStringLiteral("τ"));
    result.replace(QStringLiteral("\\upsilon"), QStringLiteral("υ"));
    result.replace(QStringLiteral("\\phi"), QStringLiteral("φ"));
    result.replace(QStringLiteral("\\varphi"), QStringLiteral("φ"));
    result.replace(QStringLiteral("\\chi"), QStringLiteral("χ"));
    result.replace(QStringLiteral("\\psi"), QStringLiteral("ψ"));
    result.replace(QStringLiteral("\\omega"), QStringLiteral("ω"));
    result.replace(QStringLiteral("\\Gamma"), QStringLiteral("Γ"));
    result.replace(QStringLiteral("\\Delta"), QStringLiteral("Δ"));
    result.replace(QStringLiteral("\\Theta"), QStringLiteral("Θ"));
    result.replace(QStringLiteral("\\Lambda"), QStringLiteral("Λ"));
    result.replace(QStringLiteral("\\Xi"), QStringLiteral("Ξ"));
    result.replace(QStringLiteral("\\Pi"), QStringLiteral("Π"));
    result.replace(QStringLiteral("\\Sigma"), QStringLiteral("Σ"));
    result.replace(QStringLiteral("\\Phi"), QStringLiteral("Φ"));
    result.replace(QStringLiteral("\\Psi"), QStringLiteral("Ψ"));
    result.replace(QStringLiteral("\\Omega"), QStringLiteral("Ω"));
    
    // Common symbols
    result.replace(QStringLiteral("\\infty"), QStringLiteral("∞"));
    result.replace(QStringLiteral("\\pm"), QStringLiteral("±"));
    result.replace(QStringLiteral("\\mp"), QStringLiteral("∓"));
    result.replace(QStringLiteral("\\times"), QStringLiteral("×"));
    result.replace(QStringLiteral("\\div"), QStringLiteral("÷"));
    result.replace(QStringLiteral("\\cdot"), QStringLiteral("·"));
    result.replace(QStringLiteral("\\leq"), QStringLiteral("≤"));
    result.replace(QStringLiteral("\\le"), QStringLiteral("≤"));
    result.replace(QStringLiteral("\\geq"), QStringLiteral("≥"));
    result.replace(QStringLiteral("\\ge"), QStringLiteral("≥"));
    result.replace(QStringLiteral("\\neq"), QStringLiteral("≠"));
    result.replace(QStringLiteral("\\ne"), QStringLiteral("≠"));
    result.replace(QStringLiteral("\\approx"), QStringLiteral("≈"));
    result.replace(QStringLiteral("\\equiv"), QStringLiteral("≡"));
    result.replace(QStringLiteral("\\propto"), QStringLiteral("∝"));
    result.replace(QStringLiteral("\\partial"), QStringLiteral("∂"));
    result.replace(QStringLiteral("\\nabla"), QStringLiteral("∇"));
    result.replace(QStringLiteral("\\sum"), QStringLiteral("∑"));
    result.replace(QStringLiteral("\\prod"), QStringLiteral("∏"));
    result.replace(QStringLiteral("\\int"), QStringLiteral("∫"));
    result.replace(QStringLiteral("\\oint"), QStringLiteral("∮"));
    result.replace(QStringLiteral("\\forall"), QStringLiteral("∀"));
    result.replace(QStringLiteral("\\exists"), QStringLiteral("∃"));
    result.replace(QStringLiteral("\\in"), QStringLiteral("∈"));
    result.replace(QStringLiteral("\\notin"), QStringLiteral("∉"));
    result.replace(QStringLiteral("\\subset"), QStringLiteral("⊂"));
    result.replace(QStringLiteral("\\subseteq"), QStringLiteral("⊆"));
    result.replace(QStringLiteral("\\supset"), QStringLiteral("⊃"));
    result.replace(QStringLiteral("\\supseteq"), QStringLiteral("⊇"));
    result.replace(QStringLiteral("\\cup"), QStringLiteral("∪"));
    result.replace(QStringLiteral("\\cap"), QStringLiteral("∩"));
    result.replace(QStringLiteral("\\emptyset"), QStringLiteral("∅"));
    result.replace(QStringLiteral("\\land"), QStringLiteral("∧"));
    result.replace(QStringLiteral("\\wedge"), QStringLiteral("∧"));
    result.replace(QStringLiteral("\\lor"), QStringLiteral("∨"));
    result.replace(QStringLiteral("\\vee"), QStringLiteral("∨"));
    result.replace(QStringLiteral("\\neg"), QStringLiteral("¬"));
    result.replace(QStringLiteral("\\lnot"), QStringLiteral("¬"));
    result.replace(QStringLiteral("\\to"), QStringLiteral("→"));
    result.replace(QStringLiteral("\\rightarrow"), QStringLiteral("→"));
    result.replace(QStringLiteral("\\leftarrow"), QStringLiteral("←"));
    result.replace(QStringLiteral("\\Rightarrow"), QStringLiteral("⇒"));
    result.replace(QStringLiteral("\\Leftarrow"), QStringLiteral("⇐"));
    result.replace(QStringLiteral("\\leftrightarrow"), QStringLiteral("↔"));
    result.replace(QStringLiteral("\\Leftrightarrow"), QStringLiteral("⇔"));
    result.replace(QStringLiteral("\\therefore"), QStringLiteral("∴"));
    result.replace(QStringLiteral("\\because"), QStringLiteral("∵"));
    result.replace(QStringLiteral("\\ldots"), QStringLiteral("…"));
    result.replace(QStringLiteral("\\cdots"), QStringLiteral("⋯"));
    result.replace(QStringLiteral("\\vdots"), QStringLiteral("⋮"));
    result.replace(QStringLiteral("\\ddots"), QStringLiteral("⋱"));
    
    // Number superscripts
    result.replace(QStringLiteral("^2"), QStringLiteral("<sup>2</sup>"));
    result.replace(QStringLiteral("^3"), QStringLiteral("<sup>3</sup>"));
    result.replace(QStringLiteral("^n"), QStringLiteral("<sup>n</sup>"));
    result.replace(QStringLiteral("^0"), QStringLiteral("<sup>0</sup>"));
    result.replace(QStringLiteral("^1"), QStringLiteral("<sup>1</sup>"));
    
    // Number subscripts
    result.replace(QStringLiteral("_0"), QStringLiteral("<sub>0</sub>"));
    result.replace(QStringLiteral("_1"), QStringLiteral("<sub>1</sub>"));
    result.replace(QStringLiteral("_2"), QStringLiteral("<sub>2</sub>"));
    result.replace(QStringLiteral("_n"), QStringLiteral("<sub>n</sub>"));
    
    // Fractions - use Unicode fraction characters
    result.replace(QStringLiteral("\\frac{1}{2}"), QStringLiteral("½"));
    result.replace(QStringLiteral("\\frac{1}{3}"), QStringLiteral("⅓"));
    result.replace(QStringLiteral("\\frac{2}{3}"), QStringLiteral("⅔"));
    result.replace(QStringLiteral("\\frac{1}{4}"), QStringLiteral("¼"));
    result.replace(QStringLiteral("\\frac{3}{4}"), QStringLiteral("¾"));
    result.replace(QStringLiteral("\\frac{1}{5}"), QStringLiteral("⅕"));
    result.replace(QStringLiteral("\\frac{1}{6}"), QStringLiteral("⅙"));
    result.replace(QStringLiteral("\\frac{1}{8}"), QStringLiteral("⅛"));
    result.replace(QStringLiteral("\\frac{3}{8}"), QStringLiteral("⅜"));
    result.replace(QStringLiteral("\\frac{5}{8}"), QStringLiteral("⅝"));
    result.replace(QStringLiteral("\\frac{7}{8}"), QStringLiteral("⅞"));
    
    // Square root
    result.replace(QStringLiteral("\\sqrt{"), QStringLiteral("√("));
    result.replace(QStringLiteral("}"), QStringLiteral(")"));
    
    // Clean up
    result.replace(QStringLiteral("\\ "), QStringLiteral(" "));
    result.replace(QStringLiteral("\\,"), QStringLiteral(" "));
    result.replace(QStringLiteral("\\;"), QStringLiteral(" "));
    result.replace(QStringLiteral("\\:"), QStringLiteral(" "));
    result.replace(QStringLiteral("\\!"), QStringLiteral(""));
    
    // Escape remaining HTML
    result.replace(QStringLiteral("&"), QStringLiteral("&amp;"));
    result.replace(QStringLiteral("<"), QStringLiteral("&lt;"));
    result.replace(QStringLiteral(">"), QStringLiteral("&gt;"));
    
    return result;
}

