# Khi CVNSS4 bị chặn lúc tải xuống

Nếu trình duyệt hiện **“Couldn't download – Virus detected”**, hãy dừng tải và giữ nguyên cách ly. Không tắt phần mềm bảo vệ, thêm ngoại lệ hoặc khôi phục tệp bị chặn để thử chạy. Thông báo trên trình duyệt chưa cho biết tên mối đe dọa hoặc công cụ phát hiện.

## Xác định nguồn cảnh báo

1. Mở **Windows Security → Virus & threat protection → Protection history**. Tìm mục đúng thời điểm tải xuống và mở chi tiết. Nếu máy dùng phần mềm bảo mật khác, hãy xem nhật ký của phần mềm đó.
2. Ghi tên sản phẩm, tên mối đe dọa, thời điểm, phiên bản bộ gõ và tên tệp bị phát hiện (ZIP, EXE hay DLL). Nếu chia sẻ ảnh, hãy che tên tài khoản, đường dẫn cá nhân và mã phiên. Không đăng tệp cách ly hoặc dữ liệu cá nhân lên GitHub.
3. Nếu không có sự kiện tương ứng, lưu nguyên thông báo của trình duyệt, Gmail, Drive hoặc hệ thống bảo mật của cơ quan. Không tự kết luận đó là cảnh báo nhầm.
4. Nếu xác định Microsoft Defender là nơi phát hiện, nhà phát triển có thể [gửi bản phát hành gốc cho Microsoft kiểm tra](https://www.microsoft.com/en-us/wdsi/filesubmission). Nếu công cụ khác phát hiện, cần gửi đúng nhà cung cấp đó. Không cần lấy tệp ra khỏi vùng cách ly.

Thông báo về nhà phát hành chưa xác minh, chặn tệp đính kèm và phát hiện virus là các trường hợp khác nhau. [Gmail chặn một số loại tệp](https://support.google.com/mail/answer/6590?hl=vi), bao gồm EXE trong ZIP. Khi trao đổi qua thư, có thể chia sẻ [trang dự án](https://github.com/xulytiengviet/CSS) để người nhận đọc thông tin kiểm tra. Nếu có cảnh báo bảo mật, không tiếp tục tải hoặc chạy.

## Kết quả kiểm tra phiên bản 1.1.0

Mã nguồn tại [v1.1.0](https://github.com/xulytiengviet/CSS/tree/v1.1.0) được biên dịch lại bằng quy trình trong README. Hai EXE khớp từng byte với các tệp trong hai gói đã phát hành. Cả EXE và DLL của hai kiến trúc đều chưa ký Authenticode.

- [Microsoft Defender trên Windows Server 2022](https://github.com/xulytiengviet/CSS/actions/runs/50020735216), động cơ 1.1.26110.10, bộ nhận diện 1.467.37.0, không báo mối đe dọa khi quét thư mục chứa sáu tệp.
- ClamAV 1.5.5, cơ sở dữ liệu 28210, quét riêng hai ZIP, hai EXE và hai DLL. Kết quả 0/6 tệp bị phát hiện.

Đây là kiểm tra tệp tĩnh. Không chạy bộ gõ trong bước quét. Các kết quả này không bảo đảm rằng mọi máy sẽ cho phép tải hoặc rằng mọi hành vi khi chạy đều an toàn. Khớp SHA-256 giúp xác minh đúng tệp được kiểm tra. Chưa xác định được nguồn cảnh báo trên máy đã báo lỗi.

| Tệp | SHA-256 |
| --- | --- |
| CVNSS4-Windows-x64.zip | `cb4a3c46f281f3377589fc9cac72489ca268ed90d3b0675e0ff03ab1f53a9190` |
| x64/CVNSS4.exe | `f3d7f63f97df6df5d3392031cb7465173cc89d11f6549ee1fd636ce1f608a01a` |
| x64/CvnssCore.dll | `47ff1adf086e442791f0810d5b98494e1adb309dfeb93afe8c7ff2eb4882f04e` |
| CVNSS4-Windows-x86.zip | `3c87ec236a9305b34f13e81be05d2ea40a40fef2119e5e888cc33144c9acd125` |
| x86/CVNSS4.exe | `cea2759dd0acb78e51fd869dd394d9fb8212d36c620ec13ebab76f8e15956fbd` |
| x86/CvnssCore.dll | `bfe1883b77a56210cb77244196ba52c7398cb43c50104639ec7c2dc72886d19b` |

## Dành cho người bảo trì

Khi ứng dụng được bật, bộ gõ sử dụng các hook bàn phím và chuột của Windows để nhận biết âm tiết đang nhập và vị trí con trỏ thay đổi. Ứng dụng lưu bản sao DLL nhúng trong thư mục dữ liệu cục bộ và kiểm tra SHA-256 trước khi nạp. Đây là các hành vi cần nêu rõ với nhà cung cấp bảo mật khi yêu cầu phân tích. Chưa có bằng chứng xác định hành vi nào gây cảnh báo.

[Tác vụ kiểm tra](https://github.com/xulytiengviet/CSS/actions/workflows/check-downloads.yml) chạy khi các tệp trong thư mục downloads hoặc công cụ kiểm tra thay đổi. Tác vụ đọc nội dung gói, kiểm tra cấu trúc, kiến trúc, mã SHA-256 và trạng thái chữ ký, rồi quét các bản sao bằng Defender. Tác vụ không ký số, không tự xuất bản và không tự xóa bản phát hành cũ.

Trên máy kiểm thử Windows có Microsoft Defender đang hoạt động và Python 3, chạy từ thư mục gốc của kho với các gói có sẵn. Nếu một tệp đã bị cách ly, dừng kiểm tra và giữ nguyên cách ly.

```powershell
python tools/verify_release.py --defender
```

Để đối chiếu thêm với EXE và DLL vừa biên dịch từ cùng phiên bản mã nguồn, dùng `python tools/verify_release.py --compare-build bin`. Kiểm tra mã băm và kiến trúc không thay cho việc quét virus. Khi có phát hiện hoặc phép quét không hoàn tất, cần kiểm tra nhật ký trước khi quyết định phát hành.
