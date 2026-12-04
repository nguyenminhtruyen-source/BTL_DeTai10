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

// Đưa sinh viên vào hàng đợi chờ:
// - uuTienNamCuoi = false: hàng đợi FIFO chuẩn (thêm vào cuối).
// - uuTienNamCuoi = true : ưu tiên sinh viên năm cuối (namHoc >= 4) xếp trước năm dưới,
//                          nhưng vẫn giữ thứ tự FIFO trong cùng nhóm.
void enqueueWaitStudent(
    WaitNode*& front,
    WaitNode*& rear,
    const std::string& mssv,
    const std::string& hoTen,
    int namHoc,
    bool uuTienNamCuoi = true
);

// Lấy sinh viên ra khỏi hàng đợi:
// - uuTienNamCuoi = false: lấy phần tử đầu hàng đợi (FIFO).
// - uuTienNamCuoi = true : ưu tiên lấy SV năm cuối đầu tiên nếu có, nếu không lấy phần tử đầu.
bool dequeueWaitStudent(
    WaitNode*& front,
    WaitNode*& rear,
    std::string& outMssv,
    std::string& outHoTen,
    int& outNamHoc,
    bool uuTienNamCuoi = false
);

// Xóa một sinh viên cụ thể khỏi hàng đợi chờ (khi sinh viên tự hủy chờ hoặc được chuyển vào lớp)
bool removeFromWaitQueue(WaitNode*& front, WaitNode*& rear, const std::string& mssv);

// Đếm số lượng sinh viên đang chờ trong hàng đợi
int countWaitQueue(const WaitNode* front);

// Giải phóng toàn bộ bộ nhớ động của hàng đợi
void freeWaitQueue(WaitNode*& front, WaitNode*& rear);

#endif // CORE_QUEUE_H
