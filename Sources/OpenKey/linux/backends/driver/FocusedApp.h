//
//  FocusedApp.h
//  Cach thay chu ("xoa roi go lai") hop voi ung dung dang co con tro.
//

#ifndef OPENKEY_LINUX_FOCUSED_APP_H
#define OPENKEY_LINUX_FOCUSED_APP_H

#include <chrono>
#include <cstdint>
#include <string>

namespace openkey {

struct ReplacePolicy {
    // O nhap co the tu dien phan goi y va boi den no (thanh dia chi, o tim kiem
    // tren web, o Calc). Backspace dau tien khi do chi xoa goi y: "hoangf" ->
    // "hooàng". Go dem mot chu cai de xoa goi y, roi xoa chinh chu do.
    bool padSuggestion = false;
    // Writer chay Backspace nhu mot lenh bat dong bo: chu toi ngay sau duoc chen
    // TRUOC, roi Backspace xoa mat chinh no. Phai nghi giua xoa va go.
    bool waitAfterDelete = false;
};

// Do tren Writer 26.8: nghi co dinh 20-30 ms van sot khi xoa 3 chu lien.
constexpr std::chrono::milliseconds deleteSettleTime(uint32_t backspaces) {
    return std::chrono::milliseconds(25 + 10 * backspaces);
}

// Phan thuan, tach rieng de kiem thu. resClass la phan thu hai cua WM_CLASS.
ReplacePolicy replacePolicyForClass(const std::string& resClass);

// Hoi X11 cua so dang hoat dong. Khong hoi duoc (Wayland, khong co cua so) thi
// coi nhu o co goi y. Chi goi tren luong worker cua driver.
ReplacePolicy focusedReplacePolicy();

} // namespace openkey

#endif // OPENKEY_LINUX_FOCUSED_APP_H
