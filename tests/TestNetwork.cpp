#include <QtTest/QtTest>
#include "../NetworkManager.h"

class TestNetwork : public QObject {
    Q_OBJECT
private slots:
    void testHostClientJsonExchange() {
        NetworkManager host, client;
        QSignalSpy hostConnected(&host, &NetworkManager::clientConnected);
        QSignalSpy clientConnected(&client, &NetworkManager::connectedToHost);
        QSignalSpy hostMsg(&host, &NetworkManager::messageReceived);
        QSignalSpy clientMsg(&client, &NetworkManager::messageReceived);

        QSignalSpy hostErr(&host, &NetworkManager::errorOccurred);
        const bool started = host.startServer(0);
        if (!started) qWarning() << "listen error:" << (hostErr.isEmpty() ? QString() : hostErr.at(0).at(0).toString());
        QVERIFY(started);
        QVERIFY(host.isServer());
        client.connectToServer("127.0.0.1", host.serverPort());
        QTRY_COMPARE(hostConnected.count(), 1);
        QTRY_COMPARE(clientConnected.count(), 1);
        QVERIFY(host.isConnected());
        QVERIFY(client.isConnected());

        QJsonObject input;
        input["type"] = "INPUT";
        input["key"] = 1;
        input["pressed"] = true;
        client.sendJson(input);
        QTRY_COMPARE(hostMsg.count(), 1);
        QCOMPARE(hostMsg.at(0).at(0).toJsonObject()["type"].toString(), QString("INPUT"));
        QVERIFY(hostMsg.at(0).at(0).toJsonObject()["pressed"].toBool());

        for (int i = 0; i < 5; ++i) {
            QJsonObject st;
            st["type"] = "STATE";
            st["bScore"] = i;
            host.sendJson(st);
        }
        QTRY_COMPARE(clientMsg.count(), 5);
        QCOMPARE(clientMsg.at(4).at(0).toJsonObject()["bScore"].toInt(), 4);
    }

    void testDisconnectSignal() {
        NetworkManager host, client;
        QSignalSpy hostConnected(&host, &NetworkManager::clientConnected);
        QSignalSpy hostDisc(&host, &NetworkManager::disconnected);
        QVERIFY(host.startServer(0));
        client.connectToServer("127.0.0.1", host.serverPort());
        QTRY_COMPARE(hostConnected.count(), 1);
        client.disconnectAll();
        QTRY_COMPARE(hostDisc.count(), 1);
    }

    void testImmediateHandshakeOnConnect() {
        NetworkManager host, client;
        QSignalSpy hostMsg(&host, &NetworkManager::messageReceived);
        QSignalSpy clientMsg(&client, &NetworkManager::messageReceived);

        QObject::connect(&client, &NetworkManager::connectedToHost, &client, [&client]() {
            QJsonObject hello;
            hello["type"] = "HELLO";
            hello["name"] = "RedClient";
            client.sendJson(hello);
        });
        QObject::connect(&host, &NetworkManager::messageReceived, &host, [&host](const QJsonObject& msg) {
            if (msg["type"].toString() == "HELLO") {
                QJsonObject start;
                start["type"] = "START";
                start["p1"] = "BlueHost";
                start["p2"] = msg["name"].toString();
                host.sendJson(start);
            }
        });

        QVERIFY(host.startServer(0));
        client.connectToServer("127.0.0.1", host.serverPort());
        QTRY_COMPARE(hostMsg.count(), 1);
        QTRY_COMPARE(clientMsg.count(), 1);
        QVERIFY(host.isServer());
        QVERIFY(!client.isServer());
        QCOMPARE(clientMsg.at(0).at(0).toJsonObject()["p1"].toString(), QString("BlueHost"));
        QCOMPARE(clientMsg.at(0).at(0).toJsonObject()["p2"].toString(), QString("RedClient"));
    }
};

QTEST_MAIN(TestNetwork)
#include "TestNetwork.moc"
