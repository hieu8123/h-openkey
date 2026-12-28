//
//  ModifierState.h
//  Trang thai Shift/Ctrl/Alt/Super/CapsLock tinh tu phim vat ly.
//

#ifndef OPENKEY_LINUX_MODIFIERSTATE_H
#define OPENKEY_LINUX_MODIFIERSTATE_H

#include <linux/input.h>

#include <cstdint>

namespace openkey {

// Phai cho ra dung trang thai ma X server/compositor dang co, vi core tinh
// hoa/thuong theo day con ung dung hien chu theo ben kia.
class ModifierState {
public:
    // value theo quy uoc evdev: 0 = nha, 1 = bam, 2 = tu lap (bo qua).
    void onKey(uint16_t code, int32_t value) {
        if (value == 2) return;
        const bool down = value == 1;
        switch (code) {
            // Trai va phai dem rieng: nha mot ben khi ben kia con giu thi
            // modifier van dang giu.
            case KEY_LEFTSHIFT: set(kShiftLeft, down); break;
            case KEY_RIGHTSHIFT: set(kShiftRight, down); break;
            case KEY_LEFTCTRL: set(kCtrlLeft, down); break;
            case KEY_RIGHTCTRL: set(kCtrlRight, down); break;
            case KEY_LEFTALT: set(kAltLeft, down); break;
            case KEY_RIGHTALT: set(kAltRight, down); break;
            case KEY_LEFTMETA: set(kSuperLeft, down); break;
            case KEY_RIGHTMETA: set(kSuperRight, down); break;
            case KEY_CAPSLOCK:
                // XKB khoa ngay luc BAM nhung chi mo khoa luc NHA. Go nhanh khi
                // chua kip nha CapsLock thi chu van con la chu hoa.
                if (down) {
                    _unlockOnRelease = _capsLock;
                    _capsLock = true;
                } else if (_unlockOnRelease) {
                    _capsLock = false;
                    _unlockOnRelease = false;
                }
                break;
            default: break;
        }
    }

    void setCapsLock(bool on) { _capsLock = on; }

    bool shift() const { return any(kShiftLeft | kShiftRight); }
    bool ctrl() const { return any(kCtrlLeft | kCtrlRight); }
    bool alt() const { return any(kAltLeft | kAltRight); }
    bool super() const { return any(kSuperLeft | kSuperRight); }
    bool capsLock() const { return _capsLock; }

private:
    enum : uint8_t {
        kShiftLeft = 1, kShiftRight = 2, kCtrlLeft = 4, kCtrlRight = 8,
        kAltLeft = 16, kAltRight = 32, kSuperLeft = 64, kSuperRight = 128,
    };
    void set(uint8_t bit, bool down) {
        _held = static_cast<uint8_t>(down ? _held | bit : _held & ~bit);
    }
    bool any(int bits) const { return (_held & bits) != 0; }

    uint8_t _held = 0;
    bool _capsLock = false;
    bool _unlockOnRelease = false;
};

} // namespace openkey

#endif // OPENKEY_LINUX_MODIFIERSTATE_H
