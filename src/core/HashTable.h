#ifndef CORE_HASHTABLE_H
#define CORE_HASHTABLE_H

#include "DataTypes.h"
#include <string>

// Kích thước bảng băm là số nguyên tố
constexpr int HASH_TABLE_SIZE = 101;

// Node trong bucket của bảng băm kết nối trực tiếp
struct HashNodeSV {
    SinhVien data;
    HashNodeSV* next;
};

// Bảng băm quản lý danh sách SinhVien theo MSSV
struct HashTableSV {
    HashNodeSV* buckets[HASH_TABLE_SIZE];
    int count;
};

// Hàm băm Horner trên chuỗi khóa (MSSV), trả về chỉ số trong [0, tableSize - 1]
int hornerHash(const std::string& key, int tableSize);

// Khởi tạo bảng băm rỗng
void initHashTable(HashTableSV& ht);

// Sao chép danh sách học phần đã học
MaHPNode* cloneCompletedCourses(const MaHPNode* head);

// Thêm một mã học phần đã học vào đầu DSLK của sinh viên
void addCompletedCourse(SinhVien& sv, const std::string& maHP);

// Kiểm tra sinh viên đã hoàn thành học phần maHP hay chưa
bool hasCompletedCourse(const SinhVien* sv, const std::string& maHP);

// Giải phóng DSLK học phần đã học
void freeCompletedCourses(MaHPNode*& head);

// Thêm (hoặc cập nhật nếu trùng MSSV) sinh viên vào bảng băm
void insertSinhVien(HashTableSV& ht, const SinhVien& sv);

// Tìm kiếm sinh viên theo MSSV (trả về nullptr nếu không tìm thấy)
SinhVien* findSinhVien(const HashTableSV& ht, const std::string& mssv);

// Giải phóng toàn bộ bộ nhớ động của bảng băm
void freeHashTable(HashTableSV& ht);

#endif // CORE_HASHTABLE_H
