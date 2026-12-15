#include "jsonrequester.h"
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QCoreApplication>
#include <QTimer>

namespace {
constexpr int kRequestTimeoutMs = 10000;
}

JsonRequester::JsonRequester(QObject* parent) : QObject(parent) {
}

QNetworkAccessManager* JsonRequester::sharedNetworkManager() {
    // 只在 GUI 线程使用；挂在 QCoreApplication 下随应用退出释放
    static QNetworkAccessManager* manager = new QNetworkAccessManager(QCoreApplication::instance());
    return manager;
}

QString JsonRequester::generateBasicAuthHeader(QString username, QString password) {
    QString combined = QString("%1:%2").arg(username).arg(password);
    QString authHeader = "Basic " + combined.toUtf8().toBase64();
    return authHeader;
}

void JsonRequester::makePostRequest(const QString& url, const QString& authHeader, const QString contentType,
                                    const QString body) {
    makeRequest(true, url, authHeader, contentType, body);
}

void JsonRequester::makeGetRequest(const QString& url, const QString& authHeader, const QString contentType) {
    makeRequest(false, url, authHeader, contentType, nullptr);
}

void JsonRequester::makeRequest(bool post, const QString& url, const QString& authHeader, const QString contentType,
                                const QString body) {
    QUrl q_url(url);
    QNetworkRequest request(q_url);
    request.setRawHeader("Authorization", authHeader.toUtf8());
    request.setRawHeader("Content-Type", contentType.toUtf8());

    QNetworkAccessManager* networkManager = sharedNetworkManager();
    QNetworkReply* reply;
    if (post) {
        QByteArray postData = body.toUtf8();
        reply = networkManager->post(request, postData);
    } else {
        reply = networkManager->get(request);
    }
    // reply 归本对象所有：请求者先被销毁时随之中止并释放
    reply->setParent(this);
    // 共享的 manager 会把所有 reply 的 finished 发给每个连接者，所以按 reply 单独连接
    connect(reply, &QNetworkReply::finished, this, [this, reply, url]() {
        onRequestFinished(reply, url);
    });

    QTimer* timeoutTimer = new QTimer(reply);
    timeoutTimer->setSingleShot(true);
    connect(timeoutTimer, &QTimer::timeout, reply, [reply]() {
        if (!reply->isFinished()) {
            reply->setProperty("timed_out", true);
            reply->abort();
        }
    });
    timeoutTimer->start(kRequestTimeoutMs);
}

void JsonRequester::onRequestFinished(QNetworkReply* reply, const QString& url) {
    if (reply->error() == QNetworkReply::NoError) {
        const QByteArray data = reply->readAll();
        const QJsonDocument jsonDocument = QJsonDocument::fromJson(data);

        emit requestFinished(url, jsonDocument);
    } else {
        const bool timedOut = reply->property("timed_out").toBool();
        const QString errorString = timedOut ? QStringLiteral("Request timed out") : reply->errorString();
        emit requestError(url, errorString, reply->error());
    }

    reply->deleteLater();
}
