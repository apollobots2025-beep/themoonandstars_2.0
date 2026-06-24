#pragma once
#include <QObject>
#include <QNetworkRequest>
#include <QUrl>
#include <QVector>
#include "CatalogLoader.h"

class CatalogProvider
{
public:
    virtual ~CatalogProvider() = default;
    virtual QString id() const = 0;
    virtual QString displayName() const = 0;
    virtual QVector<CatalogFetchRequest> requests() const = 0;
    virtual QVector<UniverseRecord> parse(const CatalogFetchRequest &request, const QByteArray &body) const = 0;
};

class AbstractCatalogProvider : public CatalogProvider
{
public:
    QString id() const override { return m_id; }
    QString displayName() const override { return m_name; }
protected:
    AbstractCatalogProvider(QString id, QString name) : m_id(std::move(id)), m_name(std::move(name)) {}
    CatalogFetchRequest request(const QString &parser, const QUrl &url, const QString &description, int priority = 0) const;
private:
    QString m_id;
    QString m_name;
};

class GaiaProvider final : public AbstractCatalogProvider { public: GaiaProvider(); QVector<CatalogFetchRequest> requests() const override; QVector<UniverseRecord> parse(const CatalogFetchRequest&, const QByteArray&) const override; };
class SimbadProvider final : public AbstractCatalogProvider { public: SimbadProvider(); QVector<CatalogFetchRequest> requests() const override; QVector<UniverseRecord> parse(const CatalogFetchRequest&, const QByteArray&) const override; };
class NedProvider final : public AbstractCatalogProvider { public: NedProvider(); QVector<CatalogFetchRequest> requests() const override; QVector<UniverseRecord> parse(const CatalogFetchRequest&, const QByteArray&) const override; };
class ExoplanetProvider final : public AbstractCatalogProvider { public: ExoplanetProvider(); QVector<CatalogFetchRequest> requests() const override; QVector<UniverseRecord> parse(const CatalogFetchRequest&, const QByteArray&) const override; };
class MessierProvider final : public AbstractCatalogProvider { public: MessierProvider(); QVector<CatalogFetchRequest> requests() const override; QVector<UniverseRecord> parse(const CatalogFetchRequest&, const QByteArray&) const override; };
class NgcProvider final : public AbstractCatalogProvider { public: NgcProvider(); QVector<CatalogFetchRequest> requests() const override; QVector<UniverseRecord> parse(const CatalogFetchRequest&, const QByteArray&) const override; };
