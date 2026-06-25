#include "AppModel.h"
#include "TravelController.h"
#include "Cosmology.h"
#include <QtMath>
#include <cmath>

namespace {
constexpr double kPi = 3.14159265358979323846;
}

AppModel::AppModel(QObject *parent)
    : QObject(parent)
{
    connect(&m_catalogLoader, &CatalogLoader::status, this, &AppModel::onCatalogStatus);
    connect(&m_catalogLoader, &CatalogLoader::recordsReady, this, &AppModel::onCatalogReady);
}

AppModel::~AppModel() = default;

void AppModel::setTravelController(TravelController *controller)
{
    m_travel = controller;
}

QVector3D AppModel::directionFromRaDec(double raDeg, double decDeg)
{
    const double ra = qDegreesToRadians(raDeg);
    const double dec = qDegreesToRadians(decDeg);
    return QVector3D(float(qCos(dec) * qCos(ra)),
                     float(qSin(dec)),
                     float(qCos(dec) * qSin(ra)));
}

QString AppModel::formatDistance(double ly, bool known)
{
    if (!known || ly < 0)
        return "Unknown";
    if (ly >= 1e6)
        return QString::number(ly / 1e6, 'f', 2) + " Mly";
    if (ly >= 1000)
        return QString::number(ly / 1000, 'f', 2) + " kly";
    return QString::number(ly, 'f', 1) + " ly";
}

QString AppModel::formatRadius(double km, bool known)
{
    if (!known || km <= 0)
        return "Unknown";
    if (km >= 1e6)
        return QString::number(km / 1e6, 'f', 2) + " M km";
    if (km >= 1000)
        return QString::number(km / 1000, 'f', 2) + " k km";
    return QString::number(km, 'f', 1) + " km";
}

QString AppModel::formatMagnitude(double mag, bool known)
{
    if (!known || mag >= 90)
        return "Unknown";
    return QString::number(mag, 'f', 2);
}

QString AppModel::formatRa(double raDeg)
{
    const double h = raDeg / 15.0;
    const int hours = int(h);
    const double minutes = (h - hours) * 60.0;
    const int mins = int(minutes);
    const double seconds = (minutes - mins) * 60.0;
    return QString("%1h %2m %3s").arg(hours).arg(mins, 2, 10, QChar('0')).arg(seconds, 4, 'f', 1, QChar('0'));
}

QString AppModel::formatDec(double decDeg)
{
    const QString sign = decDeg >= 0 ? "+" : "-";
    const double absDec = qAbs(decDeg);
    const int deg = int(absDec);
    const double minutes = (absDec - deg) * 60.0;
    const int mins = int(minutes);
    const double seconds = (minutes - mins) * 60.0;
    return QString("%1%2° %3' %4\"").arg(sign).arg(deg).arg(mins, 2, 10, QChar('0')).arg(seconds, 4, 'f', 1, QChar('0'));
}

QVariantMap AppModel::recordToVariant(const UniverseRecord &record, double cosmicTime, bool onlyMeasured)
{
    if (onlyMeasured && !record.radiusKnown)
        return {};

    const QVector3D dir = directionFromRaDec(record.raDeg, record.decDeg);
    double sizeWorld = 1.0;
    if (record.radiusKnown && record.radiusKm > 0) {
        sizeWorld = qBound(0.4, std::log10(record.radiusKm + 1.0) * 0.8, 8.0);
    } else if (record.category.contains("Star", Qt::CaseInsensitive)) {
        sizeWorld = 1.2;
    } else {
        sizeWorld = 2.0;
    }

    const double scaledDist = record.distanceKnown && record.distanceLy > 0
        ? Cosmology::scaledComovingDistance(record.distanceLy, cosmicTime)
        : 1.0;
    Q_UNUSED(scaledDist);

    QVariantMap map;
    map["name"] = record.name.isEmpty() ? record.id : record.name;
    map["category"] = record.category.isEmpty() ? "Object" : record.category;
    map["source"] = record.source;
    map["radiusText"] = formatRadius(record.radiusKm, record.radiusKnown);
    map["distanceText"] = formatDistance(record.distanceLy, record.distanceKnown);
    map["sizeWorld"] = sizeWorld;
    map["x"] = dir.x();
    map["y"] = dir.y();
    map["z"] = dir.z();
    return map;
}

void AppModel::loadData()
{
    setStatusText("Loading trusted sources...");
    m_catalogLoader.loadAll();
}

void AppModel::enterTravelMode()
{
    if (m_globeMode) {
        m_globeMode = false;
        emit globeModeChanged();
    }
}

void AppModel::exitTravelMode()
{
    if (!m_globeMode) {
        m_globeMode = true;
        emit globeModeChanged();
    }
    setForwardHeld(false);
    setBackHeld(false);
    setLeftHeld(false);
    setRightHeld(false);
    setUpHeld(false);
    setDownHeld(false);
}

void AppModel::selectObject(int index)
{
    if (index < 0 || index >= m_filteredIndices.size())
        return;
    applySelection(m_filteredIndices.at(index));
}

void AppModel::focusOnSearchResult(int index)
{
    if (index < 0 || index >= m_searchResults.size())
        return;
    const QVariantMap item = m_searchResults.at(index).toMap();
    const int sourceIndex = item.value("sourceIndex", -1).toInt();
    if (sourceIndex >= 0)
        applySelection(sourceIndex);
}

void AppModel::setSearchText(const QString &text)
{
    if (m_searchText != text) {
        m_searchText = text;
        rebuildSearchResults();
        emit searchTextChanged();
        emit searchResultsChanged();
    }
}

void AppModel::setCategoryFilter(const QString &filter)
{
    if (m_categoryFilter != filter) {
        m_categoryFilter = filter;
        rebuildDisplayList();
        emit categoryFilterChanged();
        emit objectsChanged();
        emit objectCountChanged();
    }
}

void AppModel::setOnlyMeasured(bool value)
{
    if (m_onlyMeasured != value) {
        m_onlyMeasured = value;
        rebuildDisplayList();
        emit onlyMeasuredChanged();
        emit objectsChanged();
        emit objectCountChanged();
    }
}

void AppModel::setCosmicTime(double value)
{
    const double clamped = qBound(0.0, value, 13.787);
    if (!qFuzzyCompare(m_cosmicTime, clamped)) {
        m_cosmicTime = clamped;
        rebuildDisplayList();
        emit cosmicTimeChanged();
        emit objectsChanged();
    }
}

void AppModel::setForwardHeld(bool value)
{
    if (m_forwardHeld != value) {
        m_forwardHeld = value;
        emit movementChanged();
        syncMovementToTravel();
    }
}

void AppModel::setBackHeld(bool value)
{
    if (m_backHeld != value) {
        m_backHeld = value;
        emit movementChanged();
        syncMovementToTravel();
    }
}

void AppModel::setLeftHeld(bool value)
{
    if (m_leftHeld != value) {
        m_leftHeld = value;
        emit movementChanged();
        syncMovementToTravel();
    }
}

void AppModel::setRightHeld(bool value)
{
    if (m_rightHeld != value) {
        m_rightHeld = value;
        emit movementChanged();
        syncMovementToTravel();
    }
}

void AppModel::setUpHeld(bool value)
{
    if (m_upHeld != value) {
        m_upHeld = value;
        emit movementChanged();
        syncMovementToTravel();
    }
}

void AppModel::setDownHeld(bool value)
{
    if (m_downHeld != value) {
        m_downHeld = value;
        emit movementChanged();
        syncMovementToTravel();
    }
}

void AppModel::syncMovementToTravel()
{
    if (!m_travel)
        return;
    m_travel->setMovementInput(m_forwardHeld, m_backHeld, m_leftHeld, m_rightHeld, m_upHeld, m_downHeld);
}

void AppModel::onCatalogStatus(const QString &message)
{
    setStatusText(message);
}

void AppModel::onCatalogReady(const QVector<UniverseRecord> &records)
{
    if (!records.isEmpty())
        m_records = records;
    rebuildDisplayList();
    setStatusText(QString("Loaded %1 trusted records").arg(m_records.size()));
}

void AppModel::setStatusText(const QString &text)
{
    if (m_statusText != text) {
        m_statusText = text;
        emit statusTextChanged();
    }
}

void AppModel::rebuildDisplayList()
{
    m_filteredIndices.clear();
    m_displayObjects.clear();

    // Pass 1: build the filtered candidate set and a spatial index over each
    // object's world position so large catalogs can be culled instead of all
    // being pushed to the renderer.
    QVector<QVariantMap> candidateMaps;
    QVector<int> candidateSource;
    QVector<SpatialItem> items;
    for (int i = 0; i < m_records.size(); ++i) {
        const auto &record = m_records.at(i);
        if (m_categoryFilter != "All" && !record.category.contains(m_categoryFilter, Qt::CaseInsensitive))
            continue;
        const QVariantMap map = recordToVariant(record, m_cosmicTime, m_onlyMeasured);
        if (map.isEmpty())
            continue;
        const int candidateIndex = candidateMaps.size();
        candidateMaps.push_back(map);
        candidateSource.push_back(i);
        items.push_back({QVector3D(map.value("x").toFloat(), map.value("y").toFloat(), map.value("z").toFloat()), candidateIndex});
    }

    m_index.build(items);
    m_totalCandidates = candidateMaps.size();

    // Pass 2: level-of-detail / distance culling. When the candidate set
    // exceeds the render budget, keep only the objects nearest the viewer.
    QVector<int> keep;
    const bool culled = m_maxRenderedObjects > 0 && candidateMaps.size() > m_maxRenderedObjects;
    if (culled) {
        keep = m_index.kNearest(m_viewerPosition, m_maxRenderedObjects);
    } else {
        keep.reserve(candidateMaps.size());
        for (int i = 0; i < candidateMaps.size(); ++i)
            keep.push_back(i);
    }

    m_filteredIndices.reserve(keep.size());
    m_displayObjects.reserve(keep.size());
    for (int candidateIndex : keep) {
        m_filteredIndices.push_back(candidateSource.at(candidateIndex));
        m_displayObjects.push_back(candidateMaps.at(candidateIndex));
    }

    if (culled)
        setStatusText(QString("Rendering nearest %1 of %2 objects (LOD)").arg(m_displayObjects.size()).arg(m_totalCandidates));

    rebuildSearchResults();
    emit objectsChanged();
    emit objectCountChanged();
}

void AppModel::setMaxRenderedObjects(int value)
{
    const int clamped = qMax(1, value);
    if (m_maxRenderedObjects != clamped) {
        m_maxRenderedObjects = clamped;
        rebuildDisplayList();
        emit maxRenderedObjectsChanged();
    }
}

void AppModel::setViewerPosition(const QVector3D &position)
{
    m_viewerPosition = position;
    // Only the distance-culled (over-budget) case depends on the viewer
    // position, so avoid rebuilding when everything is already rendered.
    if (m_maxRenderedObjects > 0 && m_totalCandidates > m_maxRenderedObjects)
        rebuildDisplayList();
}

void AppModel::rebuildSearchResults()
{
    m_searchResults.clear();
    if (m_searchText.trimmed().isEmpty())
        return;

    const QString needle = m_searchText.trimmed();
    for (int displayIndex = 0; displayIndex < m_displayObjects.size(); ++displayIndex) {
        const QVariantMap map = m_displayObjects.at(displayIndex).toMap();
        const QString hay = map.value("name").toString() + " " + map.value("category").toString() + " " + map.value("source").toString();
        if (hay.contains(needle, Qt::CaseInsensitive)) {
            QVariantMap result = map;
            result["sourceIndex"] = m_filteredIndices.at(displayIndex);
            m_searchResults.push_back(result);
        }
    }
}

void AppModel::applySelection(int sourceIndex)
{
    if (sourceIndex < 0 || sourceIndex >= m_records.size())
        return;

    m_selectedIndex = sourceIndex;
    const UniverseRecord &record = m_records.at(sourceIndex);
    m_selectedName = record.name.isEmpty() ? record.id : record.name;
    m_selectedType = record.category.isEmpty() ? "Object" : record.category;
    m_selectedSource = record.source;
    m_selectedDistance = formatDistance(record.distanceLy, record.distanceKnown);
    m_selectedDiameter = formatRadius(record.radiusKm, record.radiusKnown);
    m_selectedMagnitude = formatMagnitude(record.magnitude, record.magnitudeKnown);
    m_selectedRA = formatRa(record.raDeg);
    m_selectedDec = formatDec(record.decDeg);
    m_travelTarget = directionFromRaDec(record.raDeg, record.decDeg);
    emit selectionChanged();
}
