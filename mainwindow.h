#ifndef MAINWINDOW_H
#define MAINWINDOW_H
#include <QMainWindow>
#include <QStackedWidget>
#include <QPushButton>
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QKeyEvent>
#include <vector>
#include <QString>
#include "GameSceneWidget.h"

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

private slots:
    void showAboutDialog();
    void showInstructions();
    void showMenu();
    void pickRandomCharacter();
    void runCoreTests();
private:
    QStackedWidget* stackedWidget;
    QWidget* menuWidget;
    QWidget* charSelectWidget;
    QWidget* instructionsWidget;
    GameSceneWidget* gameWidget;
    QMediaPlayer* menuMusic;
    QAudioOutput* menuMusicOutput;
    std::vector<CharacterStats> allCharacters;
    CharacterStats selectedP1;
    int pendingGameMode = 1;
    QPushButton* createPlayerCard(const QString& imgPath, const QString& name, const QString& spText, const QString& statsText);
    void onModeSelected(int mode);
    void onCharacterSelected(CharacterStats stats);
    void updateBackgrounds();
};
#endif