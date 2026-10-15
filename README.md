# Hệ thống Kết nối Gia sư — OOP C++17 (1 file) — v5

Đề tài: hệ thống kết nối/phân luồng gia sư theo PP lập trình hướng đối tượng, C++17.
Luồng chuẩn: **Phụ huynh tạo yêu cầu → đẩy lên hệ thống → Gia sư ứng tuyển → Phụ huynh chọn 1 → chốt HĐ** (hệ thống thu phí = 3 × học phí đề xuất, thanh toán tự sinh) → sau 30 ngày → phụ huynh đánh giá → BXH uy tín.

## 1. Biên dịch & chạy (chỉ thư viện chuẩn)
```bash
g++ -std=c++17 -Wall -Wextra -o hethong main.cpp
./hethong            # Windows: hethong.exe
```
Lần chạy đầu, nếu dulieu_v3.txt chưa có -> tự nạp dữ liệu mẫu rồi ghi. Xóa dulieu_v3.txt để chạy lại từ đầu. Ngày tháng lấy ngày THẬT của máy.

## 2. Màn hình đăng nhập
1. Đăng nhập (admin | phuhuynh01/02/03 | giasu01..08)
2. Đăng ký tài khoản mới (Phụ huynh / Gia sư)
3. Thoát

Quy tắc UI: mọi chọn đều hiện danh sách số 1..n, bấm số (0=huỷ), không gõ mã.

## 3. Vai trò & chức năng
- Phụ huynh: 1. Tìm gia sư | 2. Tạo yêu cầu | 3. Xem ứng viên & chốt HĐ | 4. Đánh giá | 5. BXH | 6. Xem lớp học hiện tại | 7. Đổi MK
- Gia sư: 1. Hồ sơ | 2. Nhận lớp (hiện tất cả yêu cầu đang mở cùng môn) | 3. Xem yêu cầu mở | 4. BXH | 5. Xem lớp học hiện tại | 6. Đổi MK
- Admin: 1. Xem tài khoản + Khóa/Mở | 2. Duyệt hồ sơ | 3. BXH | 4. Báo cáo

## 4. Nghiệp vụ then chốt (tự động theo ngày thật)
- HĐ mới chốt -> ghi ngày tạo; khi >=30 ngày -> tự "đủ 1 tháng" -> phụ huynh đánh giá.
- Menu "Đánh giá" chỉ hiện HĐ đủ 1 tháng (HĐ mới bị ẩn).
- Yêu cầu đã có HĐ ẩn khỏi danh sách ứng viên (không gọi là "da chop", không hiển thị trạng thái).

## 5. Khớp yêu cầu (match)
Gia sư thấy tất cả yêu cầu đang mở cùng môn dạy. Học phí do phụ huynh đề xuất, dùng để hiển thị và tính phí kết nối khi chốt hợp đồng.

## 5b. Xem lớp học hiện tại (FR06b)
- Phụ huynh: 1. Hiện tất cả lớp học đã chốt của bản thân\n
- Gia sư: 1. Hiện tất cả lớp học đã chốt của bản thân\n
- Hiển thị: Mã hợp đồng | Môn | Trình độ | Học sinh | Nơi học | Ngày nhận | Trạng thái | Phí kết nối\n
- Trạng thái: "Đang dạy từ <ngày>" hoặc "Đã kết thúc <ngày>"

## 6. Checklist chạy thủ công
| Mã | Thao tác | Kết quả |
|---|---|---|
| TC01 | Đăng nhập sai MK | DangNhapThatBaiException |
| TC02/09 | TK bị khóa / admin tự khóa | TaiKhoanBiKhoaException / ThaoTacKhongHopLeException |
| TC03/05/07 | đổi MK, điền sai MK cũ, SĐT | DuLieuKhongHopLeException / ..." |
| TC10/12 | tạo/cập nhật hồ sơ gia sư; tạo YC HP<=0 | Hồ sơ chờ duyệt / DuLieuKhongHopLeException |
| TC14 | chốt ứng viên (HP 150k) | phí = 450000, tự sinh |
| TC16 | đánh giá điểm ngoài 1..5 | DuLieuKhongHopLeException |
| TC17/18 | báo cáo từ>đến; khoảng trống | DuLieuKhongHopLeException / DuLieuRongException |

## 7. Nguyên lý OOP
Đóng gói · Kế thừa 2 cây x 2 cấp · Đa hình · Ngoại lệ 8 lớp · Điểm cộng: operator</<, STL, smart pointer, màu, file CSV.

## 8. Giải thích trạng thái yêu cầu
- "Dang cho gia su" -> loại bỏ (không hiển thị nhãn; chỉ hiện số ứng viên).
- "Da chop HD" -> loại bỏ (yêu cầu có HĐ tự ẩn qua daCoHopDong).
- Hiển thị: "số người ứng viên" + chọn để chốt.

## 9. File dữ liệu dulieu_v3.txt (CSV '|')
Tag: NGUOIDUNG | HOSO | YEUCAU | DANGKY | HOPDONG | THANHTOAN | DANHGIA.
Xóa file để chạy lại mẫu 12 gia sư / 15 yêu cầu / 6 yêu cầu mở có ứng viên.
