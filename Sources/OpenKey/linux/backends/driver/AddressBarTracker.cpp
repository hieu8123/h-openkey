//
//  AddressBarTracker.cpp
//

#include "AddressBarTracker.h"

#include <dlfcn.h>
#include <linux/input.h>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>

namespace openkey {
namespace {

std::string lowered(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    return text;
}

// Nap libX11 luc chay, cung ly do voi XkbGroupGuard: goi cai dat khong can them
// thu vien phat trien.
class X11Probe {
public:
    using Display = void;
    using Window = unsigned long;

    bool load() {
        if (_display) return true;
        if (_tried) return false;
        _tried = true;
        const char* session = std::getenv("XDG_SESSION_TYPE");
        if (!session || std::strcmp(session, "x11") != 0) return false;
        void* lib = dlopen("libX11.so.6", RTLD_NOW | RTLD_LOCAL);
        if (!lib) return false;
        auto get = [lib](auto& fn, const char* name) {
            fn = reinterpret_cast<std::decay_t<decltype(fn)>>(dlsym(lib, name));
            return fn != nullptr;
        };
        Display* (*open)(const char*) = nullptr;
        int (*(*setErrorHandler)(int (*)(Display*, void*)))(Display*, void*) =
            nullptr;
        char* (*getDefault)(Display*, const char*, const char*) = nullptr;
        if (!get(open, "XOpenDisplay") ||
            !get(setErrorHandler, "XSetErrorHandler") ||
            !get(getDefault, "XGetDefault") ||
            !get(_internAtom, "XInternAtom") ||
            !get(_rootWindow, "XDefaultRootWindow") ||
            !get(_getProperty, "XGetWindowProperty") || !get(_free, "XFree") ||
            !get(_queryPointer, "XQueryPointer")) {
            return false;
        }
        Display* display = open(nullptr);
        if (!display) return false;
        // Cua so co the dong giua hai lan hoi. Handler mac dinh cua Xlib se tat
        // ca tien trinh khi gap BadWindow.
        setErrorHandler([](Display*, void*) { return 0; });
        if (const char* dpi = getDefault(display, "Xft", "dpi")) {
            const double value = std::atof(dpi);
            if (value >= 48) _scale = value / 96.0;
        }
        _display = display;
        return true;
    }

    double scale() const { return _scale; }

    Window activeWindow() {
        const std::string raw =
            property(_rootWindow(_display), "_NET_ACTIVE_WINDOW");
        Window window = 0;
        if (raw.size() >= sizeof(window)) {
            std::memcpy(&window, raw.data(), sizeof(window));
        }
        return window;
    }

    std::string property(Window window, const char* name) {
        unsigned long type = 0, items = 0, after = 0;
        int format = 0;
        unsigned char* data = nullptr;
        const unsigned long atom = _internAtom(_display, name, 0);
        if (_getProperty(_display, window, atom, 0, 256, 0, 0, &type, &format,
                         &items, &after, &data) != 0 ||
            !data) {
            return {};
        }
        // Xlib tra phan tu 32 bit duoi dang long.
        const size_t unit = format == 32 ? sizeof(long) : format / 8;
        std::string value(reinterpret_cast<const char*>(data), items * unit);
        _free(data);
        return value;
    }

    // Khoang cach tu mep tren phan nhin thay cua cua so toi con tro chuot.
    bool pointerOffset(Window window, int& y) {
        Window root = 0, child = 0;
        int rootX = 0, rootY = 0, x = 0;
        unsigned mask = 0;
        if (!_queryPointer(_display, window, &root, &child, &rootX, &rootY, &x,
                           &y, &mask)) {
            return false;
        }
        // Vien bong do cua cua so tu ve khung: trai, phai, tren, duoi.
        const std::string extents = property(window, "_GTK_FRAME_EXTENTS");
        if (extents.size() >= 4 * sizeof(long)) {
            long top = 0;
            std::memcpy(&top, extents.data() + 2 * sizeof(long), sizeof(top));
            y -= static_cast<int>(top);
        }
        return true;
    }

private:
    Display* _display = nullptr;
    bool _tried = false;
    double _scale = 1.0;
    unsigned long (*_internAtom)(Display*, const char*, int) = nullptr;
    Window (*_rootWindow)(Display*) = nullptr;
    int (*_getProperty)(Display*, Window, unsigned long, long, long, int,
                        unsigned long, unsigned long*, int*, unsigned long*,
                        unsigned long*, unsigned char**) = nullptr;
    int (*_free)(void*) = nullptr;
    int (*_queryPointer)(Display*, Window, Window*, Window*, int*, int*, int*,
                         int*, unsigned*) = nullptr;
};

X11Probe& probe() {
    static X11Probe instance;
    return instance;
}

} // namespace

bool isChromiumClass(const std::string& resClass) {
    const std::string name = lowered(resClass);
    for (const char* prefix : {"google-chrome", "chromium", "brave-browser",
                               "microsoft-edge", "vivaldi", "opera"}) {
        if (name.rfind(prefix, 0) == 0) return true;
    }
    return false;
}

bool isNewTabTitle(const std::string& title) {
    for (const char* prefix : {"New Tab", "New Incognito Tab", "Thẻ mới",
                               "Tab mới", "Thẻ ẩn danh mới"}) {
        if (title.rfind(prefix, 0) == 0) return true;
    }
    return false;
}

bool isToolbarOffset(int y, double scale) {
    // Chrome: dai the cao ~41, thanh cong cu ket thuc o ~80 (don vi logic).
    return y >= 36 * scale && y < 82 * scale;
}

void AddressBarTracker::onKeyPress(uint16_t code, bool ctrl, bool alt,
                                   bool super) {
    if (super) return;
    const bool opens =
        (ctrl && !alt && (code == KEY_L || code == KEY_T || code == KEY_N)) ||
        (alt && !ctrl && code == KEY_D) || (!ctrl && !alt && code == KEY_F6);
    // Ctrl+Tab, Ctrl+W, Ctrl+1..9 doi the: khong biet o nao co con tro, coi nhu
    // trong trang vi do la truong hop khong chen phim la.
    const bool leaves = code == KEY_ENTER || code == KEY_KPENTER ||
                        code == KEY_TAB || (ctrl && code == KEY_W) ||
                        (ctrl && code >= KEY_1 && code <= KEY_9);
    if (!opens && !leaves) return;
    _inAddressBar = opens;
    _pointerPending = false;
}

AddressBarState AddressBarTracker::state() {
    X11Probe& x = probe();
    if (!x.load()) return AddressBarState::Unknown;
    const X11Probe::Window window = x.activeWindow();
    if (window == 0) return AddressBarState::Unknown;

    // WM_CLASS = "instance\0class\0"
    const std::string raw = x.property(window, "WM_CLASS");
    const std::string instance = raw.c_str();
    const std::string resClass =
        instance.size() < raw.size() ? raw.c_str() + instance.size() + 1 : "";
    if (lowered(resClass).rfind("firefox", 0) == 0) return AddressBarState::Unknown;
    if (!isChromiumClass(resClass)) return AddressBarState::No;
    // Trang web cai thanh ung dung (PWA) khong co thanh dia chi.
    if (instance.rfind("crx_", 0) == 0) return AddressBarState::No;

    // O tim kiem giua trang the moi chuyen thang con tro len thanh dia chi.
    if (isNewTabTitle(x.property(window, "_NET_WM_NAME"))) {
        return AddressBarState::Yes;
    }
    int y = 0;
    if (_pointerPending && x.pointerOffset(window, y)) {
        _inAddressBar = isToolbarOffset(y, x.scale());
        _pointerPending = false;
    }
    return _inAddressBar ? AddressBarState::Yes : AddressBarState::No;
}

} // namespace openkey
