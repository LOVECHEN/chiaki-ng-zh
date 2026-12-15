#include "psnaccountid.h"
#include "jsonrequester.h"

#include <QJsonObject>
#include <QObject>
#include <QDebug>
PSNAccountID::PSNAccountID(Settings *settings, QObject *parent)
    : QObject(parent)
    , settings(settings)
{
    basicAuthHeader = JsonRequester::generateBasicAuthHeader(PSNAuth::CLIENT_ID, PSNAuth::CLIENT_SECRET);
}

void PSNAccountID::GetPsnAccountId(QString redirectCode) {
    QString body = PSNAuth::TokenRequestBody(QStringLiteral("authorization_code"), QStringLiteral("code"), redirectCode);
    JsonRequester* requester = new JsonRequester(this);
    connect(requester, &JsonRequester::requestFinished, this, &PSNAccountID::handleAccessTokenResponse);
    connect(requester, &JsonRequester::requestError, this, &PSNAccountID::handleErrorResponse);
    requester->makePostRequest(PSNAuth::TOKEN_URL, basicAuthHeader, "application/x-www-form-urlencoded", std::move(body));
}

void PSNAccountID::handleAccessTokenResponse(const QString& url, const QJsonDocument& jsonDocument) {
    QJsonObject object = jsonDocument.object();
    if (!PSNAuth::StoreTokenResponse(settings, object)) {
        emit AccountIDError(QStringLiteral("[E] : Url (%1) returned an invalid token response").arg(url));
        emit Finished();
        return;
    }
    const QString access_token = object.value("access_token").toString();

    QString accountInfoUrl = QString("%1/%2").arg(PSNAuth::TOKEN_URL).arg(access_token);
    JsonRequester* requester = new JsonRequester(this);
    connect(requester, &JsonRequester::requestFinished, this, &PSNAccountID::handUserIDResponse);
    connect(requester, &JsonRequester::requestError, this, &PSNAccountID::handleErrorResponse);
    requester->makeGetRequest(accountInfoUrl, basicAuthHeader, "application/json");
}

void PSNAccountID::handUserIDResponse(const QString& url, const QJsonDocument& jsonDocument) {
    QJsonObject object = jsonDocument.object();
    QString user_id = object.value("user_id").toString();
    bool ok = false;
    const qlonglong user_id_value = user_id.toLongLong(&ok);
    if (!ok) {
        emit AccountIDError(QStringLiteral("[E] : Url (%1) returned an invalid user id").arg(url));
        emit Finished();
        return;
    }
    QByteArray byte_representation = to_bytes_little_endian(user_id_value, 8);
    settings->SetPsnAccountId(byte_representation.toBase64());
    emit AccountIDResponse(byte_representation.toBase64());
    emit Finished();
}

void PSNAccountID::handleErrorResponse(const QString& url, const QString& error, const QNetworkReply::NetworkError& err) {
    Q_UNUSED(url);
    Q_UNUSED(err);
    emit AccountIDError(error);
    emit Finished();
}
