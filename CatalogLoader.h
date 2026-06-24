#pragma once
#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QTimer>
#include <QUrl>
#include <QVariantMap>
#include <QVector>
#include <memory>
#include <vector>
#include "OrbitMath.h"

struct UniverseRecord { QString source,id,name,category; double raDeg=0,decDeg=0,distanceLy=-1,radiusKm=-1,magnitude=99; bool radiusKnown=false,distanceKnown=false,magnitudeKnown=false,hasOrbit=false; OrbitElements orbit; QVariantMap extra; };
struct CatalogFetchRequest { QString providerId; QString parser; QUrl url; QString description; int priority = 0; };
class CatalogProvider; class CatalogStore;

class CatalogLoader : public QObject
{ Q_OBJECT
public:
    explicit CatalogLoader(QObject *parent=nullptr); ~CatalogLoader();
    void loadCache(); void loadAll(); void saveCache(const QVector<UniverseRecord>&records) const; Q_INVOKABLE void cancel();
signals:
    void status(const QString&message); void progress(int completed,int total); void recordsReady(const QVector<UniverseRecord>&records);
private slots: void onReplyFinished(QNetworkReply*reply);
private:
    struct PendingJob { CatalogFetchRequest request; const CatalogProvider *provider=nullptr; int attempt=0; };
    QString cachePath() const; QNetworkRequest makeRequest(const QUrl&url) const; void registerProviders(); void queueRequest(const CatalogFetchRequest &request,const CatalogProvider *provider,int attempt=0); void seedLocalProviders(); void flushIfDone(); QVector<UniverseRecord> deduplicate(const QVector<UniverseRecord>&records) const;
    QNetworkAccessManager m_net; QMap<QNetworkReply*, PendingJob> m_pending; std::vector<std::unique_ptr<CatalogFetchRequest>> m_requests; std::vector<std::unique_ptr<CatalogProvider>> m_providers; std::unique_ptr<CatalogStore> m_store; QVector<UniverseRecord> m_accum; int m_completed=0; int m_total=0; bool m_cancelled=false;
};
