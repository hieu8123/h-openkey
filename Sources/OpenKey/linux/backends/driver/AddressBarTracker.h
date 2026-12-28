//
//  AddressBarTracker.h
//  Doan xem con tro dang o thanh dia chi cua trinh duyet nhan Chromium hay o
//  trong trang web.
//

#ifndef OPENKEY_LINUX_ADDRESS_BAR_TRACKER_H
#define OPENKEY_LINUX_ADDRESS_BAR_TRACKER_H

#include <cstdint>
#include <string>

namespace openkey {

enum class AddressBarState {
    Unknown, // khong phai X11, hoac trinh duyet chua kiem chung (Firefox)
    No,
    Yes,
};

// Thanh dia chi tu dien phan goi y va boi den no, nen Backspace dau tien chi
// xoa goi y ("hoangf" -> "hooàng"). Trang web thi khong: moi phim dem chen vao
// do deu la phim that ma JavaScript nhin thay. Hai noi can hai cach sua khac
// nhau, ma X11 khong cho biet o nao dang co con tro, nen suy tu hanh dong cuoi.
// Chi dung tren luong worker cua driver.
class AddressBarTracker {
public:
    // Goi khi bam chuot/cham touchpad. Vi tri con tro duoc doc luc can.
    void onPointer() { _pointerPending = true; }
    void onKeyPress(uint16_t evdevCode, bool ctrl, bool alt, bool super);
    AddressBarState state();

private:
    bool _inAddressBar = false;
    bool _pointerPending = false;
};

// Phan thuan, tach rieng de kiem thu.
bool isChromiumClass(const std::string& resClass);
bool isNewTabTitle(const std::string& title);
// y tinh tu mep tren phan nhin thay cua cua so, scale = Xft.dpi / 96.
bool isToolbarOffset(int y, double scale);

} // namespace openkey

#endif // OPENKEY_LINUX_ADDRESS_BAR_TRACKER_H
