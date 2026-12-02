#ifndef CORE_FILEIO_H
#define CORE_FILEIO_H

#include "HashTable.h"
#include "LinkedList.h"
#include <string>

// Tìm đường dẫn hợp lệ tới tệp dữ liệu trong thư mục data/
std::string resolveDataPath(const std::string& filename);

// Đọc danh sách học phần từ tệp văn bản (định dạng: maHP|tenHP|soTinChi|maHPTienQuyet)
bool loadHocPhan(const std::string& filePath, HocPhanNode*& dsHocPhan);

// Đọc danh sách sinh viên vào bảng băm (định dạng: mssv|hoTen|namHoc|dsDaHoc)
bool loadSinhVien(const std::string& filePath, HashTableSV& htSinhVien);

// Đọc danh sách lớp học phần vào DSLK đơn (định dạng: maLop|maHP|thu|tietBatDau|soTiet|siSoMax|soLuongDaDK)
bool loadLopHocPhan(const std::string& filePath, LopHPNode*& dsLopHP);

// Ghi danh sách lớp học phần ra tệp văn bản
bool saveLopHocPhan(const std::string& filePath, const LopHPNode* dsLopHP);

#endif // CORE_FILEIO_H
