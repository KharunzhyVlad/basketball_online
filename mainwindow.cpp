#include "mainwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QLabel>
#include <QCoreApplication>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    QMenu* appMenu = menuBar()->addMenu("О программе");
    appMenu->addAction("Разработчик", this, &MainWindow::showAboutDialog);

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
    menuLayout->setAlignment(Qt::AlignCenter);

    QLabel* titleLabel = new QLabel("BSU BASKETBALL");
    titleLabel->setStyleSheet("color: #ff6d00; font-size: 56px; font-weight: bold; background-color: rgba(0,0,0,140); padding: 15px; border-radius: 14px; margin-bottom: 30px;");
    titleLabel->setAlignment(Qt::AlignCenter);
    menuLayout->addWidget(titleLabel, 0, Qt::AlignCenter);

    QString btnStyle = "QPushButton { background-color: #e65100; color: white; font-size: 20px; font-weight: bold; border-radius: 12px; border: 3px solid #b23c00; min-width: 400px; max-width: 500px; min-height: 55px; margin: 8px; } QPushButton:hover { background-color: #ff6d00; }";

    QPushButton* btn1v1Bot = new QPushButton("1 НА 1"); btn1v1Bot->setStyleSheet(btnStyle);
    connect(btn1v1Bot, &QPushButton::clicked, [this](){ onModeSelected(1); });

    QPushButton* btn5v5 = new QPushButton("МАТЧ КОМАНД 5 НА 5"); btn5v5->setStyleSheet(btnStyle);
    connect(btn5v5, &QPushButton::clicked, [this](){ onModeSelected(3); });

    QPushButton* btnInst = new QPushButton("ИНСТРУКЦИИ"); btnInst->setStyleSheet(btnStyle);
    connect(btnInst, &QPushButton::clicked, this, &MainWindow::showInstructions);

    menuLayout->addWidget(btn1v1Bot, 0, Qt::AlignCenter);
    menuLayout->addWidget(btn5v5, 0, Qt::AlignCenter);
    menuLayout->addWidget(btnInst, 0, Qt::AlignCenter);

    QHBoxLayout* bottomMenuLayout = new QHBoxLayout();

    // Новая кнопка отключения звука в главном меню
    QPushButton* btnMuteMenu = new QPushButton("🔊 ЗВУК: ВКЛ");
    btnMuteMenu->setStyleSheet("QPushButton { background-color: rgba(0,0,0,180); color: white; font-size: 16px; border-radius: 10px; padding: 12px 20px; border: 2px solid #555; } QPushButton:hover { border-color: #ff6d00; }");
    connect(btnMuteMenu, &QPushButton::clicked, [this, btnMuteMenu]() {
        bool isMuted = menuMusicOutput->isMuted();
        menuMusicOutput->setMuted(!isMuted);
        btnMuteMenu->setText(!isMuted ? "🔇 ЗВУК: ВЫКЛ" : "🔊 ЗВУК: ВКЛ");
    });

    QPushButton* btnTests = new QPushButton("Тесты");
    btnTests->setStyleSheet("QPushButton { background-color: rgba(0,0,0,180); color: #ccc; font-size: 18px; font-weight: bold; border: 2px solid #555; border-radius: 10px; padding: 12px 30px; } QPushButton:hover { background-color: rgba(80,80,80,220); color: white; border-color: #ff6d00; }");
    connect(btnTests, &QPushButton::clicked, this, &MainWindow::runCoreTests);

    bottomMenuLayout->addWidget(btnMuteMenu); // Добавили слева
    bottomMenuLayout->addStretch();
    bottomMenuLayout->addWidget(btnTests); // Тесты справа
    menuLayout->addLayout(bottomMenuLayout);

    charSelectWidget = new QWidget();
    charSelectWidget->setObjectName("charSelectWidget");
    QVBoxLayout* charLayout = new QVBoxLayout(charSelectWidget);

    QHBoxLayout* topCharLayout = new QHBoxLayout();
    QPushButton* btnBackFromChar = new QPushButton("◀ НАЗАД В МЕНЮ");
    btnBackFromChar->setStyleSheet("QPushButton { background-color: #444; color: white; font-size: 16px; border-radius: 8px; min-height: 40px; padding: 0 15px; } QPushButton:hover { background-color: #666; }");
    connect(btnBackFromChar, &QPushButton::clicked, this, &MainWindow::showMenu);

    topCharLayout->addWidget(btnBackFromChar);
    topCharLayout->addStretch();
    charLayout->addLayout(topCharLayout);

    // Добавлены характеристики для каждого персонажа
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
        {"Антон Владимирович", ":/semenchenko.jpg", "Superpower: Невидимость", "Скор: 6.0 | Точн: 80% | Сила: 1.3"}
    };

    QGridLayout* gridCards = new QGridLayout();
    for (size_t i = 0; i < allCharacters.size(); ++i) {
        QPushButton* btn = createPlayerCard(allCharacters[i].imagePath, allCharacters[i].name, allCharacters[i].superpowerLabel, allCharacters[i].statsLabel);
        gridCards->addWidget(btn, static_cast<int>(i / 4), static_cast<int>(i % 4));
        connect(btn, &QPushButton::clicked, [this, i](){ onCharacterSelected(allCharacters[i]); });
    }
    charLayout->addLayout(gridCards);

    QHBoxLayout* bottomCharLayout = new QHBoxLayout();
    QPushButton* btnRandom = new QPushButton("СЛУЧАЙНЫЙ ВЫБОР");
    btnRandom->setStyleSheet("QPushButton { background-color: #2e7d32; color: white; font-size: 18px; font-weight: bold; border-radius: 8px; min-height: 50px; min-width: 250px; margin-top: 15px; } QPushButton:hover { background-color: #388e3c; }");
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
        "<p style='font-size: 16px;'>Ваша цель — набрать 30 очков или вести в счете по истечении 60 секунд.<br>"
        "Атакуйте правое кольцо и защищайте свое левое. Используйте тактику, пасы, финты и перехваты для победы!</p>"
        "<hr style='background-color: #555; height: 1px; border: none; margin: 15px 0;'>"
        "<h2 style='color: #ff6d00;'>УПРАВЛЕНИЕ</h2>"
        "<p><b>W, A, S, D</b> - Движение по площадке</p>"
        "<p><b>ПРОБЕЛ (удерживать)</b> - Заполнение шкалы броска</p>"
        "<p><b>E</b> - Попытка отобрать мяч (работает в защите вблизи соперника)</p>"
        "<p><b>F</b> - Выполнить финт (оглушает соперника в атаке)</p>"
        "<p><b>Q</b> - Передача паса / смена игрока (режим 5 на 5)</p>"
        "<p><b>SHIFT</b> - Активация Суперспособности</p>"
        );
    instText->setStyleSheet("color: white; font-size: 18px; background: rgba(0,0,0,200); padding: 25px; border-radius: 15px; border: 2px solid #ff6d00;");
    instText->setAlignment(Qt::AlignCenter);

    QPushButton* btnBackFromInst = new QPushButton("◀ НАЗАД В МЕНЮ");
    btnBackFromInst->setStyleSheet("QPushButton { background-color: #444; color: white; font-size: 18px; border-radius: 8px; min-height: 50px; min-width: 200px; margin-top: 20px;} QPushButton:hover { background-color: #666; }");
    connect(btnBackFromInst, &QPushButton::clicked, this, &MainWindow::showMenu);

    instLayout->addWidget(instText);
    instLayout->addWidget(btnBackFromInst, 0, Qt::AlignCenter);

    gameWidget = new GameSceneWidget();
    connect(gameWidget, &GameSceneWidget::backToMenuRequested, this, &MainWindow::showMenu);

    stackedWidget->addWidget(menuWidget);
    stackedWidget->addWidget(charSelectWidget);
    stackedWidget->addWidget(gameWidget);
    stackedWidget->addWidget(instructionsWidget);

    updateBackgrounds();
}

MainWindow::~MainWindow() {}

QPushButton* MainWindow::createPlayerCard(const QString& imgPath, const QString& name, const QString& spText, const QString& statsText) {
    QPushButton* card = new QPushButton();
    card->setFixedSize(240, 220); // Чуть увеличили высоту для хар-к
    card->setStyleSheet("QPushButton { background-color: rgba(20,20,25,230); border: 3px solid #444; border-radius: 12px; } QPushButton:hover { border-color: #ff6d00; }");

    QVBoxLayout* cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(8, 8, 8, 8);
    cardLayout->setSpacing(4);

    QLabel* imgLabel = new QLabel(card);
    imgLabel->setFixedSize(220, 115);
    imgLabel->setAlignment(Qt::AlignCenter);
    imgLabel->setStyleSheet("background-color: #000; border-radius: 6px;");

    QPixmap pix(imgPath);
    if (!pix.isNull()) {
        imgLabel->setPixmap(pix.scaled(220, 115, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }

    QLabel* nameLabel = new QLabel(name, card);
    nameLabel->setAlignment(Qt::AlignCenter);
    nameLabel->setStyleSheet("color: white; font-size: 14px; font-weight: bold; background: transparent; border: none;");

    QLabel* spLabel = new QLabel(spText, card);
    spLabel->setAlignment(Qt::AlignCenter);
    spLabel->setStyleSheet("color: #00e676; font-size: 11px; font-weight: bold; background: transparent; border: none;");

    // Вывод характеристик
    QLabel* statsLabel = new QLabel(statsText, card);
    statsLabel->setAlignment(Qt::AlignCenter);
    statsLabel->setStyleSheet("color: #aaaaaa; font-size: 11px; background: transparent; border: none;");

    cardLayout->addWidget(imgLabel);
    cardLayout->addWidget(nameLabel);
    cardLayout->addWidget(spLabel);
    cardLayout->addWidget(statsLabel);

    return card;
}

void MainWindow::showAboutDialog() {
    QMessageBox::about(this, "О программе", "<h2 style='color: #ff6d00;'>BSU BASKETBALL</h2><p><b>Разработал:</b> Хорунжий Владислав Андреевич<br>ФПМИ<br>1 курс 6 группа</p>");
}

void MainWindow::runCoreTests() {
    if (CoreUnitTester::runTests()) {
        QMessageBox::information(this, "Тестирование", "Все юнит-тесты CoreLogic успешно пройдены!");
    } else {
        QMessageBox::critical(this, "Тестирование", "Ошибка! Юнит-тесты не пройдены.");
    }
}

void MainWindow::onModeSelected(int mode) {
    pendingGameMode = mode;
    stackedWidget->setCurrentIndex(1);
}

void MainWindow::showInstructions() {
    stackedWidget->setCurrentIndex(3);
}

void MainWindow::pickRandomCharacter() {
    if(!allCharacters.empty()) {
        onCharacterSelected(allCharacters[std::rand() % allCharacters.size()]);
    }
}

void MainWindow::onCharacterSelected(CharacterStats stats) {
    selectedP1 = stats;
    if (menuMusic) menuMusic->stop();
    stackedWidget->setCurrentIndex(2);
    gameWidget->setupGame(pendingGameMode, selectedP1.name, "Бот-Соперник");
}

void MainWindow::showMenu() {
    if (gameWidget) gameWidget->releaseControl();
    if (menuMusic && menuMusic->playbackState() != QMediaPlayer::PlayingState) menuMusic->play();
    stackedWidget->setCurrentIndex(0);
}

void MainWindow::updateBackgrounds() {
    menuWidget->setStyleSheet("QWidget#menuWidget { border-image: url(:/menu_bg.jpg) 0 0 0 0 stretch stretch; }");
    charSelectWidget->setStyleSheet("QWidget#charSelectWidget { border-image: url(:/draft_bg.jpg) 0 0 0 0 stretch stretch; }");
    instructionsWidget->setStyleSheet("background-color: #222;");
}

void MainWindow::keyPressEvent(QKeyEvent *event) {
    if (stackedWidget && stackedWidget->currentIndex() == 2 && gameWidget) {
        QCoreApplication::sendEvent(gameWidget, event);
    }
    QMainWindow::keyPressEvent(event);
}

void MainWindow::keyReleaseEvent(QKeyEvent *event) {
    if (stackedWidget && stackedWidget->currentIndex() == 2 && gameWidget) {
        QCoreApplication::sendEvent(gameWidget, event);
    }
    QMainWindow::keyReleaseEvent(event);
}