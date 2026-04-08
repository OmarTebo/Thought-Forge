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
    QList<QString> noteNames() const;

private:
    QHash<QString, QString> m_vaultIndex;
};

#endif // VAULTENGINE_H

