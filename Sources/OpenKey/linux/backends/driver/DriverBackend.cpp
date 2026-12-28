//
//  DriverBackend.cpp
//

#include "DriverBackend.h"

#include <dlfcn.h>
#include <linux/input.h>
#include <unistd.h>

#include <atomic>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <set>
#include <thread>

#include "AddressBarTracker.h"
#include "CharCodec.h"
#include "DebugLog.h"
#include "DriverKeymap.h"
#include "EvdevKeyboard.h"
#include "UInputKeyboard.h"

namespace openkey {
namespace {

#define DRIVER_LOG(...) debugLog("driver", __VA_ARGS__)

constexpr uint32_t kEvdevToX11 = 8;
constexpr auto kDriverHangTimeout = std::chrono::seconds(2);

int64_t steadyNowNanoseconds() {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

bool isModifier(uint16_t code) {
    switch (code) {
        case KEY_LEFTSHIFT: case KEY_RIGHTSHIFT:
        case KEY_LEFTCTRL: case KEY_RIGHTCTRL:
        case KEY_LEFTALT: case KEY_RIGHTALT:
        case KEY_LEFTMETA: case KEY_RIGHTMETA:
        case KEY_CAPSLOCK: case KEY_NUMLOCK: case KEY_SCROLLLOCK:
            return true;
        default:
            return false;
    }
}

// Tren phien Xorg, moi lan tao ban phim ao (service khoi dong lai, cam them
// ban phim) X co the tra nhom XKB ve nhom dau (thuong la us) trong khi GNOME van
// hien custom. Luc do chu co dau thanh chu tron ("aa" -> "aa") cho toi khi nguoi
// dung doi input source. Lop nay khoa lai dung nhom custom truoc khi go chu co
// dau. Nap libX11 luc chay de goi cai dat khong can them thu vien phat trien.
// Chi doi nhom (group), khong dong toi Caps/Shift.
class XkbGroupGuard {
public:
    // Cho log: "-" khong phai X11, "?" keymap khong co custom, "!" loi,
    // "0/1*" nhom 0 trong khi custom la 1 va vua khoa lai.
    std::string ensureDriverGroup() {
        if (!load()) return "-";
        unsigned target = 0;
        if (!readDriverGroup(target)) return "?";
        XkbStateRec state{};
        if (_getState(_display, kUseCoreKbd, &state) != 0) return "!";
        const std::string seen =
            std::to_string(state.group) + "/" + std::to_string(target);
        if (state.group == target) return seen;
        DRIVER_LOG("nhom XKB %u khac custom %u, khoa lai", state.group, target);
        _lockGroup(_display, kUseCoreKbd, target);
        _sync(_display, 0);
        return seen + "*";
    }

private:
    struct XkbStateRec {
        unsigned char group, locked_group;
        unsigned short base_group, latched_group;
        unsigned char mods, base_mods, latched_mods, locked_mods, compat_state;
        unsigned char grab_mods, compat_grab_mods, lookup_mods, compat_lookup_mods;
        unsigned short ptr_buttons;
    };
    using Display = void;
    static constexpr unsigned kUseCoreKbd = 0x0100;

    bool load() {
        if (_display) return true;
        if (_failed) return false;
        _failed = true; // chi thu mot lan
        const char* session = std::getenv("XDG_SESSION_TYPE");
        if (!session || std::strcmp(session, "x11") != 0) return false;
        void* lib = dlopen("libX11.so.6", RTLD_NOW | RTLD_LOCAL);
        if (!lib) return false;
        auto sym = [lib](const char* name) { return dlsym(lib, name); };
        auto open = reinterpret_cast<Display* (*)(const char*)>(sym("XOpenDisplay"));
        _internAtom = reinterpret_cast<decltype(_internAtom)>(sym("XInternAtom"));
        _rootWindow = reinterpret_cast<decltype(_rootWindow)>(sym("XDefaultRootWindow"));
        _getProperty = reinterpret_cast<decltype(_getProperty)>(sym("XGetWindowProperty"));
        _free = reinterpret_cast<decltype(_free)>(sym("XFree"));
        _getState = reinterpret_cast<decltype(_getState)>(sym("XkbGetState"));
        _lockGroup = reinterpret_cast<decltype(_lockGroup)>(sym("XkbLockGroup"));
        _sync = reinterpret_cast<decltype(_sync)>(sym("XSync"));
        if (!open || !_internAtom || !_rootWindow || !_getProperty || !_free ||
            !_getState || !_lockGroup || !_sync) return false;
        // Display rieng cho luong driver; Qt dung ket noi xcb cua no.
        _display = open(nullptr);
        if (!_display) return false;
        _rulesAtom = _internAtom(_display, "_XKB_RULES_NAMES", 1);
        _failed = _rulesAtom == 0;
        return !_failed;
    }

    bool readDriverGroup(unsigned& group) {
        unsigned long type = 0, items = 0, after = 0;
        int format = 0;
        unsigned char* data = nullptr;
        if (_getProperty(_display, _rootWindow(_display), _rulesAtom, 0, 1024,
                         0, 0, &type, &format, &items, &after, &data) != 0 ||
            !data) {
            return false;
        }
        const std::string names(reinterpret_cast<const char*>(data), items);
        _free(data);
        return driverXkbGroupFromRulesNames(names, group);
    }

    Display* _display = nullptr;
    bool _failed = false;
    unsigned long _rulesAtom = 0;
    unsigned long (*_internAtom)(Display*, const char*, int) = nullptr;
    unsigned long (*_rootWindow)(Display*) = nullptr;
    int (*_getProperty)(Display*, unsigned long, unsigned long, long, long, int,
                        unsigned long, unsigned long*, int*, unsigned long*,
                        unsigned long*, unsigned char**) = nullptr;
    int (*_free)(void*) = nullptr;
    int (*_getState)(Display*, unsigned, XkbStateRec*) = nullptr;
    int (*_lockGroup)(Display*, unsigned, unsigned) = nullptr;
    int (*_sync)(Display*, int) = nullptr;
};

bool isHeldModifier(uint16_t code) {
    switch (code) {
        case KEY_LEFTSHIFT: case KEY_RIGHTSHIFT:
        case KEY_LEFTCTRL: case KEY_RIGHTCTRL:
        case KEY_LEFTALT: case KEY_RIGHTALT:
        case KEY_LEFTMETA: case KEY_RIGHTMETA:
            return true;
        default:
            return false;
    }
}

class DriverBackend final : public IBackend {
public:
    ~DriverBackend() override { stop(); }

    const char* name() const override { return "evdev-uinput"; }
    BackendCaps caps() const override { return _caps; }
    bool start() override;
    void activate() override;
    void stop() override;
    const std::string& lastError() const override { return _error; }
    std::string focusedAppId() override { return {}; }
    void setSecureInput(bool secure) override;
    bool watchdogHealthy() const override;
    std::string runtimeWarning() const override;

    void sendResult(const DeleteRequest& del, const std::u32string& out) override;
    void forwardKey(const KeyEvent& ev) override;

private:
    void inputLoop();
    void handleKey(const EvdevKeyEvent& raw);
    void sendVirtualKey(uint16_t code, int32_t value);
    void tapVirtualKey(uint16_t code);
    void typeCodePoint(char32_t codePoint);
    std::vector<uint16_t> releaseHeldModifiers();
    void restoreHeldModifiers(const std::vector<uint16_t>& released);

    EvdevKeyboard _evdev;
    UInputKeyboard _uinput;
    XkbGroupGuard _xkbGroup; // chi dung tren luong worker
    AddressBarTracker _addressBar; // chi dung tren luong worker
    std::set<uint16_t> _virtualKeysDown;
    std::set<uint16_t> _swallowedPhysicalKeys;
    bool _capsLock = false;
    // Layout tu tinh CapsLock: driver khong phai dong toi phim CapsLock.
    bool _layoutHandlesCaps = false;
    std::atomic<bool> _running{false};
    // 0 khi epoll dang ngu. Khac 0 khi da co event va duong dispatch chua tra
    // ve; moi event cap nhat lai moc nay. Watchdog chi doc atomic nay.
    std::atomic<int64_t> _dispatchHeartbeatNs{0};
    std::atomic<bool> _outputFailed{false};
    std::atomic<bool> _secureInput{false};
    std::atomic<bool> _resetRequested{false};
    std::atomic<size_t> _pendingKeyboardCount{0};
    std::thread _worker;
    BackendCaps _caps;
    std::string _error;
};

bool DriverBackend::start() {
    if (!driverXkbLayoutIsInstalled(_error)) {
        _error = "layout H-OpenKey chưa được cài đúng: " + _error;
        return false;
    }
    _layoutHandlesCaps = driverXkbLayoutHandlesCapsLock();
    _evdev.followCapsLed(_layoutHandlesCaps);
    DRIVER_LOG("CapsLock: %s", _layoutHandlesCaps
                                   ? "layout tu tinh"
                                   : "layout cu, phai tat/bat CapsLock");
    if (!_uinput.start(_error)) return false;

    // UI_DEV_CREATE tra ve truoc khi udev va compositor mo xong thiet bi. Day
    // chi la thoi gian khoi dong, khong nam tren duong go phim.
    std::this_thread::sleep_for(std::chrono::milliseconds(120));

    // GNOME/Mutter khong phai luc nao cung dong bo keymap moi sang XWayland
    // trong cung phien. Chay SAU khi tao ban phim ao: Xorg gan layout mac dinh
    // (/etc/default/keyboard) cho thiet bi vua cam, chay truoc thi bi de mat.
    if (std::getenv("DISPLAY") != nullptr) {
        const int status = std::system(
            "setxkbmap -layout custom >/dev/null 2>&1");
        DRIVER_LOG("dong bo X layout custom: status=%d", status);
    }

    _evdev.onPendingKeyboardCountChanged = [this](size_t count) {
        _pendingKeyboardCount.store(count, std::memory_order_release);
        if (_runtimeStatusHandler) _runtimeStatusHandler();
    };
    if (!_evdev.start(_error, driverReservedKeycodes(),
                      kOpenKeyVirtualKeyboardName)) {
        _uinput.stop();
        return false;
    }
    _evdev.onKey = [this](const EvdevKeyEvent& ev) { handleKey(ev); };
    _evdev.onContextBreak = [this] {
        _addressBar.onPointer();
        if (_contextBreakHandler) _contextBreakHandler();
    };
    _evdev.onDispatchState = [this](bool active) {
        _dispatchHeartbeatNs.store(active ? steadyNowNanoseconds() : 0,
                                   std::memory_order_release);
    };
    _outputFailed.store(false, std::memory_order_release);

    _caps.canForwardKey = true;
    _caps.hasSurroundingText = false;
    _caps.hasAppId = false;
    DRIVER_LOG("bat dau: grab evdev, xuat qua uinput");
    return true;
}

void DriverBackend::activate() {
    if (_running.exchange(true)) return;
    try {
        _worker = std::thread([this] { inputLoop(); });
    } catch (...) {
        _running = false;
        _error = "không tạo được luồng bàn phím riêng";
    }
}

void DriverBackend::stop() {
    _running = false;
    _evdev.wake();
    if (_worker.joinable()) _worker.join();
    _evdev.stop();
    _uinput.stop();
    _virtualKeysDown.clear();
    _swallowedPhysicalKeys.clear();
}

void DriverBackend::inputLoop() {
    while (_running.load()) {
        _evdev.waitAndDispatch(-1);
    }
}

bool DriverBackend::watchdogHealthy() const {
    // Watchdog chi duoc khoi dong sau activate(). Neu khong tao duoc worker thi
    // grab da mo nhung khong co ai bom event; phai fail-fast ngay.
    if (!_running.load(std::memory_order_acquire)) return false;
    if (_outputFailed.load(std::memory_order_acquire)) return false;
    const int64_t heartbeat =
        _dispatchHeartbeatNs.load(std::memory_order_acquire);
    if (heartbeat == 0) return true; // epoll_wait dang ngu, khong phai hang
    return steadyNowNanoseconds() - heartbeat <=
           std::chrono::duration_cast<std::chrono::nanoseconds>(
               kDriverHangTimeout)
               .count();
}

std::string DriverBackend::runtimeWarning() const {
    const size_t count =
        _pendingKeyboardCount.load(std::memory_order_acquire);
    if (count == 0) return {};
    return std::to_string(count) +
           " bàn phím chưa được H-OpenKey nhận vì vẫn báo có phím đang giữ. "
           "Hãy nhả hết phím; nếu cảnh báo không mất, hãy rút thiết bị HID "
           "bị lỗi hoặc khởi động lại service.";
}

void DriverBackend::setSecureInput(bool secure) {
    _secureInput.store(secure, std::memory_order_release);
    // Core sống ở worker; chỉ yêu cầu reset tại event kế tiếp để không gọi nó
    // đồng thời từ luồng DBus/Qt.
    _resetRequested.store(true, std::memory_order_release);
}

void DriverBackend::sendVirtualKey(uint16_t code, int32_t value) {
    if (value == 1) {
        _virtualKeysDown.insert(code);
    } else if (value == 0) {
        _virtualKeysDown.erase(code);
    }
    if (!_uinput.sendKey(code, value)) {
        _error = "không ghi được sự kiện vào /dev/uinput";
        _outputFailed.store(true, std::memory_order_release);
    }
}

void DriverBackend::tapVirtualKey(uint16_t code) {
    // Neu phim that chua kip nha ma ket qua can go lai dung phim do, mot lan
    // press thu hai se bi bo. Nha ban ao truoc; release vat ly toi sau la thua
    // nhung vo hai.
    if (_virtualKeysDown.count(code) > 0) sendVirtualKey(code, 0);
    sendVirtualKey(code, 1);
    sendVirtualKey(code, 0);
}

void DriverBackend::forwardKey(const KeyEvent& ev) {
    if (ev.keycode < kEvdevToX11 || ev.keycode - kEvdevToX11 > KEY_MAX) return;
    const uint16_t code = static_cast<uint16_t>(ev.keycode - kEvdevToX11);
    sendVirtualKey(code, ev.repeat ? 2 : (ev.pressed ? 1 : 0));
}

void DriverBackend::handleKey(const EvdevKeyEvent& raw) {
    if (raw.x11Keycode < kEvdevToX11 ||
        raw.x11Keycode - kEvdevToX11 > KEY_MAX) return;

    KeyEvent ev;
    ev.keycode = raw.x11Keycode;
    ev.pressed = raw.pressed;
    ev.repeat = raw.repeat;
    ev.shift = raw.shift;
    ev.capsLock = raw.capsLock;
    ev.ctrl = raw.ctrl;
    ev.alt = raw.alt;
    ev.super = raw.super;
    _capsLock = raw.capsLock;

    if (_resetRequested.exchange(false, std::memory_order_acq_rel) &&
        _contextBreakHandler) {
        _contextBreakHandler();
    }

    const uint16_t physical = static_cast<uint16_t>(ev.keycode - kEvdevToX11);
    if (ev.pressed && !ev.repeat) {
        _addressBar.onKeyPress(physical, ev.ctrl, ev.alt, ev.super);
    }
    const KeyVerdict verdict = _secureInput.load(std::memory_order_acquire)
                                   ? KeyVerdict::Forward
                                   : (_handler ? _handler(ev) : KeyVerdict::Forward);

    if (!ev.pressed) {
        const bool wasSwallowed = _swallowedPhysicalKeys.erase(physical) > 0;
        if (isModifier(physical) || !wasSwallowed) {
            forwardKey(ev);
        }
    } else if (verdict == KeyVerdict::Forward || isModifier(physical)) {
        if (isModifier(physical)) {
            forwardKey(ev);
        } else if (!ev.repeat) {
            // Giu trang thai "dang giu" that (game WASD, csTimer, ...): chi
            // chuyen tiep press dau; release vat ly se nha phim ao.
            sendVirtualKey(physical, 1);
        } else {
            // Bo repeat vat ly: compositor tu sinh repeat tu key-down dang mo,
            // so lan khong khop voi so repeat core vua dem -> reset tu de core
            // khong xoa/thay sai so ky tu o phim dau tiep theo.
            if (_contextBreakHandler) _contextBreakHandler();
        }
    } else if (!ev.repeat) {
        _swallowedPhysicalKeys.insert(physical);
    }

}

std::vector<uint16_t> DriverBackend::releaseHeldModifiers() {
    std::vector<uint16_t> released;
    for (uint16_t code : _virtualKeysDown) {
        if (isHeldModifier(code)) released.push_back(code);
    }
    for (uint16_t code : released) sendVirtualKey(code, 0);
    return released;
}

void DriverBackend::restoreHeldModifiers(const std::vector<uint16_t>& released) {
    for (uint16_t code : released) sendVirtualKey(code, 1);
}

void DriverBackend::typeCodePoint(char32_t codePoint) {
    const DriverKeyStroke stroke =
        driverKeyStrokeFor(codePoint, _capsLock && _layoutHandlesCaps);
    if (stroke.evdevCode == 0) {
        DRIVER_LOG("khong co keycode cho U+%04X",
                   static_cast<unsigned>(codePoint));
        return;
    }

    if (stroke.shift) sendVirtualKey(KEY_LEFTSHIFT, 1);
    if (stroke.level3) sendVirtualKey(driverLevel3Keycode(), 1);
    if (stroke.level5) sendVirtualKey(driverLevel5Keycode(), 1);
    tapVirtualKey(stroke.evdevCode);
    if (stroke.level5) sendVirtualKey(driverLevel5Keycode(), 0);
    if (stroke.level3) sendVirtualKey(driverLevel3Keycode(), 0);
    if (stroke.shift) sendVirtualKey(KEY_LEFTSHIFT, 0);
}

void DriverBackend::sendResult(const DeleteRequest& del,
                               const std::u32string& out) {
    // Chu co dau nam o level 3-8 cua layout custom; neu nhom XKB dang la us
    // thi chung thanh chu tron. Kiem truoc khi go, khong o duong phim ASCII.
    std::string group = "-";
    for (char32_t cp : out) {
        const DriverKeyStroke stroke = driverKeyStrokeFor(cp);
        if (stroke.level3 || stroke.level5) {
            group = _xkbGroup.ensureDriverGroup();
            break;
        }
    }
    const auto started = std::chrono::steady_clock::now();

    // Ket qua core da mang dung hoa/thuong. Nha moi modifier dang giu de XKB
    // khong bien doi them lan nua, sau do tra lai dung trang thai cu. CapsLock
    // thi tinh vao Shift trong typeCodePoint(); chi layout cu moi phai tat/bat.
    _uinput.beginBatch();
    const std::vector<uint16_t> released = releaseHeldModifiers();
    const bool toggleCaps = _capsLock && !_layoutHandlesCaps;
    if (toggleCaps) tapVirtualKey(KEY_CAPSLOCK);

    // Thanh dia chi Chromium tu dien va boi den phan goi y; Backspace dau tien
    // chi xoa phan do. Shift+Left noi vung chon sang trai mot ky tu, nen phim ke
    // tiep xoa ca goi y lan ky tu do ma khong sinh ky tu thua.
    // Trong trang web thi KHONG chen gi them: dau cach dem tung lam o the/hashtag
    // chot som va o cam dau cach mat chu ("khoong" -> "kông").
    uint32_t backspaces = del.keyPresses;
    const AddressBarState addressBar =
        backspaces > 0 ? _addressBar.state() : AddressBarState::No;
    if (addressBar == AddressBarState::Yes) {
        sendVirtualKey(KEY_LEFTSHIFT, 1);
        tapVirtualKey(KEY_LEFT);
        sendVirtualKey(KEY_LEFTSHIFT, 0);
        if (backspaces == 1 && !out.empty()) backspaces = 0;
    } else if (addressBar == AddressBarState::Unknown && backspaces == 1 &&
               !out.empty()) {
        // Wayland/Firefox: khong nhan ra duoc o nhap, giu cach cu.
        tapVirtualKey(KEY_SPACE);
        tapVirtualKey(KEY_BACKSPACE);
    }

    for (uint32_t i = 0; i < backspaces; ++i) {
        tapVirtualKey(KEY_BACKSPACE);
    }
    for (char32_t cp : out) typeCodePoint(cp);

    if (toggleCaps) tapVirtualKey(KEY_CAPSLOCK);
    restoreHeldModifiers(released);
    const size_t events = _uinput.pendingCount();
    const bool written = _uinput.endBatch();
    if (!written) {
        _error = "không ghi được gói sự kiện vào /dev/uinput";
        _outputFailed.store(true, std::memory_order_release);
    }
    const long long micros =
        std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() - started)
            .count();
    // Vi du: -2 +"ọn" g0/0 ev20 2.1ms   (xoa, chen, nhom/nhom custom, so su kien)
    DRIVER_LOG("-%u +\"%s\" g%s ev%zu %.1fms%s%s%s", del.keyPresses,
               utf8Encode(out).c_str(), group.c_str(), events, micros / 1000.0,
               _capsLock ? " CAPS" : "",
               addressBar == AddressBarState::Yes ? " URL" : "",
               written ? "" : " LOI_GHI");
}

} // namespace

std::unique_ptr<IBackend> makeDriverBackend(std::string& error) {
    if (!driverXkbLayoutIsInstalled(error)) return nullptr;
    if (access("/dev/uinput", W_OK) != 0) {
        error = "không có quyền ghi /dev/uinput; hãy cài udev rule của H-OpenKey";
        return nullptr;
    }
    return std::make_unique<DriverBackend>();
}

} // namespace openkey
