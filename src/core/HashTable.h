#ifndef CORE_HASHTABLE_H
#define CORE_HASHTABLE_H

#include "DataTypes.h"
#include <iostream>
#include <string>

// Kích thước mặc định của bảng băm là số nguyên tố
constexpr int HASH_TABLE_SIZE = 101;

// Node trong bucket của bảng băm kết nối trực tiếp (Separate Chaining)
struct HashNodeSV {
    SinhVien data;
    HashNodeSV* next;
};

// Bảng băm quản lý danh sách SinhVien theo MSSV
struct HashTableSV {
    HashNodeSV** buckets;
    int tableSize;
    int count;
};

// Thống kê hiệu năng của bảng băm (hệ số tải & số lần dò/duyệt)
struct HashTableStats {
    int count;
    int tableSize;
    int usedBuckets;
    int maxChainLength;
    double loadFactor;
    double avgProbesSuccess;
};

// Hàm callback duyệt bảng băm
using SinhVienVisitor = void (*)(const SinhVien& sv, int bucketIndex, void* userData);

// Hàm băm Horner trên chuỗi khóa (MSSV), trả về chỉ số trong [0, tableSize - 1]
int hornerHash(const std::string& key, int tableSize);

// Khởi tạo bảng băm rỗng với kích thước tableSize (mặc định HASH_TABLE_SIZE)
void initHashTable(HashTableSV& ht, int tableSize = HASH_TABLE_SIZE);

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

// Tìm kiếm sinh viên theo MSSV; nếu outProbes != nullptr sẽ ghi lại số lần dò/duyệt node
SinhVien* findSinhVien(const HashTableSV& ht, const std::string& mssv, int* outProbes = nullptr);

// Xóa sinh viên theo MSSV khỏi bảng băm (trả về true nếu xóa thành công)
bool removeSinhVien(HashTableSV& ht, const std::string& mssv);

// Duyệt toàn bộ sinh viên trong bảng băm qua hàm callback
void traverseHashTable(const HashTableSV& ht, SinhVienVisitor visitor, void* userData = nullptr);

// In toàn bộ danh sách sinh viên trong bảng băm ra luồng xuất
void printHashTable(const HashTableSV& ht, std::ostream& os);

// Tính hệ số tải (Load Factor = count / tableSize)
double getHashTableLoadFactor(const HashTableSV& ht);

// Tính toán thống kê đầy đủ về bảng băm (hệ số tải, chuỗi dài nhất, số lần dò trung bình)
HashTableStats getHashTableStats(const HashTableSV& ht);

// Giải phóng toàn bộ bộ nhớ động của bảng băm
void freeHashTable(HashTableSV& ht);

#endif // CORE_HASHTABLE_H
