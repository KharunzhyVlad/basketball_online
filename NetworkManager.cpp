#include "NetworkManager.h"
#include <QHostAddress>
#include <QNetworkProxy>

NetworkManager::NetworkManager(QObject* parent) : QObject(parent) {}

NetworkManager::~NetworkManager() {
    disconnectAll();
}

bool NetworkManager::startServer(quint16 port) {
    disconnectAll();
    serverMode = true;
    server = new QTcpServer(this);
    server->setProxy(QNetworkProxy::NoProxy);
    connect(server, &QTcpServer::newConnection, this, &NetworkManager::onNewConnection);
    if (!server->listen(QHostAddress::AnyIPv4, port)) {
        const QString err = server->errorString();
        server->deleteLater();
        server = nullptr;
        emit errorOccurred(err);
        return false;
    }
    return true;
}

void NetworkManager::connectToServer(const QString& host, quint16 port) {
    disconnectAll();
    serverMode = false;
    QTcpSocket* clientSocket = new QTcpSocket(this);
    clientSocket->setProxy(QNetworkProxy::NoProxy);
    attachSocket(clientSocket);
    connect(clientSocket, &QTcpSocket::connected, this, [this]() {
        if (socket) socket->setSocketOption(QAbstractSocket::LowDelayOption, 1);
        emit connectedToHost();
    });
    clientSocket->connectToHost(host, port, QIODevice::ReadWrite, QAbstractSocket::IPv4Protocol);
}

void NetworkManager::onNewConnection() {
    while (server && server->hasPendingConnections()) {
        QTcpSocket* incoming = server->nextPendingConnection();
        if (socket) {
            incoming->disconnectFromHost();
            incoming->deleteLater();
            continue;
        }
        incoming->setProxy(QNetworkProxy::NoProxy);
        incoming->setSocketOption(QAbstractSocket::LowDelayOption, 1);
        attachSocket(incoming);
        emit clientConnected();
        if (socket && socket->canReadLine()) {
            onReadyRead();
        }
    }
}

void NetworkManager::attachSocket(QTcpSocket* s) {
    socket = s;
    connect(socket, &QTcpSocket::readyRead, this, &NetworkManager::onReadyRead);
    connect(socket, &QTcpSocket::disconnected, this, &NetworkManager::disconnected);
    connect(socket, &QTcpSocket::errorOccurred, this, [this](QAbstractSocket::SocketError) {
        if (socket) emit errorOccurred(socket->errorString());
    });
}

void NetworkManager::sendJson(const QJsonObject& obj) {
    if (!isConnected()) return;
    socket->write(QJsonDocument(obj).toJson(QJsonDocument::Compact) + "\n");
    socket->flush();
}

void NetworkManager::onReadyRead() {
    while (socket && socket->canReadLine()) {
        const QByteArray line = socket->readLine().trimmed();
        const QJsonDocument doc = QJsonDocument::fromJson(line);
        if (doc.isObject()) {
            emit messageReceived(doc.object());
        }
    }
}

void NetworkManager::disconnectAll() {
    if (socket) {
        socket->disconnect(this);
        socket->abort();
        socket->deleteLater();
        socket = nullptr;
    }
    if (server) {
        server->close();
        server->deleteLater();
        server = nullptr;
    }
    serverMode = false;
}
