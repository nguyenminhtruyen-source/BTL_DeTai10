#ifndef CORE_DATATYPES_H
#define CORE_DATATYPES_H

#include <string>

// Node lưu mã học phần đã học trong DSLK đơn của SinhVien
struct MaHPNode {
    std::string maHP;
    MaHPNode* next;
};

// Node lưu sinh viên đã đăng ký trong DSLK đơn của LopHocPhan
struct SVDangKyNode {
    std::string mssv;
    std::string hoTen;
    int namHoc;
    SVDangKyNode* next;
};

// Node lưu sinh viên trong hàng đợi chờ khi lớp đầy (hỗ trợ ưu tiên năm cuối)
struct WaitNode {
    std::string mssv;
    std::string hoTen;
    int namHoc;
    WaitNode* next;
};

// Thông tin một Học phần
struct HocPhan {
    std::string maHP;
    std::string tenHP;
    int soTinChi;
    std::string maHPTienQuyet;
};

// Thông tin một Sinh viên
struct SinhVien {
    std::string mssv;
    std::string hoTen;
    int namHoc;
    MaHPNode* dsHPDaHoc;
};

// Thông tin một Lớp học phần
struct LopHocPhan {
    std::string maLop;
    std::string maHP;
    int thu;            // Thứ 2..7
    int tietBatDau;     // Tiết bắt đầu (1..10)
    int soTiet;         // Số tiết học
    int siSoMax;
    int soLuongDaDK;
    SVDangKyNode* dsSinhVienDK;
    WaitNode* hangDoiFront;
    WaitNode* hangDoiRear;
};

#endif // CORE_DATATYPES_H
