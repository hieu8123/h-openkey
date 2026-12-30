# OpenKey Change Log

> Từ đây trở đi, phần Linux (`h-openkey`) đi đường riêng và **không còn theo dõi
> repo gốc** nữa. Các mục dưới mốc "H-OpenKey (Linux)" là của bản fork; phần
> lịch sử của OpenKey gốc giữ nguyên bên dưới để ghi nhận nguồn.

## H-OpenKey (Linux)

##### Version 1.3.7: (30/12/2026)

- Ô có gợi ý tự điền (ô tìm kiếm trên web, thanh địa chỉ, ô LibreOffice Calc)
  không còn thừa chữ ("hooàng" thay vì "hoàng"). Bộ gõ gõ đệm một chữ cái để xoá
  phần gợi ý, không còn đoán con trỏ đang ở thanh địa chỉ hay trong trang.
- LibreOffice Writer: không còn mất chữ có dấu ("Day la" thay vì "Đây là").
  Writer chạy Backspace bất đồng bộ nên bộ gõ nghỉ 35–60 ms giữa xoá và gõ lại.

##### Version 1.3.6: (28/12/2026)

- Nút **Cập nhật** tự tải bản mới, đối chiếu SHA-256, biên dịch, cài rồi khởi
  động lại bộ gõ, không còn mở trang GitHub. Chỉ hỏi mật khẩu một lần khi tệp hệ
  thống thay đổi; bản mới không chạy được thì tự quay lại bản đang dùng.
- Hỏi GitHub Releases mỗi khi mở bảng điều khiển và 6 giờ một lần, thay vì chỉ
  một lần lúc khởi động.
- Sửa số phiên bản: các bản 1.3.3–1.3.5 vẫn tự nhận là 1.3.2 nên luôn báo có bản
  mới. Workflow phát hành nay từ chối tag lệch với `CMakeLists.txt`.
- CapsLock và Shift: tính sẵn chữ hoa/thường thay vì tắt/bật CapsLock mỗi lần bỏ
  dấu; Shift + CapsLock ra chữ thường; CapsLock không còn tác động tới số và dấu
  câu; giữ hai phím Shift rồi nhả một bên không mất Shift; bàn phím ngắt kết nối
  khi đang giữ phím không làm kẹt Shift.
- Chrome: không chèn dấu cách đệm vào ô nhập trên trang web nữa; chỉ thanh địa
  chỉ dùng Shift + Left để xoá cả phần gợi ý.
- Dolphin/Konsole và ứng dụng Qt: không còn đảo thứ tự chữ có dấu ("bngỗ") do chế
  độ đồng bộ của IBus.
- Nhật ký gỡ lỗi được giữ qua lần khởi động lại; nhận lại bàn phím không dây sau
  khi máy ngủ.

##### Version 1.3.2: (24/08/2026)

- Khôi phục `xkb:custom` khi GNOME làm mất H-OpenKey Layout khỏi danh sách
  nguồn nhập sau khi đăng nhập lại. Runtime xác nhận symbols hệ thống trước,
  chỉ bổ sung source còn thiếu, giữ nguyên US/IBus và các bộ gõ khác, rồi mới
  bật tiếng Việt; có kiểm thử cho danh sách rỗng, danh sách hỗn hợp và chống
  thêm trùng.
- Thêm kiểm tra bản phát hành Linux mới từ GitHub Releases. Bảng điều khiển và
  menu khay hiển thị phiên bản hiện tại, thông báo khi có bản mới và mở đúng
  trang tải HTTPS khi người dùng chủ động bấm cập nhật; không tự chạy installer
  hoặc lệnh cần quyền quản trị.
- Thêm trang giới thiệu GitHub Pages gọn nhẹ với ảnh chụp thật của ứng dụng,
  hướng dẫn cài một lệnh và phạm vi hỗ trợ GNOME Wayland / US QWERTY.

##### Version 1.3.1: (23/08/2026)

- Sửa lỗi đổi ô nhập bằng thao tác tap-to-click trên touchpad nhưng bộ đệm từ
  cũ không được ngắt. Driver nay giữ và nhận `BTN_TOUCH` bên cạnh nút chuột,
  nên lần gõ đầu trong ô mới không còn bị ghép với nội dung của ô trước.
- Bỏ workaround chèn rồi xoá ký tự đệm U+202F trước mỗi lần thay chữ. Driver
  trực tiếp đã bảo đảm Backspace và ký tự thay thế đi cùng một hàng sự kiện;
  ký tự đệm chỉ tạo thêm các lần `beforeinput`/`input`, khiến Chrome và những ô
  do JavaScript quản lý đôi lúc khôi phục giá trị cũ hoặc nuốt mất chữ.
- Bỏ công tắc “Sửa lỗi gợi ý của trình duyệt” không còn phù hợp với driver trực
  tiếp. Cấu hình cũ vẫn đọc an toàn nhưng trường này được bỏ qua và sẽ biến mất
  ở lần lưu cấu hình tiếp theo.
- Thêm kiểm thử hồi quy cho `khoong → không`, `khuaan → khuân`,
  `khuoon → khuôn` và cho thao tác ngắt ngữ cảnh bằng `BTN_TOUCH`.

##### Version 1.3.0: (16/08/2026)

- Đổi tên hiển thị của nguồn `xkb:custom` từ “A user-defined custom Layout”
  thành **H-OpenKey Layout**, mã ngắn **HOK**, trong metadata XKB mà GNOME đọc.
  ID nội bộ vẫn giữ nguyên để Mutter nhận layout ổn định; trình gỡ cài đặt hoàn
  nguyên nhãn mặc định nếu metadata chưa bị thành phần khác thay đổi.
- Khi bật lại tiếng Việt trên GNOME, H-OpenKey tự chuyển nguồn hiện tại về
  `xkb:custom` rồi mới bật engine. Nếu `gsettings` thất bại hoặc nguồn bị thiếu,
  ứng dụng giữ chế độ tiếng Anh và cảnh báo ở khay, không phát carrier Unicode
  bằng keymap Mozc/IBus rồi nuốt chữ. Đã xoá parser `uint32 current` không còn
  được runtime sử dụng.
- Ẩn các công tắc Smart Switch, nhớ bảng mã theo ứng dụng và tự nhận bố cục khác
  trên driver trực tiếp vì backend không cung cấp app-id/focus; không còn tuỳ
  chọn bật được nhưng không có tác dụng.
- Nếu thiết bị vẫn báo có phím giữ sau ba giây, khay hiển thị cảnh báo bàn phím
  chưa được grab. Trạng thái được đẩy theo sự kiện trên fd pending, không polling
  hoặc quét lại `/dev/input`.
- Khi ring buffer chẩn đoán đầy, logger đếm riêng bản ghi rơi cho file và stderr,
  rồi ghi marker `[dropped N]` từ luồng flusher; đường gõ vẫn không chờ I/O.
- Cho phép H-OpenKey chạy song song với IBus, Fcitx và các engine tiếng Nhật,
  tiếng Hàn. Ứng dụng và trình cài đặt không còn dừng tiến trình, vô hiệu hoá
  autostart hay xoá biến môi trường của bộ gõ khác; danh sách nguồn nhập GNOME
  được giữ nguyên và chỉ bổ sung `xkb:custom` nếu còn thiếu.
- Thêm watchdog độc lập cho đường `evdev → uinput`: nếu luồng dispatch treo quá
  hai giây hoặc đầu ra uinput lỗi, tiến trình chủ động abort để kernel trả grab;
  unit systemd còn giám sát từ bên ngoài để xử lý cả trường hợp process bị đóng
  băng hoàn toàn.
- Sửa trường hợp gợi ý tự động của thanh địa chỉ Chrome nuốt Backspace đầu tiên
  khi chuỗi Telex chỉ cần xoá một ký tự, bằng cùng tín hiệu xoá gợi ý mà OpenKey
  trên Windows/macOS sử dụng; không thêm timer vào đường gõ.
- Tách ghi file chẩn đoán khỏi `OPENKEY_DEBUG` và chuyển toàn bộ I/O sang luồng
  flusher riêng. Đường gõ chỉ đẩy vào ring buffer RAM; file có quyền `0600` và
  được drain khi người dùng dừng ghi.
- Tự chuyển driver sang pass-through khi logind/GNOME báo phiên bị khoá, để
  Telex/VNI không sửa mật khẩu trên màn hình khoá; bộ đệm được reset ở luồng
  evdev thay vì gọi core đồng thời từ DBus.
- Bàn phím đang giữ phím lúc service khởi động được theo dõi bằng chính fd evdev
  chưa grab. Sự kiện nhả cuối cùng kích hoạt grab, không cần restart, hotplug hay
  quét thiết bị theo timer.
- Bỏ heuristic tự reset từ sau bốn giây không gõ. Dừng lại để suy nghĩ không còn
  làm phím dấu kế tiếp mất tác dụng; ngữ cảnh được reset bằng click, phím điều
  hướng/ngắt từ và tín hiệu khoá phiên thực tế.
- Trình cài đặt không còn thêm tài khoản vào nhóm `input`, không tự tải nhánh
  `master` khi release thiếu source asset, và hỏi rõ trước khi thêm H-OpenKey
  Layout dựa trên US. Việc tích hợp tự động ngoài GNOME và layout ngoài US được
  ghi là chưa hỗ trợ thay vì quảng cáo quá phạm vi.
- Khoá single-instance dùng `QLockFile` nguyên tử trước khi xoá socket IPC; hai
  tiến trình khởi động cùng lúc không còn có thể xoá socket của nhau rồi cùng
  grab và nhân đôi phím.

- Thêm driver trực tiếp `evdev → OpenKeyCore → uinput`. Backspace và ký tự thay
  thế đi qua cùng một bàn phím ảo nên không cần preedit, giao thức chèn văn bản
  hay khoảng chờ khi sửa dấu.
- Thêm layout `xkb:custom` chứa đủ 142 ký tự tiếng Việt dựng sẵn và tổ hợp;
  có kiểm thử biên dịch layout thật bằng libxkbcommon.
- Sửa lỗi Chrome/XWayland nhận Backspace nhưng nuốt ký tự tiếng Việt do layout
  cũ dùng mã evdev 352–398, tương ứng XKB keycode 360–406 trong khi X11 chỉ nhận
  tới 255. Layout mới chỉ dành riêng hai mã modifier dưới giới hạn X11, rồi dùng
  level 3–8 của 24 phím chữ làm carrier; không thêm timer hay độ trễ khi gõ.
- Sửa lỗi restart driver giữa lúc đang giữ phím làm lần nhấn đi từ bàn phím
  thật nhưng lần nhả đi từ uinput. Mutter giữ phím cũ ở trạng thái nhấn và tự
  lặp liên tục, gây lag theo đợt hoặc làm Backspace mất tác dụng. Driver nay chỉ
  grab từng bàn phím sau khi thiết bị đó đã nhả hết phím; không thêm delay trên
  đường gõ.
- Sửa lỗi từ đang gõ ở ô cũ còn nằm trong bộ đệm khi bấm sang ô nhập mới. Driver
  quan sát nút chuột mà không grab chuột và ngắt ngữ cảnh ngay khi bấm, tránh
  lần gõ đầu trong Facebook/Lexical bị ghép với chữ của ô trước rồi xoá, chèn
  lại thành một cụm lớn.
- Bàn phím uinput nay chỉ khai báo mã bàn phím, không còn khai báo nhầm dải nút
  chuột, joystick và gamepad. Driver cũng loại chính bàn phím ảo của mình khỏi
  nhánh quan sát con trỏ, tránh vòng tự đánh thức và phân loại thiết bị lai trong
  libinput/Mutter.
- Giảm độ trễ cảm nhận sau khi thêm nhận biết click: dùng event mask của evdev
  để kernel chỉ chuyển nút bấm, không đẩy toàn bộ chuyển động chuột/touchpad vào
  hàng đợi bàn phím. Đường gõ chạy trên một luồng `epoll_wait` riêng, tách khỏi
  Qt/tray/DBus; hotplug dùng `inotify`, không còn quét `/dev/input` theo timer.
- Sửa lỗi giữ hoặc gõ nhanh một phím có thể sinh chuỗi như `aaaaaa`: compositor
  từng tự lặp từ key-down trong lúc driver lại chuyển tiếp cả `EV_KEY value=2`.
  Phím thường nay được phát thành tap hoàn chỉnh và chỉ repeat theo một nguồn.
- Chỉ giữ một cơ chế chạy duy nhất là driver trực tiếp. Đã xoá mã nguồn và phụ
  thuộc của các backend IBus, Wayland input-method-v2 và X11/XTEST; cấu hình cũ
  được tự nâng cấp sang `driver`, không còn tự động rơi sang backend khác.
- Sửa lỗi khởi động do đọc `gsettings current` là `32` thay vì `0` từ chuỗi
  `uint32 0`; bổ sung kiểm thử hồi quy cho đúng định dạng GNOME trả về.
- Sửa lỗi mất toàn bộ nguyên âm có dấu do chỉ cài tệp symbols nhưng chưa đăng
  ký layout trong `rules/evdev.xml`: GNOME âm thầm dùng layout US, nhận
  Backspace nhưng bỏ keycode Unicode thành `NoSymbol`. Driver nay từ chối chạy
  trong phiên GNOME chưa nạp rules mới và yêu cầu đăng xuất, đăng nhập lại.
- Cài thêm symbols vào XKB root hệ thống: kiểm tra sau đăng nhập cho thấy GNOME
  Shell 46 nhận đăng ký H-OpenKey trong HOME nhưng Mutter vẫn tạo keymap `us` và
  không có các mã `<I361>...`. Trình gỡ cài đặt chỉ xoá tệp hệ thống có chữ ký
  do chính H-OpenKey sinh ra.
- Dùng tên layout chuẩn `xkb:custom` đã có sẵn trong xkeyboard-config, thay cho
  tên tự đăng ký `xkb:hopenkey` mà Mutter có thể âm thầm trả về US. Không sửa
  `evdev.xml` do distro quản lý và không ghi đè symbols `custom` của người dùng.
- Trình cài đặt thêm quy tắc udev cho `/dev/input` và `/dev/uinput`, cài layout
  H-OpenKey, chọn nguồn nhập đó và chỉ cài các phụ thuộc còn thực sự sử dụng.
- Thêm công tắc khởi động cùng phiên đăng nhập trong tab Hệ thống. Khi có
  fcitx/fcitx5, ứng dụng yêu cầu xác nhận: đồng ý thì dừng và vô hiệu hoá cơ chế
  tự khởi động của bộ gõ kia; từ chối thì H-OpenKey tự tắt cơ chế khởi động cùng
  phiên và thoát, không cho phép hai bộ gõ chạy đồng thời.

##### Version 1.2.1: (04/08/2026)

**Chọn nhầm backend không còn làm kẹt cứng ứng dụng.**

Cấu hình chỉ định rõ một backend mà backend đó không dùng được thì OpenKey thoát
luôn. Nghe thì hợp lý, nhưng bảng điều khiển lại là chỗ *duy nhất* đổi được lựa
chọn đó — ứng dụng không chạy thì không mở được bảng điều khiển, nên người dùng
kẹt cứng, không có đường nào tự sửa. Gặp thật trên Zorin OS phiên Wayland: chọn
backend `wayland`, Mutter không cấp `zwp_input_method_manager_v2`, thế là hỏng.

Nay khi backend được chỉ định không dùng được, bộ gõ rơi xuống “Tự động” và vẫn
khởi động. Việc rơi xuống **không im lặng**: hiện hộp thoại nói rõ backend nào
hỏng, vì sao, đang chạy bằng backend gì; đồng thời đặt lại cấu hình về “Tự động”
để bảng điều khiển hiển thị đúng thứ đang chạy. Nếu không backend nào dùng được
thì vẫn báo lỗi và dừng như cũ — lúc đó có mở bảng điều khiển cũng không cứu được.

**Thông báo lỗi nay là tiếng Việt có dấu**, thay vì không dấu như trước.

Kèm theo: README ghi nhận tình trạng GNOME/Mutter đã kiểm chứng trên máy thật.

##### Version 1.2: (04/08/2026)

**Backend X11 viết lại: chặn phím ở tầng kernel, hết mất chữ khi gõ nhanh.**

XRecord chỉ *quan sát* được phím chứ không chặn được, nên phím gốc luôn tới ứng
dụng trước rồi bộ gõ mới chạy theo sửa — race condition là không tránh khỏi. Nay chặn
thẳng ở kernel bằng `EVIOCGRAB`, phím gốc không còn lọt ra ngoài. Cần tài khoản
thuộc nhóm `input`; script cài tự lo.

Sáu lỗi tìm được và sửa, tất cả đều đo bằng `xev` chứ không đoán:

- **Mất chữ khi gõ nhanh.** Gõ nhanh là gõ gối đầu — phím trước chưa nhả thì phím
  sau đã bấm. Lúc bộ gõ bơm lại chính phím đó để xuất chữ, X thấy phím *đang bấm*
  nên lọc bỏ lệnh bấm, chỉ release lọt qua và ký tự biến mất. Đo được: lần hỏng
  chỉ có `R kc=38`, không hề có `P kc=38`. Sửa: nhả phím đó ra trước khi bơm.
  Kết quả đo lại — trước: `của của củ củ của củ`, sau: mất 0 ký tự.
- **Keysym Latin-1 sai chuẩn.** `â` gán bằng `0x010000E2` thay vì `0x00E2`; nhiều
  ứng dụng không đổi ngược ra ký tự nên bỏ qua luôn — kéo theo cả họ `ấ ầ ẩ ẫ ậ`.
- **Đổi bảng phím ngay trước mỗi ký tự.** Ứng dụng tra chữ bằng bản sao keymap
  riêng, chỉ cập nhật khi xử lý tới `MappingNotify`; gõ nhanh thì phím tới trước
  thông báo đó. Nay gán sẵn 237 ký tự một lần lúc khởi động.
- **Rò rỉ keycode khi thoát.** Không trả lại keycode đã mượn, nên mỗi lần chạy
  lại mất dần cho tới khi cạn sạch và không khởi động được nữa.
- **Bàn phím rời/không dây rớt kết nối.** Node thiết bị cũ bị xoá nhưng fd chết
  vẫn nằm trong epoll → quay vòng 100% CPU; bàn phím hiện lại dưới node mới thì
  không được chặn nên mất hẳn tiếng Việt. Nay dọn fd chết và quét lại mỗi giây.
- **X tự lặp phím** sinh ký tự mà engine không biết, làm lệch bộ đệm đếm xoá.

Ba lỗi nữa quanh việc chuyển tiếng Việt / tiếng Anh:

- **`Ctrl+Shift` làm kẹt Shift.** Phím tắt chỉ gồm phím bổ trợ được kích hoạt lúc
  *nhả* phím, và engine nuốt đúng lần nhả đó. Trước đây XRecord không chặn được
  phím nên nuốt cũng vô hại; nay chặn thật nên lệnh bấm đã gửi mà lệnh nhả không
  tới X — X tưởng Shift bị giữ mãi, gõ tiếp ra chữ hoa và loạn phím tắt. Nay phím
  bổ trợ luôn được chuyển tiếp bất kể engine phán gì.
- **Phím tắt đổi chế độ nhưng giao diện không biết.** Chế độ đã đổi thật nhưng
  biểu tượng khay đứng im nên tưởng phím tắt hỏng. Đường bấm bằng chuột tự vẽ lại
  nên không dính; nay `toggleLanguage()` tự báo cho giao diện.
- **Smart Switch Key không chạy trên X11.** Backend khai `hasAppId = true` nhưng
  chưa bao giờ báo cửa sổ focus đổi, nên tính năng nhớ chế độ theo ứng dụng nằm
  im và bộ đệm gõ không được xoá khi đổi ứng dụng (gõ tiếp ở ứng dụng mới sẽ xoá
  sai số ký tự). Nay tự hỏi cửa sổ đang focus mỗi ~150ms.

- **Chế độ tiếng Anh chưa bao giờ có tác dụng.** `Engine.h` chỉ *khai báo*
  `vLanguage` chứ engine không đọc nó — việc chặn lại là phần của tầng nền tảng.
  Bản macOS (`OpenKey.mm:672`) và Windows (`OpenKey.cpp:565`) đều có bước
  `if (vLanguage == 0)`, riêng bản Linux thiếu hẳn, nên chuyển sang tiếng Anh chỉ
  đổi biểu tượng còn chữ vẫn bị bỏ dấu. Nay ở chế độ tiếng Anh chỉ xử lý gõ tắt
  (nếu bật), còn lại chuyển tiếp nguyên phím.

Đổi: phím tắt mặc định thành **Ctrl + Shift** (chỉ phím bổ trợ) cho khớp README;
trước đó code để `Alt + Z` trong khi tài liệu ghi `Ctrl + Shift`.

Thêm: nút **bắt đầu/dừng ghi nhật ký** trong tab Hệ thống, ghi ra
`~/.local/share/h-openkey/debug.log` để gửi kèm khi báo lỗi.

##### Version 1.1: (28/07/2026)

**Sửa lỗi không gõ được trong ô chat Facebook và một số ô nhập trên web.**

Nguyên nhân: chữ đi ra bằng **hai đường** khác nhau — phím ảo (BackSpace, chuyển
tiếp phím) và text-input (`commit_string`). Trong cùng một đường thì thứ tự được
bảo đảm, nhưng giữa hai đường thì không. Các bộ soạn thảo giàu định dạng trên web
(ô chat Facebook dùng Lexical, và Draft.js/ProseMirror) tự dựng lại nội dung theo
mô hình riêng, nên khi hai đường đến lệch nhau thì **một trong hai bị nuốt mất**,
và không đoán trước được bên nào. Đo được cả hai chiều trong cùng ô chat đó:

```
mất phần xoá:   "ting vie" + (xoá 1, chèn "ê")  →  "ting vieê"
mất phần chèn:  "tie"      + (xoá 1, chèn "ê")  →  "ti"
```

Sửa:

- Mọi thao tác xuất chữ đi qua **một hàng đợi FIFO duy nhất**, không còn chỗ nào
  gửi thẳng ra ngoài hàng đợi. Trong cùng một đường thì chạy liền, chỉ khi **đổi
  đường** mới chờ ứng dụng báo đã xử lý xong (`surrounding_text`). Có hạn chót
  60 ms để không bao giờ kẹt nếu ứng dụng im lặng.
- Với họ Chromium, **ký tự thường cũng đi đường text-input** — không phải vì
  đường phím hỏng, mà để khỏi phải đổi đường; gõ một chữ có dấu vì thế chỉ còn
  một lần chờ thay vì hai, đỡ giật khi gõ nhanh.
- **Firefox** đi đường bàn phím ảo, là cấu hình đo được là đúng với nó.
- VS Code, terminal và các ứng dụng khác **giữ nguyên** cơ chế cũ, không chờ.

##### Version 1.0: (07/2026)
- Bộ gõ tiếng Việt native trên Wayland qua `zwp_input_method_v2`.
- Bảng điều khiển Qt6, bảng gõ tắt, công cụ chuyển mã, tuỳ chọn phím chuyển chế độ.
- Smart Switch Key theo ứng dụng đang focus.
- Backend X11 (XRecord + XTEST).
- Script cài một lệnh, đóng gói bản phát hành, chạy cùng phiên đăng nhập.

---

## OpenKey gốc (macOS / Windows)

##### Version 1.2 RC5: (26/08/2019)
- Sửa lỗi không gõ được chữ "quởn".
- Không kiểm tra chính tả khi sử dụng dấu "[ ] { }".

##### Version 1.2 RC4: (24/08/2019)
- Bảng gõ tắt tiện lợi hơn, thêm tính năng Sửa từ.
- Cải thiện khả năng bỏ dấu, tốc độ nhanh hơn.
- Tự phục hồi dấu câu khi xóa ký tự (chữ “tuỳa” xóa “a” sẽ thành “tùy”,… )
- Sửa lỗi không gõ được từ “quét” khi bật chức năng tự phục hồi phím.
- Sửa lỗi ư và ơ khi gõ font Palatino trong MS Word.
- Sửa lỗi bảng mã VNI khi xóa ký tự, không thể gõ tiếng việt tiếp.

##### Version 1.2 RC3: (16/08/2019)
- Không gõ được "dui9, duoi96".
- Không gõ được "tuyps".

##### Version 1.2 RC2: (15/08/2019)
- Sửa lỗi không gõ được d i e u 9 6.
- Sửa lỗi không gõ tắt được khi dùng chế độ tiếng Anh với từ bắt đầu bằng.
- Sửa lỗi tự nhảy dấu khi gõ sai.
- Thêm thông tin phiên bản trong bảng giới thiệu.

##### Version 1.2 RC1: (13/08/2019)
- Chuyển chế độ thông minh: Bạn đang dùng chế độ gõ Tiếng Việt trên ứng dụng A, bạn chuyển qua ứng dụng B trước đó bạn dùng chế độ gõ Tiếng Anh, OpenKey sẽ tự động chuyển qua chế độ gõ Tiếng Anh cho bạn, khi bạn quay lại ứng dụng A, OpenKey tất nhiên sẽ chuyển lại chế độ gõ tiếng Việt, rất cơ động.
- Viết Hoa chữ cái đầu câu: Khi gõ văn bản dài, đôi khi bạn quên ghi hoa chữ cái đầu câu khi kết thúc một câu hoặc khi xuống hàng, tính năng này sẽ tự ghi hoa chữ cái đầu câu cho bạn, thật tuyệt vời.
Khôi phục phím với từ sai: hỗ trợ thêm các dấu ngắt câu như dấu chấm, phẩy,...
Sửa vài lỗi nho nhỏ khác.

##### Version 1.1 RC: (12/08/2019)
- Chế độ “Gửi từng phím”: OpenKey bản mới (1.1) mặc định dùng kỹ thuật mới gửi dữ liệu 1 lần thay vì gửi nhiều lần cho chuỗi ký tự, nên nếu có ứng dụng nào không tương thích, hãy bật tính năng này lên, mặc định thì nên tắt vì kỹ thuật mới sẽ chạy nhanh hơn.
- Phục hồi phím với từ sai.
- Nâng cao khả năng check chính tả.
- Sửa lỗi thanh địa chỉ trình duyệt (on/off).
- Bỏ tính năng "cho phép bỏ dấu tự do".
- Gõ tắt: bao gồm bật/tắt, bảng soạn các từ gõ tắt, hỗ trợ ký tự bất kỳ, bảng mã bất kỳ. Khi soạn thảo các từ gõ tắt, bạn phải nhập ở bảng mã Unicode dựng sẵn.
- Gõ tắt ngay khi trong chế độ gõ tiếng Anh (on/off).
- Sửa lỗi trên một số phần mềm.

##### Version 1.0.20: (06/08/2019)
- Sửa lỗi phím tắt chuyển chế độ, phím tắt của ứng dụng khác vẫn hoạt động nếu bị trùng.
- Cho phép gõ “Đ” ngay sau phụ âm.
- Không hiện Icon trên thanh Dock mục recent app.
- Sửa lỗi “oăc” ra “ooạc” trong kiểu gõ VNI.
- Sửa vài lỗi nhỏ xíu khác.

##### Version 1.0.19: (04/08/2019)
- Sửa lỗi không gõ được chữ “gì” khi dùng bỏ dấu kiểu cũ.
- Sửa lỗi không gõ được Unicode tổ hợp trên ứng dụng Stickies.
- Sửa lỗi gõ các âm "oong, ooc".

##### Version 1.0.18: (01/08/2019)
- Không sử dụng w -> ư trong Simple Telex.
- Bật tắt kêu beep khi chuyển chế độ.
- Thêm phím chuyển Shift, giờ có thể sử dụng Ctrl + Shift hoặc Command + Shift.
- Sửa vài lỗi khác.
- Hỗ trợ cho macOS bản cũ.

##### Version 1.0.17: (31/07/2019)
- Add Simple Telex mode.
- Black/White icon on menu bar.
- Space and back key improved.
- Modern orthography.
- Custom switch key.
- Quick telex (cc=ch, gg=gi, kk=kh, nn=ng, qq=qu, pp=ph, tt=th).
- Support TextWrangler.

##### Version 1.0.14: (09/04/2019)
- Add case "uýt".
- Improve typing English in Vietnamese mode.

##### Version 1.0.11: (27/02/2019)
- Add case "chú thòong", "gòong".

##### Version 1.0.10: (26/02/2019)
- Fix case "duocd".

##### Version 1.0.9: (22/02/2019)
- Fix incorrect word when switch language without pressing Space key.

##### Version 1.0.8: (19/02/2019)
- Switch key: Control + Command + Space  --> Control + Z

##### Version 1.0.7: (15/02/2019)
- Fix case "duongd".
- Fix end consonant "t".

##### Version 1.0.6: (15/02/2019)
- Fix case "quatw".

##### Version 1.0.5: (13/02/2019)
- Spelling enhanced.
- Correct 1x menu icon.

##### Version 1.0.3: (11/02/2019)
- Fix auto correct on Chrome.

##### Version 1.0: (11/02/2019)
- First release.



# OpenKey lịch sử

##### Version 1.0.17: (31/07/2019)
- Thêm chế độ Simple Telex.
- Icon trắng đen trên menu bar.
- Lỡ bấm phím Space, xoá space vẫn có thể bỏ dấu.
- Bỏ dấu kiểu cũ/mới: òa, úy | oà, uý.
- Tuỳ chọn phím chuyển.
- Gõ nhanh (cc=ch, gg=gi, kk=kh, nn=ng, qq=qu, pp=ph, tt=th).
- Hỗ trợ TextWrangler.

##### Version 1.0.11: (27/02/2019)
- Thêm trường hợp "chú thòong", "gòong".

##### Version 1.0.10: (26/02/2019)
- Sửa lỗi "duocd".

##### Version 1.0.9: (22/02/2019)
- Sửa lỗi từ sai khi đổi chế độ mà không bấm phím Space.

##### Version 1.0.8: (19/02/2019)
- Phím chuyển: Control + Command + Space  --> Control + Z

##### Version 1.0.7: (15/02/2019)
- Sửa lỗi "duongd".
- Sửa lỗi phụ âm cuối "t".

##### Version 1.0.6: (15/02/2019)
- Sửa lỗi "quatw".

##### Version 1.0.5: (13/02/2019)
- Nâng cao chính tả.
- Sửa icon cho màn hình non-retina.

##### Version 1.0.3: (11/02/2019)
- Sửa lỗi thanh địa chỉ trên Chrome.

##### Version 1.0: (11/02/2019)
- Phát hành lần đầu.
