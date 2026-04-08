#ifndef VAULTENGINE_H
#define VAULTENGINE_H

#include <QHash>
#include <QList>
#include <QString>

class VaultEngine
{
public:
    VaultEngine() = default;

    void buildVaultIndex(const QString &vaultRoot);
    QString processObsidianLinks(const QString &rawText) const;
    QString processLatexMath(const QString &text) const;
    QList<QString> noteNames() const;

private:
    QString convertLatexToHtml(const QString &latex, bool isBlock) const;
    QHash<QString, QString> m_vaultIndex;
};

#endif // VAULTENGINE_H

