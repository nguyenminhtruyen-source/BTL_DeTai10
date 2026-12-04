#ifndef CORE_FILEIO_H
#define CORE_FILEIO_H

#include "HashTable.h"
#include "LinkedList.h"
#include <string>

// Thống kê quá trình đọc tệp (để phát hiện tệp thiếu/rỗng, sai định dạng, trùng mã, sai miền)
struct FileLoadStats {
    bool fileOpened;
    int linesRead;
    int recordsLoaded;
    int skippedInvalid;
    int skippedDuplicate;
};

// Tìm đường dẫn hợp lệ tới tệp dữ liệu trong thư mục data/
std::string resolveDataPath(const std::string& filename);

// Đọc danh sách học phần (định dạng: maHP|tenHP|soTinChi|maHPTienQuyet)
bool loadHocPhan(
    const std::string& filePath,
    HocPhanNode*& dsHocPhan,
    FileLoadStats* outStats = nullptr
);

// Đọc danh sách sinh viên vào bảng băm (định dạng: mssv|hoTen|namHoc|dsDaHoc)
bool loadSinhVien(
    const std::string& filePath,
    HashTableSV& htSinhVien,
    FileLoadStats* outStats = nullptr
);

// Đọc danh sách lớp học phần vào DSLK đơn
// Định dạng: maLop|maHP|thu|tietBatDau|soTiet|siSoMax|soLuongDaDK[|dsSVDangKy|dsHangDoi]
bool loadLopHocPhan(
    const std::string& filePath,
    LopHPNode*& dsLopHP,
    const HocPhanNode* dsHocPhan = nullptr,
    const HashTableSV* htSinhVien = nullptr,
    FileLoadStats* outStats = nullptr
);

// Ghi danh sách học phần ra tệp văn bản
bool saveHocPhan(const std::string& filePath, const HocPhanNode* dsHocPhan);

// Ghi danh sách sinh viên từ bảng băm ra tệp văn bản
bool saveSinhVien(const std::string& filePath, const HashTableSV& htSinhVien);

// Ghi danh sách lớp học phần (kèm danh sách SV đã ĐK và hàng đợi chờ) ra tệp văn bản
bool saveLopHocPhan(const std::string& filePath, const LopHPNode* dsLopHP);

// Đọc đồng bộ toàn bộ 3 tệp dữ liệu khi khởi động ứng dụng
bool loadAllData(
    const std::string& pathHP,
    const std::string& pathSV,
    const std::string& pathLHP,
    HocPhanNode*& dsHocPhan,
    HashTableSV& htSinhVien,
    LopHPNode*& dsLopHP,
    FileLoadStats* statsHP = nullptr,
    FileLoadStats* statsSV = nullptr,
    FileLoadStats* statsLHP = nullptr
);

// Ghi đồng bộ toàn bộ 3 tệp dữ liệu khi lưu hoặc thoát ứng dụng
bool saveAllData(
    const std::string& pathHP,
    const std::string& pathSV,
    const std::string& pathLHP,
    const HocPhanNode* dsHocPhan,
    const HashTableSV& htSinhVien,
    const LopHPNode* dsLopHP
);

// Sinh bộ dữ liệu ngẫu nhiên (>= 10.000 sinh viên) ra 3 tệp văn bản phục vụ mô phỏng thực nghiệm
bool generateSimulationDataset(
    const std::string& hpPath,
    const std::string& svPath,
    const std::string& lhpPath,
    int numStudents = 10000,
    int numCourses = 40,
    int classesPerCourse = 5,
    int classCapacity = 80,
    unsigned long long seed = 20261202ULL
);

#endif // CORE_FILEIO_H
