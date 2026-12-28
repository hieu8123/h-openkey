//
//  ReleaseVersion.cpp
//

#include "ReleaseVersion.h"

#include <QJsonArray>
#include <QRegularExpression>
#include <QVersionNumber>

namespace openkey {
namespace {

bool parseStableVersion(const QString& text, QVersionNumber& version) {
    qsizetype suffixIndex = 0;
    version = QVersionNumber::fromString(text, &suffixIndex);
    return suffixIndex == text.size() && version.segmentCount() == 3;
}

} // namespace

bool isNewerLinuxRelease(const QString& currentVersion,
                         const QString& releaseTag, QString& versionText) {
    static const QString prefix = QStringLiteral("linux-v");
    if (!releaseTag.startsWith(prefix)) return false;

    versionText = releaseTag.mid(prefix.size());
    QVersionNumber current;
    QVersionNumber release;
    if (!parseStableVersion(currentVersion, current) ||
        !parseStableVersion(versionText, release)) {
        versionText.clear();
        return false;
    }
    return QVersionNumber::compare(release, current) > 0;
}

bool findSourceAsset(const QJsonObject& release, const QString& version,
                     ReleaseAsset& asset) {
    const QString name = QStringLiteral("openkey-linux-%1-src.tar.gz").arg(version);
    const QString path =
        QStringLiteral("/hieu8123/h-openkey/releases/download/linux-v%1/%2")
            .arg(version, name);
    static const QRegularExpression digest(
        QStringLiteral("^sha256:([0-9a-f]{64})$"));
    for (const QJsonValue& value :
         release.value(QStringLiteral("assets")).toArray()) {
        const QJsonObject item = value.toObject();
        if (item.value(QStringLiteral("name")).toString() != name) continue;
        const QUrl url(
            item.value(QStringLiteral("browser_download_url")).toString());
        const auto match =
            digest.match(item.value(QStringLiteral("digest")).toString());
        if (url.scheme() != QStringLiteral("https") ||
            url.host() != QStringLiteral("github.com") || url.path() != path ||
            !match.hasMatch()) return false;
        asset.url = url;
        asset.sha256 = match.captured(1).toLatin1();
        return true;
    }
    return false;
}

QString projectVersion(const QString& cmakeLists) {
    static const QRegularExpression pattern(
        QStringLiteral("project\\([^)]*\\bVERSION\\s+([0-9.]+)"));
    return pattern.match(cmakeLists).captured(1);
}

QString lastInstallerMessage(const QString& log) {
    static const QRegularExpression color(QStringLiteral("\x1b\\[[0-9;]*m"));
    const QStringList lines = log.split(QLatin1Char('\n'));
    for (auto it = lines.crbegin(); it != lines.crend(); ++it) {
        QString line = *it;
        line.remove(color);
        if (line.startsWith(QStringLiteral("==> "))) return line.mid(4).trimmed();
    }
    return {};
}

} // namespace openkey
