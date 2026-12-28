//
//  DriverKeymap.h
//  Bang ma phim rieng cho ban phim ao H-OpenKey.
//

#ifndef OPENKEY_LINUX_DRIVER_KEYMAP_H
#define OPENKEY_LINUX_DRIVER_KEYMAP_H

#include <cstdint>
#include <string>
#include <vector>

namespace openkey {

struct DriverKeyStroke {
    uint16_t evdevCode = 0;
    bool shift = false;
    bool level3 = false;
    bool level5 = false;
};

// Phim ao dung lam ISO_Level3_Shift. Day la mot ma ma moi ban phim vat ly tren
// may deu phai KHONG ho tro; DriverBackend kiem tra dieu do truoc khi grab.
uint16_t driverLevel3Keycode();

// Phim ao thu hai dung lam ISO_Level5_Shift. Hai modifier ket hop voi Shift
// tao sau level Unicode tren moi phim chu carrier.
uint16_t driverLevel5Keycode();

// Hai ma evdev ma layout H-OpenKey chiem dung cho Level3 va Level5. Cac phim
// chu carrier van giu nguyen level 1/2 nen khong can chiem keycode rieng.
const std::vector<uint16_t>& driverReservedKeycodes();

// Tra ve cach go mot ky tu qua layout H-OpenKey. ASCII dung vi tri phim US;
// chu tieng Viet dung level 3..8 cua cac phim chu. evdevCode=0 nghia la chua
// ho tro.
DriverKeyStroke driverKeyStrokeFor(char32_t codePoint);

// Nhu tren nhung tinh ca CapsLock: phim chu trong XKB lay Shift XOR CapsLock,
// nen khi CapsLock dang bat thi dao Shift thay vi tat/bat CapsLock. Phim so va
// dau cau khong chiu anh huong cua CapsLock.
DriverKeyStroke driverKeyStrokeFor(char32_t codePoint, bool capsLock);

// Layout da cai trong XKB root co tinh CapsLock cho cac level tieng Viet khong.
// Ban cai truoc 28/12/2026 thi khong, driver phai tat/bat CapsLock nhu cu.
bool driverXkbLayoutHandlesCapsLock();

// Noi dung ~/.config/xkb/symbols/hopenkey. Sinh tu cung bang voi ham tren de
// code va layout khong bao gio lech nhau.
std::string driverXkbSymbols();

// Ghi ban symbols dung de staging vao XDG_CONFIG_HOME. Trinh cai dat se chep
// no thanh symbols/custom trong XKB root he thong.
bool installDriverXkbLayout(std::string& error);

// Kiểm tra symbols đã được cài. Không đọc GNOME/gsettings ở runtime để driver
// vẫn khởi động trên desktop khác và khi nguồn hiện tại là IBus/Fcitx.
bool driverXkbLayoutIsInstalled(std::string& error);

// Tim vi tri ('xkb', 'custom') trong GVariant sources cua GNOME. Chi dung luc
// chuyen tu engine khac ve tieng Viet, tuyet doi khong goi tren duong tung phim.
bool findDriverSourceIndex(const std::string& sources, size_t& index);

// Dam bao danh sach GVariant cua GNOME co xkb:custom. Neu bi GNOME loai sau
// dang nhap, them lai o cuoi ma van giu nguyen cac source XKB/IBus khac.
// Tra ve false neu dau vao khong phai mot mang (ss) hop le.
bool ensureDriverSource(const std::string& sources, std::string& updated,
                        size_t& index);

// Doc gia tri thuoc tinh _XKB_RULES_NAMES cua X (rules\0model\0layout\0...)
// va tra ve nhom XKB cua layout custom. False neu keymap khong co custom.
bool driverXkbGroupFromRulesNames(const std::string& rulesNames,
                                  unsigned& group);

} // namespace openkey

#endif // OPENKEY_LINUX_DRIVER_KEYMAP_H
