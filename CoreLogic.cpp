#include "CoreLogic.h"
#include <cmath>
#include <cstdlib>
#include <QDebug>
#include <QtGlobal>

PlayerModel::PlayerModel(const std::string& n, double acc, double spd, double stam, Superpower sp)
    : name(n), shotAccuracy(acc), speed(spd), stamina(stam), superpower(sp), superpowerActive(false) {}

std::string PlayerModel::getName() const { return name; }

double PlayerModel::getShotAccuracy() const {
    if (superpowerActive && superpower == Superpower::PERFECT_ACCURACY) return 1.0;
    return shotAccuracy;
}

double PlayerModel::getSpeed() const {
    if (superpowerActive && superpower == Superpower::SPEED_BOOST) return speed * 1.5;
    return speed;
}

double PlayerModel::getStamina() const { return stamina; }
Superpower PlayerModel::getSuperpower() const { return superpower; }
bool PlayerModel::isSuperpowerActive() const { return superpowerActive; }

bool PlayerModel::activateSuperpower() {
    if (stamina >= 50.0 && !superpowerActive && superpower != Superpower::NONE) {
        superpowerActive = true;
        stamina -= 50.0;
        return true;
    }
    return false;
}

void PlayerModel::deactivateSuperpower() { superpowerActive = false; }

void PlayerModel::updateStamina(double delta) {
    stamina += delta;
    if (stamina > 100.0) stamina = 100.0;
    if (stamina < 0.0) stamina = 0.0;
}

double RealRandomGenerator::generate() {
    return static_cast<double>(std::rand()) / RAND_MAX;
}

MockRNG::MockRNG(double val) : fixedValue(val) {}
double MockRNG::generate() { return fixedValue; }

int ShotCalculator::calculatePoints(double pX, double pY, double hX, double hY) {
    double dist = std::sqrt(std::pow(pX - hX, 2) + std::pow(pY - hY, 2));
    return (dist > 213.0) ? 3 : 2;
}

bool ShotCalculator::isShotSuccessful(PlayerModel* player, double meterValue, IRandomGenerator* rng) {
    if (player->isSuperpowerActive() && player->getSuperpower() == Superpower::PERFECT_ACCURACY) {
        return true;
    }
    double baseChance = player->getShotAccuracy();
    double timingModifier = 1.0 - std::abs(meterValue - 0.7);
    return (rng->generate() < (baseChance * timingModifier));
}

LoggingShotDecorator::LoggingShotDecorator(IShotCalculator* calc)
    : wrappedCalculator(calc) {}

LoggingShotDecorator::~LoggingShotDecorator() { delete wrappedCalculator; }

int LoggingShotDecorator::calculatePoints(double pX, double pY, double hX, double hY) {
    int pts = wrappedCalculator->calculatePoints(pX, pY, hX, hY);
    qDebug() << "[DECORATOR LOG] Расчет очков за попадание. Результат:" << pts;
    return pts;
}

bool LoggingShotDecorator::isShotSuccessful(PlayerModel* player, double meterValue, IRandomGenerator* rng) {
    bool result = wrappedCalculator->isShotSuccessful(player, meterValue, rng);
    qDebug() << "[DECORATOR LOG] Проверка броска для:" << player->getName().c_str()
             << "Результат:" << (result ? "УСПЕХ" : "ПРОМАХ");
    return result;
}

IShotCalculator* ShotCalculatorFactory::createCalculator() {
    return new LoggingShotDecorator(new ShotCalculator());
}

QString EnvConfig::getHostIp() {
    return qEnvironmentVariable("BASKET_HOST_IP", "127.0.0.1");
}

quint16 EnvConfig::getHostPort() {
    bool ok = false;
    int port = qEnvironmentVariableIntValue("BASKET_HOST_PORT", &ok);
    return (ok && port > 0 && port <= 65535) ? static_cast<quint16>(port) : 5555;
}

QString EnvConfig::getDefaultPlayerName() {
    return qEnvironmentVariable("BASKET_PLAYER_NAME", "Майкл Джордан");
}

bool CoreUnitTester::runTests() {
    PlayerModel p1("TestPlayer", 0.8, 5.0, 100.0, Superpower::SPEED_BOOST);
    if (p1.getName() != "TestPlayer" || p1.getShotAccuracy() != 0.8) return false;
    if (!p1.activateSuperpower() || p1.getStamina() != 50.0 || p1.getSpeed() != 7.5) return false;
    p1.deactivateSuperpower();
    if (p1.getSpeed() != 5.0) return false;

    IShotCalculator* testCalc = ShotCalculatorFactory::createCalculator();
    MockRNG mockHit(0.01);
    bool ok = (testCalc->calculatePoints(0, 0, 0, 0) == 2) &&
              (testCalc->calculatePoints(0, 0, 220, 0) == 3) &&
              testCalc->isShotSuccessful(&p1, 0.7, &mockHit);
    delete testCalc;
    return ok;
}
