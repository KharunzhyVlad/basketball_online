#ifndef CORELOGIC_H
#define CORELOGIC_H

#include <string>
#include <vector>
#include <QString>
#include "BasketCoreExport.h"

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

class BASKETCORE_EXPORT PlayerModel {
private:
    std::string name;
    double shotAccuracy;
    double speed;
    double stamina;
    Superpower superpower;
    bool superpowerActive;

public:
    PlayerModel(const std::string& n, double acc, double spd, double stam, Superpower sp);

    std::string getName() const;
    double getShotAccuracy() const;
    double getSpeed() const;
    double getStamina() const;
    Superpower getSuperpower() const;
    bool isSuperpowerActive() const;

    bool activateSuperpower();
    void deactivateSuperpower();
    void updateStamina(double delta);
};

class IRandomGenerator {
public:
    virtual ~IRandomGenerator() = default;
    virtual double generate() = 0;
};

class BASKETCORE_EXPORT RealRandomGenerator : public IRandomGenerator {
public:
    double generate() override;
};

class BASKETCORE_EXPORT MockRNG : public IRandomGenerator {
private:
    double fixedValue;
public:
    explicit MockRNG(double val);
    double generate() override;
};

class IShotCalculator {
public:
    virtual ~IShotCalculator() = default;
    virtual int calculatePoints(double pX, double pY, double hX, double hY) = 0;
    virtual bool isShotSuccessful(PlayerModel* player, double meterValue, IRandomGenerator* rng) = 0;
};

class BASKETCORE_EXPORT ShotCalculator : public IShotCalculator {
public:
    int calculatePoints(double pX, double pY, double hX, double hY) override;
    bool isShotSuccessful(PlayerModel* player, double meterValue, IRandomGenerator* rng) override;
};

class BASKETCORE_EXPORT LoggingShotDecorator : public IShotCalculator {
private:
    IShotCalculator* wrappedCalculator;
public:
    explicit LoggingShotDecorator(IShotCalculator* calc);
    ~LoggingShotDecorator() override;

    int calculatePoints(double pX, double pY, double hX, double hY) override;
    bool isShotSuccessful(PlayerModel* player, double meterValue, IRandomGenerator* rng) override;
};

class BASKETCORE_EXPORT ShotCalculatorFactory {
public:
    static IShotCalculator* createCalculator();
};

class BASKETCORE_EXPORT EnvConfig {
public:
    static QString getHostIp();
    static quint16 getHostPort();
    static QString getDefaultPlayerName();
};

class BASKETCORE_EXPORT CoreUnitTester {
public:
    static bool runTests();
};

#endif // CORELOGIC_H
