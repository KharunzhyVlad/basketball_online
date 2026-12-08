#ifndef GAMESCENEWIDGET_H
#define GAMESCENEWIDGET_H

#include <QWidget>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QGraphicsEllipseItem>
#include <QGraphicsRectItem>
#include <QGraphicsProxyWidget>
#include <QLabel>
#include <QTimer>
#include <QProgressBar>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QShowEvent>
#include <QResizeEvent>
#include <QMediaPlayer>
#include <QAudioOutput>
#include <map>
#include <vector>
#include <QPointF>
#include "CoreLogic.h"
#include "NetworkManager.h"

class ScoreBoardObserver : public IObserver {
private:
    QLabel* sLabel;
public:
    ScoreBoardObserver(QLabel* score) : sLabel(score) {}
    void onScoreChanged(int blue, int red) override {
        sLabel->setText(QString("%1 : %2").arg(blue).arg(red));
    }
};

class GameSceneWidget : public QWidget, public ISubject {
    Q_OBJECT
public:
    GameSceneWidget(QWidget *parent = nullptr);
    ~GameSceneWidget();
    void setupGame(int mode, const QString& p1Name, const QString& p2Name);
    void releaseControl();
    void setNetwork(NetworkManager* net);
    void shutdownNetwork();
    void addObserver(IObserver* observer) override;
    void removeObserver(IObserver* observer) override;
    void notifyScore(int blue, int red) override;

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

signals:
    void backToMenuRequested();

private slots:
    void updatePhysics();
    void updateMatchTimer();
    void updateCountdown();
    void sendState();

private:
    // --- сетевой режим (gameMode == 4) ---
    NetworkManager* netManager = nullptr;
    bool netActive = false;
    QTimer* netTimer = nullptr;
    std::map<int, bool> remoteKeys;   // ввод удалённого игрока (на хосте)
    QString lastNetMsg;
    bool netStarted = false;

    bool isTwoPlayer() const { return gameMode == 2 || gameMode == 4; }
    bool isNetHost() const { return gameMode == 4 && netManager && netManager->isServer(); }
    bool isNetClient() const { return gameMode == 4 && netManager && !netManager->isServer(); }
    static int normalizeKey(QKeyEvent* event);
    void sendInput(int key, bool pressed);
    void onNetMessage(const QJsonObject& msg);
    void applyState(const QJsonObject& st);

    QGraphicsView* view;
    QGraphicsScene* scene;
    QGraphicsEllipseItem* ballItem;
    std::vector<QGraphicsEllipseItem*> myTeam;
    std::vector<QGraphicsEllipseItem*> botTeam;
    QLabel* scoreLabel;
    QLabel* timeLabel;
    QLabel* stateLabel;

    QProgressBar* shotMeter;
    QGraphicsProxyWidget* shotMeterProxy;

    QProgressBar* shotMeter2;
    QGraphicsProxyWidget* shotMeterProxy2;

    QTimer* gameLoopTimer;
    QTimer* matchTimer;
    QTimer* countdownTimer;

    QMediaPlayer* fansAudio;
    QMediaPlayer* foulAudio;
    QMediaPlayer* startAudio;

    QAudioOutput* fansOut;
    QAudioOutput* foulOut;
    QAudioOutput* startOut;
    bool isMuted = false;

    double p1Athleticism = 1.0;
    double p2Athleticism = 1.0;

    std::vector<IObserver*> observers;
    PlayerModel* p1Model;
    PlayerModel* p2Model;
    IRandomGenerator* rng;

    IShotCalculator* shotCalculator;

    std::map<int, bool> keys;
    int gameMode = 1;
    int blueScore = 0;
    int redScore = 0;
    int remainingTime = 120;
    int countdownValue = 3;

    double ballX = 640;
    double ballY = 360;
    int ballPossession = 0;
    bool isShooting = false;
    double shotMeterValue = 0.0;
    bool isShooting2 = false;
    double shotMeterValue2 = 0.0;
    bool isDeadBall = false;

    bool isBallInAir = false;
    bool isPass = false;
    int passTargetTeam = 0;
    int passTargetIndex = 0;
    double ballTargetX = 0;
    double ballTargetY = 0;
    double startBallX = 0;
    double startBallY = 0;
    int framesInAir = 0;
    int maxFramesInAir = 30;
    bool shotWasSuccessful = false;
    int lastShootingTeam = 0;

    int activePlayerIndex = 0;
    int activeBotIndex = 0;
    int p1StunTimer = 0;
    std::vector<QPointF> blueBasePositions;
    std::vector<QPointF> redBasePositions;
    std::vector<int> botStunTimers;
    std::vector<int> botSprintTimers;

    QWidget* mobileOverlay;

    void applyCharacterStats(const QString& name, double& acc, double& spd, double& ath, Superpower& sp);
    void movePlayer(QGraphicsEllipseItem* item, double dx, double dy);
    void moveEntity(QGraphicsEllipseItem* item, double tx, double ty, double speed);
    void updateAIMovement();
    void releaseShooting();
    void releaseShootingP2();
    void botShoot();
    void passBall(double sx, double sy, double tx, double ty, int team, int targetIdx);
    void scoreGoal(int team, int pts);
    void resetPositions(int newPossession);
    void showStatusMessage(const QString& msg);
    void setupMobileControls();
    void checkWinCondition();
};

#endif
