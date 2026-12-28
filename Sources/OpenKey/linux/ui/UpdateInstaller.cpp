//
//  UpdateInstaller.cpp
//

#include "UpdateInstaller.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QStandardPaths>

namespace openkey {
namespace {

constexpr qint64 kMaxArchiveBytes = 50 * 1024 * 1024;

QString cacheDir() {
    return QStandardPaths::writableLocation(
               QStandardPaths::GenericCacheLocation) +
           QStringLiteral("/h-openkey");
}

QString installPrefix() {
    return QFileInfo(QCoreApplication::applicationDirPath()).absolutePath();
}

bool writeFile(const QString& path, const QByteArray& data) {
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(data) == data.size();
}

} // namespace

UpdateInstaller::UpdateInstaller(QObject* parent)
    : QObject(parent), _network(this), _process(this), _logTimer(this) {
    _logTimer.setInterval(400);
    connect(&_logTimer, &QTimer::timeout, this, [this] {
        const QString line = lastLogLine();
        if (line.isEmpty() || line == _lastProgress) return;
        _lastProgress = line;
        emit progress(line);
    });
}

bool UpdateInstaller::canInstall() {
    const QFileInfo dir(QCoreApplication::applicationDirPath());
    return dir.fileName() == QStringLiteral("bin") && dir.isWritable() &&
           QFileInfo(installPrefix() +
                     QStringLiteral("/lib/systemd/user/h-openkey.service"))
               .isWritable() &&
           !QStandardPaths::findExecutable(QStringLiteral("systemd-run"))
                .isEmpty();
}

void UpdateInstaller::start(const QString& version, const ReleaseAsset& asset) {
    if (_running) return;
    _running = true;
    _version = version;
    _lastProgress.clear();
    emit progress(tr("Đang tải H-OpenKey %1…").arg(version));

    QNetworkRequest request(asset.url);
    request.setRawHeader(
        "User-Agent",
        QString("H-OpenKey/%1").arg(QCoreApplication::applicationVersion())
            .toUtf8());
    request.setTransferTimeout(30000);
    QNetworkReply* reply = _network.get(request);
    connect(reply, &QNetworkReply::downloadProgress, this,
            [reply](qint64 received, qint64) {
                if (received > kMaxArchiveBytes) reply->abort();
            });
    connect(reply, &QNetworkReply::finished, this,
            [this, reply, sha256 = asset.sha256] {
                reply->deleteLater();
                if (reply->error() != QNetworkReply::NoError) {
                    fail(tr("không tải được bản mới (%1)")
                             .arg(reply->errorString()));
                    return;
                }
                const QByteArray archive = reply->readAll();
                if (QCryptographicHash::hash(archive, QCryptographicHash::Sha256)
                        .toHex() != sha256) {
                    fail(tr("gói tải về không khớp mã SHA-256"));
                    return;
                }
                unpack(archive);
            });
}

void UpdateInstaller::unpack(const QByteArray& archive) {
    // Thu muc rieng, song qua lan khoi dong lai vi trinh cai dat chay tiep sau
    // khi tien trinh nay da bi thay.
    _workDir = cacheDir() + QStringLiteral("/update");
    QDir(_workDir).removeRecursively();
    const QString archivePath = _workDir + QStringLiteral("/src.tar.gz");
    if (!QDir().mkpath(_workDir) || !writeFile(archivePath, archive)) {
        fail(tr("không ghi được vào %1").arg(_workDir));
        return;
    }

    QObject::disconnect(&_process, nullptr, this, nullptr);
    connect(&_process, &QProcess::finished, this, [this](int code) {
        _sourceDir = QStringLiteral("%1/openkey-linux-%2/linux")
                         .arg(_workDir, _version);
        QFile project(_sourceDir + QStringLiteral("/CMakeLists.txt"));
        if (code != 0 || !project.open(QIODevice::ReadOnly)) {
            fail(tr("gói tải về bị hỏng"));
            return;
        }
        // Ban 1.3.3-1.3.5 tung quen tang so phien ban: cai xong van tu nhan la
        // ban cu va bao cap nhat mai. Gap goi nhu vay thi khong cai.
        if (projectVersion(QString::fromUtf8(project.readAll())) != _version) {
            fail(tr("gói tải về ghi sai số phiên bản"));
            return;
        }
        runInstaller();
    });
    connect(&_process, &QProcess::errorOccurred, this,
            [this](QProcess::ProcessError error) {
                if (error == QProcess::FailedToStart) {
                    fail(tr("không chạy được lệnh %1").arg(_process.program()));
                }
            });
    _process.start(QStringLiteral("tar"),
                   {QStringLiteral("-xzf"), archivePath, QStringLiteral("-C"),
                    _workDir, QStringLiteral("--no-same-owner")});
}

void UpdateInstaller::runInstaller() {
    const QString log = _workDir + QStringLiteral("/update.log");
    // Chay trong unit rieng: trinh cai dat khoi dong lai h-openkey.service, neu
    // la tien trinh con thi no bi systemd dung cung luc voi ung dung.
    QStringList args{QStringLiteral("--user"),
                     QStringLiteral("--collect"),
                     QStringLiteral("--wait"),
                     QStringLiteral("--quiet"),
                     QStringLiteral("--unit=h-openkey-update"),
                     QStringLiteral("--property=StandardOutput=append:") + log,
                     QStringLiteral("--property=StandardError=append:") + log,
                     QStringLiteral("--setenv=OPENKEY_PREFIX=") + installPrefix()};
    for (const char* name : {"PATH", "HOME", "XDG_CACHE_HOME", "XDG_CONFIG_HOME",
                             "DISPLAY", "WAYLAND_DISPLAY", "XAUTHORITY", "LANG"}) {
        if (qEnvironmentVariableIsSet(name)) {
            args << QStringLiteral("--setenv=%1").arg(QLatin1String(name));
        }
    }
    args << QStringLiteral("/bin/bash")
         << _sourceDir + QStringLiteral("/packaging/install.sh")
         << QStringLiteral("--update") << QStringLiteral("--from-source")
         << _sourceDir;

    QObject::disconnect(&_process, &QProcess::finished, this, nullptr);
    connect(&_process, &QProcess::finished, this, [this](int code) {
        _logTimer.stop();
        if (code != 0) {
            const QString reason = lastLogLine();
            fail(reason.isEmpty() ? tr("trình cài đặt dừng với mã %1").arg(code)
                                  : reason);
            return;
        }
        _running = false;
    });
    _logTimer.start();
    _process.start(QStringLiteral("systemd-run"), args);
}

QString UpdateInstaller::lastLogLine() const {
    QFile log(_workDir + QStringLiteral("/update.log"));
    if (!log.open(QIODevice::ReadOnly)) return {};
    return lastInstallerMessage(QString::fromUtf8(log.readAll()));
}

void UpdateInstaller::fail(const QString& reason) {
    _running = false;
    _logTimer.stop();
    emit failed(tr("Chưa cập nhật được: %1").arg(reason));
}

QString UpdateInstaller::takeResultMessage(bool& succeeded) {
    QFile marker(cacheDir() + QStringLiteral("/updated-to"));
    if (!marker.open(QIODevice::ReadOnly)) return {};
    const QString target = QString::fromUtf8(marker.readAll()).trimmed();
    marker.close();
    marker.remove();
    if (target.isEmpty()) return {};
    const QString current = QCoreApplication::applicationVersion();
    succeeded = target == current;
    return succeeded
               ? tr("Đã cập nhật lên H-OpenKey %1.").arg(current)
               : tr("Bản %1 không chạy được, đã quay lại bản %2.")
                     .arg(target, current);
}

} // namespace openkey
