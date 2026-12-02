# QUY TẮC BẮT BUỘC CỦA DỰ ÁN (ĐỀ TÀI 10: HỆ THỐNG ĐĂNG KÝ HỌC PHẦN)

Tài liệu này quy định các nguyên tắc kỹ thuật bắt buộc đối với mọi mã nguồn trong dự án **Hệ thống Đăng ký Học phần** (môn Cấu trúc dữ liệu & Giải thuật).

## 1. Chuẩn ngôn ngữ & Phong cách lập trình
- Sử dụng chuẩn **C++17** (`CMAKE_CXX_STANDARD 17`).
- Áp dụng **lập trình thủ tục** với `struct` và các hàm độc lập (free functions), tránh lạm dụng OOP/kế thừa/đa hình phức tạp để mã nguồn rõ ràng, dễ đọc, bám sát tư duy cấu trúc dữ liệu thuần túy.

## 2. Quy tắc nghiêm ngặt cho phần lõi (`src/core/`)
- **CẤM TUYỆT ĐỐI** sử dụng các container và thuật toán của thư viện chuẩn STL sau đây trong `src/core/`:
  - `std::vector`, `std::list`, `std::stack`, `std::queue`, `std::deque`
  - `std::map`, `std::set`, `std::unordered_map`, `std::unordered_set`
  - `std::priority_queue`
  - `std::sort`, `std::find` (và các thuật toán `<algorithm>`)
- **Chỉ được phép** sử dụng các thư viện chuẩn sau trong `src/core/`:
  - `<iostream>`
  - `<fstream>`
  - `<string>`
  - `<cstring>`
  - `<ctime>`
  - `<cstdlib>`
  - `<iomanip>`
- Toàn bộ cấu trúc dữ liệu (Bảng băm kết nối trực tiếp, Danh sách liên kết đơn, Hàng đợi ưu tiên bằng DSLK đơn, Thuật toán sắp xếp Quick Sort / Merge Sort) **phải tự cài đặt thủ công**.

## 3. Tách biệt kiến trúc (`src/core/` và GUI)
- **Bắt buộc tách rời hoàn toàn `src/core/` khỏi thư viện đồ họa** (Dear ImGui, GLFW, OpenGL).
- Không được `#include` bất kỳ header nào của GLFW, OpenGL hay ImGui bên trong `src/core/`.
- Giao diện (`src/main.cpp`) chỉ gọi các hàm nghiệp vụ và duyệt cấu trúc dữ liệu từ `src/core/`.

## 4. Quản lý bộ nhớ động
- Mọi nút (`Node`), mảng động hoặc đối tượng được cấp phát bằng `new` / `new[]` **bắt buộc phải được giải phóng đầy đủ bằng `delete` / `delete[]`** trước khi kết thúc chương trình (khi đóng cửa sổ ứng dụng hoặc thoát).
- Không để rò rỉ bộ nhớ (memory leak) hoặc con trỏ treo (dangling pointer) sau khi xóa phần tử khỏi DSLK, bảng băm, hoặc hàng đợi.

## 5. Quy tắc biên dịch & Kiểm thử
- Mã nguồn phải biên dịch sạch với chuẩn C++17 và cờ cảnh báo `-Wall`.
- Dữ liệu kiểm thử được lưu tại thư mục `data/` (`hocphan.txt`, `sinhvien.txt`, `lophocphan.txt`).
