// Kiem thu parser tag Linux dung cho thong bao cap nhat.

#include <cstdio>

#include <QJsonArray>

#include "ReleaseVersion.h"

namespace {

int failures = 0;

void check(bool ok, const char* message) {
    if (ok) return;
    std::printf("FAIL: %s\n", message);
    failures++;
}

QJsonObject releaseWith(const QString& url, const QString& digest) {
    return {{"assets",
             QJsonArray{QJsonObject{{"name", "openkey-linux-1.3.7-ubuntu.tar.gz"}},
                        QJsonObject{{"name", "openkey-linux-1.3.7-src.tar.gz"},
                                    {"browser_download_url", url},
                                    {"digest", digest}}}}};
}

void testSourceAsset() {
    const QString good =
        "https://github.com/hieu8123/h-openkey/releases/download/"
        "linux-v1.3.7/openkey-linux-1.3.7-src.tar.gz";
    const QString sha = "sha256:" + QString(64, 'a');
    openkey::ReleaseAsset asset;
    check(openkey::findSourceAsset(releaseWith(good, sha), "1.3.7", asset) &&
              asset.url == QUrl(good) && asset.sha256 == QByteArray(64, 'a'),
          "phai chon dung goi ma nguon cua ban phat hanh");
    check(!openkey::findSourceAsset(releaseWith(good, ""), "1.3.7", asset),
          "khong duoc cai goi thieu ma SHA-256");
    check(!openkey::findSourceAsset(
              releaseWith("https://example.com/x-src.tar.gz", sha), "1.3.7",
              asset),
          "khong duoc tai goi ngoai repo H-OpenKey");
    check(!openkey::findSourceAsset(releaseWith(good, sha), "1.3.8", asset),
          "goi phai dung phien ban da chon");
}

void testInstallerText() {
    check(openkey::projectVersion(
              "cmake_minimum_required(VERSION 3.16)\n"
              "project(OpenKeyLinux VERSION 1.3.7 LANGUAGES C CXX)") == "1.3.7",
          "phai doc so phien ban cua project, khong phai cua cmake");
    check(openkey::projectVersion("project(X)").isEmpty(),
          "project khong ghi phien ban");
    check(openkey::lastInstallerMessage(
              "\x1b[1;32m==>\x1b[0m Đang biên dịch\nCMake Warning: abc\n") ==
              "Đang biên dịch",
          "phai lay dong thong bao cuoi cua trinh cai dat");
}

} // namespace

int main() {
    testSourceAsset();
    testInstallerText();
    QString version;
    check(openkey::isNewerLinuxRelease("1.3.1", "linux-v1.3.2", version) &&
              version == "1.3.2",
          "phai nhan ra patch Linux moi");
    check(!openkey::isNewerLinuxRelease("1.3.2", "linux-v1.3.2", version),
          "khong duoc bao cap nhat cho cung phien ban");
    check(!openkey::isNewerLinuxRelease("1.4.0", "linux-v1.3.9", version),
          "khong duoc ha phien ban");
    check(!openkey::isNewerLinuxRelease("1.3.1", "v2.0.0", version),
          "phai bo qua tag khong thuoc Linux");
    check(!openkey::isNewerLinuxRelease("1.3.1", "linux-v1.4.0-beta", version),
          "phai bo qua prerelease khong on dinh");

    if (failures == 0) {
        std::printf("Tat ca kiem thu phien ban deu dat.\n");
        return 0;
    }
    return 1;
}
