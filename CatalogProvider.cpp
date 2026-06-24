#include "CatalogProvider.h"
#include "Parsing.h"
#include <QUrlQuery>

CatalogFetchRequest AbstractCatalogProvider::request(const QString &parser, const QUrl &url, const QString &description, int priority) const { return {id(), parser, url, description, priority}; }
GaiaProvider::GaiaProvider() : AbstractCatalogProvider("gaia", "Gaia DR3") {}
SimbadProvider::SimbadProvider() : AbstractCatalogProvider("simbad", "SIMBAD") {}
NedProvider::NedProvider() : AbstractCatalogProvider("ned", "NASA/IPAC Extragalactic Database") {}
ExoplanetProvider::ExoplanetProvider() : AbstractCatalogProvider("exoplanets", "NASA Exoplanet Archive") {}
MessierProvider::MessierProvider() : AbstractCatalogProvider("messier", "Messier Seed Catalog") {}
NgcProvider::NgcProvider() : AbstractCatalogProvider("ngc", "NGC Seed Catalog") {}

QVector<CatalogFetchRequest> GaiaProvider::requests() const { QVector<CatalogFetchRequest> out; for (double ra : {0.0,90.0,180.0,270.0}) out << request("votable", QUrl(QString("https://vizier.cds.unistra.fr/viz-bin/votable?-source=I/355/gaiadr3&-out.max=200&RA_ICRS=%1&DE_ICRS=0&-c.rs=8").arg(ra)), "Gaia sky tile", 10); return out; }
QVector<UniverseRecord> GaiaProvider::parse(const CatalogFetchRequest&, const QByteArray& b) const { return parseVOTable(b, displayName()); }
QVector<CatalogFetchRequest> SimbadProvider::requests() const { QVector<CatalogFetchRequest> out; for (const QString &t : {"M31","M42","M45","M87","M82","NGC 7293"}) out << request("html", QUrl("https://simbad.cds.unistra.fr/simbad/sim-id?Ident=" + QString(QUrl::toPercentEncoding(t))), t, 20); return out; }
QVector<UniverseRecord> SimbadProvider::parse(const CatalogFetchRequest&, const QByteArray& b) const { return parseHtmlFallback(b, displayName()); }
QVector<CatalogFetchRequest> NedProvider::requests() const { QVector<CatalogFetchRequest> out; for (const QString &t : {"m31","ngc 1300","ngc 5128","arp 220"}) out << request("xml", QUrl("https://ned.ipac.caltech.edu/cgi-bin/objsearch?objname=" + QString(QUrl::toPercentEncoding(t)) + "&extend=no&of=xml_main"), t, 20); return out; }
QVector<UniverseRecord> NedProvider::parse(const CatalogFetchRequest&, const QByteArray& b) const { return parseXmlRecords(b, displayName()); }
QVector<CatalogFetchRequest> ExoplanetProvider::requests() const { return {request("json", QUrl("https://exoplanetarchive.ipac.caltech.edu/cgi-bin/nstedAPI/nph-nstedAPI?table=pscomppars&select=pl_name,hostname,ra,dec,pl_rade,st_rad,sy_dist,pl_orbper,pl_orbsmax,pl_orbeccen,pl_bmasse,sy_vmag&format=json"), "confirmed planets", 30)}; }
QVector<UniverseRecord> ExoplanetProvider::parse(const CatalogFetchRequest&, const QByteArray& b) const { return parseJsonArrayRecords(b, displayName()); }
QVector<CatalogFetchRequest> MessierProvider::requests() const { return {}; }
QVector<UniverseRecord> MessierProvider::parse(const CatalogFetchRequest&, const QByteArray&) const { return seedMessierRecords(displayName()); }
QVector<CatalogFetchRequest> NgcProvider::requests() const { return {}; }
QVector<UniverseRecord> NgcProvider::parse(const CatalogFetchRequest&, const QByteArray&) const { return seedNgcRecords(displayName()); }
