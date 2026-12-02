#include <QtTest/QtTest>
#include "../CoreLogic.h"

class TestCoreLogic : public QObject {
    Q_OBJECT

private slots:
    void testPlayerInitialization() {
        PlayerModel p("Кобе", 0.88, 5.1, 100.0, Superpower::PERFECT_ACCURACY);
        QCOMPARE(p.getName(), std::string("Кобе"));
        QCOMPARE(p.getShotAccuracy(), 0.88);
        QCOMPARE(p.getSpeed(), 5.1);
        QCOMPARE(p.getStamina(), 100.0);
        QVERIFY(!p.isSuperpowerActive());
    }

    void testSuperpowerAndStamina() {
        PlayerModel p("Влад", 0.8, 5.0, 100.0, Superpower::SPEED_BOOST);
        QVERIFY(p.activateSuperpower());
        QVERIFY(p.isSuperpowerActive());
        QCOMPARE(p.getStamina(), 50.0);
        QCOMPARE(p.getSpeed(), 7.5);
        QVERIFY(!p.activateSuperpower());

        p.deactivateSuperpower();
        QVERIFY(!p.isSuperpowerActive());
        QCOMPARE(p.getSpeed(), 5.0);

        p.updateStamina(-20.0);
        QVERIFY(!p.activateSuperpower());
    }

    void testShotPointsZones() {
        IShotCalculator* calc = ShotCalculatorFactory::createCalculator();
        QCOMPARE(calc->calculatePoints(850, 360, 1017, 360), 2);
        QCOMPARE(calc->calculatePoints(750, 360, 1017, 360), 3);
        delete calc;
    }

    void testShotProbabilityWithMockRng() {
        PlayerModel p("Карри", 0.8, 5.0, 100.0, Superpower::PERFECT_ACCURACY);
        IShotCalculator* calc = ShotCalculatorFactory::createCalculator();

        MockRNG lowRoll(0.05);
        MockRNG highRoll(0.99);

        QVERIFY(calc->isShotSuccessful(&p, 0.7, &lowRoll));
        QVERIFY(!calc->isShotSuccessful(&p, 0.7, &highRoll));

        p.activateSuperpower();
        QVERIFY(calc->isShotSuccessful(&p, 0.1, &highRoll));

        delete calc;
    }

    void testEnvironmentVariables() {
        qunsetenv("BASKET_HOST_IP");
        qunsetenv("BASKET_HOST_PORT");
        qunsetenv("BASKET_PLAYER_NAME");
        QCOMPARE(EnvConfig::getHostIp(), QString("127.0.0.1"));
        QCOMPARE(EnvConfig::getHostPort(), static_cast<quint16>(5555));

        qputenv("BASKET_HOST_IP", "10.0.0.42");
        qputenv("BASKET_HOST_PORT", "8899");
        qputenv("BASKET_PLAYER_NAME", "Максим Александрович");

        QCOMPARE(EnvConfig::getHostIp(), QString("10.0.0.42"));
        QCOMPARE(EnvConfig::getHostPort(), static_cast<quint16>(8899));
        QCOMPARE(EnvConfig::getDefaultPlayerName(), QString("Максим Александрович"));

        qunsetenv("BASKET_HOST_IP");
        qunsetenv("BASKET_HOST_PORT");
        qunsetenv("BASKET_PLAYER_NAME");
    }
};

QTEST_MAIN(TestCoreLogic)
#include "TestCoreLogic.moc"
