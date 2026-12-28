//
//  EvdevKeyboard.cpp
//  OpenKey cho Linux
//

#include "EvdevKeyboard.h"

#include <dirent.h>
#include <fcntl.h>
#include <sys/epoll.h>
#include <sys/eventfd.h>
#include <sys/inotify.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <ctime>

#include "DebugLog.h"

namespace openkey {
namespace {

// evdev + 8 = quy uoc keycode ma engine Linux da dung trong platforms/linux.h.
constexpr uint32_t kEvdevToX11 = 8;

bool bitSet(const unsigned long* bits, int bit) {
    constexpr int kBitsPerLong = sizeof(unsigned long) * 8;
    return (bits[bit / kBitsPerLong] >> (bit % kBitsPerLong)) & 1;
}

void setBit(unsigned long* bits, int bit) {
    constexpr int kBitsPerLong = sizeof(unsigned long) * 8;
    bits[bit / kBitsPerLong] |= 1UL << (bit % kBitsPerLong);
}

bool hasHeldKeys(int fd) {
    unsigned long state[(KEY_MAX / (sizeof(unsigned long) * 8)) + 1] = {};
    if (ioctl(fd, EVIOCGKEY(sizeof(state)), state) < 0) return true;
    for (int code = 0; code <= KEY_MAX; ++code) {
        if (bitSet(state, code)) return true;
    }
    return false;
}

bool looksLikePointer(int fd) {
    unsigned long bits[(KEY_MAX / (sizeof(unsigned long) * 8)) + 1] = {};
    if (ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(bits)), bits) < 0) return false;
    return bitSet(bits, BTN_LEFT) || bitSet(bits, BTN_RIGHT) ||
           bitSet(bits, BTN_MIDDLE) || bitSet(bits, BTN_TOUCH);
}

bool keepOnlyContextBreakKeys(int fd) {
    unsigned long keyMask[(KEY_MAX / (sizeof(unsigned long) * 8)) + 1] = {};
    for (int code = BTN_LEFT; code <= BTN_TASK; ++code) {
        setBit(keyMask, code);
    }
    // Tap-to-click duoc libinput tong hop tu BTN_TOUCH + ABS; kernel khong phat
    // BTN_LEFT. Giu BTN_TOUCH de doi o bang cach cham touchpad van ngat tu cu.
    setBit(keyMask, BTN_TOUCH);

    struct input_mask mask {};
    mask.type = EV_KEY;
    mask.codes_size = sizeof(keyMask);
    mask.codes_ptr = reinterpret_cast<uintptr_t>(keyMask);
    if (ioctl(fd, EVIOCSMASK, &mask) < 0) return false;

    // Mask la theo tung file descriptor. Xoa tat ca event type con lai de
    // REL/ABS/SYN tu chuot va touchpad khong danh thuc event loop ban phim.
    unsigned long empty = 0;
    mask.codes_size = sizeof(empty);
    mask.codes_ptr = reinterpret_cast<uintptr_t>(&empty);
    for (int type = 0; type <= EV_MAX; ++type) {
        if (type == EV_KEY) continue;
        mask.type = static_cast<uint32_t>(type);
        if (ioctl(fd, EVIOCSMASK, &mask) < 0) return false;
    }
    return true;
}

} // namespace

bool isContextBreakKey(uint16_t code) {
    return (code >= BTN_LEFT && code <= BTN_TASK) || code == BTN_TOUCH;
}

EvdevKeyboard::~EvdevKeyboard() { stop(); }

bool EvdevKeyboard::looksLikeKeyboard(int fd) const {
    char name[256] = {};
    if (!_ignoredDeviceName.empty() &&
        ioctl(fd, EVIOCGNAME(sizeof(name)), name) >= 0 &&
        _ignoredDeviceName == name) {
        return false;
    }

    // Chi coi la ban phim "that" neu co day du phim chu cai — loai duoc chuot,
    // volume key rieng le, va chinh cac thiet bi ao (virtual keyboard/uinput)
    // ma backend khac cua ta tao ra, vi chung thuong chi co mot vai keycode.
    unsigned long bits[(KEY_MAX / (sizeof(unsigned long) * 8)) + 1] = {};
    if (ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(bits)), bits) < 0) {
        return false;
    }
    for (int k = KEY_Q; k <= KEY_P; k++) {
        if (!bitSet(bits, k)) return false;
    }
    return bitSet(bits, KEY_SPACE) && bitSet(bits, KEY_ENTER);
}

bool EvdevKeyboard::tryAddDevice(const std::string& path, bool* permissionDenied,
                                 bool* forbiddenCollision, bool* heldKeys) {
    // Da giu thiet bi nay roi thi thoi. So sanh theo duong dan vi do la thu duy
    // nhat on dinh giua hai lan do.
    for (const Device& d : _devices) {
        if (d.path == path) return false;
    }

    const int fd = open(path.c_str(), O_RDWR | O_NONBLOCK);
    if (fd < 0) {
        if (errno == EACCES && permissionDenied) *permissionDenied = true;
        return false;
    }
    if (!looksLikeKeyboard(fd)) {
        close(fd);
        return false;
    }

    if (!_forbiddenCodes.empty()) {
        unsigned long bits[(KEY_MAX / (sizeof(unsigned long) * 8)) + 1] = {};
        if (ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(bits)), bits) < 0) {
            close(fd);
            return false;
        }
        for (uint16_t code : _forbiddenCodes) {
            if (code <= KEY_MAX && bitSet(bits, code)) {
                if (forbiddenCollision) *forbiddenCollision = true;
                close(fd);
                return false;
            }
        }
    }

    // Khong grab giua mot lan nhan/nha. Van theo doi fd de chinh su kien release
    // cuoi cung danh thuc epoll; nhu vay khong can polling hay doi hotplug.
    if (hasHeldKeys(fd)) {
        if (heldKeys) *heldKeys = true;
        struct epoll_event pending {};
        pending.events = EPOLLIN;
        pending.data.fd = fd;
        if (epoll_ctl(_epollFd, EPOLL_CTL_ADD, fd, &pending) != 0) {
            close(fd);
            return false;
        }
        _devices.push_back({fd, path, false, true});
        publishPendingKeyboardCount();
        return true;
    }
    if (ioctl(fd, EVIOCGRAB, 1) != 0) {
        close(fd);
        return false;
    }

    struct epoll_event ev {};
    ev.events = EPOLLIN;
    ev.data.fd = fd;
    if (epoll_ctl(_epollFd, EPOLL_CTL_ADD, fd, &ev) != 0) {
        ioctl(fd, EVIOCGRAB, 0);
        close(fd);
        return false;
    }

    _devices.push_back({fd, path, true});
    syncCapsLockFromLed(fd);
    return true;
}

// Den Caps cua ban phim that do compositor/X server bat tat theo trang thai
// XKB that. Dem bam tu luc grab se nguoc neu Caps da bat truoc khi OpenKey khoi
// dong. Chi doc MOT lan: ban phim cam lai sau do chua kip duoc X bat den, doc
// den se tuong Caps dang tat trong khi X van dang khoa.
void EvdevKeyboard::syncCapsLockFromLed(int fd) {
    if (_capsLockKnown) return;
    unsigned long supported[(LED_MAX / (sizeof(unsigned long) * 8)) + 1] = {};
    if (ioctl(fd, EVIOCGBIT(EV_LED, sizeof(supported)), supported) < 0 ||
        !bitSet(supported, LED_CAPSL)) return;
    unsigned long leds[(LED_MAX / (sizeof(unsigned long) * 8)) + 1] = {};
    if (ioctl(fd, EVIOCGLED(sizeof(leds)), leds) < 0) return;
    _modifiers.setCapsLock(bitSet(leds, LED_CAPSL));
    _capsLockKnown = true;
}

bool EvdevKeyboard::tryGrabPendingDevice(int fd) {
    if (hasHeldKeys(fd) || ioctl(fd, EVIOCGRAB, 1) != 0) return false;
    // Dong cua so dua giua EVIOCGKEY va EVIOCGRAB: neu mot phim vua duoc nhan,
    // bo grab ngay de compositor van nhan release cua lan nhan do.
    if (hasHeldKeys(fd)) {
        ioctl(fd, EVIOCGRAB, 0);
        return false;
    }
    for (Device& device : _devices) {
        if (device.fd != fd) continue;
        device.grabbedKeyboard = true;
        device.pendingKeyboard = false;
        syncCapsLockFromLed(fd);
        publishPendingKeyboardCount();
        return true;
    }
    ioctl(fd, EVIOCGRAB, 0);
    return false;
}

bool EvdevKeyboard::tryAddPointerDevice(const std::string& path) {
    for (const Device& d : _devices) {
        if (d.path == path) return false;
    }

    const int fd = open(path.c_str(), O_RDONLY | O_NONBLOCK);
    if (fd < 0) return false;
    char name[256] = {};
    if (!_ignoredDeviceName.empty() &&
        ioctl(fd, EVIOCGNAME(sizeof(name)), name) >= 0 &&
        _ignoredDeviceName == name) {
        close(fd);
        return false;
    }
    if (!looksLikePointer(fd)) {
        close(fd);
        return false;
    }

    // Neu kernel ho tro event mask, chi dua click vao epoll. Neu khong ho tro,
    // van giu fallback cu de context reset hoat dong tren kernel cu.
    keepOnlyContextBreakKeys(fd);

    struct epoll_event ev {};
    ev.events = EPOLLIN;
    ev.data.fd = fd;
    if (epoll_ctl(_epollFd, EPOLL_CTL_ADD, fd, &ev) != 0) {
        close(fd);
        return false;
    }
    // Chi doc song song de biet luc nao con tro co the doi o nhap. Tuyet doi
    // khong EVIOCGRAB, nen chuot van di thang toi compositor nhu binh thuong.
    _devices.push_back({fd, path, false});
    return true;
}

void EvdevKeyboard::removeDevice(int fd) {
    // Thiet bi da bi rut: fd chet van bao "san sang" mai mai, khong go ra khoi
    // epoll thi vong lap su kien quay 100% CPU va bo go ngung phan hoi.
    epoll_ctl(_epollFd, EPOLL_CTL_DEL, fd, nullptr);
    close(fd);
    std::set<uint16_t> heldKeys;
    for (size_t i = 0; i < _devices.size(); i++) {
        if (_devices[i].fd == fd) {
            heldKeys.swap(_devices[i].heldKeys);
            _devices.erase(_devices.begin() + static_cast<long>(i));
            break;
        }
    }
    // Ban phim ngat ket noi luc dang giu phim (hay gap nhat la Shift) thi kernel
    // khong con gui su kien nha: tu nha giup, khong thi Shift bi ket.
    for (uint16_t code : heldKeys) {
        struct input_event release {};
        release.type = EV_KEY;
        release.code = code;
        handleEvent(release);
    }
    publishPendingKeyboardCount();
}

void EvdevKeyboard::publishPendingKeyboardCount() {
    size_t count = 0;
    for (const Device& device : _devices) {
        if (device.pendingKeyboard) ++count;
    }
    if (count == _lastPendingKeyboardCount) return;
    _lastPendingKeyboardCount = count;
    if (onPendingKeyboardCountChanged) {
        onPendingKeyboardCountChanged(count);
    }
}

void EvdevKeyboard::rescan() {
    DIR* dir = opendir("/dev/input");
    if (!dir) return;

    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        if (std::strncmp(entry->d_name, "event", 5) != 0) continue;
        const std::string path = std::string("/dev/input/") + entry->d_name;
        tryAddDevice(path, nullptr, nullptr, nullptr);
        tryAddPointerDevice(path);
    }
    closedir(dir);
}

bool EvdevKeyboard::start(std::string& error,
                          const std::vector<uint16_t>& forbiddenCodes,
                          const std::string& ignoredDeviceName) {
    _forbiddenCodes = forbiddenCodes;
    _ignoredDeviceName = ignoredDeviceName;
    DIR* dir = opendir("/dev/input");
    if (!dir) {
        error = "không mở được /dev/input";
        return false;
    }

    _epollFd = epoll_create1(EPOLL_CLOEXEC);
    if (_epollFd < 0) {
        closedir(dir);
        error = "không tạo được epoll";
        return false;
    }

    _wakeFd = eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);
    struct epoll_event wakeEvent {};
    wakeEvent.events = EPOLLIN;
    wakeEvent.data.fd = _wakeFd;
    if (_wakeFd < 0 ||
        epoll_ctl(_epollFd, EPOLL_CTL_ADD, _wakeFd, &wakeEvent) != 0) {
        closedir(dir);
        error = "không tạo được eventfd đánh thức luồng bàn phím";
        stop();
        return false;
    }

    // Khong quet /dev/input theo timer: mot so node HID tren may that lam lan
    // quet mat hang tram ms. Kernel se danh thuc fd nay chi khi thu muc doi.
    _inotifyFd = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
    if (_inotifyFd >= 0) {
        // IN_ATTRIB: kernel tao node 0600 root, ~10 ms sau udev moi chgrp input.
        // Chi nghe IN_CREATE thi mo node luc con EACCES va khong bao gio thu lai
        // (ban phim khong day ket noi lai sau khi ngu se go ra Telex tho).
        _inputWatch = inotify_add_watch(
            _inotifyFd, "/dev/input",
            IN_CREATE | IN_MOVED_TO | IN_DELETE | IN_ATTRIB);
        struct epoll_event notifyEvent {};
        notifyEvent.events = EPOLLIN;
        notifyEvent.data.fd = _inotifyFd;
        if (_inputWatch < 0 ||
            epoll_ctl(_epollFd, EPOLL_CTL_ADD, _inotifyFd, &notifyEvent) != 0) {
            if (_inputWatch >= 0) inotify_rm_watch(_inotifyFd, _inputWatch);
            close(_inotifyFd);
            _inotifyFd = -1;
            _inputWatch = -1;
        }
    }

    bool anyPermissionDenied = false;
    bool forbiddenCollision = false;
    bool heldKeys = false;
    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        if (std::strncmp(entry->d_name, "event", 5) != 0) continue;
        const std::string path = std::string("/dev/input/") + entry->d_name;
        tryAddDevice(path, &anyPermissionDenied, &forbiddenCollision, &heldKeys);
        tryAddPointerDevice(path);
    }
    closedir(dir);

    if (forbiddenCollision) {
        stop();
        error = "bàn phím thật dùng trùng keycode dành riêng của H-OpenKey; "
                "đã từ chối grab để tránh làm mất phím";
        return false;
    }

    bool hasKeyboard = false;
    for (const Device& device : _devices) {
        hasKeyboard = hasKeyboard || device.grabbedKeyboard ||
                      device.pendingKeyboard;
    }
    if (!hasKeyboard) {
        stop();
        error = heldKeys
            ? "đang có phím được giữ; hãy nhả hết phím rồi bật lại H-OpenKey"
            : anyPermissionDenied
            ? "không có quyền đọc /dev/input/event*: thêm user vào nhóm "
              "'input' (hoặc cài udev rule của gói cài đặt) rồi đăng nhập lại"
            : "không tìm thấy thiết bị bàn phím nào trong /dev/input";
        return false;
    }
    return true;
}

void EvdevKeyboard::stop() {
    for (const Device& d : _devices) {
        // Tra lai quyen doc cho compositor/X server truoc khi dong, neu khong
        // ban phim vat ly se "bien mat" cho toi khi rut cam lai.
        if (d.grabbedKeyboard) ioctl(d.fd, EVIOCGRAB, 0);
        close(d.fd);
    }
    _devices.clear();
    _modifiers = {};
    _capsLockKnown = false;
    publishPendingKeyboardCount();
    if (_inotifyFd >= 0) {
        if (_inputWatch >= 0) inotify_rm_watch(_inotifyFd, _inputWatch);
        close(_inotifyFd);
        _inotifyFd = -1;
        _inputWatch = -1;
    }
    if (_wakeFd >= 0) {
        close(_wakeFd);
        _wakeFd = -1;
    }
    if (_epollFd >= 0) {
        close(_epollFd);
        _epollFd = -1;
    }
}

void EvdevKeyboard::dispatchEvents() {
    waitAndDispatch(0);
}

void EvdevKeyboard::wake() {
    if (_wakeFd < 0) return;
    const uint64_t value = 1;
    const ssize_t ignored = write(_wakeFd, &value, sizeof(value));
    (void)ignored;
}

void EvdevKeyboard::waitAndDispatch(int timeoutMs) {
    if (_epollFd < 0) return;

    struct epoll_event events[16];
    const int n = epoll_wait(_epollFd, events, 16, timeoutMs);
    if (n <= 0) return;
    if (onDispatchState) onDispatchState(true);
    bool needsRescan = false;
    for (int i = 0; i < n; i++) {
        const int fd = events[i].data.fd;

        if (fd == _wakeFd) {
            uint64_t value;
            while (read(fd, &value, sizeof(value)) > 0) {}
            continue;
        }

        if (fd == _inotifyFd) {
            alignas(struct inotify_event) char buffer[4096];
            for (;;) {
                const ssize_t got = read(fd, buffer, sizeof(buffer));
                if (got <= 0) break;
                size_t offset = 0;
                while (offset + sizeof(struct inotify_event) <=
                       static_cast<size_t>(got)) {
                    const auto* changed = reinterpret_cast<const struct inotify_event*>(
                        buffer + offset);
                    if (changed->len > 0 &&
                        std::strncmp(changed->name, "event", 5) == 0 &&
                        (changed->mask & (IN_CREATE | IN_MOVED_TO | IN_ATTRIB))) {
                        needsRescan = true;
                    }
                    offset += sizeof(struct inotify_event) + changed->len;
                }
            }
            continue;
        }

        bool grabbedKeyboard = false;
        bool pendingKeyboard = false;
        for (const Device& device : _devices) {
            if (device.fd == fd) {
                grabbedKeyboard = device.grabbedKeyboard;
                pendingKeyboard = device.pendingKeyboard;
                break;
            }
        }

        if (events[i].events & (EPOLLERR | EPOLLHUP)) {
            removeDevice(fd);
            continue;
        }

        bool dead = false;
        for (;;) {
            struct input_event ev;
            const ssize_t got = read(fd, &ev, sizeof(ev));
            if (got == static_cast<ssize_t>(sizeof(ev))) {
                if (onDispatchState) onDispatchState(true);
                if (ev.type == EV_SYN && ev.code == SYN_DROPPED) {
                    // Luong driver doc khong kip: kernel da bo phim cua ban
                    // phim that, chu go ra se thieu/lech so voi phim da bam.
                    debugLog("evdev", "SYN_DROPPED tu ban phim that fd=%d", fd);
                }
                if (ev.type == EV_KEY && grabbedKeyboard) {
                    for (Device& device : _devices) {
                        if (device.fd != fd) continue;
                        if (ev.value == 0) {
                            device.heldKeys.erase(ev.code);
                        } else {
                            device.heldKeys.insert(ev.code);
                        }
                        break;
                    }
                    handleEvent(ev);
                } else if (ev.type == EV_LED && ev.code == LED_CAPSL &&
                           grabbedKeyboard && _followCapsLed) {
                    _modifiers.setCapsLock(ev.value != 0);
                } else if (ev.type == EV_KEY && ev.value == 1 &&
                           isContextBreakKey(ev.code) && onContextBreak) {
                    onContextBreak();
                }
                continue;
            }
            // EAGAIN la het du lieu — binh thuong. Con lai (nhat la ENODEV khi
            // ban phim vua bi rut) nghia la fd nay da chet, phai go bo ngay chu
            // khong se bao "san sang" mai mai va quay vong vo tan.
            if (got < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
                break;
            }
            dead = true;
            break;
        }
        if (dead) {
            removeDevice(fd);
        } else if (pendingKeyboard) {
            tryGrabPendingDevice(fd);
        }
    }
    if (needsRescan) rescan();
    if (onDispatchState) onDispatchState(false);
}

void EvdevKeyboard::handleEvent(const struct input_event& ev) {
    // value: 0 = nha, 1 = bam, 2 = tu lap (giu phim). Coi tu lap nhu bam lai,
    // giong hanh vi go-lap ma X server/compositor van lam khi con quan ly
    // ban phim nay.
    const bool pressed = ev.value != 0;

    _modifiers.onKey(ev.code, ev.value);

    if (!onKey) return;

    // Do tre tu luc kernel nhan phim toi luc driver xu ly (evdev mac dinh dung
    // CLOCK_REALTIME). Chi ghi khi cham ro, de log khong ngap.
    if (debugLoggingEnabled() && ev.input_event_sec != 0) {
        struct timespec now {};
        clock_gettime(CLOCK_REALTIME, &now);
        const long long lagMs =
            (now.tv_sec - ev.input_event_sec) * 1000LL +
            (now.tv_nsec / 1000 - ev.input_event_usec) / 1000;
        if (lagMs >= 20) {
            debugLog("evdev", "phim %u tre %lld ms truoc khi xu ly",
                     static_cast<unsigned>(ev.code), lagMs);
        }
    }

    EvdevKeyEvent out;
    out.x11Keycode = static_cast<uint32_t>(ev.code) + kEvdevToX11;
    out.pressed = pressed;
    out.repeat = ev.value == 2;
    out.shift = _modifiers.shift();
    out.capsLock = _modifiers.capsLock();
    out.ctrl = _modifiers.ctrl();
    out.alt = _modifiers.alt();
    out.super = _modifiers.super();
    onKey(out);
}

} // namespace openkey
