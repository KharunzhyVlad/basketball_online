#ifndef NETWORKMANAGER_H
#define NETWORKMANAGER_H

#include <QObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QJsonObject>
#include <QJsonDocument>

// TCP-обмен JSON-сообщениями (одно сообщение = одна строка, разделитель '\n').
// Хост: QTcpServer, принимает одного клиента. Клиент: QTcpSocket.
class NetworkManager : public QObject {
    Q_OBJECT
public:
    explicit NetworkManager(QObject* parent = nullptr);
    ~NetworkManager() override;

    bool startServer(quint16 port);
    void connectToServer(const QString& host, quint16 port);
    void sendJson(const QJsonObject& obj);
    void disconnectAll();

    bool isServer() const { return serverMode; }
    bool isConnected() const { return socket && socket->state() == QAbstractSocket::ConnectedState; }
    quint16 serverPort() const { return server ? server->serverPort() : 0; }

signals:
    void clientConnected();
    void connectedToHost();
    void messageReceived(const QJsonObject& msg);
    void disconnected();
    void errorOccurred(const QString& err);

private slots:
    void onNewConnection();
    void onReadyRead();

private:
    QTcpServer* server = nullptr;
    QTcpSocket* socket = nullptr;
    bool serverMode = false;
    void attachSocket(QTcpSocket* s);
};

#endif // NETWORKMANAGER_H
