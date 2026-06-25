#pragma once
#include <QObject>
#include <QVariantList>
#include <QVector3D>
#include "CatalogLoader.h"
#include "SpatialIndex.h"

class TravelController;

class AppModel : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool globeMode READ globeMode NOTIFY globeModeChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusTextChanged)
    Q_PROPERTY(int objectCount READ objectCount NOTIFY objectCountChanged)
    Q_PROPERTY(int totalObjectCount READ totalObjectCount NOTIFY objectCountChanged)
    Q_PROPERTY(int maxRenderedObjects READ maxRenderedObjects WRITE setMaxRenderedObjects NOTIFY maxRenderedObjectsChanged)
    Q_PROPERTY(QVariantList objects READ objects NOTIFY objectsChanged)
    Q_PROPERTY(QVariantList searchResults READ searchResults NOTIFY searchResultsChanged)
    Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY searchTextChanged)
    Q_PROPERTY(QString categoryFilter READ categoryFilter WRITE setCategoryFilter NOTIFY categoryFilterChanged)
    Q_PROPERTY(bool onlyMeasured READ onlyMeasured WRITE setOnlyMeasured NOTIFY onlyMeasuredChanged)
    Q_PROPERTY(double cosmicTime READ cosmicTime WRITE setCosmicTime NOTIFY cosmicTimeChanged)
    Q_PROPERTY(QString selectedName READ selectedName NOTIFY selectionChanged)
    Q_PROPERTY(QString selectedType READ selectedType NOTIFY selectionChanged)
    Q_PROPERTY(QString selectedSource READ selectedSource NOTIFY selectionChanged)
    Q_PROPERTY(QString selectedDistance READ selectedDistance NOTIFY selectionChanged)
    Q_PROPERTY(QString selectedDiameter READ selectedDiameter NOTIFY selectionChanged)
    Q_PROPERTY(QString selectedMagnitude READ selectedMagnitude NOTIFY selectionChanged)
    Q_PROPERTY(QString selectedRA READ selectedRA NOTIFY selectionChanged)
    Q_PROPERTY(QString selectedDec READ selectedDec NOTIFY selectionChanged)
    Q_PROPERTY(QVector3D travelTarget READ travelTarget NOTIFY selectionChanged)
    Q_PROPERTY(bool forwardHeld READ forwardHeld WRITE setForwardHeld NOTIFY movementChanged)
    Q_PROPERTY(bool backHeld READ backHeld WRITE setBackHeld NOTIFY movementChanged)
    Q_PROPERTY(bool leftHeld READ leftHeld WRITE setLeftHeld NOTIFY movementChanged)
    Q_PROPERTY(bool rightHeld READ rightHeld WRITE setRightHeld NOTIFY movementChanged)
    Q_PROPERTY(bool upHeld READ upHeld WRITE setUpHeld NOTIFY movementChanged)
    Q_PROPERTY(bool downHeld READ downHeld WRITE setDownHeld NOTIFY movementChanged)

public:
    explicit AppModel(QObject *parent = nullptr);
    ~AppModel();

    void setTravelController(TravelController *controller);

    bool globeMode() const { return m_globeMode; }
    QString statusText() const { return m_statusText; }
    int objectCount() const { return m_displayObjects.size(); }
    int totalObjectCount() const { return m_totalCandidates; }
    int maxRenderedObjects() const { return m_maxRenderedObjects; }
    QVariantList objects() const { return m_displayObjects; }
    QVariantList searchResults() const { return m_searchResults; }
    QString searchText() const { return m_searchText; }
    QString categoryFilter() const { return m_categoryFilter; }
    bool onlyMeasured() const { return m_onlyMeasured; }
    double cosmicTime() const { return m_cosmicTime; }
    QString selectedName() const { return m_selectedName; }
    QString selectedType() const { return m_selectedType; }
    QString selectedSource() const { return m_selectedSource; }
    QString selectedDistance() const { return m_selectedDistance; }
    QString selectedDiameter() const { return m_selectedDiameter; }
    QString selectedMagnitude() const { return m_selectedMagnitude; }
    QString selectedRA() const { return m_selectedRA; }
    QString selectedDec() const { return m_selectedDec; }
    QVector3D travelTarget() const { return m_travelTarget; }
    bool forwardHeld() const { return m_forwardHeld; }
    bool backHeld() const { return m_backHeld; }
    bool leftHeld() const { return m_leftHeld; }
    bool rightHeld() const { return m_rightHeld; }
    bool upHeld() const { return m_upHeld; }
    bool downHeld() const { return m_downHeld; }

    void setSearchText(const QString &text);
    void setCategoryFilter(const QString &filter);
    void setOnlyMeasured(bool value);
    void setCosmicTime(double value);
    void setMaxRenderedObjects(int value);
    void setForwardHeld(bool value);
    void setBackHeld(bool value);
    void setLeftHeld(bool value);
    void setRightHeld(bool value);
    void setUpHeld(bool value);
    void setDownHeld(bool value);

    Q_INVOKABLE void loadData();
    Q_INVOKABLE void enterTravelMode();
    Q_INVOKABLE void exitTravelMode();
    Q_INVOKABLE void selectObject(int index);
    Q_INVOKABLE void focusOnSearchResult(int index);
    Q_INVOKABLE void setViewerPosition(const QVector3D &position);

signals:
    void globeModeChanged();
    void statusTextChanged();
    void objectCountChanged();
    void objectsChanged();
    void searchResultsChanged();
    void searchTextChanged();
    void categoryFilterChanged();
    void onlyMeasuredChanged();
    void cosmicTimeChanged();
    void maxRenderedObjectsChanged();
    void selectionChanged();
    void movementChanged();

private slots:
    void onCatalogStatus(const QString &message);
    void onCatalogReady(const QVector<UniverseRecord> &records);

private:
    static QVariantMap recordToVariant(const UniverseRecord &record, double cosmicTime, bool onlyMeasured);
    static QVector3D directionFromRaDec(double raDeg, double decDeg);
    static QString formatDistance(double ly, bool known);
    static QString formatRadius(double km, bool known);
    static QString formatMagnitude(double mag, bool known);
    static QString formatRa(double raDeg);
    static QString formatDec(double decDeg);

    void rebuildDisplayList();
    void rebuildSearchResults();
    void applySelection(int sourceIndex);
    void setStatusText(const QString &text);
    void syncMovementToTravel();

    bool m_globeMode = true;
    QString m_statusText = "Ready";
    QString m_searchText;
    QString m_categoryFilter = "All";
    bool m_onlyMeasured = false;
    double m_cosmicTime = 13.787;
    QString m_selectedName = "No object selected";
    QString m_selectedType = "-";
    QString m_selectedSource = "-";
    QString m_selectedDistance = "-";
    QString m_selectedDiameter = "-";
    QString m_selectedMagnitude = "-";
    QString m_selectedRA = "-";
    QString m_selectedDec = "-";
    QVector3D m_travelTarget;
    bool m_forwardHeld = false;
    bool m_backHeld = false;
    bool m_leftHeld = false;
    bool m_rightHeld = false;
    bool m_upHeld = false;
    bool m_downHeld = false;

    QVector<UniverseRecord> m_records;
    Octree m_index;
    int m_totalCandidates = 0;
    int m_maxRenderedObjects = 50000;
    QVector3D m_viewerPosition;
    QVector<int> m_filteredIndices;
    QVariantList m_displayObjects;
    QVariantList m_searchResults;
    int m_selectedIndex = -1;
    CatalogLoader m_catalogLoader;
    TravelController *m_travel = nullptr;
};
