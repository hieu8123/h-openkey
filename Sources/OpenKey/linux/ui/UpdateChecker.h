//
//  UpdateChecker.h
//  Kiem tra GitHub Release moi cho H-OpenKey Linux.
//

#ifndef OPENKEY_LINUX_UPDATECHECKER_H
#define OPENKEY_LINUX_UPDATECHECKER_H

#include <QElapsedTimer>
#include <QObject>
#include <QString>
#include <QUrl>

#include <QNetworkAccessManager>

#include "UpdateInstaller.h"

namespace openkey {

class UpdateChecker : public QObject {
    Q_OBJECT

public:
    explicit UpdateChecker(QObject* parent = nullptr);

    void checkForUpdates(bool userInitiated = false);
    // Hoi lai GitHub neu lan truoc da qua vai phut (mo bang dieu khien). GitHub
    // chi cho 60 lan/gio moi dia chi mang nen khong hoi moi lan mo.
    void checkIfStale();
    bool hasAvailableRelease() const;
    QString availableVersion() const;
    // Tai va cai luon ban moi; tien do bao qua installProgress/installFailed.
    // Cai xong ung dung tu khoi dong lai. Chi mo trang tai khi ban dang chay
    // khong do trinh cai dat H-OpenKey quan ly.
    void installAvailableRelease();

signals:
    void checkStarted();
    void checkFinished(bool available, const QString& version,
                       const QString& message, bool userInitiated);
    void installProgress(const QString& message);
    void installFailed(const QString& message);

private:
    QNetworkAccessManager _network;
    bool _checking = false;
    QElapsedTimer _sinceCheck;
    QString _availableVersion;
    QUrl _availableUrl;
    ReleaseAsset _availableAsset;
    UpdateInstaller _installer;
};

} // namespace openkey

#endif // OPENKEY_LINUX_UPDATECHECKER_H
