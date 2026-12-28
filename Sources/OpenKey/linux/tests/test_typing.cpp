//
//  test_typing.cpp
//  OpenKey cho Linux — kiem thu
//
//  Bom mot chuoi phim vao core roi doi chieu voi van ban ky vong. Khong can
//  compositor, khong can man hinh.
//

#include <cstdio>
#include <map>
#include <string>

#include "AppState.h"
#include "FakeBackend.h"
#include "OpenKeyCore.h"

namespace {

int failures = 0;

uint32_t keycodeForChar(char c) {
    static const std::map<char, uint32_t> table = {
        {'a', KEY_A}, {'b', KEY_B}, {'c', KEY_C}, {'d', KEY_D}, {'e', KEY_E},
        {'f', KEY_F}, {'g', KEY_G}, {'h', KEY_H}, {'i', KEY_I}, {'j', KEY_J},
        {'k', KEY_K}, {'l', KEY_L}, {'m', KEY_M}, {'n', KEY_N}, {'o', KEY_O},
        {'p', KEY_P}, {'q', KEY_Q}, {'r', KEY_R}, {'s', KEY_S}, {'t', KEY_T},
        {'u', KEY_U}, {'v', KEY_V}, {'w', KEY_W}, {'x', KEY_X}, {'y', KEY_Y},
        {'z', KEY_Z},
        {'1', KEY_1}, {'2', KEY_2}, {'3', KEY_3}, {'4', KEY_4}, {'5', KEY_5},
        {'6', KEY_6}, {'7', KEY_7}, {'8', KEY_8}, {'9', KEY_9}, {'0', KEY_0},
        {' ', KEY_SPACE}, {'.', KEY_DOT}, {',', KEY_COMMA},
        {'[', KEY_LEFT_BRACKET}, {']', KEY_RIGHT_BRACKET},
    };
    auto it = table.find(c);
    return it == table.end() ? 0 : it->second;
}

// Go mot chuoi ky tu. Chu hoa trong `keys` nghia la giu Shift.
std::string typeKeys(const std::string& keys, int inputType, int codeTable,
                     bool capsLock = false) {
    openkey::resetAppStateToDefault();
    vInputType = inputType;
    vCodeTable = codeTable;

    openkey::FakeBackend backend;
    openkey::OpenKeyCore core(backend);
    core.attach();
    core.resetTypingState();

    for (char c : keys) {
        openkey::KeyEvent ev;
        ev.pressed = true;
        static const std::map<char, char> shifted = {
            {'!', '1'}, {'%', '5'}, {'{', '['}, {'}', ']'}};
        const auto symbol = shifted.find(c);
        ev.shift = (c >= 'A' && c <= 'Z') || symbol != shifted.end();
        ev.capsLock = capsLock;
        const char lower = symbol != shifted.end() ? symbol->second
                           : ev.shift ? static_cast<char>(c - 'A' + 'a') : c;
        ev.keycode = keycodeForChar(lower);
        if (ev.keycode == 0) {
            std::printf("  [canh bao] khong biet phim '%c'\n", c);
            continue;
        }
        backend.feed(ev);
    }
    return backend.buffer;
}

void check(const char* label, const std::string& got, const std::string& want) {
    if (got == want) {
        std::printf("  ok   %-28s -> %s\n", label, got.c_str());
    } else {
        std::printf("  FAIL %-28s -> got \"%s\", want \"%s\"\n", label, got.c_str(),
                    want.c_str());
        failures++;
    }
}

void telexTests() {
    std::printf("Telex, bang ma Unicode:\n");
    check("as", typeKeys("as", vTelex, 0), "á");
    check("dd", typeKeys("dd", vTelex, 0), "đ");
    check("vieejt", typeKeys("vieejt", vTelex, 0), "việt");
    check("tieengs", typeKeys("tieengs", vTelex, 0), "tiếng");
    check("ddaay", typeKeys("ddaay", vTelex, 0), "đây");
    // Hoi quy cho thanh dia chi Chromium: cung cum nguyen am nhung thu tu
    // phim khac nhau phai deu duoc core tinh dung, truoc khi xet tang uinput.
    check("looi", typeKeys("looi", vTelex, 0), "lôi");
    check("loio", typeKeys("loio", vTelex, 0), "lôi");
    check("looix", typeKeys("looix", vTelex, 0), "lỗi");
    // Hoi quy cho cac nguyen am kep tung hay hong trong input Chrome. Core
    // phai chi yeu cau thay chu that, khong chen ky tu dem U+202F xen giua.
    check("khoong", typeKeys("khoong", vTelex, 0), "không");
    check("khuaan", typeKeys("khuaan", vTelex, 0), "khuân");
    check("khuoon", typeKeys("khuoon", vTelex, 0), "khuôn");
    // Mac dinh la kieu dat dau cu, nen "hoaf" phai ra "hòa" chu khong phai "hoà".
    check("hoaf (kieu cu)", typeKeys("hoaf", vTelex, 0), "hòa");
    check("nhuwng", typeKeys("nhuwng", vTelex, 0), "nhưng");
    check("Vieejt Nam", typeKeys("Vieejt Nam", vTelex, 0), "Việt Nam");
    // CapsLock: chu hoa; Shift + CapsLock ra chu thuong nhu XKB.
    check("caps vieejt", typeKeys("vieejt", vTelex, 0, true), "VIỆT");
    check("caps Vieejt", typeKeys("Vieejt", vTelex, 0, true), "vIỆT");
    check("caps VIEEJT", typeKeys("VIEEJT", vTelex, 0, true), "việt");
    // CapsLock khong duoc bien dau ngoac thanh { }, nhung ơ/ư van phai hoa.
    check("caps [", typeKeys("[", vTelex, 0, true), "Ơ");
    check("caps [[", typeKeys("[[", vTelex, 0, true), "[");
    check("caps ]]", typeKeys("]]", vTelex, 0, true), "]");
    check("caps {{", typeKeys("{{", vTelex, 0, true), "{");
    check("{{", typeKeys("{{", vTelex, 0), "{");
    check("Shift giua tu", typeKeys("uwOwng", vTelex, 0), "ưƠng");
    check("caps Shift giua tu", typeKeys("uwOwng", vTelex, 0, true), "ƯơNG");
    check("Shift o phim dau", typeKeys("vieejT", vTelex, 0), "việT");
    check("caps khoong!", typeKeys("khoong!", vTelex, 0, true), "KHÔNG!");
}

void vniTests() {
    std::printf("VNI, bang ma Unicode:\n");
    check("a1", typeKeys("a1", vVNI, 0), "á");
    check("d9", typeKeys("d9", vVNI, 0), "đ");
    check("vie6t5", typeKeys("vie6t5", vVNI, 0), "việt");
    check("tie6ng1", typeKeys("tie6ng1", vVNI, 0), "tiếng");
    // Shift + so la dau cau, CapsLock bat cung khong duoc nuot thanh dau thanh.
    check("a5%", typeKeys("a5%", vVNI, 0), "ạ%");
    check("caps vie6t5", typeKeys("vie6t5", vVNI, 0, true), "VIỆT");
    check("caps a5%", typeKeys("a5%", vVNI, 0, true), "Ạ%");
    check("caps kho6ng!", typeKeys("kho6ng!", vVNI, 0, true), "KHÔNG!");
}

void modernOrthographyTest() {
    std::printf("Dat dau kieu moi:\n");
    openkey::resetAppStateToDefault();
    vUseModernOrthography = 1;

    openkey::FakeBackend backend;
    openkey::OpenKeyCore core(backend);
    core.attach();
    core.resetTypingState();
    for (char c : std::string("hoaf")) {
        openkey::KeyEvent ev;
        ev.pressed = true;
        ev.keycode = keycodeForChar(c);
        backend.feed(ev);
    }
    check("hoaf (kieu moi)", backend.buffer, "hoà");
}

void multiWordTest() {
    std::printf("Nhieu tu lien tiep:\n");
    check("hoc4 sinh (space)", typeKeys("hocj sinh", vTelex, 0), "học sinh");
    check("xoa giua chung", typeKeys("tieengs Vieejt", vTelex, 0),
          "tiếng Việt");
}

// Hoi quy: phim bo tro tung duoc nap vao engine nhu ky tu, lam hong bo dem tu
// dang go va tat luon viec xu ly cho toi khi ngat tu. Phat hien khi chay that
// tren COSMIC: bam Alt roi go thi khong ra chu nao nua.
void modifierKeyTest() {
    std::printf("Phim bo tro khong duoc lam hong bo dem:\n");
    openkey::resetAppStateToDefault();

    openkey::FakeBackend backend;
    openkey::OpenKeyCore core(backend);
    core.attach();
    core.resetTypingState();

    // Alt trai (keycode X11 64), giong dung chuoi da thay trong log that.
    openkey::KeyEvent alt;
    alt.pressed = true;
    alt.keycode = 64;
    backend.feed(alt);

    for (char c : std::string("vieejt")) {
        openkey::KeyEvent ev;
        ev.pressed = true;
        ev.keycode = keycodeForChar(c);
        backend.feed(ev);
    }
    check("Alt roi 'vieejt'", backend.buffer, "việt");
}

void mouseContextBreakTest() {
    std::printf("Click chuot phai ngat bo dem cua o nhap cu:\n");
    openkey::resetAppStateToDefault();

    openkey::FakeBackend backend;
    openkey::OpenKeyCore core(backend);
    core.attach();
    core.resetTypingState();

    for (char c : std::string("hieeu")) {
        openkey::KeyEvent ev;
        ev.pressed = true;
        ev.keycode = keycodeForChar(c);
        backend.feed(ev);
    }

    // Gia lap click sang mot o Lexical khac: van ban moi rong, con core phai
    // bo toan bo ky uc cua tu o truoc.
    backend.breakContext();
    backend.buffer.clear();
    for (char c : std::string("lee")) {
        openkey::KeyEvent ev;
        ev.pressed = true;
        ev.keycode = keycodeForChar(c);
        backend.feed(ev);
    }
    check("click roi 'lee'", backend.buffer, "lê");
}

void languageActivationTest() {
    std::printf("Chi bat tieng Viet sau khi layout san sang:\n");
    openkey::resetAppStateToDefault();
    vLanguage = 0;

    openkey::FakeBackend backend;
    openkey::OpenKeyCore core(backend);
    core.attach();
    int requests = 0;
    core.onVietnameseActivationRequested = [&requests] { requests++; };

    core.toggleLanguage();
    check("cho layout", std::to_string(vLanguage), "0");
    if (requests != 1) {
        std::printf("  FAIL phai yeu cau UI chuyen layout dung mot lan\n");
        failures++;
    }
    core.toggleLanguage();
    if (requests != 1) {
        std::printf("  FAIL khong duoc lap yeu cau khi dang cho layout\n");
        failures++;
    }
    core.completeVietnameseActivation(true);
    check("layout da san sang", std::to_string(vLanguage), "1");

    core.toggleLanguage();
    core.toggleLanguage();
    core.completeVietnameseActivation(false);
    check("layout loi giu tieng Anh", std::to_string(vLanguage), "0");
}

} // namespace

int main() {
    telexTests();
    vniTests();
    modernOrthographyTest();
    multiWordTest();
    modifierKeyTest();
    mouseContextBreakTest();
    languageActivationTest();

    if (failures == 0) {
        std::printf("\nTat ca deu dat.\n");
        return 0;
    }
    std::printf("\n%d truong hop khong dat.\n", failures);
    return 1;
}
