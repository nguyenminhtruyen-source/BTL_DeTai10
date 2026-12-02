#ifndef CORE_SORTING_H
#define CORE_SORTING_H

#include "LinkedList.h"

// Sắp xếp danh sách lớp học phần theo tên học phần (Merge Sort tự cài đặt trên DSLK đơn)
void sortLopHPByTenHP(LopHPNode*& head, const HocPhanNode* dsHocPhan, bool ascending = true);

// Sắp xếp danh sách lớp học phần theo mã lớp (Merge Sort tự cài đặt trên DSLK đơn)
void sortLopHPByMaLop(LopHPNode*& head, bool ascending = true);

#endif // CORE_SORTING_H
