#include "psntoken.h"
#include "psnaccountid.h"
#include <qjsonobject.h>
#include "jsonrequester.h"

#include <QObject>
#include <QDateTime>
#include <QDebug>

QString PSNAuth::TokenRequestBody(const QString &grant, const QString &credential_field, const QString &credential)
{
    return QStringLiteral("grant_type=%1&%2=%3&scope=%4&redirect_uri=%5&")
        .arg(grant, credential_field, credential, SCOPE, REDIRECT_URI);
}

bool PSNAuth::StoreTokenResponse(Settings *settings, const QJsonObject &object)
{
    QString access_token = object.value("access_token").toString();
    QString refresh_token = object.value("refresh_token").toString();
    // 响应不是预期的 JSON 时不覆盖已保存的凭据
    if (access_token.isEmpty() || refresh_token.isEmpty())
        return false;
    QDateTime currentTime = QDateTime::currentDateTime();
    auto secondsLeft = object.value("expires_in").toInt();
    QDateTime expiry = currentTime.addSecs(secondsLeft);
    QString access_token_expiry = expiry.toString(settings->GetTimeFormat());
    settings->SetPsnAuthToken(std::move(access_token));
    settings->SetPsnRefreshToken(std::move(refresh_token));
    settings->SetPsnAuthTokenExpiry(std::move(access_token_expiry));
    return true;
}

PSNToken::PSNToken(Settings *settings, QObject *parent)
    : QObject(parent)
    , settings(settings)
{
    basicAuthHeader = JsonRequester::generateBasicAuthHeader(PSNAuth::CLIENT_ID, PSNAuth::CLIENT_SECRET);
}

void PSNToken::RefreshPsnToken(QString refreshToken) {
    QString body = PSNAuth::TokenRequestBody(QStringLiteral("refresh_token"), QStringLiteral("refresh_token"), refreshToken);
    JsonRequester* requester = new JsonRequester(this);
    connect(requester, &JsonRequester::requestFinished, this, &PSNToken::handleAccessTokenResponse);
    connect(requester, &JsonRequester::requestError, this, &PSNToken::handleErrorResponse);
    requester->makePostRequest(PSNAuth::TOKEN_URL, basicAuthHeader, "application/x-www-form-urlencoded", std::move(body));
}

void PSNToken::handleAccessTokenResponse(const QString& url, const QJsonDocument& jsonDocument) {
    if (!PSNAuth::StoreTokenResponse(settings, jsonDocument.object())) {
        emit PSNTokenError(QString("[E] : Url (%1) returned an invalid token response").arg(url));
        emit Finished();
        return;
    }
    emit PSNTokenSuccess();
    emit Finished();
}

void PSNToken::handleErrorResponse(const QString& url, const QString& error, const QNetworkReply::NetworkError& err) {
    emit PSNTokenError(QString("[E] : Url (%1) returned error (%2) with error code (%3)").arg(url).arg(error).arg(err));
    if(err == QNetworkReply::ProtocolInvalidOperationError)
        emit UnauthorizedError();
    emit Finished();
}
