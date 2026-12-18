#ifndef REWRAITHED_RA_LOGIN_H
#define REWRAITHED_RA_LOGIN_H

#include <QNetworkReply>

namespace RaLogin
{
QNetworkRequest request();
QByteArray form(const QString &user, const QString &password);

struct Result
{
    QByteArray user;
    QByteArray token;
    QString error;
};

Result parse(QNetworkReply::NetworkError networkError, int http, const QByteArray &data, const QString &user);
} // namespace RaLogin
#endif
