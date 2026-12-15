#ifndef JSONREQUESTER_H
#define JSONREQUESTER_H
#include <QObject>
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QNetworkReply>

class JsonRequester : public QObject {
    Q_OBJECT

public:
    explicit JsonRequester(QObject* parent = nullptr);

    void makePostRequest(const QString& url, const QString& authHeader, QString contentType = "application/json",
    QString body = "");

    void makeGetRequest(const QString& url, const QString& authHeader, QString contentType = "application/json");

    static QString generateBasicAuthHeader(QString username, QString password);


signals:
    void requestFinished(const QString& url, const QJsonDocument& jsonDocument);
    void requestError(const QString& url, const QString& error, const QNetworkReply::NetworkError& err);

private:
    void onRequestFinished(QNetworkReply* reply, const QString& url);
    void makeRequest(bool post, const QString& url, const QString& authHeader, QString contentType,
                     QString body = nullptr);

    // 进程级共享，复用连接与 TLS 会话
    static QNetworkAccessManager* sharedNetworkManager();
};

#endif //JSONREQUESTER_H
