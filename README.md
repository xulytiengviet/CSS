# CVNSS4.0 · Bộ gõ Unicode cho Windows x64 và x86

Gõ `Tizb Vidf` để nhập **Tiếng Việt** ngay trong ô đang soạn thảo. Bộ gõ chạy dưới khay hệ thống, chỉ có một thao tác Bật/Tắt.

**Long Ngo** phát triển phần mềm bộ gõ CVNSS4.0 và phát hành mã nguồn theo [giấy phép MIT](LICENSE). © 2026 Long Ngo.

Phiên bản 1.1.0 nhúng lõi C++ vào tệp chạy. Mỗi gói ZIP chỉ gồm `CVNSS4.exe` và [`Huongdan.txt`](Huongdan.txt).

## Tải trực tiếp

> [!WARNING]
> Đã có báo cáo **“Virus detected”** khi tải cả x64 và x86. Nếu máy chặn, hãy dừng tải, giữ nguyên cách ly và xem [hướng dẫn kiểm tra cảnh báo](https://github.com/xulytiengviet/CSS/blob/main/SECURITY.md). [Microsoft Defender](https://github.com/xulytiengviet/CSS/actions/runs/50020735216) và ClamAV không phát hiện mối đe dọa trong lần quét tĩnh của dự án. Chưa xác định được nguyên nhân trên máy báo lỗi.

Gmail có thể chặn tệp EXE ngay cả khi nằm trong ZIP. Khi chia sẻ qua email, hãy gửi [trang thông tin bộ gõ](https://github.com/xulytiengviet/CSS) thay cho tệp đính kèm. [Chính sách tệp của Gmail](https://support.google.com/mail/answer/6590?hl=vi).

| Hệ điều hành | Tệp tải về |
| --- | --- |
| Windows 11 hoặc Windows 10 64-bit | **[Tải bản x64](https://raw.githubusercontent.com/xulytiengviet/CSS/main/downloads/CVNSS4-Windows-x64.zip)** |
| Windows 10 32-bit | **[Tải bản x86](https://raw.githubusercontent.com/xulytiengviet/CSS/main/downloads/CVNSS4-Windows-x86.zip)** |

Xem **Settings → System → About → System type** nếu chưa rõ máy đang chạy Windows 32-bit hay 64-bit. Chọn theo Windows, kể cả khi Office có kiến trúc khác. Cần .NET Framework 4.8.

[Thông tin bản phát hành](https://github.com/xulytiengviet/CSS/releases/latest) · [Mã kiểm tra SHA-256](https://raw.githubusercontent.com/xulytiengviet/CSS/main/downloads/SHA256SUMS.txt)

## Sử dụng

Nếu đang dùng bản cũ, mở **Task Manager** → chọn **CVNSS4.exe** → **End task** trước khi chạy bản mới. Nhấp S để Tắt vẫn giữ ứng dụng trong khay hệ thống.

1. Giải nén gói ZIP vào thư mục riêng. Bạn có thể dùng riêng `CVNSS4.exe`.
2. Chọn bàn phím **ENG (US)**, tắt bộ gõ tiếng Việt khác rồi chạy **CVNSS4.exe**.
3. Tìm biểu tượng **S** bên cạnh đồng hồ. Bấm một lần để chuyển giữa **xanh đậm (Bật)** và **xám (Tắt)**.
4. Gõ từng phím trong Notepad để thử. Backspace lùi từng phím của âm tiết đang gõ.

| Phím gõ | Kết quả |
| --- | --- |
| `Tizb Vidf` | Tiếng Việt |
| `Toiy iwy Vidf Nam.` | Tôi yêu Việt Nam. |
| `TIZB VIDF` | TIẾNG VIỆT |

Bộ gõ hoạt động ngoại tuyến, không ghi nhật ký phím và không thay đổi clipboard. **Tắt khi nhập mật khẩu**, đặc biệt trong trình duyệt hoặc ứng dụng có ô nhập tùy chỉnh. Xem [hướng dẫn đầy đủ](Huongdan.txt) và [cách gõ CVNSS4.0](https://cvnss.sourceforge.io/).

**Bản v1.1.0 hiện chưa ký Authenticode.** [Quy trình ký mã và xác minh nhà phát hành](SIGNING.md) dành cho các bản tiếp theo. Windows có thể hiển thị cảnh báo SmartScreen. Một số ứng dụng chặn SendInput hoặc chạy với quyền cao hơn có thể không nhận đủ ký tự.

## Về Chữ VN Song Song 4.0

**Chữ VN Song Song 4.0 (CVNSS4.0)** dùng 26 chữ cái La-tinh để viết tiếng Việt không dấu, rút gọn. Công trình do **Kiều Trường Lâm** và **Trần Tư Bình** đồng sáng tạo, được cấp bản quyền số **1850/2020/QTG ngày 25/3/2020**, nhằm sử dụng song song với Chữ Quốc ngữ.

Công trình kết hợp **Chữ Việt Nhanh** của Trần Tư Bình với hệ thống **18 ký hiệu dấu thay thế** của Kiều Trường Lâm.

## Biên dịch

### Visual Studio 2022 trên Windows

Cần Desktop development with C++, Windows SDK và .NET Framework 4.8. Mở **x64 Native Tools Command Prompt** hoặc **x86 Native Tools Command Prompt** tại thư mục dự án, sau đó chạy `build.cmd`. Mỗi lần chạy tạo `CVNSS4.exe` trong `bin\x64` hoặc `bin\x86`. Trình biên dịch nhúng `CvnssCore.dll` vào EXE dưới dạng tài nguyên .NET. DLL trong thư mục biên dịch chỉ dùng cho khâu tạo EXE và kiểm tra gói ZIP. Tệp `Tray.cs` quản lý WinForms NotifyIcon.

Khi mở EXE, `EmbeddedCore.cs` lưu bản sao DLL trong `%LOCALAPPDATA%\CVNSS4\<SHA-256>` nếu chưa có. Mỗi lần chạy, ứng dụng đối chiếu mã SHA-256 của bản sao với tài nguyên đã nhúng trước khi nạp bằng đường dẫn tuyệt đối. Ứng dụng không tìm DLL cạnh EXE. Có thể xóa thư mục bộ nhớ đệm sau khi đóng hẳn bộ gõ.

Tùy chọn `build.cmd cli` dùng C++/CLI để tạo một EXE. Cần C++/CLI support for v143, .NET Framework 4.8 Developer Pack và Visual C++ Runtime phù hợp. Chưa kiểm thử hai lệnh MSVC này.

### Biên dịch chéo cả hai kiến trúc

Các gói tải về được tạo bằng Zig 0.14.1 và Roslyn trong .NET SDK 8.0.408. Trên Linux, đặt `zig` và `dotnet` trong PATH. Đặt `NET48_REFS` trỏ đến thư mục `build/.NETFramework/v4.8` trong gói NuGet Microsoft.NETFramework.ReferenceAssemblies.net48 1.0.3 và `CSC_DLL` trỏ đến `sdk/8.0.408/Roslyn/bincore/csc.dll` trong thư mục cài .NET SDK. Cả hai biến cần dùng đường dẫn tuyệt đối.

```sh
bash build-cross.sh
python3 package.py
```

Sau khi có đủ hai bản dựng, `package.py` kiểm tra kiến trúc của từng tệp và đối chiếu DLL đã nhúng với bản vừa biên dịch, sau đó tạo hai gói ZIP và `SHA256SUMS.txt` trong `dist/`.

## Nguyên tắc

- `composer.h` đọc tối đa 6 phím chữ cái ASCII cho một mã, tra nhị phân trong 810 mã vần của `rimes.inc`, khôi phục âm đầu, xử lý i/y, gi, qu, chữ hoa và tìm phần cuối cần thay đổi. Không có từ điển trực tuyến. Mã chưa có vần hợp lệ giữ nguyên phím gốc. Chính sách này tránh biến đổi tiền tố đơn lẻ như w, d khi chưa gõ xong.
- `keyboard.cpp` đăng ký WH_KEYBOARD_LL và WH_MOUSE_LL trên luồng chạy WinForms khi Bật. Khi có thay đổi, SendInput gửi Backspace và ký tự Unicode dựng sẵn cho phần cuối cần sửa. Một hàng đợi nhỏ giữ đúng thứ tự khi Windows gọi lại hàm xử lý trong lúc gửi chữ. Khi Tắt, ứng dụng gỡ cả hai hook. Không đọc nội dung tài liệu.
- Nhận diện ô mật khẩu chuẩn Edit với ES_PASSWORD. Không bảo đảm phát hiện trường mật khẩu của trình duyệt hoặc ứng dụng tùy biến. Tắt trước khi nhập dữ liệu nhạy cảm. Không dùng cùng bộ gõ khác. Khi chủ động di chuyển con trỏ hoặc thay đổi tiêu điểm, bộ gõ bỏ âm tiết đang lưu.
- Bảng mã có thể ánh xạ nhiều cách đọc. Chương trình giữ chính sách mặc định của bộ chuyển đổi cho 56 nhóm đa nghĩa. Không phân tích ngữ cảnh. Tệp JavaScript và SDK không cần thiết khi chạy.

## Nguồn và kiểm thử

Tệp tham chiếu bên ngoài kho là `cvnss4_0_converter.pro.v5_0.audit_safe.js`. Mã SHA-256 khớp trường cvnss.converter_sha256 do VCorNLP | CDCABI Agent SDK trả về qua vcornlp_abi phiên bản vcornlp-agent-abi/1.

```text
8137cdf0949444f5e7cec215befc9391d768701c9dafc5f93adcf3d0e58ba708
```

Bảng sinh sẵn đã đủ để biên dịch. Để tạo lại bảng và kiểm thử đối chiếu, dùng Node.js có ICU và g++ hỗ trợ C++17. Từ thư mục nguồn trên Linux hoặc WSL, chạy các lệnh sau với đường dẫn tới tệp gốc.

```sh
node generate.cjs /path/to/cvnss4_0_converter.pro.v5_0.audit_safe.js vectors.tsv
g++ -std=c++17 -O2 -Wall -Wextra tests/check.cpp -o check
./check vectors.tsv
```

Đã chạy 23 phép tự kiểm tra của tệp gốc và đối chiếu 58.314 trường hợp gõ rồi xóa với 24 lựa chọn âm đầu (kể cả âm đầu rỗng), 810 mã vần và các kiểu viết hoa khác nhau. Tất cả đều khớp. Tập này có cả các tổ hợp không phải từ có nghĩa. Kết quả cho biết mức khớp với bộ chuyển đổi trên tập thử.

Đã chạy riêng EXE x64 trong thư mục không có DLL với Wine 10, Wine Mono 9.4 và ô Win32 Edit. Đã thử khởi động lần đầu, mở lại, chuyển đổi Unicode, viết hoa, Backspace và Bật/Tắt. Đã chạy DLL x86 trong trình giả lập Unicorn với các hàm Windows mô phỏng cho các thao tác trên. Chưa kiểm thử giao diện x86, Windows thật, Microsoft Office, trình duyệt hoặc ứng dụng nhắn tin.

Tài liệu công thức tham khảo tại [Chữ Việt Nhanh](https://chuvietnhanh.sourceforge.net/TomGonCongThucCVNSS.htm).
