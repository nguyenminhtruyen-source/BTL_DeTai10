#ifndef CORE_LINKEDLIST_H
#define CORE_LINKEDLIST_H

#include "DataTypes.h"
#include "HashTable.h"
#include <iostream>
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
void syncLopHPWithHocPhan(LopHPNode* dsLopHP, const HocPhanNode* dsHocPhan);
std::string getLopTenHP(const LopHocPhan& lop, const HocPhanNode* dsHP);
int getLopSoTinChi(const LopHocPhan& lop, const HocPhanNode* dsHP);
std::string getLopTienQuyet(const LopHocPhan& lop, const HocPhanNode* dsHP);
bool hasScheduleConflict(const LopHPNode* dsLop, const std::string& mssv, const LopHocPhan& targetLop);
int getStudentRegisteredCredits(const LopHPNode* dsLop, const HocPhanNode* dsHP, const std::string& mssv);
void freeLopHPList(LopHPNode*& head);

// --- Mở lớp mới & Lọc danh sách lớp còn chỗ theo học phần ---
bool openNewLopHocPhan(
    LopHPNode*& dsLop,
    const HocPhanNode* dsHP,
    const LopHocPhan& newLop,
    std::string& outMessage
);

void filterAvailableClassesByHocPhan(
    const LopHPNode* dsLop,
    const std::string& maHP,
    const LopHocPhan**& outList,
    int& outCount
);

void freeFilteredClasses(const LopHocPhan**& list);

void printAvailableClassesByHocPhan(
    const LopHPNode* dsLop,
    const HocPhanNode* dsHP,
    const std::string& maHP,
    std::ostream& os
);

// --- Nghiệp vụ Đăng ký & Hủy đăng ký học phần ---
KetQuaDK registerStudentToClass(
    const HashTableSV& htSV,
    const HocPhanNode* dsHP,
    LopHPNode* dsLop,
    const std::string& mssv,
    const std::string& maLop,
    std::string& outMessage,
    bool uuTienNamCuoi = true
);

KetQuaDK cancelStudentFromClass(
    const HashTableSV& htSV,
    LopHPNode* dsLop,
    const std::string& mssv,
    const std::string& maLop,
    std::string& outMessage,
    const HocPhanNode* dsHP = nullptr,
    bool uuTienNamCuoi = true
);

// --- Thời khóa biểu sinh viên ---
void printStudentTimetable(
    const HashTableSV& htSV,
    const HocPhanNode* dsHP,
    const LopHPNode* dsLop,
    const std::string& mssv,
    std::ostream& os
);

bool exportStudentTimetable(
    const HashTableSV& htSV,
    const HocPhanNode* dsHP,
    const LopHPNode* dsLop,
    const std::string& mssv,
    const std::string& filePath
);

// --- Thống kê lớp có tỉ lệ đăng ký thấp để đề xuất hủy lớp ---
void getLowEnrollmentClasses(
    const LopHPNode* dsLop,
    const HocPhanNode* dsHP,
    double thresholdRatio,
    LowEnrollmentClass*& outList,
    int& outCount
);

void freeLowEnrollmentClasses(LowEnrollmentClass*& list);

void printLowEnrollmentReport(
    const LopHPNode* dsLop,
    const HocPhanNode* dsHP,
    double thresholdRatio,
    std::ostream& os
);

#endif // CORE_LINKEDLIST_H
