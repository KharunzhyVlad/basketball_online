#include "GameSceneWidget.h"
#include <QGraphicsProxyWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QPainterPath>
#include <QPushButton>
#include <algorithm>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

GameSceneWidget::GameSceneWidget(QWidget *parent) : QWidget(parent),
    p1Model(nullptr), p2Model(nullptr), rng(new RealRandomGenerator()), mobileOverlay(nullptr)
{
    shotCalculator = ShotCalculatorFactory::createCalculator();

    setFocusPolicy(Qt::StrongFocus);

    scene = new QGraphicsScene(this);
    scene->setSceneRect(0, 0, 1280, 720);
    scene->setBackgroundBrush(QBrush(Qt::black));

    QLinearGradient floorGrad(0, 0, 0, 720);
    floorGrad.setColorAt(0, QColor(240, 160, 95));
    floorGrad.setColorAt(1, QColor(195, 110, 50));
    scene->addRect(50, 50, 1180, 620, QPen(Qt::NoPen), QBrush(floorGrad));
    scene->addRect(50, 50, 1180, 620, QPen(Qt::white, 3), QBrush(Qt::NoBrush));

    scene->addRect(50, 260, 240, 200, QPen(Qt::white, 2), QBrush(Qt::NoBrush));
    scene->addRect(990, 260, 240, 200, QPen(Qt::white, 2), QBrush(Qt::NoBrush));
    scene->addEllipse(560, 280, 160, 160, QPen(Qt::white, 2), QBrush(Qt::NoBrush));
    scene->addLine(640, 50, 640, 670, QPen(Qt::white, 3));

    scene->addRect(240, 290, 8, 140, QPen(Qt::black), QBrush(Qt::white));
    scene->addEllipse(248, 345, 30, 30, QPen(Qt::red, 4), QBrush(Qt::NoBrush));
    scene->addRect(1032, 290, 8, 140, QPen(Qt::black), QBrush(Qt::white));
    scene->addEllipse(1002, 345, 30, 30, QPen(Qt::red, 4), QBrush(Qt::NoBrush));

    QPainterPath leftArc;
    leftArc.arcMoveTo(50, 160, 400, 400, 270);
    leftArc.arcTo(50, 160, 400, 400, 270, 180);
    scene->addPath(leftArc, QPen(Qt::white, 3));

    QPainterPath rightArc;
    rightArc.arcMoveTo(830, 160, 400, 400, 90);
    rightArc.arcTo(830, 160, 400, 400, 90, 180);
    scene->addPath(rightArc, QPen(Qt::white, 3));

    ballItem = scene->addEllipse(0, 0, 16, 16, QPen(Qt::black, 1), QBrush(QColor(255, 120, 0)));
    ballItem->setZValue(10);

    view = new QGraphicsView(scene, this);
    view->setRenderHint(QPainter::Antialiasing);
    view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    view->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    view->setFocusPolicy(Qt::NoFocus);
    view->setInteractive(true);
    view->setFrameShape(QFrame::NoFrame);

    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->addWidget(view);

    QWidget* hud = new QWidget();
    hud->setStyleSheet("background-color: rgba(0,0,0,160); border-radius: 8px;");
    hud->setFixedSize(1200, 60);

    QHBoxLayout* hudLayout = new QHBoxLayout(hud);
    scoreLabel = new QLabel("0 : 0", hud);
    scoreLabel->setStyleSheet("color: #ff6d00; font-size: 28px; font-weight: bold;");
    timeLabel = new QLabel("02:00", hud);
    timeLabel->setStyleSheet("color: white; font-size: 24px;");
    stateLabel = new QLabel("ПРИГОТОВИТЬСЯ...", hud);
    stateLabel->setStyleSheet("color: #00e5ff; font-size: 20px; font-weight: bold;");

    QPushButton* btnMute = new QPushButton("ЗВУК: ВКЛ", hud);
    btnMute->setStyleSheet("QPushButton { background-color: #37474f; color: white; font-weight: bold; border-radius: 4px; padding: 5px 15px; } QPushButton:pressed { background-color: #4f5b62; }");
    btnMute->setFocusPolicy(Qt::NoFocus);

    QPushButton* btnLeave = new QPushButton("ВЫЙТИ", hud);
    btnLeave->setStyleSheet("QPushButton { background-color: #d32f2f; color: white; font-weight: bold; border-radius: 4px; padding: 5px 15px; } QPushButton:pressed { background-color: #b71c1c; }");
    btnLeave->setFocusPolicy(Qt::NoFocus);
    connect(btnLeave, &QPushButton::clicked, this, &GameSceneWidget::backToMenuRequested);

    hudLayout->addWidget(scoreLabel);
    hudLayout->addStretch();
    hudLayout->addWidget(stateLabel);
    hudLayout->addStretch();
    hudLayout->addWidget(timeLabel);
    hudLayout->addWidget(btnMute);
    hudLayout->addWidget(btnLeave);

    QGraphicsProxyWidget* hudProxy = scene->addWidget(hud);
    hudProxy->setPos(40, 60);
    hudProxy->setZValue(100);

    shotMeter = new QProgressBar();
    shotMeter->setRange(0, 100);
    shotMeter->setValue(0);
    shotMeter->setTextVisible(false);
    shotMeter->setFocusPolicy(Qt::NoFocus);
    shotMeter->setStyleSheet("QProgressBar { border: 2px solid white; background: rgba(0,0,0,100); height: 15px; border-radius: 4px; } QProgressBar::chunk { background-color: #00e676; }");
    shotMeter->resize(200, 20);

    shotMeterProxy = scene->addWidget(shotMeter);
    shotMeterProxy->setZValue(100);
    shotMeterProxy->hide();

    shotMeter2 = new QProgressBar();
    shotMeter2->setRange(0, 100);
    shotMeter2->setValue(0);
    shotMeter2->setTextVisible(false);
    shotMeter2->setFocusPolicy(Qt::NoFocus);
    shotMeter2->setStyleSheet("QProgressBar { border: 2px solid white; background: rgba(0,0,0,100); height: 15px; border-radius: 4px; } QProgressBar::chunk { background-color: #00e5ff; }");
    shotMeter2->resize(200, 20);

    shotMeterProxy2 = scene->addWidget(shotMeter2);
    shotMeterProxy2->setZValue(100);
    shotMeterProxy2->hide();

    fansAudio = new QMediaPlayer(this);
    fansOut = new QAudioOutput(this);
    fansAudio->setAudioOutput(fansOut);
    fansAudio->setSource(QUrl("qrc:/fans.mp3"));
    fansAudio->setLoops(QMediaPlayer::Infinite);
    fansOut->setVolume(0.3);

    foulAudio = new QMediaPlayer(this);
    foulOut = new QAudioOutput(this);
    foulAudio->setAudioOutput(foulOut);
    foulAudio->setSource(QUrl("qrc:/foul.mp3"));
    foulOut->setVolume(0.6);

    startAudio = new QMediaPlayer(this);
    startOut = new QAudioOutput(this);
    startAudio->setAudioOutput(startOut);
    startAudio->setSource(QUrl("qrc:/game_start.mp3"));
    startOut->setVolume(0.7);

    connect(btnMute, &QPushButton::clicked, this, [this, btnMute]() {
        isMuted = !isMuted;
        fansOut->setMuted(isMuted);
        foulOut->setMuted(isMuted);
        startOut->setMuted(isMuted);
        btnMute->setText(isMuted ? "ЗВУК: ВЫКЛ" : "ЗВУК: ВКЛ");
        btnMute->setStyleSheet(isMuted ?
                                   "QPushButton { background-color: #757575; color: #e0e0e0; font-weight: bold; border-radius: 4px; padding: 5px 15px; }" :
                                   "QPushButton { background-color: #37474f; color: white; font-weight: bold; border-radius: 4px; padding: 5px 15px; }");
    });

    observers.push_back(new ScoreBoardObserver(scoreLabel));
    setupMobileControls();

    gameLoopTimer = new QTimer(this);
    connect(gameLoopTimer, &QTimer::timeout, this, &GameSceneWidget::updatePhysics);
    matchTimer = new QTimer(this);
    connect(matchTimer, &QTimer::timeout, this, &GameSceneWidget::updateMatchTimer);
    countdownTimer = new QTimer(this);
    connect(countdownTimer, &QTimer::timeout, this, &GameSceneWidget::updateCountdown);

    blueBasePositions = {{450, 360}, {350, 200}, {350, 520}, {250, 280}, {250, 440}};
    redBasePositions  = {{830, 360}, {930, 200}, {930, 520}, {1030, 280}, {1030, 440}};
}

GameSceneWidget::~GameSceneWidget() {
    delete p1Model;
    delete p2Model;
    delete rng;
    delete shotCalculator;
    for (auto obs : observers) delete obs;
}

void GameSceneWidget::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    view->fitInView(scene->sceneRect(), Qt::KeepAspectRatio);
}

void GameSceneWidget::setupMobileControls() {
    mobileOverlay = new QWidget();
    mobileOverlay->setFixedSize(1160, 180);
    mobileOverlay->setAttribute(Qt::WA_TranslucentBackground);

    QHBoxLayout* overlayLayout = new QHBoxLayout(mobileOverlay);
    overlayLayout->setContentsMargins(0, 0, 0, 0);

    QWidget* joyWidget = new QWidget(mobileOverlay);
    QGridLayout* joyGrid = new QGridLayout(joyWidget);
    joyGrid->setSpacing(5);

    QPushButton* btnW = new QPushButton("▲", joyWidget);
    QPushButton* btnA = new QPushButton("◀", joyWidget);
    QPushButton* btnS = new QPushButton("▼", joyWidget);
    QPushButton* btnD = new QPushButton("▶", joyWidget);

    QString joyStyle = "QPushButton { background-color: rgba(255,255,255,80); color: white; font-size: 22px; border-radius: 22px; width: 44px; height: 44px; border: 1px solid rgba(255,255,255,150); } QPushButton:pressed { background-color: rgba(255,255,255,180); color: black; }";
    btnW->setStyleSheet(joyStyle); btnA->setStyleSheet(joyStyle);
    btnS->setStyleSheet(joyStyle); btnD->setStyleSheet(joyStyle);

    btnW->setFocusPolicy(Qt::NoFocus); btnA->setFocusPolicy(Qt::NoFocus);
    btnS->setFocusPolicy(Qt::NoFocus); btnD->setFocusPolicy(Qt::NoFocus);

    joyGrid->addWidget(btnW, 0, 1);
    joyGrid->addWidget(btnA, 1, 0);
    joyGrid->addWidget(btnD, 1, 2);
    joyGrid->addWidget(btnS, 2, 1);

    connect(btnW, &QPushButton::pressed, this, [this]() { keys[Qt::Key_W] = true; });
    connect(btnW, &QPushButton::released, this, [this]() { keys[Qt::Key_W] = false; });
    connect(btnA, &QPushButton::pressed, this, [this]() { keys[Qt::Key_A] = true; });
    connect(btnA, &QPushButton::released, this, [this]() { keys[Qt::Key_A] = false; });
    connect(btnS, &QPushButton::pressed, this, [this]() { keys[Qt::Key_S] = true; });
    connect(btnS, &QPushButton::released, this, [this]() { keys[Qt::Key_S] = false; });
    connect(btnD, &QPushButton::pressed, this, [this]() { keys[Qt::Key_D] = true; });
    connect(btnD, &QPushButton::released, this, [this]() { keys[Qt::Key_D] = false; });

    QWidget* actionWidget = new QWidget(mobileOverlay);
    QVBoxLayout* actionLayout = new QVBoxLayout(actionWidget);
    actionLayout->setSpacing(10);

    QPushButton* btnActionShoot = new QPushButton("БРОСОК (ПРОБЕЛ)", actionWidget);
    QPushButton* btnActionSuper = new QPushButton("СУПЕРСИЛА (SHIFT)", actionWidget);

    btnActionShoot->setFocusPolicy(Qt::NoFocus);
    btnActionSuper->setFocusPolicy(Qt::NoFocus);

    btnActionShoot->setStyleSheet("QPushButton { background-color: #e65100; color: white; font-weight: bold; border-radius: 10px; min-width: 180px; min-height: 45px; font-size: 14px; } QPushButton:pressed { background-color: #ff6d00; }");
    btnActionSuper->setStyleSheet("QPushButton { background-color: #00e5ff; color: black; font-weight: bold; border-radius: 10px; min-width: 180px; min-height: 45px; font-size: 14px; } QPushButton:pressed { background-color: white; }");

    connect(btnActionShoot, &QPushButton::pressed, this, [this]() { keys[Qt::Key_Space] = true; });
    connect(btnActionShoot, &QPushButton::released, this, [this]() { keys[Qt::Key_Space] = false; if(isShooting) releaseShooting(); });
    connect(btnActionSuper, &QPushButton::pressed, this, [this]() { keys[Qt::Key_Shift] = true; });
    connect(btnActionSuper, &QPushButton::released, this, [this]() { keys[Qt::Key_Shift] = false; });

    actionLayout->addWidget(btnActionShoot);
    actionLayout->addWidget(btnActionSuper);

    QGraphicsProxyWidget* mobileProxy = scene->addWidget(mobileOverlay);
    mobileProxy->setPos(60, 500);
    mobileProxy->setZValue(100);

#if defined(Q_OS_ANDROID) || defined(Q_OS_IOS)
    mobileOverlay->show();
#else
    mobileOverlay->hide();
#endif
}

void GameSceneWidget::showEvent(QShowEvent *event) {
    QWidget::showEvent(event);
    view->fitInView(scene->sceneRect(), Qt::KeepAspectRatio);
    QTimer::singleShot(100, this, [this]() {
        this->setFocus(Qt::ActiveWindowFocusReason);
        this->activateWindow();
    });
}

void GameSceneWidget::mousePressEvent(QMouseEvent *event) {
    this->setFocus(Qt::ActiveWindowFocusReason);
    QWidget::mousePressEvent(event);
}

void GameSceneWidget::applyCharacterStats(const QString& name, double& acc, double& spd, double& ath, Superpower& sp) {
    if (name.contains("Джордан")) {
        acc = 0.85; spd = 5.0; ath = 1.0; sp = Superpower::SPEED_BOOST;
    } else if (name.contains("Леброн")) {
        acc = 0.70; spd = 5.2; ath = 1.6; sp = Superpower::SPEED_BOOST;
    } else if (name.contains("Карри")) {
        acc = 0.95; spd = 5.0; ath = 0.7; sp = Superpower::PERFECT_ACCURACY;
    } else if (name.contains("Коби")) {
        acc = 0.88; spd = 5.1; ath = 1.2; sp = Superpower::PERFECT_ACCURACY;
    } else if (name.contains("Шакилл")) {
        acc = 0.65; spd = 4.5; ath = 2.0; sp = Superpower::STUN_OPPONENTS;
    } else if (name.contains("Владислав")) {
        acc = 0.80; spd = 5.5; ath = 1.1; sp = Superpower::SPEED_BOOST;
    } else if (name.contains("Зубович")) {
        acc = 0.75; spd = 4.8; ath = 1.5; sp = Superpower::STUN_OPPONENTS;
    } else if (name.contains("Скрипко")) {
        acc = 0.78; spd = 4.9; ath = 1.3; sp = Superpower::SPEED_BOOST;
    } else if (name.contains("Ставер")) {
        acc = 0.82; spd = 4.7; ath = 0.9; sp = Superpower::PERFECT_ACCURACY;
    } else if (name == "Антон Владимирович") {
        acc = 0.80; spd = 6.0; ath = 1.3; sp = Superpower::INVISIBILITY_AND_STRIKE;
    } else if (name == "Максим Александрович") {
        acc = 0.86; spd = 5.3; ath = 1.4; sp = Superpower::STUN_OPPONENTS;
    }
}

void GameSceneWidget::setupGame(int mode, const QString& p1Name, const QString& p2Name) {
    gameMode = mode;
    blueScore = 0;
    redScore = 0;
    remainingTime = 120;
    countdownValue = 3;
    ballX = 640;
    ballY = 360;
    ballPossession = 1;
    isShooting = false;
    isShooting2 = false;
    shotMeterProxy->hide();
    shotMeterProxy2->hide();
    isDeadBall = true;
    isBallInAir = false;
    activePlayerIndex = 0;
    activeBotIndex = 0;
    p1StunTimer = 0;
    keys.clear();

    notifyScore(blueScore, redScore);
    timeLabel->setText("02:00");
    if (isTwoPlayer()) {
        stateLabel->setText(QString("%1 vs %2. ПРИГОТОВИТЬСЯ!").arg(p1Name.toUpper(), p2Name.toUpper()));
    } else {
        stateLabel->setText(QString("ВЫБРАН: %1. ПРИГОТОВИТЬСЯ!").arg(p1Name.toUpper()));
    }

    double p1Accuracy = 0.75;
    double p1Speed = 4.8;
    p1Athleticism = 1.0;
    Superpower sp1 = Superpower::SPEED_BOOST;
    applyCharacterStats(p1Name, p1Accuracy, p1Speed, p1Athleticism, sp1);

    double p2Accuracy = (isTwoPlayer()) ? 0.75 : 0.65;
    double p2Speed = (isTwoPlayer()) ? 4.8 : 4.2;
    p2Athleticism = (isTwoPlayer()) ? 1.0 : 0.8;
    Superpower sp2 = (isTwoPlayer()) ? Superpower::SPEED_BOOST : Superpower::NONE;
    if (isTwoPlayer()) {
        applyCharacterStats(p2Name, p2Accuracy, p2Speed, p2Athleticism, sp2);
    }

    delete p1Model;
    delete p2Model;

    p1Model = new PlayerModel(p1Name.toStdString(), p1Accuracy, p1Speed, 100.0, sp1);
    p2Model = new PlayerModel(p2Name.toStdString(), p2Accuracy, p2Speed, 100.0, sp2);

    for (auto p : myTeam) { scene->removeItem(p); delete p; }
    for (auto p : botTeam) { scene->removeItem(p); delete p; }
    myTeam.clear();
    botTeam.clear();

    int count = (gameMode == 3) ? 5 : 1;
    botStunTimers.assign(count, 0);
    botSprintTimers.assign(count, 0);

    for (int i = 0; i < count; ++i) {
        auto p1 = scene->addEllipse(0, 0, 30, 30, QPen(Qt::black), QBrush(Qt::blue));
        p1->setPos(blueBasePositions[i]);
        myTeam.push_back(p1);

        auto p2 = scene->addEllipse(0, 0, 30, 30, QPen(Qt::black), QBrush(Qt::red));
        p2->setPos(redBasePositions[i]);
        botTeam.push_back(p2);
    }

    ballItem->setPos(ballX - 8, ballY - 8);

    remoteKeys.clear();
    lastNetMsg.clear();
    netStarted = false;
    netActive = (gameMode == 4);
    if (gameMode == 4 && netTimer) {
        if (isNetHost()) netTimer->start(30);
        else netTimer->stop();
        const QString role = isNetHost() ? "ВЫ — СИНИЙ (WASD)" : "ВЫ — КРАСНЫЙ (WASD)";
        const QString intro = QString("%1 vs %2. %3").arg(p1Name.toUpper(), p2Name.toUpper(), role);
        stateLabel->setText(intro);
        if (isNetClient()) lastNetMsg = intro;
    }

    if (!isNetClient()) {
        const int introDelay = (gameMode == 4) ? 4000 : 2000;
        QTimer::singleShot(introDelay, this, [this](){
            if (!isVisible() || (gameMode == 4 && !netActive)) return;
            countdownTimer->start(1000);
            stateLabel->setText("3");
        });
    }

    QTimer::singleShot(50, this, [this]() {
        this->setFocus();
        this->activateWindow();
    });
}

void GameSceneWidget::releaseControl() {
    gameLoopTimer->stop();
    matchTimer->stop();
    countdownTimer->stop();
    isShooting = false;
    isShooting2 = false;
    shotMeterProxy->hide();
    shotMeterProxy2->hide();
    keys.clear();
    remoteKeys.clear();
    fansAudio->stop();
}

int GameSceneWidget::normalizeKey(QKeyEvent *event) {
    int key = event->key();
    QString text = event->text().toLower();

    if (key == Qt::Key_W || key == 0x0426 || text == "ц" || text == "w") return Qt::Key_W;
    if (key == Qt::Key_A || key == 0x0424 || text == "ф" || text == "a") return Qt::Key_A;
    if (key == Qt::Key_S || key == 0x042B || text == "ы" || text == "s") return Qt::Key_S;
    if (key == Qt::Key_D || key == 0x0412 || text == "в" || text == "d") return Qt::Key_D;
    if (key == Qt::Key_Q || key == 0x0419 || text == "й" || text == "q") return Qt::Key_Q;
    if (key == Qt::Key_E || key == 0x0423 || text == "у" || text == "e") return Qt::Key_E;
    if (key == Qt::Key_F || key == 0x0410 || text == "а" || text == "f") return Qt::Key_F;
    if (key == Qt::Key_K || key == 0x041B || text == "л" || text == "k") return Qt::Key_K;
    if (key == Qt::Key_L || key == 0x0414 || text == "д" || text == "l") return Qt::Key_L;
    if (key == Qt::Key_M || key == 0x042C || text == "ь" || text == "m") return Qt::Key_M;
    if (key == Qt::Key_Return || key == Qt::Key_Enter) return Qt::Key_Return;
    return key;
}

void GameSceneWidget::keyPressEvent(QKeyEvent *event) {
    if (event->isAutoRepeat()) {
        event->accept();
        return;
    }
    int nk = normalizeKey(event);
    if (isNetClient()) sendInput(nk, true);
    else keys[nk] = true;
    event->accept();
}

void GameSceneWidget::keyReleaseEvent(QKeyEvent *event) {
    if (event->isAutoRepeat()) {
        event->accept();
        return;
    }
    int nk = normalizeKey(event);
    if (isNetClient()) sendInput(nk, false);
    else keys[nk] = false;
    event->accept();
}

void GameSceneWidget::setNetwork(NetworkManager* net) {
    if (netManager == net) return;
    netManager = net;
    if (netManager) {
        connect(netManager, &NetworkManager::messageReceived, this, &GameSceneWidget::onNetMessage);
        connect(netManager, &NetworkManager::disconnected, this, [this]() {
            if (!netActive) return;
            netActive = false;
            releaseControl();
            stateLabel->setText("СОПЕРНИК ОТКЛЮЧИЛСЯ. МАТЧ ПРЕРВАН");
        });
    }
    if (!netTimer) {
        netTimer = new QTimer(this);
        connect(netTimer, &QTimer::timeout, this, &GameSceneWidget::sendState);
    }
}

void GameSceneWidget::shutdownNetwork() {
    netActive = false;
    if (netTimer) netTimer->stop();
    remoteKeys.clear();
    if (netManager) netManager->disconnectAll();
}

void GameSceneWidget::sendInput(int key, bool pressed) {
    int mapped = 0;
    switch (key) {
    case Qt::Key_W: case Qt::Key_Up: mapped = Qt::Key_Up; break;
    case Qt::Key_S: case Qt::Key_Down: mapped = Qt::Key_Down; break;
    case Qt::Key_A: case Qt::Key_Left: mapped = Qt::Key_Left; break;
    case Qt::Key_D: case Qt::Key_Right: mapped = Qt::Key_Right; break;
    case Qt::Key_Space: case Qt::Key_Return: mapped = Qt::Key_Return; break;
    case Qt::Key_E: case Qt::Key_K: mapped = Qt::Key_K; break;
    case Qt::Key_F: case Qt::Key_L: mapped = Qt::Key_L; break;
    case Qt::Key_Shift: case Qt::Key_M: mapped = Qt::Key_M; break;
    default: return;
    }
    QJsonObject o;
    o["type"] = "INPUT";
    o["key"] = mapped;
    o["pressed"] = pressed;
    netManager->sendJson(o);
}

void GameSceneWidget::sendState() {
    if (!isNetHost() || !netManager->isConnected() || myTeam.empty() || botTeam.empty()) return;
    QJsonObject s;
    s["type"] = "STATE";
    s["p1x"] = myTeam[0]->x();  s["p1y"] = myTeam[0]->y();
    s["p2x"] = botTeam[0]->x(); s["p2y"] = botTeam[0]->y();
    s["bx"] = ballX;            s["by"] = ballY;
    s["bScore"] = blueScore;    s["rScore"] = redScore;
    s["time"] = timeLabel->text();
    QString clientMsg = stateLabel->text();
    clientMsg.replace("ВЫ — СИНИЙ", "ВЫ — КРАСНЫЙ");
    s["msg"] = clientMsg;
    s["m1"] = isShooting ? shotMeterValue : -1.0;
    s["m2"] = isShooting2 ? shotMeterValue2 : -1.0;
    s["c1"] = static_cast<double>(myTeam[0]->brush().color().rgba());
    s["c2"] = static_cast<double>(botTeam[0]->brush().color().rgba());
    netManager->sendJson(s);
}

void GameSceneWidget::onNetMessage(const QJsonObject& msg) {
    if (gameMode != 4 || !netActive) return;
    const QString type = msg["type"].toString();
    if (type == "INPUT" && isNetHost()) {
        remoteKeys[msg["key"].toInt()] = msg["pressed"].toBool();
    } else if (type == "STATE" && isNetClient()) {
        applyState(msg);
    }
}

void GameSceneWidget::applyState(const QJsonObject& st) {
    if (myTeam.empty() || botTeam.empty()) return;
    myTeam[0]->setPos(st["p1x"].toDouble(), st["p1y"].toDouble());
    botTeam[0]->setPos(st["p2x"].toDouble(), st["p2y"].toDouble());
    ballX = st["bx"].toDouble();
    ballY = st["by"].toDouble();
    ballItem->setPos(ballX - 8, ballY - 8);
    myTeam[0]->setBrush(QBrush(QColor::fromRgba(static_cast<QRgb>(st["c1"].toDouble()))));
    botTeam[0]->setBrush(QBrush(QColor::fromRgba(static_cast<QRgb>(st["c2"].toDouble()))));

    const int bs = st["bScore"].toInt();
    const int rs = st["rScore"].toInt();
    if (bs != blueScore || rs != redScore) {
        blueScore = bs;
        redScore = rs;
        notifyScore(blueScore, redScore);
    }
    timeLabel->setText(st["time"].toString());

    const double m1 = st["m1"].toDouble(-1.0);
    if (m1 >= 0) {
        shotMeter->setValue(static_cast<int>(m1 * 100));
        shotMeterProxy->setPos(myTeam[0]->x() - 85, myTeam[0]->y() - 30);
        shotMeterProxy->show();
    } else {
        shotMeterProxy->hide();
    }
    const double m2 = st["m2"].toDouble(-1.0);
    if (m2 >= 0) {
        shotMeter2->setValue(static_cast<int>(m2 * 100));
        shotMeterProxy2->setPos(botTeam[0]->x() - 85, botTeam[0]->y() - 30);
        shotMeterProxy2->show();
    } else {
        shotMeterProxy2->hide();
    }

    QString m = st["msg"].toString();
    m.replace("ВЫ — СИНИЙ", "ВЫ — КРАСНЫЙ");
    if (m != lastNetMsg) {
        lastNetMsg = m;
        stateLabel->setText(m);
        if (m == "МАТЧ НАЧАТ!" && !netStarted) {
            netStarted = true;
            startAudio->play();
            fansAudio->play();
        } else if (m.contains("ЗАБИЛ") || m.contains("ПЕРЕХВАТИЛ") || m.contains("ПРОМАХ")) {
            foulAudio->play();
        }
        if (m.contains("ВРЕМЯ ВЫШЛО") || m.contains("МАТЧ ОКОНЧЕН")) {
            fansAudio->stop();
        }
    }
}

void GameSceneWidget::addObserver(IObserver* observer) {
    observers.push_back(observer);
}

void GameSceneWidget::removeObserver(IObserver* observer) {
    auto it = std::find(observers.begin(), observers.end(), observer);
    if (it != observers.end()) observers.erase(it);
}

void GameSceneWidget::notifyScore(int blue, int red) {
    for (auto obs : observers) obs->onScoreChanged(blue, red);
}

void GameSceneWidget::updateCountdown() {
    countdownValue--;
    if (countdownValue > 0) {
        stateLabel->setText(QString::number(countdownValue));
    } else {
        countdownTimer->stop();
        startAudio->play();
        fansAudio->play();
        stateLabel->setText("МАТЧ НАЧАТ!");
        isDeadBall = false;
        gameLoopTimer->start(20);
        matchTimer->start(1000);
    }
}

void GameSceneWidget::updateMatchTimer() {
    if (remainingTime > 0) {
        remainingTime--;
        int mins = remainingTime / 60;
        int secs = remainingTime % 60;
        timeLabel->setText(QString("%1:%2").arg(mins, 2, 10, QChar('0')).arg(secs, 2, 10, QChar('0')));
    }

    if (remainingTime <= 0) {
        releaseControl();
        if (blueScore > redScore) {
            stateLabel->setText(gameMode == 4 ? "ВРЕМЯ ВЫШЛО: ПОБЕДА СИНЕГО!" : (isTwoPlayer() ? "ВРЕМЯ ВЫШЛО: ПОБЕДА ИГРОКА 1!" : "ВРЕМЯ ВЫШЛО: ВЫ ПОБЕДИЛИ!"));
        } else if (redScore > blueScore) {
            stateLabel->setText(gameMode == 4 ? "ВРЕМЯ ВЫШЛО: ПОБЕДА КРАСНОГО!" : (isTwoPlayer() ? "ВРЕМЯ ВЫШЛО: ПОБЕДА ИГРОКА 2!" : "ВРЕМЯ ВЫШЛО: ПОБЕДА БОТОВ!"));
        } else {
            stateLabel->setText("ВРЕМЯ ВЫШЛО: НИЧЬЯ!");
        }
    }
}

void GameSceneWidget::checkWinCondition() {
    if (blueScore >= 30 || redScore >= 30) {
        releaseControl();
        if (blueScore >= 30) {
            stateLabel->setText(gameMode == 4 ? "МАТЧ ОКОНЧЕН: ПОБЕДА СИНЕГО!" : (isTwoPlayer() ? "МАТЧ ОКОНЧЕН: ПОБЕДА ИГРОКА 1!" : "МАТЧ ОКОНЧЕН: ВЫ ПОБЕДИЛИ!"));
        } else {
            stateLabel->setText(gameMode == 4 ? "МАТЧ ОКОНЧЕН: ПОБЕДА КРАСНОГО!" : (isTwoPlayer() ? "МАТЧ ОКОНЧЕН: ПОБЕДА ИГРОКА 2!" : "МАТЧ ОКОНЧЕН: ПОБЕДА БОТОВ!"));
        }
    }
}

void GameSceneWidget::showStatusMessage(const QString& msg) {
    stateLabel->setText(msg);
    QTimer::singleShot(2000, this, [this]() {
        if (!isDeadBall && remainingTime > 0) stateLabel->setText("");
    });
}

void GameSceneWidget::scoreGoal(int team, int pts) {
    isDeadBall = true;
    isShooting = false;
    isShooting2 = false;
    shotMeterProxy->hide();
    shotMeterProxy2->hide();
    foulAudio->play();
    if (team == 1) {
        stateLabel->setText(gameMode == 4 ? QString("СИНИЙ ЗАБИЛ! +%1 ОЧКА").arg(pts) : (isTwoPlayer() ? QString("ИГРОК 1 ЗАБИЛ! +%1 ОЧКА").arg(pts) : QString("ВЫ ЗАБИЛИ! +%1 ОЧКА").arg(pts)));
        QTimer::singleShot(1500, this, [this]() { resetPositions(2); });
    } else {
        stateLabel->setText(gameMode == 4 ? QString("КРАСНЫЙ ЗАБИЛ! +%1 ОЧКА").arg(pts) : (isTwoPlayer() ? QString("ИГРОК 2 ЗАБИЛ! +%1 ОЧКА").arg(pts) : QString("БОТ ЗАБИЛ! +%1 ОЧКА").arg(pts)));
        QTimer::singleShot(1500, this, [this]() { resetPositions(1); });
    }
    checkWinCondition();
}

void GameSceneWidget::resetPositions(int newPossession) {
    if (remainingTime <= 0 || blueScore >= 30 || redScore >= 30) return;
    ballPossession = newPossession;
    p1StunTimer = 0;
    for (size_t i = 0; i < botStunTimers.size(); ++i) botStunTimers[i] = 0;
    for (size_t i = 0; i < myTeam.size(); ++i) {
        myTeam[i]->setPos(blueBasePositions[i]);
        botTeam[i]->setPos(redBasePositions[i]);
    }
    if (newPossession == 1) {
        activePlayerIndex = 0;
        ballX = blueBasePositions[0].x() + 15;
        ballY = blueBasePositions[0].y() + 15;
    } else {
        activeBotIndex = 0;
        ballX = redBasePositions[0].x() + 15;
        ballY = redBasePositions[0].y() + 15;
    }
    ballItem->setPos(ballX - 8, ballY - 8);
    isDeadBall = false;
    stateLabel->setText("ИГРА ПРОДОЛЖАЕТСЯ");
}

void GameSceneWidget::passBall(double sx, double sy, double tx, double ty, int team, int targetIdx) {
    isBallInAir = true;
    isPass = true;
    passTargetTeam = team;
    passTargetIndex = targetIdx;
    framesInAir = 0;
    maxFramesInAir = 15;
    startBallX = sx + 15;
    startBallY = sy + 15;
    ballTargetX = tx + 15;
    ballTargetY = ty + 15;
    ballPossession = 0;
    foulAudio->play();
}

void GameSceneWidget::botShoot() {
    int botIdx = activeBotIndex;
    double sx = botTeam[botIdx]->x();
    double sy = botTeam[botIdx]->y();
    isBallInAir = true;
    isPass = false;
    lastShootingTeam = 2;
    framesInAir = 0;
    maxFramesInAir = 30;
    startBallX = sx + 15;
    startBallY = sy + 15;
    ballPossession = 0;

    if (rng->generate() <= p2Model->getShotAccuracy()) {
        shotWasSuccessful = true;
        ballTargetX = 263;
        ballTargetY = 360;
    } else {
        shotWasSuccessful = false;
        ballTargetX = 263 + (rng->generate() * 200 - 100);
        ballTargetY = 360 + (rng->generate() * 200 - 100);
    }
}

void GameSceneWidget::releaseShooting() {
    if (!isShooting) return;
    isShooting = false;
    shotMeterProxy->hide();

    isBallInAir = true;
    isPass = false;
    lastShootingTeam = 1;
    framesInAir = 0;
    maxFramesInAir = 30;
    startBallX = myTeam[activePlayerIndex]->x() + 15;
    startBallY = myTeam[activePlayerIndex]->y() + 15;
    ballPossession = 0;

    if (shotCalculator->isShotSuccessful(p1Model, shotMeterValue, rng)) {
        shotWasSuccessful = true;
        ballTargetX = 1017;
        ballTargetY = 360;
    } else {
        shotWasSuccessful = false;
        ballTargetX = 1017 + (rng->generate() * 200 - 100);
        ballTargetY = 360 + (rng->generate() * 200 - 100);
    }
}

void GameSceneWidget::releaseShootingP2() {
    if (!isShooting2) return;
    isShooting2 = false;
    shotMeterProxy2->hide();

    isBallInAir = true;
    isPass = false;
    lastShootingTeam = 2;
    framesInAir = 0;
    maxFramesInAir = 30;
    startBallX = botTeam[activeBotIndex]->x() + 15;
    startBallY = botTeam[activeBotIndex]->y() + 15;
    ballPossession = 0;

    if (shotCalculator->isShotSuccessful(p2Model, shotMeterValue2, rng)) {
        shotWasSuccessful = true;
        ballTargetX = 263;
        ballTargetY = 360;
    } else {
        shotWasSuccessful = false;
        ballTargetX = 263 + (rng->generate() * 200 - 100);
        ballTargetY = 360 + (rng->generate() * 200 - 100);
    }
}

void GameSceneWidget::updatePhysics() {
    if (isDeadBall) return;

    if (isBallInAir) {
        framesInAir++;
        double t = (double)framesInAir / maxFramesInAir;
        ballX = startBallX + (ballTargetX - startBallX) * t;
        ballY = startBallY + (ballTargetY - startBallY) * t;
        ballItem->setPos(ballX - 8, ballY - 8);

        if (framesInAir >= maxFramesInAir) {
            isBallInAir = false;
            if (isPass) {
                ballPossession = passTargetTeam;
                if (passTargetTeam == 1) activePlayerIndex = passTargetIndex;
                else activeBotIndex = passTargetIndex;
                isPass = false;
                showStatusMessage("ПАС ПРИНЯТ");
            } else {
                if (shotWasSuccessful) {
                    if (lastShootingTeam == 1) {
                        int pts = shotCalculator->calculatePoints(startBallX, startBallY, 1017, 360);
                        blueScore += pts;
                        notifyScore(blueScore, redScore);
                        scoreGoal(1, pts);
                    } else {
                        int pts = shotCalculator->calculatePoints(startBallX, startBallY, 263, 360);
                        redScore += pts;
                        notifyScore(blueScore, redScore);
                        scoreGoal(2, pts);
                    }
                } else {
                    foulAudio->play();
                    showStatusMessage("ПРОМАХ! МЯЧ СВОБОДЕН");
                }
            }
        }
        return;
    }

    if (ballPossession == 0 && !isBallInAir) {
        for (size_t i = 0; i < myTeam.size(); ++i) {
            if (std::hypot(myTeam[i]->x() + 15 - ballX, myTeam[i]->y() + 15 - ballY) < 35) {
                ballPossession = 1;
                activePlayerIndex = i;
                showStatusMessage(gameMode == 4 ? "СИНИЙ ПОДОБРАЛ МЯЧ!" : (isTwoPlayer() ? "ИГРОК 1 ПОДОБРАЛ МЯЧ!" : "ВЫ ПОДОБРАЛИ МЯЧ!"));
                break;
            }
        }
        if (ballPossession == 0) {
            for (size_t i = 0; i < botTeam.size(); ++i) {
                if (std::hypot(botTeam[i]->x() + 15 - ballX, botTeam[i]->y() + 15 - ballY) < 35) {
                    ballPossession = 2;
                    activeBotIndex = i;
                    showStatusMessage(gameMode == 4 ? "КРАСНЫЙ ПОДОБРАЛ МЯЧ!" : (isTwoPlayer() ? "ИГРОК 2 ПОДОБРАЛ МЯЧ!" : "БОТ ПОДОБРАЛ МЯЧ!"));
                    break;
                }
            }
        }
    }

    bool p1Stunned = false;
    if (p1StunTimer > 0) {
        p1StunTimer--;
        p1Stunned = true;
    }

    if (p1Model->isSuperpowerActive()) {
        p1Model->updateStamina(-0.3);
        if (p1Model->getStamina() <= 0) {
            p1Model->deactivateSuperpower();
        }
    } else {
        p1Model->updateStamina(0.1);
    }

    if (keys[Qt::Key_Shift] && !p1Stunned) {
        if (p1Model->activateSuperpower()) {
            if (p1Model->getSuperpower() == Superpower::INVISIBILITY_AND_STRIKE) {
                showStatusMessage(gameMode == 4 ? "СИНИЙ: НЕВИДИМОСТЬ И УДАР!" : "ИГРОК 1: НЕВИДИМОСТЬ И УДАР!");
                for (size_t i = 0; i < botTeam.size(); ++i) {
                    double dist = std::hypot(botTeam[i]->x() - myTeam[activePlayerIndex]->x(), botTeam[i]->y() - myTeam[activePlayerIndex]->y());
                    if (dist < 200.0) {
                        botStunTimers[i] = 180;
                    }
                }
            } else if (p1Model->getSuperpower() == Superpower::STUN_OPPONENTS) {
                showStatusMessage(gameMode == 4 ? "СИНИЙ: ТАКТИЧЕСКИЙ ШОК!" : "ИГРОК 1: ТАКТИЧЕСКИЙ ШОК!");
                for (size_t i = 0; i < botTeam.size(); ++i) {
                    double dist = std::hypot(botTeam[i]->x() - myTeam[activePlayerIndex]->x(), botTeam[i]->y() - myTeam[activePlayerIndex]->y());
                    if (dist < 250.0) {
                        botStunTimers[i] = 120;
                    }
                }
            } else {
                showStatusMessage(gameMode == 4 ? "СИНИЙ: СУПЕРСПОСОБНОСТЬ!" : "ИГРОК 1: СУПЕРСПОСОБНОСТЬ!");
            }
        }
    }

    if (keys[Qt::Key_Q] && ballPossession == 1 && myTeam.size() > 1 && !p1Stunned) {
        keys[Qt::Key_Q] = false;
        int bestIdx = activePlayerIndex;
        double minDist = 1e9;
        for (size_t i = 0; i < myTeam.size(); ++i) {
            if (i == static_cast<size_t>(activePlayerIndex)) continue;
            double d = std::hypot(myTeam[i]->x() - myTeam[activePlayerIndex]->x(), myTeam[i]->y() - myTeam[activePlayerIndex]->y());
            if (d < minDist) { minDist = d; bestIdx = i; }
        }
        passBall(myTeam[activePlayerIndex]->x(), myTeam[activePlayerIndex]->y(), myTeam[bestIdx]->x(), myTeam[bestIdx]->y(), 1, bestIdx);
    }

    if (keys[Qt::Key_E] && !p1Stunned) {
        keys[Qt::Key_E] = false;
        if (ballPossession == 2) {
            double dist = std::hypot(botTeam[activeBotIndex]->x() - myTeam[activePlayerIndex]->x(), botTeam[activeBotIndex]->y() - myTeam[activePlayerIndex]->y());
            double playerStealProb = 0.35 * (p1Athleticism / p2Athleticism);
            if (dist < 75.0 && rng->generate() < playerStealProb) {
                foulAudio->play();
                isShooting2 = false;
                shotMeterProxy2->hide();
                ballPossession = 1;
                showStatusMessage(gameMode == 4 ? "СИНИЙ ПЕРЕХВАТИЛ МЯЧ!" : (isTwoPlayer() ? "ИГРОК 1 ПЕРЕХВАТИЛ МЯЧ!" : "ВЫ ПЕРЕХВАТИЛИ МЯЧ!"));
            }
        }
    }

    if (keys[Qt::Key_F] && ballPossession == 1 && !p1Stunned) {
        keys[Qt::Key_F] = false;
        double dist = std::hypot(botTeam[activeBotIndex]->x() - myTeam[activePlayerIndex]->x(), botTeam[activeBotIndex]->y() - myTeam[activePlayerIndex]->y());
        if (dist < 65.0 && rng->generate() < 0.4) {
            botStunTimers[activeBotIndex] = 60;
            showStatusMessage(gameMode == 4 ? "УДАЧНЫЙ ФИНТ СИНЕГО!" : (isTwoPlayer() ? "УДАЧНЫЙ ФИНТ ИГРОКА 1!" : "УДАЧНЫЙ ФИНТ!"));
        }
    }

    if (p1Stunned) {
        myTeam[activePlayerIndex]->setBrush(QBrush(QColor(100, 180, 255)));
    } else if (p1Model->isSuperpowerActive() && p1Model->getSuperpower() == Superpower::INVISIBILITY_AND_STRIKE) {
        myTeam[activePlayerIndex]->setBrush(QBrush(QColor(0, 0, 255, 70)));
    } else {
        myTeam[activePlayerIndex]->setBrush(QBrush(Qt::blue));
    }

    if (!p1Stunned) {
        double speed = p1Model->getSpeed();
        double dx = 0, dy = 0;
        if (keys[Qt::Key_W]) dy -= speed;
        if (keys[Qt::Key_S]) dy += speed;
        if (keys[Qt::Key_A]) dx -= speed;
        if (keys[Qt::Key_D]) dx += speed;

        if (dx != 0 && dy != 0) {
            double length = std::sqrt(dx * dx + dy * dy);
            dx = (dx / length) * speed;
            dy = (dy / length) * speed;
        }

        if (dx != 0 || dy != 0) {
            movePlayer(myTeam[activePlayerIndex], dx, dy);
        }

        if (keys[Qt::Key_Space]) {
            if (!isShooting && ballPossession == 1) {
                isShooting = true;
                shotMeterValue = 0.0;
                shotMeterProxy->show();
            }
            if (isShooting) {
                shotMeterValue += 0.02;
                if (shotMeterValue > 1.0) shotMeterValue = 0.0;
                shotMeter->setValue(static_cast<int>(shotMeterValue * 100));
                shotMeterProxy->setPos(myTeam[activePlayerIndex]->x() - 85, myTeam[activePlayerIndex]->y() - 30);
            }
        } else {
            if (isShooting) {
                releaseShooting();
            }
        }
    } else if (isShooting) {
        isShooting = false;
        shotMeterProxy->hide();
    }

    if (isTwoPlayer()) {
        auto& p2keys = (gameMode == 4) ? remoteKeys : keys;
        bool p2Stunned = false;
        if (botStunTimers[0] > 0) {
            botStunTimers[0]--;
            p2Stunned = true;
        }

        if (p2Model->isSuperpowerActive()) {
            p2Model->updateStamina(-0.3);
            if (p2Model->getStamina() <= 0) {
                p2Model->deactivateSuperpower();
            }
        } else {
            p2Model->updateStamina(0.1);
        }

        if (p2keys[Qt::Key_M] && !p2Stunned) {
            if (p2Model->activateSuperpower()) {
                if (p2Model->getSuperpower() == Superpower::INVISIBILITY_AND_STRIKE) {
                    showStatusMessage(gameMode == 4 ? "КРАСНЫЙ: НЕВИДИМОСТЬ И УДАР!" : "ИГРОК 2: НЕВИДИМОСТЬ И УДАР!");
                    double dist = std::hypot(myTeam[0]->x() - botTeam[0]->x(), myTeam[0]->y() - botTeam[0]->y());
                    if (dist < 200.0) {
                        p1StunTimer = 180;
                    }
                } else if (p2Model->getSuperpower() == Superpower::STUN_OPPONENTS) {
                    showStatusMessage(gameMode == 4 ? "КРАСНЫЙ: ТАКТИЧЕСКИЙ ШОК!" : "ИГРОК 2: ТАКТИЧЕСКИЙ ШОК!");
                    double dist = std::hypot(myTeam[0]->x() - botTeam[0]->x(), myTeam[0]->y() - botTeam[0]->y());
                    if (dist < 250.0) {
                        p1StunTimer = 120;
                    }
                } else {
                    showStatusMessage(gameMode == 4 ? "КРАСНЫЙ: СУПЕРСПОСОБНОСТЬ!" : "ИГРОК 2: СУПЕРСПОСОБНОСТЬ!");
                }
            }
        }

        if (p2keys[Qt::Key_K] && !p2Stunned) {
            p2keys[Qt::Key_K] = false;
            if (ballPossession == 1) {
                double dist = std::hypot(myTeam[0]->x() - botTeam[0]->x(), myTeam[0]->y() - botTeam[0]->y());
                double p2StealProb = 0.35 * (p2Athleticism / p1Athleticism);
                if (dist < 75.0 && rng->generate() < p2StealProb) {
                    foulAudio->play();
                    isShooting = false;
                    shotMeterProxy->hide();
                    ballPossession = 2;
                    showStatusMessage(gameMode == 4 ? "КРАСНЫЙ ПЕРЕХВАТИЛ МЯЧ!" : "ИГРОК 2 ПЕРЕХВАТИЛ МЯЧ!");
                }
            }
        }

        if (p2keys[Qt::Key_L] && ballPossession == 2 && !p2Stunned) {
            p2keys[Qt::Key_L] = false;
            double dist = std::hypot(myTeam[0]->x() - botTeam[0]->x(), myTeam[0]->y() - botTeam[0]->y());
            if (dist < 65.0 && rng->generate() < 0.4) {
                p1StunTimer = 60;
                showStatusMessage(gameMode == 4 ? "УДАЧНЫЙ ФИНТ КРАСНОГО!" : "УДАЧНЫЙ ФИНТ ИГРОКА 2!");
            }
        }

        if (p2Stunned) {
            botTeam[0]->setBrush(QBrush(QColor(255, 100, 100)));
        } else if (p2Model->isSuperpowerActive() && p2Model->getSuperpower() == Superpower::INVISIBILITY_AND_STRIKE) {
            botTeam[0]->setBrush(QBrush(QColor(255, 0, 0, 70)));
        } else {
            botTeam[0]->setBrush(QBrush(Qt::red));
        }

        if (!p2Stunned) {
            double speed2 = p2Model->getSpeed();
            double dx2 = 0, dy2 = 0;
            if (p2keys[Qt::Key_Up]) dy2 -= speed2;
            if (p2keys[Qt::Key_Down]) dy2 += speed2;
            if (p2keys[Qt::Key_Left]) dx2 -= speed2;
            if (p2keys[Qt::Key_Right]) dx2 += speed2;

            if (dx2 != 0 && dy2 != 0) {
                double length2 = std::sqrt(dx2 * dx2 + dy2 * dy2);
                dx2 = (dx2 / length2) * speed2;
                dy2 = (dy2 / length2) * speed2;
            }

            if (dx2 != 0 || dy2 != 0) {
                movePlayer(botTeam[0], dx2, dy2);
            }

            if (p2keys[Qt::Key_Return]) {
                if (!isShooting2 && ballPossession == 2) {
                    isShooting2 = true;
                    shotMeterValue2 = 0.0;
                    shotMeterProxy2->show();
                }
                if (isShooting2) {
                    shotMeterValue2 += 0.02;
                    if (shotMeterValue2 > 1.0) shotMeterValue2 = 0.0;
                    shotMeter2->setValue(static_cast<int>(shotMeterValue2 * 100));
                    shotMeterProxy2->setPos(botTeam[0]->x() - 85, botTeam[0]->y() - 30);
                }
            } else {
                if (isShooting2) {
                    releaseShootingP2();
                }
            }
        } else if (isShooting2) {
            isShooting2 = false;
            shotMeterProxy2->hide();
        }
    } else {
        updateAIMovement();
    }

    if (ballPossession == 1) {
        ballX = myTeam[activePlayerIndex]->x() + 15;
        ballY = myTeam[activePlayerIndex]->y() + 15;
    } else if (ballPossession == 2) {
        ballX = botTeam[activeBotIndex]->x() + 15;
        ballY = botTeam[activeBotIndex]->y() + 15;
    }

    ballItem->setPos(ballX - 8, ballY - 8);
}

void GameSceneWidget::movePlayer(QGraphicsEllipseItem* item, double dx, double dy) {
    double nx = item->x() + dx;
    double ny = item->y() + dy;
    nx = std::max(50.0, std::min(1200.0, nx));
    ny = std::max(50.0, std::min(640.0, ny));
    item->setPos(nx, ny);
}

void GameSceneWidget::moveEntity(QGraphicsEllipseItem* item, double tx, double ty, double speed) {
    double bx = item->x();
    double by = item->y();
    double dist = std::hypot(tx - bx, ty - by);

    if (dist <= speed) {
        item->setPos(tx, ty);
        return;
    }

    double angle = std::atan2(ty - by, tx - bx);
    double nx = bx + speed * std::cos(angle);
    double ny = by + speed * std::sin(angle);
    nx = std::max(50.0, std::min(1200.0, nx));
    ny = std::max(50.0, std::min(640.0, ny));
    item->setPos(nx, ny);
}

void GameSceneWidget::updateAIMovement() {
    for (size_t i = 0; i < myTeam.size(); ++i) {
        if (static_cast<int>(i) == activePlayerIndex) continue;

        double aiSpeed = p1Model->getSpeed() * 0.85;

        if (ballPossession == 1) {
            double angle = (M_PI / 2) + (M_PI / 4) * i;
            double tx = 1017 + 200 * cos(angle);
            double ty = 360 + 200 * sin(angle);
            moveEntity(myTeam[i], tx, ty, aiSpeed);
        } else if (ballPossession == 2) {
            moveEntity(myTeam[i], botTeam[i]->x() - 40, botTeam[i]->y(), aiSpeed);
        } else {
            moveEntity(myTeam[i], ballX, ballY, aiSpeed);
        }
    }

    for (size_t i = 0; i < botTeam.size(); ++i) {
        bool isStunned = false;
        if (botStunTimers[i] > 0) {
            botStunTimers[i]--;
            botTeam[i]->setBrush(QBrush(QColor(255, 100, 100)));
            isStunned = true;
        } else {
            botTeam[i]->setBrush(QBrush(Qt::red));
        }

        double currentBotSpeed = p2Model->getSpeed();

        if (botSprintTimers[i] > 0) {
            botSprintTimers[i]--;
            currentBotSpeed += 1.5;
        }

        if (ballPossession == 1) {
            bool isInvisible = (p1Model->isSuperpowerActive() && p1Model->getSuperpower() == Superpower::INVISIBILITY_AND_STRIKE);
            if (isInvisible) {
                moveEntity(botTeam[i], redBasePositions[i].x(), redBasePositions[i].y(), currentBotSpeed);
            } else {
                if (static_cast<int>(i) == activePlayerIndex && !isStunned) {
                    double distToPlayer = std::hypot(botTeam[i]->x() - myTeam[activePlayerIndex]->x(), botTeam[i]->y() - myTeam[activePlayerIndex]->y());
                    if (distToPlayer > 60.0 && distToPlayer < 180.0 && rng->generate() < 0.02) {
                        botSprintTimers[i] = 40;
                    }
                }

                moveEntity(botTeam[i], myTeam[i]->x() + 40, myTeam[i]->y(), currentBotSpeed);

                double distToPlayer = std::hypot(botTeam[i]->x() - myTeam[activePlayerIndex]->x(), botTeam[i]->y() - myTeam[activePlayerIndex]->y());
                double baseBotStealCheck = (gameMode == 3) ? 0.015 : 0.005;
                double adjustedStealCheck = baseBotStealCheck / p1Athleticism;

                if (!isStunned && distToPlayer < 50 && rng->generate() < adjustedStealCheck) {
                    foulAudio->play();
                    isShooting = false;
                    shotMeterProxy->hide();
                    ballPossession = 2;
                    activeBotIndex = i;
                    showStatusMessage("БОТ ПЕРЕХВАТИЛ МЯЧ!");
                }
            }
        } else if (ballPossession == 2) {
            if (i == static_cast<size_t>(activeBotIndex)) {
                moveEntity(botTeam[i], 263, 360, currentBotSpeed);
                double distToHoop = std::hypot(botTeam[i]->x() - 263, botTeam[i]->y() - 360);

                if (distToHoop < 250 && rng->generate() < 0.015) {
                    botShoot();
                } else if (rng->generate() < 0.005 && botTeam.size() > 1) {
                    int targetBot = (activeBotIndex + 1) % botTeam.size();
                    passBall(botTeam[i]->x(), botTeam[i]->y(), botTeam[targetBot]->x(), botTeam[targetBot]->y(), 2, targetBot);
                }
            } else {
                double angle = (M_PI / 4) * i - (M_PI / 2);
                double tx = 263 + 200 * cos(angle);
                double ty = 360 + 200 * sin(angle);
                moveEntity(botTeam[i], tx, ty, currentBotSpeed);
            }
        } else {
            moveEntity(botTeam[i], ballX, ballY, currentBotSpeed);
        }
    }
}
