//
//  UpdateInstaller.h
//  Tai ban phat hanh da chon, doi chieu SHA-256 roi cai va khoi dong lai bo go.
//

#ifndef OPENKEY_LINUX_UPDATEINSTALLER_H
#define OPENKEY_LINUX_UPDATEINSTALLER_H

#include <QNetworkAccessManager>
#include <QObject>
#include <QProcess>
#include <QString>
#include <QTimer>

#include "ReleaseVersion.h"

namespace openkey {

class UpdateInstaller : public QObject {
    Q_OBJECT

public:
    explicit UpdateInstaller(QObject* parent = nullptr);

    // Chi tu cai duoc khi dang chay tu ban trinh cai dat da dat vao
    // <prefix>/bin cua nguoi dung, khong phai goi he thong hay thu muc build.
    static bool canInstall();
    bool running() const { return _running; }
    void start(const QString& version, const ReleaseAsset& asset);

    // Goi mot lan luc khoi dong: chuoi khac rong neu lan khoi dong nay la do
    // vua cap nhat xong (hoac cap nhat hong va da quay lai ban cu).
    static QString takeResultMessage(bool& succeeded);

signals:
    void progress(const QString& message);
    void failed(const QString& message);

private:
    void unpack(const QByteArray& archive);
    void runInstaller();
    QString lastLogLine() const;
    void fail(const QString& reason);

    QNetworkAccessManager _network;
    QProcess _process;
    QTimer _logTimer;
    bool _running = false;
    QString _version;
    QString _workDir;
    QString _sourceDir;
    QString _lastProgress;
};

} // namespace openkey

#endif // OPENKEY_LINUX_UPDATEINSTALLER_H
