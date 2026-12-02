#ifndef CORE_QUEUE_H
#define CORE_QUEUE_H

#include "DataTypes.h"
#include <string>

// Khởi tạo hàng đợi chờ rỗng
void initWaitQueue(WaitNode*& front, WaitNode*& rear);

// Kiểm tra hàng đợi có rỗng hay không
bool isWaitQueueEmpty(const WaitNode* front);

// Kiểm tra sinh viên đã nằm trong hàng đợi chờ hay chưa
bool isInWaitQueue(const WaitNode* front, const std::string& mssv);

// Đưa sinh viên vào hàng đợi chờ (ưu tiên sinh viên năm cuối: namHoc >= 4)
void enqueueWaitStudent(
    WaitNode*& front,
    WaitNode*& rear,
    const std::string& mssv,
    const std::string& hoTen,
    int namHoc
);

// Lấy sinh viên đứng đầu hàng đợi ra khỏi hàng đợi
bool dequeueWaitStudent(
    WaitNode*& front,
    WaitNode*& rear,
    std::string& outMssv,
    std::string& outHoTen,
    int& outNamHoc
);

// Xóa một sinh viên cụ thể khỏi hàng đợi chờ (khi sinh viên tự hủy chờ)
bool removeFromWaitQueue(WaitNode*& front, WaitNode*& rear, const std::string& mssv);

// Đếm số lượng sinh viên đang chờ trong hàng đợi
int countWaitQueue(const WaitNode* front);

// Giải phóng toàn bộ bộ nhớ động của hàng đợi
void freeWaitQueue(WaitNode*& front, WaitNode*& rear);

#endif // CORE_QUEUE_H
