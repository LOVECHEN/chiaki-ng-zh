//
// Based on script by grill2010
//

#ifndef PSNACCOUNTID_H
#define PSNACCOUNTID_H

#include "settings.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <qobject.h>

#include <string>

namespace PSNAuth {
    static const QString CLIENT_ID = "ba495a24-818c-472b-b12d-ff231c1b5745";
    static const QString CLIENT_SECRET = "mvaiZkRsAsI1IBkY";
    static const QString REDIRECT_URI = "https://remoteplay.dl.playstation.net/remoteplay/redirect";
    static const QString SCOPE = "psn:clientapp referenceDataService:countryConfig.read pushNotification:webSocket.desktop.connect sessionManager:remotePlaySession.system.update";
    static const QString LOGIN_URL = QString(
                "https://auth.api.sonyentertainmentnetwork.com/2.0/oauth/authorize?service_entity=urn:service-entity:psn&response_type=code&client_id=%1&redirect_uri=%2&scope=%3&request_locale=en_US&ui=pr&service_logo=ps&layout_type=popup&smcid=remoteplay&prompt=always&PlatformPrivacyWs1=minimal&")
            .arg(CLIENT_ID, REDIRECT_URI, SCOPE);
    static const QString TOKEN_URL = "https://auth.api.sonyentertainmentnetwork.com/2.0/oauth/token";
    static const std::string REDIRECT_PAGE = REDIRECT_URI.toStdString();

    // 换取 token 的 POST body：grant 为 "authorization_code"/"refresh_token"，credential_field 为 "code"/"refresh_token"
    QString TokenRequestBody(const QString &grant, const QString &credential_field, const QString &credential);
    // 校验 token 响应并写入 settings；access/refresh token 缺失时不覆盖已有凭据并返回 false
    bool StoreTokenResponse(Settings *settings, const QJsonObject &object);
}

class PSNAccountID : public QObject {
    Q_OBJECT

public:
    PSNAccountID(Settings *settings, QObject *parent = nullptr);


    void GetPsnAccountId(QString redirectCode);


signals:
    void AccountIDResponse(QString accountId);
    void AccountIDError(const QString& error);
    void Finished();

private:
    QString basicAuthHeader;
    Settings *settings = {};

    static QByteArray to_bytes_little_endian(long long number, int num_bytes) {
        // 移位本身与主机字节序无关，直接按低字节在前输出
        QByteArray byte_array;
        for (int i = 0; i < num_bytes; i++)
        {
            char result = number & 0xFF;
            byte_array.append(result);
            number >>= 8;
        }
        return byte_array;
    }

private slots:
    void handleAccessTokenResponse(const QString& url, const QJsonDocument& jsonDocument);

    void handUserIDResponse(const QString& url, const QJsonDocument& jsonDocument);

    void handleErrorResponse(const QString& url, const QString& error, const QNetworkReply::NetworkError& err);
};

#endif //PSNACCOUNTID_H
