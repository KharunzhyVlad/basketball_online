#include "mainwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QDialog>
#include <QFrame>
#include <QWindow>
#include <QTimer>
#include <QCoreApplication>
#include <QNetworkInterface>
#include <QHostAddress>
#include <QJsonObject>
#include <QTimer>
#include <QCursor>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#endif

namespace {
class FramelessDialog : public QDialog {
public:
    explicit FramelessDialog(QWidget* parent = nullptr)
        : QDialog(parent, Qt::Dialog | Qt::FramelessWindowHint) {
        setAttribute(Qt::WA_TranslucentBackground);
        setModal(true);
    }
protected:
    void mousePressEvent(QMouseEvent* event) override {
        if (event->button() == Qt::LeftButton && windowHandle()) {
            windowHandle()->startSystemMove();
            event->accept();
            return;
        }
        QDialog::mousePressEvent(event);
    }
};
}

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("BSU BASKETBALL");
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint | Qt::WindowMinimizeButtonHint | Qt::WindowMaximizeButtonHint);
    setMinimumSize(960, 600);

    stackedWidget = new QStackedWidget(this);
    setCentralWidget(stackedWidget);
    resize(1280, 720);

    menuMusic = new QMediaPlayer(this);
    menuMusicOutput = new QAudioOutput(this);
    menuMusic->setAudioOutput(menuMusicOutput);
    menuMusic->setSource(QUrl("qrc:/menu_music.mp3"));
    menuMusic->setLoops(QMediaPlayer::Infinite);
    menuMusicOutput->setVolume(0.4);
    menuMusic->play();

    menuWidget = new QWidget();
    menuWidget->setObjectName("menuWidget");
    QVBoxLayout* menuLayout = new QVBoxLayout(menuWidget);
    menuLayout->setContentsMargins(28, 24, 28, 22);
    menuLayout->addStretch();

    QLabel* titleLabel = new QLabel("BSU BASKETBALL");
    titleLabel->setStyleSheet("color: #ff6d00; font-size: 52px; font-weight: bold; background-color: rgba(0,0,0,140); padding: 14px 28px; border-radius: 14px; margin-bottom: 18px;");
    titleLabel->setAlignment(Qt::AlignCenter);
    menuLayout->addWidget(titleLabel, 0, Qt::AlignCenter);

    QString btnStyle = "QPushButton { background-color: #e65100; color: white; font-size: 19px; font-weight: bold; border-radius: 12px; border: 3px solid #b23c00; min-width: 440px; max-width: 520px; min-height: 48px; margin: 5px; } QPushButton:hover { background-color: #ff6d00; }";

    QPushButton* btn1v1Bot = new QPushButton("1 НА 1 (ПРОТИВ БОТА)");
    btn1v1Bot->setStyleSheet(btnStyle);
    connect(btn1v1Bot, &QPushButton::clicked, [this](){ onModeSelected(1); });

    QPushButton* btn1v1Local = new QPushButton("1 НА 1 (НА ОДНОМ ЭКРАНЕ)");
    btn1v1Local->setStyleSheet(btnStyle);
    connect(btn1v1Local, &QPushButton::clicked, [this](){ onModeSelected(2); });

    QPushButton* btn5v5 = new QPushButton("МАТЧ КОМАНД 5 НА 5");
    btn5v5->setStyleSheet(btnStyle);
    connect(btn5v5, &QPushButton::clicked, [this](){ onModeSelected(3); });

    QPushButton* btnOnline = new QPushButton("ОНЛАЙН 1 НА 1");
    btnOnline->setStyleSheet(btnStyle);
    connect(btnOnline, &QPushButton::clicked, this, &MainWindow::onOnlineModeClicked);

    QPushButton* btnInst = new QPushButton("ИНСТРУКЦИИ");
    btnInst->setStyleSheet(btnStyle);
    connect(btnInst, &QPushButton::clicked, this, &MainWindow::showInstructions);

    menuLayout->addWidget(btn1v1Bot, 0, Qt::AlignCenter);
    menuLayout->addWidget(btn1v1Local, 0, Qt::AlignCenter);
    menuLayout->addWidget(btn5v5, 0, Qt::AlignCenter);
    menuLayout->addWidget(btnOnline, 0, Qt::AlignCenter);
    menuLayout->addWidget(btnInst, 0, Qt::AlignCenter);

    QHBoxLayout* bottomMenuLayout = new QHBoxLayout();

    btnMuteMenu = new QPushButton("🔊 ЗВУК: ВКЛ");
    btnMuteMenu->setStyleSheet("QPushButton { background-color: rgba(0,0,0,180); color: white; font-size: 16px; border-radius: 10px; padding: 12px 20px; border: 2px solid #555; } QPushButton:hover { border-color: #ff6d00; }");
    connect(btnMuteMenu, &QPushButton::clicked, [this]() {
        bool isMuted = menuMusicOutput->isMuted();
        menuMusicOutput->setMuted(!isMuted);
        btnMuteMenu->setText(!isMuted ? "🔇 ЗВУК: ВЫКЛ" : "🔊 ЗВУК: ВКЛ");
    });

    bottomMenuLayout->addWidget(btnMuteMenu);
    bottomMenuLayout->addStretch();

    btnAbout = new QPushButton("ℹ  О ПРОГРАММЕ");
    btnAbout->setStyleSheet(btnMuteMenu->styleSheet());
    connect(btnAbout, &QPushButton::clicked, this, &MainWindow::showAboutDialog);
    bottomMenuLayout->addWidget(btnAbout);
    menuLayout->addStretch();
    menuLayout->addLayout(bottomMenuLayout);

    charSelectWidget = new QWidget();
    charSelectWidget->setObjectName("charSelectWidget");
    QVBoxLayout* charLayout = new QVBoxLayout(charSelectWidget);
    charLayout->setContentsMargins(20, 10, 20, 10);
    charLayout->setSpacing(6);

    QHBoxLayout* topCharLayout = new QHBoxLayout();
    QPushButton* btnBackFromChar = new QPushButton("◀ НАЗАД В МЕНЮ");
    btnBackFromChar->setStyleSheet("QPushButton { background-color: #444; color: white; font-size: 15px; border-radius: 8px; min-height: 36px; padding: 0 15px; } QPushButton:hover { background-color: #666; }");
    connect(btnBackFromChar, &QPushButton::clicked, this, &MainWindow::showMenu);

    charSelectHeaderLabel = new QLabel("ВЫБЕРИТЕ ИГРОКА");
    charSelectHeaderLabel->setStyleSheet("color: #ff6d00; font-size: 20px; font-weight: bold; background-color: rgba(0,0,0,170); padding: 6px 18px; border-radius: 8px;");
    charSelectHeaderLabel->setAlignment(Qt::AlignCenter);

    topCharLayout->addWidget(btnBackFromChar);
    topCharLayout->addStretch();
    topCharLayout->addWidget(charSelectHeaderLabel);
    topCharLayout->addStretch();
    topCharLayout->addSpacing(120);
    charLayout->addLayout(topCharLayout);

    allCharacters = {
        {"Майкл Джордан", ":/jordan.jpg", "Superpower: Мега-прыжок", "Скор: 5.0 | Точн: 85% | Сила: 1.0"},
        {"Леброн Джеймс", ":/lebron.jpg", "Superpower: Прорыв", "Скор: 5.2 | Точн: 70% | Сила: 1.6"},
        {"Стефен Карри", ":/curry.jpg", "Superpower: Идеальная точность", "Скор: 5.0 | Точн: 95% | Сила: 0.7"},
        {"Коби Брайант", ":/kobe.jpg", "Superpower: Безупречный бросок", "Скор: 5.1 | Точн: 88% | Сила: 1.2"},
        {"Шакилл О'Нил", ":/shaq.jpg", "Superpower: Мощь", "Скор: 4.5 | Точн: 65% | Сила: 2.0"},
        {"Хорунжий Владислав", ":/vladislav.jpg", "Superpower: Скорость", "Скор: 5.5 | Точн: 80% | Сила: 1.1"},
        {"Константин Зубович", ":/zubovich.jpg", "Superpower: Глухой блок", "Скор: 4.8 | Точн: 75% | Сила: 1.5"},
        {"Максим Скрипко", ":/skripko.jpg", "Superpower: Перехват", "Скор: 4.9 | Точн: 78% | Сила: 1.3"},
        {"Ульяна Ставер", ":/staver.jpg", "Superpower: Выносливость", "Скор: 4.7 | Точн: 82% | Сила: 0.9"},
        {"Антон Владимирович", ":/semenchenko.jpg", "Superpower: Невидимость", "Скор: 6.0 | Точн: 80% | Сила: 1.3"},
        {"Максим Александрович", ":/maksim_alex.jpg", "Superpower: Тактический шок", "Скор: 5.3 | Точн: 86% | Сила: 1.4"}
    };

    QGridLayout* gridCards = new QGridLayout();
    gridCards->setSpacing(8);
    for (size_t i = 0; i < allCharacters.size(); ++i) {
        QPushButton* btn = createPlayerCard(allCharacters[i].imagePath, allCharacters[i].name, allCharacters[i].superpowerLabel, allCharacters[i].statsLabel);
        gridCards->addWidget(btn, static_cast<int>(i / 4), static_cast<int>(i % 4));
        connect(btn, &QPushButton::clicked, [this, i](){ onCharacterSelected(allCharacters[i]); });
    }
    charLayout->addLayout(gridCards);

    QHBoxLayout* bottomCharLayout = new QHBoxLayout();
    QPushButton* btnRandom = new QPushButton("СЛУЧАЙНЫЙ ВЫБОР");
    btnRandom->setStyleSheet("QPushButton { background-color: #2e7d32; color: white; font-size: 16px; font-weight: bold; border-radius: 8px; min-height: 40px; min-width: 240px; } QPushButton:hover { background-color: #388e3c; }");
    connect(btnRandom, &QPushButton::clicked, this, &MainWindow::pickRandomCharacter);

    bottomCharLayout->addStretch();
    bottomCharLayout->addWidget(btnRandom);
    bottomCharLayout->addStretch();
    charLayout->addLayout(bottomCharLayout);

    instructionsWidget = new QWidget();
    QVBoxLayout* instLayout = new QVBoxLayout(instructionsWidget);
    instLayout->setAlignment(Qt::AlignCenter);

    QLabel* instText = new QLabel(
        "<h2 style='color: #ff6d00;'>СУТЬ ИГРЫ</h2>"
        "<p style='font-size: 15px;'>Цель — набрать 30 очков или вести в счете по истечении 120 секунд.<br>"
        "Игрок 1 (Синий) атакует правое кольцо, Игрок 2 / Бот (Красный) атакует левое кольцо.</p>"
        "<hr style='background-color: #555; height: 1px; border: none; margin: 12px 0;'>"
        "<h2 style='color: #00e5ff;'>ИГРОК 1 (СИНИЙ)</h2>"
        "<p style='font-size: 15px;'><b>W, A, S, D</b> — движение &nbsp;|&nbsp; <b>ПРОБЕЛ (удерживать)</b> — бросок<br>"
        "<b>E</b> — перехват в защите &nbsp;|&nbsp; <b>F</b> — финт в атаке &nbsp;|&nbsp; <b>SHIFT</b> — суперспособность<br>"
        "<b>Q</b> — пас / смена игрока (в режиме 5 на 5)</p>"
        "<hr style='background-color: #555; height: 1px; border: none; margin: 12px 0;'>"
        "<h2 style='color: #ff5252;'>ИГРОК 2 (КРАСНЫЙ — НА ОДНОМ ЭКРАНЕ)</h2>"
        "<p style='font-size: 15px;'><b>СТРЕЛКИ (↑ ↓ ← →)</b> — движение &nbsp;|&nbsp; <b>ENTER (удерживать)</b> — бросок<br>"
        "<b>K</b> — перехват в защите &nbsp;|&nbsp; <b>L</b> — финт в атаке &nbsp;|&nbsp; <b>M</b> — суперспособность</p>"
    );
    instText->setStyleSheet("color: white; font-size: 16px; background: rgba(0,0,0,200); padding: 22px 30px; border-radius: 15px; border: 2px solid #ff6d00;");
    instText->setAlignment(Qt::AlignCenter);

    QPushButton* btnBackFromInst = new QPushButton("◀ НАЗАД В МЕНЮ");
    btnBackFromInst->setStyleSheet("QPushButton { background-color: #444; color: white; font-size: 18px; border-radius: 8px; min-height: 46px; min-width: 200px; } QPushButton:hover { background-color: #666; }");
    connect(btnBackFromInst, &QPushButton::clicked, this, &MainWindow::showMenu);

    instLayout->addWidget(instText);
    instLayout->addSpacing(15);
    instLayout->addWidget(btnBackFromInst, 0, Qt::AlignCenter);

    gameWidget = new GameSceneWidget();
    connect(gameWidget, &GameSceneWidget::backToMenuRequested, this, &MainWindow::showMenu);

    netManager = new NetworkManager(this);
    connect(netManager, &NetworkManager::messageReceived, this, &MainWindow::onNetMessage);
    connect(netManager, &NetworkManager::clientConnected, this, [this]() {
        lobbyStatusLabel->setText("Соперник подключился. Запуск матча...");
    });
    connect(netManager, &NetworkManager::connectedToHost, this, [this]() {
        lobbyStatusLabel->setText("Подключено. Ожидание старта от хоста...");
        QJsonObject hello;
        hello["type"] = "HELLO";
        hello["name"] = selectedP1.name;
        netManager->sendJson(hello);
    });
    connect(netManager, &NetworkManager::errorOccurred, this, [this](const QString& err) {
        if (!onlineStarted && stackedWidget->currentWidget() == lobbyWidget)
            lobbyStatusLabel->setText("Ошибка сети: " + err);
    });
    buildLobbyPage();

    stackedWidget->addWidget(menuWidget);
    stackedWidget->addWidget(charSelectWidget);
    stackedWidget->addWidget(gameWidget);
    stackedWidget->addWidget(instructionsWidget);
    stackedWidget->addWidget(lobbyWidget);

    updateBackgrounds();
    buildTopBar();
    positionTopBar();
}

MainWindow::~MainWindow() {}

QPushButton* MainWindow::createPlayerCard(const QString& imgPath, const QString& name, const QString& spText, const QString& statsText) {
    QPushButton* card = new QPushButton();
    card->setFixedSize(230, 185);
    card->setStyleSheet("QPushButton { background-color: rgba(20,20,25,230); border: 3px solid #444; border-radius: 12px; } QPushButton:hover { border-color: #ff6d00; }");

    QVBoxLayout* cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(6, 6, 6, 6);
    cardLayout->setSpacing(3);

    QLabel* imgLabel = new QLabel(card);
    imgLabel->setFixedSize(210, 92);
    imgLabel->setAlignment(Qt::AlignCenter);
    imgLabel->setStyleSheet("background-color: #111; color: #ff6d00; font-size: 26px; font-weight: bold; border-radius: 6px;");

    QPixmap pix(imgPath);
    if (!pix.isNull()) {
        imgLabel->setPixmap(pix.scaled(210, 92, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    } else {
        imgLabel->setText("BSU");
    }

    QLabel* nameLabel = new QLabel(name, card);
    nameLabel->setAlignment(Qt::AlignCenter);
    nameLabel->setStyleSheet("color: white; font-size: 13px; font-weight: bold; background: transparent; border: none;");

    QLabel* spLabel = new QLabel(spText, card);
    spLabel->setAlignment(Qt::AlignCenter);
    spLabel->setStyleSheet("color: #00e676; font-size: 11px; font-weight: bold; background: transparent; border: none;");

    QLabel* statsLabel = new QLabel(statsText, card);
    statsLabel->setAlignment(Qt::AlignCenter);
    statsLabel->setStyleSheet("color: #aaaaaa; font-size: 10px; background: transparent; border: none;");

    cardLayout->addWidget(imgLabel);
    cardLayout->addWidget(nameLabel);
    cardLayout->addWidget(spLabel);
    cardLayout->addWidget(statsLabel);

    return card;
}

void MainWindow::showAboutDialog() {
    FramelessDialog dlg(this);
    dlg.setWindowTitle("О программе");
    dlg.setFixedSize(560, 490);

    QVBoxLayout* outer = new QVBoxLayout(&dlg);
    outer->setContentsMargins(0, 0, 0, 0);

    QFrame* card = new QFrame(&dlg);
    card->setObjectName("aboutCard");
    card->setStyleSheet("QFrame#aboutCard { background-color: #15151a; border: 3px solid #ff6d00; border-radius: 16px; }");
    outer->addWidget(card);

    QVBoxLayout* lay = new QVBoxLayout(card);
    lay->setContentsMargins(24, 14, 16, 22);
    lay->setSpacing(6);

    QHBoxLayout* topRow = new QHBoxLayout();
    topRow->addStretch();
    QPushButton* btnTopClose = new QPushButton("✕");
    btnTopClose->setFixedSize(34, 28);
    btnTopClose->setToolTip("Закрыть");
    btnTopClose->setCursor(Qt::PointingHandCursor);
    btnTopClose->setFocusPolicy(Qt::NoFocus);
    btnTopClose->setStyleSheet("QPushButton { background-color: rgba(15, 15, 20, 175); color: #eaeaea; font-size: 15px; font-weight: bold; border: 1px solid rgba(255, 255, 255, 50); border-radius: 8px; } QPushButton:hover { background-color: #d32f2f; color: white; border-color: #ff5252; }");
    connect(btnTopClose, &QPushButton::clicked, &dlg, &QDialog::accept);
    topRow->addWidget(btnTopClose);
    lay->addLayout(topRow);

    QLabel* ball = new QLabel("🏀");
    ball->setAlignment(Qt::AlignCenter);
    ball->setStyleSheet("font-size: 52px; background: transparent;");

    QLabel* title = new QLabel("BSU BASKETBALL");
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("color: #ff6d00; font-family: 'Impact', 'Arial Black', sans-serif; font-size: 44px; letter-spacing: 4px; background: transparent;");

    QLabel* version = new QLabel("версия 1.0  •  Qt 6  •  C++17");
    version->setAlignment(Qt::AlignCenter);
    version->setStyleSheet("color: #8a8a93; font-size: 13px; background: transparent;");

    QFrame* line = new QFrame();
    line->setFixedHeight(2);
    line->setStyleSheet("background-color: #ff6d00; border: none; margin: 8px 40px;");

    QLabel* devHeader = new QLabel("РАЗРАБОТАЛИ");
    devHeader->setAlignment(Qt::AlignCenter);
    devHeader->setStyleSheet("color: #00e5ff; font-size: 14px; font-weight: bold; letter-spacing: 3px; background: transparent;");

    QLabel* devs = new QLabel("Хорунжий Владислав Андреевич<br>Скрипко Максим Денисович");
    devs->setAlignment(Qt::AlignCenter);
    devs->setStyleSheet("color: white; font-size: 20px; font-weight: bold; background: transparent;");

    QLabel* uni = new QLabel("ФПМИ БГУ  •  2 курс  •  6 группа");
    uni->setAlignment(Qt::AlignCenter);
    uni->setStyleSheet("color: #bdbdc7; font-size: 15px; background: transparent; margin-top: 6px;");

    QPushButton* close = new QPushButton("ЗАКРЫТЬ");
    close->setCursor(Qt::PointingHandCursor);
    close->setStyleSheet("QPushButton { background-color: #e65100; color: white; font-size: 16px; font-weight: bold; border-radius: 10px; border: 3px solid #b23c00; min-width: 200px; min-height: 40px; } QPushButton:hover { background-color: #ff6d00; }");
    connect(close, &QPushButton::clicked, &dlg, &QDialog::accept);

    lay->addWidget(ball);
    lay->addWidget(title);
    lay->addWidget(version);
    lay->addWidget(line);
    lay->addWidget(devHeader);
    lay->addWidget(devs);
    lay->addWidget(uni);
    lay->addStretch();
    lay->addWidget(close, 0, Qt::AlignCenter);
    dlg.exec();
}

void MainWindow::onOnlineModeClicked() {
    pendingGameMode = 4;
    selectingPlayerTwo = false;
    charSelectHeaderLabel->setText("ОНЛАЙН: ВЫБЕРИТЕ ВАШЕГО ИГРОКА");
    charSelectHeaderLabel->setStyleSheet("color: #00e5ff; font-size: 20px; font-weight: bold; background-color: rgba(0,0,0,180); padding: 6px 18px; border-radius: 8px;");
    stackedWidget->setCurrentIndex(1);
}

void MainWindow::buildLobbyPage() {
    lobbyWidget = new QWidget();
    lobbyWidget->setObjectName("lobbyWidget");
    QVBoxLayout* lay = new QVBoxLayout(lobbyWidget);
    lay->setContentsMargins(24, 28, 24, 24);
    lay->setSpacing(10);

    QLabel* title = new QLabel("ОНЛАЙН 1 НА 1");
    title->setStyleSheet("color: #ff6d00; font-size: 40px; font-weight: bold; background-color: rgba(0,0,0,170); padding: 10px 26px; border-radius: 12px;");
    title->setAlignment(Qt::AlignCenter);

    lobbyNameLabel = new QLabel();
    lobbyNameLabel->setAlignment(Qt::AlignCenter);
    lobbyNameLabel->setStyleSheet("color: #00e5ff; font-size: 18px; font-weight: bold; background-color: rgba(0,0,0,170); padding: 6px 16px; border-radius: 8px;");

    const QString fieldStyle = "QLineEdit { background: rgba(20,20,25,235); color: white; font-size: 17px; border: 2px solid #ff6d00; border-radius: 8px; padding: 8px 12px; }";
    QWidget* addrRow = new QWidget();
    addrRow->setAttribute(Qt::WA_TranslucentBackground);
    QHBoxLayout* addrLay = new QHBoxLayout(addrRow);
    addrLay->setContentsMargins(0, 0, 0, 0);
    addrLay->setSpacing(10);

    ipEdit = new QLineEdit();
    ipEdit->setPlaceholderText("IP или адрес хоста");
    ipEdit->setFixedSize(260, 44);
    ipEdit->setStyleSheet(fieldStyle);

    portEdit = new QLineEdit();
    portEdit->setPlaceholderText("Порт");
    portEdit->setAlignment(Qt::AlignCenter);
    portEdit->setFixedSize(110, 44);
    portEdit->setStyleSheet(fieldStyle);

    addrLay->addWidget(ipEdit);
    addrLay->addWidget(portEdit);

    const QString btnStyle = "QPushButton { background-color: #e65100; color: white; font-size: 18px; font-weight: bold; border-radius: 12px; border: 3px solid #b23c00; } QPushButton:hover { background-color: #ff6d00; } QPushButton:disabled { background-color: #555; border-color: #333; }";
    QPushButton* btnCreate = new QPushButton("СОЗДАТЬ КОМНАТУ (ХОСТ)");
    btnCreate->setFixedSize(380, 48);
    btnCreate->setCursor(Qt::PointingHandCursor);
    btnCreate->setStyleSheet(btnStyle);
    connect(btnCreate, &QPushButton::clicked, this, &MainWindow::onCreateRoom);

    QPushButton* btnJoin = new QPushButton("ПОДКЛЮЧИТЬСЯ");
    btnJoin->setFixedSize(380, 48);
    btnJoin->setCursor(Qt::PointingHandCursor);
    btnJoin->setStyleSheet(btnStyle);
    connect(btnJoin, &QPushButton::clicked, this, &MainWindow::onJoinRoom);

    lobbyStatusLabel = new QLabel();
    lobbyStatusLabel->setAlignment(Qt::AlignCenter);
    lobbyStatusLabel->setWordWrap(true);
    lobbyStatusLabel->setFixedWidth(640);
    lobbyStatusLabel->setMinimumHeight(88);
    lobbyStatusLabel->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Minimum);
    lobbyStatusLabel->setStyleSheet("color: white; font-size: 15px; background-color: rgba(15,15,20,205); padding: 12px 18px; border-radius: 10px; border: 1px solid rgba(255,109,0,120);");

    QPushButton* btnBack = new QPushButton("◀ НАЗАД В МЕНЮ");
    btnBack->setFixedSize(220, 42);
    btnBack->setCursor(Qt::PointingHandCursor);
    btnBack->setStyleSheet("QPushButton { background-color: #444; color: white; font-size: 16px; font-weight: bold; border-radius: 8px; } QPushButton:hover { background-color: #666; }");
    connect(btnBack, &QPushButton::clicked, this, &MainWindow::showMenu);

    lay->addStretch();
    lay->addWidget(title, 0, Qt::AlignCenter);
    lay->addWidget(lobbyNameLabel, 0, Qt::AlignCenter);
    lay->addSpacing(6);
    lay->addWidget(addrRow, 0, Qt::AlignCenter);
    lay->addWidget(btnCreate, 0, Qt::AlignCenter);
    lay->addWidget(btnJoin, 0, Qt::AlignCenter);
    lay->addSpacing(4);
    lay->addWidget(lobbyStatusLabel, 0, Qt::AlignCenter);
    lay->addSpacing(4);
    lay->addWidget(btnBack, 0, Qt::AlignCenter);
    lay->addStretch();

    lobbyWidget->setStyleSheet("QWidget#lobbyWidget { border-image: url(:/menu_bg.jpg) 0 0 0 0 stretch stretch; }");
}

static QStringList collectLocalHostIps() {
    QStringList ips;
    for (const QNetworkInterface& iface : QNetworkInterface::allInterfaces()) {
        const auto flags = iface.flags();
        if (!(flags & QNetworkInterface::IsUp) || !(flags & QNetworkInterface::IsRunning) || (flags & QNetworkInterface::IsLoopBack))
            continue;
        const QString human = iface.humanReadableName().toLower();
        if (human.contains("virtualbox") || human.contains("vmware") || human.contains("npcap"))
            continue;
        for (const QNetworkAddressEntry& entry : iface.addressEntries()) {
            const QHostAddress a = entry.ip();
            if (a.protocol() != QAbstractSocket::IPv4Protocol || a.isLoopback())
                continue;
            const QString ip = a.toString();
            if (ip == "192.168.56.1" || ip.startsWith("169.254."))
                continue;
            const bool isVpn = ip.startsWith("26.") || ip.startsWith("25.") || ip.startsWith("100.")
                               || human.contains("radmin") || human.contains("zerotier")
                               || human.contains("tailscale") || human.contains("hamachi") || human.contains("vpn");
            ips << (ip + (isVpn ? " (VPN)" : " (Wi-Fi/LAN)"));
        }
    }
    return ips;
}

void MainWindow::showLobby() {
    onlineStarted = false;
    netManager->disconnectAll();
    lobbyNameLabel->setText("Ваш игрок: " + selectedP1.name);
    ipEdit->setText(EnvConfig::getHostIp());
    portEdit->setText(QString::number(EnvConfig::getHostPort()));

    const QStringList ips = collectLocalHostIps();
    const QString ipLine = ips.isEmpty()
        ? QString("Хост: нажмите «Создать комнату» и сообщите сопернику один свой IP и порт.")
        : QString("Хост: создайте комнату и сообщите сопернику ОДИН нужный IP и порт:\n• ") + ips.join("   • ");
    lobbyStatusLabel->setText(ipLine + "\nКлиент: введите один адрес хоста и порт, затем нажмите «Подключиться».");
    stackedWidget->setCurrentWidget(lobbyWidget);
}

void MainWindow::onCreateRoom() {
    bool ok = false;
    int port = portEdit->text().toInt(&ok);
    if (!ok || port < 1 || port > 65535) {
        lobbyStatusLabel->setText("Некорректный порт (1–65535).");
        return;
    }
    onlineStarted = false;
    if (netManager->startServer(static_cast<quint16>(port))) {
        const QStringList ips = collectLocalHostIps();
        QString status = QString("Комната создана на порту %1. Ожидание соперника...").arg(port);
        if (!ips.isEmpty()) {
            status += "\nСообщите сопернику один ваш IP: • " + ips.join("   • ");
        }
#ifdef Q_OS_WIN
        status += QString("\nЕсли соперник не может подключиться — разрешите порт %1 (публичные сети) в Брандмауэре Windows.").arg(port);
#endif
        lobbyStatusLabel->setText(status);
    }
}

void MainWindow::onJoinRoom() {
    bool ok = false;
    int port = portEdit->text().toInt(&ok);
    const QString host = ipEdit->text().trimmed();
    if (host.isEmpty() || !ok || port < 1 || port > 65535) {
        lobbyStatusLabel->setText("Введите корректные IP/домен и порт.");
        return;
    }
    onlineStarted = false;
    lobbyStatusLabel->setText(QString("Подключение к %1:%2 ...").arg(host).arg(port));
    netManager->connectToServer(host, static_cast<quint16>(port));
}

void MainWindow::onNetMessage(const QJsonObject& msg) {
    if (onlineStarted) return;
    const QString type = msg["type"].toString();
    if (type == "HELLO" && netManager->isServer()) {
        const QString remoteName = msg["name"].toString("Соперник");
        QJsonObject start;
        start["type"] = "START";
        start["p1"] = selectedP1.name;
        start["p2"] = remoteName;
        netManager->sendJson(start);
        startOnlineGame(selectedP1.name, remoteName);
    } else if (type == "START" && !netManager->isServer()) {
        startOnlineGame(msg["p1"].toString(), msg["p2"].toString());
    }
}

void MainWindow::startOnlineGame(const QString& p1, const QString& p2) {
    onlineStarted = true;
    if (menuMusic) menuMusic->stop();
    gameWidget->setNetwork(netManager);
    stackedWidget->setCurrentWidget(gameWidget);
    gameWidget->setupGame(4, p1, p2);
}

void MainWindow::onModeSelected(int mode) {
    pendingGameMode = mode;
    selectingPlayerTwo = false;
    if (pendingGameMode == 2) {
        charSelectHeaderLabel->setText("ИГРОК 1 (СИНИЙ — WASD): ВЫБЕРИТЕ ПЕРСОНАЖА");
        charSelectHeaderLabel->setStyleSheet("color: #00e5ff; font-size: 20px; font-weight: bold; background-color: rgba(0,0,0,180); padding: 6px 18px; border-radius: 8px;");
    } else {
        charSelectHeaderLabel->setText("ВЫБЕРИТЕ ВАШЕГО ИГРОКА");
        charSelectHeaderLabel->setStyleSheet("color: #ff6d00; font-size: 20px; font-weight: bold; background-color: rgba(0,0,0,180); padding: 6px 18px; border-radius: 8px;");
    }
    stackedWidget->setCurrentIndex(1);
}

void MainWindow::showInstructions() {
    stackedWidget->setCurrentIndex(3);
}

void MainWindow::pickRandomCharacter() {
    if (!allCharacters.empty()) {
        onCharacterSelected(allCharacters[std::rand() % allCharacters.size()]);
    }
}

void MainWindow::onCharacterSelected(CharacterStats stats) {
    if (pendingGameMode == 4) {
        selectedP1 = stats;
        showLobby();
        return;
    }
    if (pendingGameMode == 2 && !selectingPlayerTwo) {
        selectedP1 = stats;
        selectingPlayerTwo = true;
        charSelectHeaderLabel->setText("ИГРОК 2 (КРАСНЫЙ — СТРЕЛКИ): ВЫБЕРИТЕ ПЕРСОНАЖА");
        charSelectHeaderLabel->setStyleSheet("color: #ff5252; font-size: 20px; font-weight: bold; background-color: rgba(0,0,0,180); padding: 6px 18px; border-radius: 8px;");
        return;
    }

    if (pendingGameMode == 2) {
        selectedP2 = stats;
        selectingPlayerTwo = false;
        if (menuMusic) menuMusic->stop();
        stackedWidget->setCurrentIndex(2);
        gameWidget->setupGame(2, selectedP1.name, selectedP2.name);
        return;
    }

    selectedP1 = stats;
    if (menuMusic) menuMusic->stop();
    stackedWidget->setCurrentIndex(2);
    gameWidget->setupGame(pendingGameMode, selectedP1.name, "Бот-Соперник");
}

void MainWindow::showMenu() {
    selectingPlayerTwo = false;
    onlineStarted = false;
    if (gameWidget) { gameWidget->releaseControl(); gameWidget->shutdownNetwork(); }
    else if (netManager) netManager->disconnectAll();
    if (menuMusic && menuMusic->playbackState() != QMediaPlayer::PlayingState) menuMusic->play();
    stackedWidget->setCurrentIndex(0);
}

void MainWindow::updateBackgrounds() {
    menuWidget->setStyleSheet("QWidget#menuWidget { border-image: url(:/menu_bg.jpg) 0 0 0 0 stretch stretch; }");
    charSelectWidget->setStyleSheet("QWidget#charSelectWidget { border-image: url(:/draft_bg.jpg) 0 0 0 0 stretch stretch; }");
    instructionsWidget->setStyleSheet("background-color: #222;");
}

void MainWindow::keyPressEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_F11) {
        toggleFullScreen();
        event->accept();
        return;
    }
    if (stackedWidget && stackedWidget->currentIndex() == 2 && gameWidget) {
        QCoreApplication::sendEvent(gameWidget, event);
        return;
    }
    QMainWindow::keyPressEvent(event);
}

void MainWindow::keyReleaseEvent(QKeyEvent *event) {
    if (stackedWidget && stackedWidget->currentIndex() == 2 && gameWidget) {
        QCoreApplication::sendEvent(gameWidget, event);
        return;
    }
    QMainWindow::keyReleaseEvent(event);
}

void MainWindow::buildTopBar() {
    topBar = new QWidget(this);
    topBar->setAttribute(Qt::WA_TranslucentBackground);

    QHBoxLayout* topLayout = new QHBoxLayout(topBar);
    topLayout->setContentsMargins(0, 0, 0, 0);
    topLayout->setSpacing(6);

    const QString winBtnStyle = "QPushButton { background-color: rgba(15, 15, 20, 175); color: #eaeaea; font-size: 15px; font-weight: bold; border: 1px solid rgba(255, 255, 255, 50); border-radius: 8px; } QPushButton:hover { background-color: #ff6d00; color: white; border-color: #ff6d00; }";
    const QString closeBtnStyle = "QPushButton { background-color: rgba(15, 15, 20, 175); color: #eaeaea; font-size: 15px; font-weight: bold; border: 1px solid rgba(255, 255, 255, 50); border-radius: 8px; } QPushButton:hover { background-color: #d32f2f; color: white; border-color: #ff5252; }";

    QPushButton* btnMin = new QPushButton("—");
    btnMin->setFixedSize(36, 30);
    btnMin->setToolTip("Свернуть");
    btnMin->setFocusPolicy(Qt::NoFocus);
    btnMin->setCursor(Qt::PointingHandCursor);
    btnMin->setStyleSheet(winBtnStyle);
    connect(btnMin, &QPushButton::clicked, this, &MainWindow::onMinimizeClicked);

    btnMaximize = new QPushButton("□");
    btnMaximize->setFixedSize(36, 30);
    btnMaximize->setToolTip("Во весь экран (F11)");
    btnMaximize->setFocusPolicy(Qt::NoFocus);
    btnMaximize->setCursor(Qt::PointingHandCursor);
    btnMaximize->setStyleSheet(winBtnStyle);
    connect(btnMaximize, &QPushButton::clicked, this, &MainWindow::toggleFullScreen);

    QPushButton* btnClose = new QPushButton("✕");
    btnClose->setFixedSize(36, 30);
    btnClose->setToolTip("Закрыть");
    btnClose->setFocusPolicy(Qt::NoFocus);
    btnClose->setCursor(Qt::PointingHandCursor);
    btnClose->setStyleSheet(closeBtnStyle);
    connect(btnClose, &QPushButton::clicked, this, &QWidget::close);

    topLayout->addWidget(btnMin);
    topLayout->addWidget(btnMaximize);
    topLayout->addWidget(btnClose);

    topBar->adjustSize();
    topBar->raise();
}

void MainWindow::positionTopBar() {
    if (!topBar) return;
    topBar->adjustSize();
    topBar->move(width() - topBar->width() - 14, 10);
    topBar->raise();
}

void MainWindow::showEvent(QShowEvent *event) {
    QMainWindow::showEvent(event);
    if (!win32StyleInitialized) {
        win32StyleInitialized = true;
        applyWin32WindowStyle(isFullScreen());
    }
    if (firstShow) {
        firstShow = false;
#ifdef Q_OS_MACOS
        QTimer::singleShot(0, this, &QWidget::showFullScreen);
#endif
    }
    positionTopBar();
}

void MainWindow::applyWin32WindowStyle(bool fullScreen) {
#ifdef Q_OS_WIN
    HWND hwnd = reinterpret_cast<HWND>(winId());
    if (!hwnd) return;
    LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
    if (fullScreen) {
        style &= ~(WS_THICKFRAME | WS_CAPTION | WS_MAXIMIZEBOX);
        style |= (WS_POPUP | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN | WS_CLIPSIBLINGS);
        SetWindowLongPtrW(hwnd, GWL_STYLE, style);
        const MARGINS margins = {0, 0, 0, 0};
        DwmExtendFrameIntoClientArea(hwnd, &margins);
    } else {
        style |= (WS_POPUP | WS_THICKFRAME | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_CLIPCHILDREN | WS_CLIPSIBLINGS);
        SetWindowLongPtrW(hwnd, GWL_STYLE, style);
        const MARGINS margins = {1, 1, 1, 1};
        DwmExtendFrameIntoClientArea(hwnd, &margins);
    }
    SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
#else
    Q_UNUSED(fullScreen);
#endif
}

void MainWindow::toggleFullScreen() {
    if (isFullScreen() || isMaximized()) {
        showNormal();
        applyWin32WindowStyle(false);
        QTimer::singleShot(0, this, [this]() {
            if (!isFullScreen()) applyWin32WindowStyle(false);
            positionTopBar();
        });
    } else {
        applyWin32WindowStyle(true);
        showFullScreen();
        positionTopBar();
    }
}

void MainWindow::onMinimizeClicked() {
#ifdef Q_OS_WIN
    if (isFullScreen()) {
        if (HWND hwnd = reinterpret_cast<HWND>(winId())) {
            LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
            SetWindowLongPtrW(hwnd, GWL_STYLE, style | WS_CAPTION | WS_MINIMIZEBOX);
        }
    }
#endif
    showMinimized();
}

bool MainWindow::nativeEvent(const QByteArray &eventType, void *message, qintptr *result) {
#ifdef Q_OS_WIN
    if (eventType == "windows_generic_MSG") {
        MSG* msg = static_cast<MSG*>(message);
        if (msg->message == WM_NCCALCSIZE) {
            if (msg->wParam == TRUE && IsZoomed(msg->hwnd) && !isFullScreen()) {
                NCCALCSIZE_PARAMS* params = reinterpret_cast<NCCALCSIZE_PARAMS*>(msg->lParam);
                HMONITOR mon = MonitorFromWindow(msg->hwnd, MONITOR_DEFAULTTONEAREST);
                MONITORINFO mi{};
                mi.cbSize = sizeof(mi);
                if (GetMonitorInfoW(mon, &mi)) {
                    params->rgrc[0] = mi.rcWork;
                }
            }
            *result = 0;
            return true;
        }
        if (msg->message == WM_NCHITTEST) {
            if (isFullScreen() || isMaximized()) {
                return QMainWindow::nativeEvent(eventType, message, result);
            }
            if (topBar && topBar->geometry().contains(mapFromGlobal(QCursor::pos()))) {
                return QMainWindow::nativeEvent(eventType, message, result);
            }
            RECT winRect{};
            if (GetWindowRect(msg->hwnd, &winRect)) {
                const long x = GET_X_LPARAM(msg->lParam);
                const long y = GET_Y_LPARAM(msg->lParam);
                const int border = GetSystemMetrics(SM_CXSIZEFRAME) + GetSystemMetrics(SM_CXPADDEDBORDER);

                const bool onLeft   = (x >= winRect.left   && x < winRect.left + border);
                const bool onRight  = (x <  winRect.right  && x >= winRect.right - border);
                const bool onTop    = (y >= winRect.top    && y < winRect.top + border);
                const bool onBottom = (y <  winRect.bottom && y >= winRect.bottom - border);

                if (onTop && onLeft)     { *result = HTTOPLEFT;     return true; }
                if (onTop && onRight)    { *result = HTTOPRIGHT;    return true; }
                if (onBottom && onLeft)  { *result = HTBOTTOMLEFT;  return true; }
                if (onBottom && onRight) { *result = HTBOTTOMRIGHT; return true; }
                if (onLeft)              { *result = HTLEFT;        return true; }
                if (onRight)             { *result = HTRIGHT;       return true; }
                if (onTop)               { *result = HTTOP;         return true; }
                if (onBottom)            { *result = HTBOTTOM;      return true; }
            }
        }
    }
#else
    Q_UNUSED(eventType);
    Q_UNUSED(message);
    Q_UNUSED(result);
#endif
    return QMainWindow::nativeEvent(eventType, message, result);
}

void MainWindow::resizeEvent(QResizeEvent *event) {
    QMainWindow::resizeEvent(event);
    positionTopBar();
}

void MainWindow::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        if (isFullScreen() || isMaximized()) {
            QMainWindow::mousePressEvent(event);
            return;
        }
#ifndef Q_OS_WIN
        const QPointF p = event->position();
        const int b = 8;
        Qt::Edges edges;
        if (p.x() <= b) edges |= Qt::LeftEdge;
        else if (p.x() >= width() - b) edges |= Qt::RightEdge;
        if (p.y() <= b) edges |= Qt::TopEdge;
        else if (p.y() >= height() - b) edges |= Qt::BottomEdge;
        if (edges && windowHandle()) {
            windowHandle()->startSystemResize(edges);
            event->accept();
            return;
        }
#endif
        const bool inGame = stackedWidget && stackedWidget->currentWidget() == gameWidget;
        if (!inGame || event->position().y() <= 48.0) {
            if (QWindow* wh = windowHandle()) {
                wh->startSystemMove();
                event->accept();
                return;
            }
        }
    }
    QMainWindow::mousePressEvent(event);
}

void MainWindow::mouseDoubleClickEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton && event->position().y() <= 48.0) {
        toggleFullScreen();
        event->accept();
        return;
    }
    QMainWindow::mouseDoubleClickEvent(event);
}

void MainWindow::changeEvent(QEvent *event) {
    QMainWindow::changeEvent(event);
    if (event->type() == QEvent::WindowStateChange) {
        const bool full = isFullScreen() || isMaximized();
        if (btnMaximize) {
            btnMaximize->setText(full ? "❐" : "□");
            btnMaximize->setToolTip(full ? "Оконный режим (F11)" : "Во весь экран (F11)");
        }
        if (!isMinimized() && isFullScreen()) {
            applyWin32WindowStyle(true);
        }
        positionTopBar();
    }
}
