#include "Queue.h"

void initWaitQueue(WaitNode*& front, WaitNode*& rear) {
    front = nullptr;
    rear = nullptr;
}

bool isWaitQueueEmpty(const WaitNode* front) {
    return front == nullptr;
}

bool isInWaitQueue(const WaitNode* front, const std::string& mssv) {
    const WaitNode* curr = front;
    while (curr != nullptr) {
        if (curr->mssv == mssv) {
            return true;
        }
        curr = curr->next;
    }
    return false;
}

void enqueueWaitStudent(
    WaitNode*& front,
    WaitNode*& rear,
    const std::string& mssv,
    const std::string& hoTen,
    int namHoc,
    bool uuTienNamCuoi
) {
    WaitNode* newNode = new WaitNode{mssv, hoTen, namHoc, nullptr};

    if (front == nullptr) {
        front = newNode;
        rear = newNode;
        return;
    }

    // Chế độ ưu tiên sinh viên năm cuối (namHoc >= 4):
    // Xếp sau các SV năm cuối đã vào trước, nhưng đứng trước các SV năm dưới (namHoc < 4).
    if (uuTienNamCuoi && namHoc >= 4) {
        if (front->namHoc < 4) {
            newNode->next = front;
            front = newNode;
            return;
        }

        WaitNode* curr = front;
        while (curr->next != nullptr && curr->next->namHoc >= 4) {
            curr = curr->next;
        }
        newNode->next = curr->next;
        curr->next = newNode;
        if (newNode->next == nullptr) {
            rear = newNode;
        }
        return;
    }

    // Chế độ FIFO chuẩn hoặc sinh viên năm dưới: thêm vào cuối hàng đợi
    rear->next = newNode;
    rear = newNode;
}

bool dequeueWaitStudent(
    WaitNode*& front,
    WaitNode*& rear,
    std::string& outMssv,
    std::string& outHoTen,
    int& outNamHoc,
    bool uuTienNamCuoi
) {
    if (front == nullptr) {
        return false;
    }

    WaitNode* target = front;
    WaitNode* targetPrev = nullptr;

    if (uuTienNamCuoi) {
        WaitNode* curr = front;
        WaitNode* prev = nullptr;
        while (curr != nullptr) {
            if (curr->namHoc >= 4) {
                target = curr;
                targetPrev = prev;
                break;
            }
            prev = curr;
            curr = curr->next;
        }
    }

    outMssv = target->mssv;
    outHoTen = target->hoTen;
    outNamHoc = target->namHoc;

    if (targetPrev == nullptr) {
        front = target->next;
    } else {
        targetPrev->next = target->next;
    }

    if (target == rear) {
        rear = targetPrev;
    }
    if (front == nullptr) {
        rear = nullptr;
    }

    delete target;
    return true;
}

bool removeFromWaitQueue(WaitNode*& front, WaitNode*& rear, const std::string& mssv) {
    WaitNode* curr = front;
    WaitNode* prev = nullptr;

    while (curr != nullptr) {
        if (curr->mssv == mssv) {
            if (prev == nullptr) {
                front = curr->next;
            } else {
                prev->next = curr->next;
            }
            if (curr == rear) {
                rear = prev;
            }
            if (front == nullptr) {
                rear = nullptr;
            }
            delete curr;
            return true;
        }
        prev = curr;
        curr = curr->next;
    }
    return false;
}

int countWaitQueue(const WaitNode* front) {
    int count = 0;
    const WaitNode* curr = front;
    while (curr != nullptr) {
        count++;
        curr = curr->next;
    }
    return count;
}

void freeWaitQueue(WaitNode*& front, WaitNode*& rear) {
    while (front != nullptr) {
        WaitNode* temp = front;
        front = front->next;
        delete temp;
    }
    rear = nullptr;
}
