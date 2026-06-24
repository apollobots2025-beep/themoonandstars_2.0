#pragma once
#include <QSqlDatabase>
#include <QVector>
#include "CatalogLoader.h"
class CatalogStore
{
public:
    CatalogStore();
    ~CatalogStore();
    bool open();
    bool upsertRecords(const QVector<UniverseRecord> &records);
    QVector<UniverseRecord> loadPage(int offset, int limit, const QString &category = {}) const;
    QString path() const;
private:
    QString m_connectionName;
    QSqlDatabase m_db;
};
