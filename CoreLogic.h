#ifndef CORELOGIC_H
#define CORELOGIC_H

#include <string>
#include <vector>
#include <cmath>
#include <cstdlib>
#include <QDebug>

class IObserver {
public:
    virtual ~IObserver() = default;
    virtual void onScoreChanged(int blue, int red) = 0;
};

class ISubject {
public:
    virtual ~ISubject() = default;
    virtual void addObserver(IObserver* observer) = 0;
    virtual void removeObserver(IObserver* observer) = 0;
    virtual void notifyScore(int blue, int red) = 0;
};

enum class Superpower {
    NONE,
    SPEED_BOOST,
    PERFECT_ACCURACY,
    STUN_OPPONENTS,
    INVISIBILITY_AND_STRIKE
};

class PlayerModel {
private:
    std::string name;
    double shotAccuracy;
    double speed;
    double stamina;
    Superpower superpower;
    bool superpowerActive;

public:
    PlayerModel(const std::string& n, double acc, double spd, double stam, Superpower sp)
        : name(n), shotAccuracy(acc), speed(spd), stamina(stam), superpower(sp), superpowerActive(false) {}

    std::string getName() const { return name; }

    double getShotAccuracy() const {
        if (superpowerActive && superpower == Superpower::PERFECT_ACCURACY) return 1.0;
        return shotAccuracy;
    }

    double getSpeed() const {
        if (superpowerActive && superpower == Superpower::SPEED_BOOST) return speed * 1.5;
        return speed;
    }

    double getStamina() const { return stamina; }
    Superpower getSuperpower() const { return superpower; }
    bool isSuperpowerActive() const { return superpowerActive; }

    bool activateSuperpower() {
        if (stamina >= 50.0 && !superpowerActive && superpower != Superpower::NONE) {
            superpowerActive = true;
            stamina -= 50.0;
            return true;
        }
        return false;
    }

    void deactivateSuperpower() {
        superpowerActive = false;
    }

    void updateStamina(double delta) {
        stamina += delta;
        if (stamina > 100.0) stamina = 100.0;
        if (stamina < 0.0) stamina = 0.0;
    }
};

class IRandomGenerator {
public:
    virtual ~IRandomGenerator() = default;
    virtual double generate() = 0;
};

class RealRandomGenerator : public IRandomGenerator {
public:
    double generate() override {
        return static_cast<double>(std::rand()) / RAND_MAX;
    }
};

class MockRNG : public IRandomGenerator {
private:
    double fixedValue;
public:
    MockRNG(double val) : fixedValue(val) {}
    double generate() override { return fixedValue; }
};

class IShotCalculator {
public:
    virtual ~IShotCalculator() = default;
    virtual int calculatePoints(double pX, double pY, double hX, double hY) = 0;
    virtual bool isShotSuccessful(PlayerModel* player, double meterValue, IRandomGenerator* rng) = 0;
};

class ShotCalculator : public IShotCalculator {
public:
    int calculatePoints(double pX, double pY, double hX, double hY) override {
        double dist = std::sqrt(std::pow(pX - hX, 2) + std::pow(pY - hY, 2));
        return (dist > 213.0) ? 3 : 2;
    }

    bool isShotSuccessful(PlayerModel* player, double meterValue, IRandomGenerator* rng) override {
        if (player->isSuperpowerActive() && player->getSuperpower() == Superpower::PERFECT_ACCURACY) {
            return true;
        }
        double baseChance = player->getShotAccuracy();
        double timingModifier = 1.0 - std::abs(meterValue - 0.7);
        return (rng->generate() < (baseChance * timingModifier));
    }
};

class LoggingShotDecorator : public IShotCalculator {
private:
    IShotCalculator* wrappedCalculator;
public:
    LoggingShotDecorator(IShotCalculator* calc) : wrappedCalculator(calc) {}
    ~LoggingShotDecorator() { delete wrappedCalculator; }

    int calculatePoints(double pX, double pY, double hX, double hY) override {
        int pts = wrappedCalculator->calculatePoints(pX, pY, hX, hY);
        qDebug() << "[DECORATOR LOG] Расчет очков за попадание. Результат:" << pts;
        return pts;
    }

    bool isShotSuccessful(PlayerModel* player, double meterValue, IRandomGenerator* rng) override {
        bool result = wrappedCalculator->isShotSuccessful(player, meterValue, rng);
        qDebug() << "[DECORATOR LOG] Проверка броска для:" << player->getName().c_str()
                 << "Результат:" << (result ? "УСПЕХ" : "ПРОМАХ");
        return result;
    }
};

class ShotCalculatorFactory {
public:
    static IShotCalculator* createCalculator() {
        return new LoggingShotDecorator(new ShotCalculator());
    }
};

class CoreUnitTester {
public:
    static bool runTests() {
        qDebug() << "========================================";
        qDebug() << "STATUS: STARTING CORELOGIC UNIT TESTS...";
        qDebug() << "========================================";

        PlayerModel p1("TestPlayer", 0.8, 5.0, 100.0, Superpower::SPEED_BOOST);

        if (p1.getName() != "TestPlayer") {
            qDebug() << "[FAIL] Тест имени игрока провален! Ожидалось: TestPlayer";
            return false;
        }
        qDebug() << "[PASS] Имя сущности инициализировано верно.";

        if (p1.getShotAccuracy() != 0.8) {
            qDebug() << "[FAIL] Базовая точность не совпадает.";
            return false;
        }
        qDebug() << "[PASS] Точность модели соответствует базовой.";

        if (!p1.activateSuperpower()) {
            qDebug() << "[FAIL] Не удалось активировать суперспособность при 100% стамины.";
            return false;
        }
        if (p1.getStamina() != 50.0) {
            qDebug() << "[FAIL] Расход стамины рассчитан неверно. Ожидалось: 50.0";
            return false;
        }
        if (p1.getSpeed() != 7.5) {
            qDebug() << "[FAIL] Множитель скорости SPEED_BOOST не применился.";
            return false;
        }
        qDebug() << "[PASS] Изменение характеристик при суперспособности работает.";

        p1.deactivateSuperpower();
        if (p1.getSpeed() != 5.0) {
            qDebug() << "[FAIL] Скорость не вернулась к исходной после деактивации.";
            return false;
        }
        qDebug() << "[PASS] Деактивация суперспособности восстанавливает параметры.";

        IShotCalculator* testCalc = ShotCalculatorFactory::createCalculator();
        if (testCalc->calculatePoints(0, 0, 0, 0) != 2) {
            qDebug() << "[FAIL] Ошибка расчета 2-очковой дистанции.";
            delete testCalc;
            return false;
        }
        if (testCalc->calculatePoints(0, 0, 220, 0) != 3) {
            qDebug() << "[FAIL] Ошибка расчета 3-очковой дистанции.";
            delete testCalc;
            return false;
        }
        qDebug() << "[PASS] Расчет зон попадания (2/3 очка) выполнен без ошибок.";

        MockRNG mockHit(0.01);
        if (!testCalc->isShotSuccessful(&p1, 0.7, &mockHit)) {
            qDebug() << "[FAIL] Расчет броска с идеальным таймингом и MockRNG дал ложный промах.";
            delete testCalc;
            return false;
        }
        qDebug() << "[PASS] Изолированное тестирование логики броска с MockRNG успешно.";

        delete testCalc;
        qDebug() << "========================================";
        qDebug() << "STATUS: ALL UNIT TESTS PASSED -> TRUE";
        qDebug() << "========================================";
        return true;
    }
};

#endif