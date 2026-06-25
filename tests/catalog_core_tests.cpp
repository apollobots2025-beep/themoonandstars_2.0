#include <QtTest/QtTest>
#include <QTemporaryDir>
#include <QStandardPaths>
#include "CatalogStore.h"
#include "Parsing.h"
#include "TravelController.h"
#include "SpatialIndex.h"
#include <algorithm>

class CatalogCoreTests : public QObject
{
    Q_OBJECT
private slots:
    void initTestCase()
    {
        QVERIFY(m_dataDir.isValid());
        QStandardPaths::setTestModeEnabled(true);
    }

    void builtInSeedsContainMajorObjectClasses()
    {
        const auto messier = seedMessierRecords("test-messier");
        const auto ngc = seedNgcRecords("test-ngc");
        QVERIFY(messier.size() >= 4);
        QVERIFY(ngc.size() >= 3);
        QVERIFY(std::any_of(messier.cbegin(), messier.cend(), [](const UniverseRecord &r) { return r.category.contains("Galaxy"); }));
        QVERIFY(std::any_of(ngc.cbegin(), ngc.cend(), [](const UniverseRecord &r) { return r.category.contains("Nebula"); }));
    }

    void sqliteStorePersistsAndPagesRecords()
    {
        CatalogStore store;
        QVERIFY(store.open());
        auto records = seedMessierRecords("store-test");
        QVERIFY(store.upsertRecords(records));

        const auto page = store.loadPage(0, 2, "Galaxy");
        QVERIFY(!page.isEmpty());
        QVERIFY(page.size() <= 2);
        QVERIFY(std::all_of(page.cbegin(), page.cend(), [](const UniverseRecord &r) { return r.category.contains("Galaxy"); }));
    }

    void travelControllerAcceleratesWithoutFixedSpeedCap()
    {
        TravelController travel;
        travel.setActive(true);
        travel.setVelocityMode("hyperboost");
        travel.setMovementInput(true, false, false, false, false, false);

        QTest::qWait(80);
        const double firstSpeed = travel.speed();
        QVERIFY(firstSpeed > 0.0);

        QTest::qWait(160);
        QVERIFY(travel.speed() > firstSpeed);

        travel.brake();
        QVERIFY(travel.speed() < firstSpeed);
    }

    void octreeRadiusAndFrustumCullingSelectSubset()
    {
        QVector<SpatialItem> items;
        for (int x = -10; x <= 10; ++x)
            for (int y = -10; y <= 10; ++y)
                items.push_back({QVector3D(float(x), float(y), 0.0f), x * 100 + y});

        Octree tree;
        tree.build(items);
        QCOMPARE(tree.size(), items.size());

        const auto nearItems = tree.queryRadius(QVector3D(0, 0, 0), 1.2f);
        QVERIFY(!nearItems.isEmpty());
        QVERIFY(nearItems.size() < items.size());
        // Only (0,0) and the four axis neighbours fall within radius 1.2; the
        // diagonal neighbours sit at distance ~1.414 and are excluded.
        QCOMPARE(nearItems.size(), 5);

        const Frustum frustum = Frustum::perspective(QVector3D(0, 0, 30), QVector3D(0, 0, -1), QVector3D(0, 1, 0), 30.0f, 1.0f, 1.0f, 100.0f);
        const auto visible = tree.queryFrustum(frustum);
        QVERIFY(!visible.isEmpty());
        QVERIFY(visible.size() < items.size());
        QVERIFY(frustum.containsPoint(QVector3D(0, 0, 0)));
        QVERIFY(!frustum.containsPoint(QVector3D(50, 0, 0)));
    }

    void octreeKNearestReturnsClosestInOrder()
    {
        QVector<SpatialItem> items;
        for (int i = 0; i < 1000; ++i)
            items.push_back({QVector3D(float(i), 0.0f, 0.0f), i});

        Octree tree;
        tree.build(items);

        const auto nearest = tree.kNearest(QVector3D(3.2f, 0, 0), 4);
        QCOMPARE(nearest.size(), 4);
        // Closest to x=3.2 are payloads 3,4,2,5 in increasing distance order.
        QCOMPARE(nearest.at(0), 3);
        QCOMPARE(nearest.at(1), 4);
        QVERIFY(nearest.contains(2));
        QVERIFY(nearest.contains(5));
    }

private:
    QTemporaryDir m_dataDir;
};

QTEST_MAIN(CatalogCoreTests)
#include "catalog_core_tests.moc"
