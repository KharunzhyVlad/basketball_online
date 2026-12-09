#ifndef MAINWINDOW_H
#define MAINWINDOW_H
#include <QMainWindow>
#include <QStackedWidget>
#include <QPushButton>
#include <QLabel>
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QResizeEvent>
#include <QShowEvent>
#include <QEvent>
#include <vector>
#include <QString>
#include <QLineEdit>
#include "GameSceneWidget.h"
#include "NetworkManager.h"

struct CharacterStats {
    QString name;
    QString imagePath;
    QString superpowerLabel;
    QString statsLabel;
};

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void changeEvent(QEvent *event) override;
    bool nativeEvent(const QByteArray &eventType, void *message, qintptr *result) override;

private slots:
    void showAboutDialog();
    void showInstructions();
    void showMenu();
    void pickRandomCharacter();
    void onOnlineModeClicked();
    void onCreateRoom();
    void onJoinRoom();
    void onNetMessage(const QJsonObject& msg);
    void toggleFullScreen();
    void onMinimizeClicked();

private:
    QStackedWidget* stackedWidget;
    QWidget* menuWidget;
    QWidget* charSelectWidget;
    QWidget* instructionsWidget;
    GameSceneWidget* gameWidget;
    QWidget* topBar = nullptr;
    QPushButton* btnMaximize = nullptr;
    QPushButton* btnMuteMenu = nullptr;
    QPushButton* btnAbout = nullptr;
    bool win32StyleInitialized = false;
    QWidget* lobbyWidget;
    QLineEdit* ipEdit;
    QLineEdit* portEdit;
    QLabel* lobbyStatusLabel;
    QLabel* lobbyNameLabel;
    NetworkManager* netManager;
    bool onlineStarted = false;
    bool firstShow = true;
    QLabel* charSelectHeaderLabel;
    QMediaPlayer* menuMusic;
    QAudioOutput* menuMusicOutput;
    std::vector<CharacterStats> allCharacters;
    CharacterStats selectedP1;
    CharacterStats selectedP2;
    int pendingGameMode = 1;
    bool selectingPlayerTwo = false;

    QPushButton* createPlayerCard(const QString& imgPath, const QString& name, const QString& spText, const QString& statsText);
    void onModeSelected(int mode);
    void onCharacterSelected(CharacterStats stats);
    void updateBackgrounds();
    void buildTopBar();
    void positionTopBar();
    void applyWin32WindowStyle(bool fullScreen);
    void buildLobbyPage();
    void showLobby();
    void startOnlineGame(const QString& p1, const QString& p2);
};
#endif
