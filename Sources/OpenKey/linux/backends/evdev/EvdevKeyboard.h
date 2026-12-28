//
//  EvdevKeyboard.h
//  OpenKey cho Linux
//
//  Chan phim vat ly thang o tang kernel bang EVIOCGRAB cho driver truc tiep.
//  Sau khi grab, khong thanh phan nao khac nhan su kien vat ly cua thiet bi;
//  driver theo doi Shift/Ctrl/Alt/Super/CapsLock va tu phat lai nhung phim
//  khong can sua qua ban phim uinput.
//
//  Can quyen doc/ghi /dev/input/eventX va /dev/uinput. Xem packaging/udev
//  de biet cach cap quyen mot lan luc cai dat.

#ifndef OPENKEY_LINUX_EVDEVKEYBOARD_H
#define OPENKEY_LINUX_EVDEVKEYBOARD_H

#include <linux/input.h>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <set>
#include <string>
#include <vector>

#include "ModifierState.h"

namespace openkey {

// Click chuot va lan cham dau tien tren touchpad deu co the doi o nhap.
// Tach ham nay de kiem thu duoc tap-to-click ma khong can thiet bi that.
bool isContextBreakKey(uint16_t code);

struct EvdevKeyEvent {
    uint32_t x11Keycode = 0; // evdev + 8, dung quy uoc chung voi phan con lai
    bool pressed = false;
    // Su kien tu lap do kernel sinh ra khi giu phim (value=2), khong phai mot
    // lan bam moi. X server tu sinh lap cho phim no thay dang giu, nen neu ta
    // chuyen tiep ca cai nay nua thi ung dung nhan hai lan.
    bool repeat = false;
    bool shift = false;
    bool capsLock = false;
    bool ctrl = false;
    bool alt = false;
    bool super = false;
};

class EvdevKeyboard {
public:
    ~EvdevKeyboard();

    // Do va grab moi thiet bi trong /dev/input/event* co dang la ban phim
    // that (co day du phim chu cai). Tra ve false kem ly do neu khong tim
    // duoc thiet bi nao hoac thieu quyen truy cap.
    bool start(std::string& error,
               const std::vector<uint16_t>& forbiddenCodes = {},
               const std::string& ignoredDeviceName = {});
    void stop();

    // Mot epoll fd duy nhat gom tat ca ban phim vat ly, de ghep vao vong lap
    // su kien cua ung dung ma khong can doi interface IBackend.
    int epollFd() const { return _epollFd; }
    // Goi khi epollFd() san sang doc. Doc het moi thiet bi dang co du lieu.
    void dispatchEvents();
    // Luong driver goi truc tiep ham nay de ngu trong epoll_wait; su kien phim
    // danh thuc no ngay, khong qua event loop Qt hay poll long epoll.
    void waitAndDispatch(int timeoutMs);
    void wake();

    // Do lai /dev/input de bat nhung ban phim vua duoc cam vao. Ban phim khong
    // day va dongle USB rat hay ngat roi hien lai duoi mot node khac; khong do
    // lai thi tu luc do tro di phim di thang ra ngoai, khong qua bo go nua.
    void rescan();

    std::function<void(const EvdevKeyEvent&)> onKey;
    std::function<void()> onContextBreak;
    // true: epoll da tra su kien va luong dang dispatch; false: da xu ly xong
    // va sap quay lai ngu. Goi true lai sau moi event de lam moi heartbeat.
    std::function<void(bool)> onDispatchState;
    // Phat theo su kien moi khi so ban phim chua grab thay doi. UI co the canh
    // bao sau vai giay ma khong can quet /dev/input theo timer.
    std::function<void(size_t)> onPendingKeyboardCountChanged;

    // Theo den CapsLock cua ban phim that de bat kip khi ung dung khac doi
    // CapsLock. Chi bat khi driver khong tu bam CapsLock, vi luc do den nhay
    // theo phim cua chinh driver.
    void followCapsLed(bool follow) { _followCapsLed = follow; }

private:
    struct Device {
        int fd = -1;
        std::string path;
        bool grabbedKeyboard = false;
        bool pendingKeyboard = false;
        std::set<uint16_t> heldKeys = {};
    };

    bool looksLikeKeyboard(int fd) const;
    void handleEvent(const struct input_event& ev);
    bool tryAddDevice(const std::string& path, bool* permissionDenied,
                      bool* forbiddenCollision, bool* heldKeys = nullptr);
    bool tryAddPointerDevice(const std::string& path);
    bool tryGrabPendingDevice(int fd);
    void removeDevice(int fd);
    void syncCapsLockFromLed(int fd);
    void publishPendingKeyboardCount();

    std::vector<Device> _devices;
    std::vector<uint16_t> _forbiddenCodes;
    std::string _ignoredDeviceName;
    int _epollFd = -1;
    int _inotifyFd = -1;
    int _inputWatch = -1;
    int _wakeFd = -1;
    size_t _lastPendingKeyboardCount = 0;

    // Compositor/X server khong con thay phim bo tro nua sau khi grab, nen
    // phai tu dem lay: khong ai khac lam ho duoc.
    ModifierState _modifiers;
    bool _capsLockKnown = false;
    bool _followCapsLed = false;
};

} // namespace openkey

#endif // OPENKEY_LINUX_EVDEVKEYBOARD_H
