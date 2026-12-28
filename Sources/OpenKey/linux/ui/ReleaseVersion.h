//
//  ReleaseVersion.h
//  So sanh phien ban H-OpenKey Linux tren GitHub Releases.
//

#ifndef OPENKEY_LINUX_RELEASEVERSION_H
#define OPENKEY_LINUX_RELEASEVERSION_H

#include <QByteArray>
#include <QJsonObject>
#include <QString>
#include <QUrl>

namespace openkey {

// Chi chap nhan tag on dinh linux-vX.Y.Z. Tra ve true neu tag moi hon phien
// ban dang chay; version nhan X.Y.Z de hien thi tren giao dien.
bool isNewerLinuxRelease(const QString& currentVersion,
                         const QString& releaseTag, QString& version);

struct ReleaseAsset {
    QUrl url;
    QByteArray sha256; // hex chu thuong
};

// Tim goi ma nguon openkey-linux-<version>-src.tar.gz trong phan hoi GitHub.
// False neu goi khong nam trong repo H-OpenKey hoac thieu ma SHA-256.
bool findSourceAsset(const QJsonObject& release, const QString& version,
                     ReleaseAsset& asset);

// So phien ban khai bao trong project(... VERSION x.y.z ...), rong neu khong co.
QString projectVersion(const QString& cmakeLists);

// Dong "==> ..." cuoi cung ma install.sh in ra, da bo ma mau.
QString lastInstallerMessage(const QString& log);

} // namespace openkey

#endif // OPENKEY_LINUX_RELEASEVERSION_H
