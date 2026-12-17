# Ký Authenticode cho CVNSS4.0

Bản v1.1.0 đang phát hành chưa được ký. Việc thêm công cụ vào kho mã nguồn không làm thay đổi các tệp đã tải lên. Chữ ký hợp lệ giúp xác minh nhà phát hành và tính toàn vẹn của tệp. SmartScreen, phần mềm diệt virus và quy định tệp đính kèm của Gmail vẫn hoạt động độc lập.

## Điều kiện để ký bản phát hành

Dùng máy Windows x64 dành cho phát hành, Visual Studio 2022 với công cụ C++ x86/x64, Windows SDK có SignTool, .NET Framework 4.8, Python 3 và Microsoft Defender đang hoạt động. Chạy Windows PowerShell 5.1 tại thư mục gốc của bản mã nguồn đã được rà soát.

Nhà phát hành cần chứng thư **Code Signing** còn hạn do tổ chức chứng thực được Windows tin cậy cấp. Công cụ dùng kho chứng thư cá nhân `Cert:\CurrentUser\My` của người ký. Khóa riêng có thể ở USB token hoặc HSM nếu trình điều khiển hỗ trợ Windows SignTool qua CSP/KSP. Với dịch vụ ký đám mây có giao diện riêng, cần cấu hình nhà cung cấp tương ứng. Không gửi tệp PFX, khóa riêng, mật khẩu hoặc PIN qua chat, email hoặc GitHub.

Liệt kê chứng thư ký mã trên máy ký. Lệnh này chỉ hiển thị thông tin công khai.

```powershell
Get-ChildItem Cert:\CurrentUser\My -CodeSigningCert |
    Select-Object Subject, Thumbprint, NotAfter, HasPrivateKey
```

Kiểm tra tên nhà phát hành và chọn đúng chứng thư. Nếu lệnh không trả về chứng thư thích hợp, cần hoàn tất xác minh danh tính và cấp quyền ký với nhà cung cấp trước.

## Ký và kiểm tra

```powershell
$thumb = Read-Host 'Thumbprint'
.\tools\sign-release.ps1 -Thumbprint $thumb
```

`Thumbprint` gồm 40 ký tự hex, dùng để chọn chứng thư. SignTool dùng SHA-256 cho chữ ký và dấu thời gian RFC 3161. Mặc định dùng máy chủ dấu thời gian DigiCert. Có thể chỉ định máy chủ của nhà cung cấp bằng `-TimestampUrl`.

1. Kiểm tra quyền dùng khóa, mục đích ký mã, chuỗi tin cậy và trạng thái thu hồi.
2. Với mỗi kiến trúc, biên dịch và ký `CvnssCore.dll`, xác minh chữ ký rồi nhúng đúng DLL đó khi biên dịch `CVNSS4.exe`. Ký và xác minh EXE sau cùng.
3. Tạo hai ZIP và mã SHA-256 trong thư mục tạm. Kiểm tra EXE và DLL trong gói khớp bản dựng, có đủ bốn chữ ký hợp lệ của cùng chứng thư và có dấu thời gian. Quét bằng Defender.
4. Chỉ khi toàn bộ bước trên thành công, công cụ chuyển kết quả vào `dist\signed-<id>`. Mỗi ZIP vẫn chỉ có `CVNSS4.exe` và `Huongdan.txt`. Không phát hành nội dung trong thư mục `pending-*`.

Công cụ không tự tải gói lên mạng. Trước khi đưa lên GitHub, kiểm tra tên nhà phát hành trên máy Windows độc lập và dùng phiên bản phát hành mới để phân biệt với các bản cũ. Không sửa tệp đã ký. Nếu có cảnh báo, dừng phát hành và làm theo [hướng dẫn bảo mật](SECURITY.md).

## Kiểm thử không có khóa

```powershell
.\tools\sign-release.ps1 -BuildOnly
```

Chế độ này kiểm tra hai bước biên dịch trên cả x64 và x86. GitHub Actions dùng chế độ này và xác nhận các gói chưa ký bị từ chối khi yêu cầu chữ ký. Các tệp thử không được phát hành. Máy kiểm tra công khai không cần khóa của nhà phát hành.

Tài liệu Microsoft về [SignTool](https://learn.microsoft.com/windows/win32/seccrypto/signtool) và [kiểm tra chữ ký tệp](https://learn.microsoft.com/windows/win32/seccrypto/using-signtool-to-verify-a-file-signature).
