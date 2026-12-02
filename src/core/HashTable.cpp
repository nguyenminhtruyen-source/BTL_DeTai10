#include "HashTable.h"

int hornerHash(const std::string& key, int tableSize) {
    if (tableSize <= 0) {
        return 0;
    }
    unsigned long long hashVal = 0;
    const unsigned long long base = 31ULL;
    for (std::size_t i = 0; i < key.length(); ++i) {
        unsigned char ch = static_cast<unsigned char>(key[i]);
        hashVal = (hashVal * base + ch) % static_cast<unsigned long long>(tableSize);
    }
    return static_cast<int>(hashVal);
}

void initHashTable(HashTableSV& ht) {
    for (int i = 0; i < HASH_TABLE_SIZE; ++i) {
        ht.buckets[i] = nullptr;
    }
    ht.count = 0;
}

MaHPNode* cloneCompletedCourses(const MaHPNode* head) {
    MaHPNode* newHead = nullptr;
    MaHPNode* newTail = nullptr;
    const MaHPNode* curr = head;
    while (curr != nullptr) {
        MaHPNode* node = new MaHPNode{curr->maHP, nullptr};
        if (newHead == nullptr) {
            newHead = node;
            newTail = node;
        } else {
            newTail->next = node;
            newTail = node;
        }
        curr = curr->next;
    }
    return newHead;
}

void addCompletedCourse(SinhVien& sv, const std::string& maHP) {
    if (maHP.empty() || maHP == "NONE") {
        return;
    }
    if (hasCompletedCourse(&sv, maHP)) {
        return;
    }
    MaHPNode* node = new MaHPNode{maHP, sv.dsHPDaHoc};
    sv.dsHPDaHoc = node;
}

bool hasCompletedCourse(const SinhVien* sv, const std::string& maHP) {
    if (sv == nullptr || maHP.empty() || maHP == "NONE") {
        return false;
    }
    const MaHPNode* curr = sv->dsHPDaHoc;
    while (curr != nullptr) {
        if (curr->maHP == maHP) {
            return true;
        }
        curr = curr->next;
    }
    return false;
}

void freeCompletedCourses(MaHPNode*& head) {
    while (head != nullptr) {
        MaHPNode* temp = head;
        head = head->next;
        delete temp;
    }
}

void insertSinhVien(HashTableSV& ht, const SinhVien& sv) {
    int idx = hornerHash(sv.mssv, HASH_TABLE_SIZE);
    HashNodeSV* curr = ht.buckets[idx];
    while (curr != nullptr) {
        if (curr->data.mssv == sv.mssv) {
            curr->data.hoTen = sv.hoTen;
            curr->data.namHoc = sv.namHoc;
            freeCompletedCourses(curr->data.dsHPDaHoc);
            curr->data.dsHPDaHoc = cloneCompletedCourses(sv.dsHPDaHoc);
            return;
        }
        curr = curr->next;
    }

    HashNodeSV* newNode = new HashNodeSV;
    newNode->data.mssv = sv.mssv;
    newNode->data.hoTen = sv.hoTen;
    newNode->data.namHoc = sv.namHoc;
    newNode->data.dsHPDaHoc = cloneCompletedCourses(sv.dsHPDaHoc);
    newNode->next = ht.buckets[idx];
    ht.buckets[idx] = newNode;
    ht.count++;
}

SinhVien* findSinhVien(const HashTableSV& ht, const std::string& mssv) {
    int idx = hornerHash(mssv, HASH_TABLE_SIZE);
    HashNodeSV* curr = ht.buckets[idx];
    while (curr != nullptr) {
        if (curr->data.mssv == mssv) {
            return &(curr->data);
        }
        curr = curr->next;
    }
    return nullptr;
}

void freeHashTable(HashTableSV& ht) {
    for (int i = 0; i < HASH_TABLE_SIZE; ++i) {
        HashNodeSV* curr = ht.buckets[i];
        while (curr != nullptr) {
            HashNodeSV* temp = curr;
            curr = curr->next;
            freeCompletedCourses(temp->data.dsHPDaHoc);
            delete temp;
        }
        ht.buckets[i] = nullptr;
    }
    ht.count = 0;
}
