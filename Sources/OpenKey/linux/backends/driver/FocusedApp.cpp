//
//  FocusedApp.cpp
//

#include "FocusedApp.h"

#include <dlfcn.h>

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
        if (!get(open, "XOpenDisplay") ||
            !get(setErrorHandler, "XSetErrorHandler") ||
            !get(_internAtom, "XInternAtom") ||
            !get(_rootWindow, "XDefaultRootWindow") ||
            !get(_getProperty, "XGetWindowProperty") || !get(_free, "XFree")) {
            return false;
        }
        Display* display = open(nullptr);
        if (!display) return false;
        // Cua so co the dong giua hai lan hoi. Handler mac dinh cua Xlib se tat
        // ca tien trinh khi gap BadWindow.
        setErrorHandler([](Display*, void*) { return 0; });
        _display = display;
        return true;
    }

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

private:
    Display* _display = nullptr;
    bool _tried = false;
    unsigned long (*_internAtom)(Display*, const char*, int) = nullptr;
    Window (*_rootWindow)(Display*) = nullptr;
    int (*_getProperty)(Display*, Window, unsigned long, long, long, int,
                        unsigned long, unsigned long*, int*, unsigned long*,
                        unsigned long*, unsigned char**) = nullptr;
    int (*_free)(void*) = nullptr;
};

X11Probe& probe() {
    static X11Probe instance;
    return instance;
}

} // namespace

ReplacePolicy replacePolicyForClass(const std::string& resClass) {
    const std::string name = lowered(resClass);
    ReplacePolicy policy;
    for (const char* prefix :
         {"google-chrome", "chromium", "brave-browser", "microsoft-edge",
          "vivaldi", "opera", "firefox", "librewolf", "libreoffice-calc"}) {
        if (name.rfind(prefix, 0) == 0) policy.padSuggestion = true;
    }
    policy.waitAfterDelete = name.rfind("libreoffice", 0) == 0 &&
                             name.rfind("libreoffice-calc", 0) != 0;
    return policy;
}

ReplacePolicy focusedReplacePolicy() {
    const ReplacePolicy unknown{true, false};
    X11Probe& x = probe();
    if (!x.load()) return unknown;
    const X11Probe::Window window = x.activeWindow();
    if (window == 0) return unknown;
    // WM_CLASS = "instance\0class\0"
    const std::string raw = x.property(window, "WM_CLASS");
    const size_t split = raw.find('\0');
    if (split == std::string::npos) return unknown;
    return replacePolicyForClass(raw.c_str() + split + 1);
}

} // namespace openkey
