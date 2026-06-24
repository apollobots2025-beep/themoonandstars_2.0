#include <QtTest/QtTest>
#include <QTemporaryDir>
#include <QStandardPaths>
#include "CatalogStore.h"
#include "Parsing.h"
#include "TravelController.h"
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

private:
    QTemporaryDir m_dataDir;
};

QTEST_MAIN(CatalogCoreTests)
#include "catalog_core_tests.moc"
