#ifndef CORE_LINKEDLIST_H
#define CORE_LINKEDLIST_H

#include "DataTypes.h"
#include "HashTable.h"
#include <string>

// Node DSLK đơn quản lý danh mục Học phần
struct HocPhanNode {
    HocPhan data;
    HocPhanNode* next;
};

// Node DSLK đơn quản lý danh sách Lớp học phần
struct LopHPNode {
    LopHocPhan data;
    LopHPNode* next;
};

// Kết quả thao tác đăng ký / hủy đăng ký để giao diện hiển thị trạng thái
enum class KetQuaDK {
    ThanhCong,
    VaoHangDoi,
    CanhBao,
    Loi
};

// --- Thao tác trên DSLK Học phần ---
void appendHocPhan(HocPhanNode*& head, const HocPhan& hp);
const HocPhan* findHocPhan(const HocPhanNode* head, const std::string& maHP);
void freeHocPhanList(HocPhanNode*& head);

// --- Thao tác trên DSLK Sinh viên đã đăng ký trong từng lớp ---
bool isStudentInClass(const SVDangKyNode* head, const std::string& mssv);
void addStudentToClassList(SVDangKyNode*& head, const std::string& mssv, const std::string& hoTen, int namHoc);
bool removeStudentFromClassList(SVDangKyNode*& head, const std::string& mssv);
void freeStudentClassList(SVDangKyNode*& head);

// --- Thao tác trên DSLK Lớp học phần ---
void appendLopHP(LopHPNode*& head, const LopHocPhan& lop);
LopHocPhan* findLopHP(LopHPNode* head, const std::string& maLop);
int countLopHP(const LopHPNode* head);
bool hasScheduleConflict(const LopHPNode* dsLop, const std::string& mssv, const LopHocPhan& targetLop);
void freeLopHPList(LopHPNode*& head);

// --- Nghiệp vụ Đăng ký & Hủy đăng ký học phần ---
KetQuaDK registerStudentToClass(
    const HashTableSV& htSV,
    const HocPhanNode* dsHP,
    LopHPNode* dsLop,
    const std::string& mssv,
    const std::string& maLop,
    std::string& outMessage
);

KetQuaDK cancelStudentFromClass(
    const HashTableSV& htSV,
    LopHPNode* dsLop,
    const std::string& mssv,
    const std::string& maLop,
    std::string& outMessage
);

#endif // CORE_LINKEDLIST_H
