#include "HashTable.h"
#include <iomanip>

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

void initHashTable(HashTableSV& ht, int tableSize) {
    if (tableSize <= 0) {
        tableSize = HASH_TABLE_SIZE;
    }
    ht.tableSize = tableSize;
    ht.count = 0;
    ht.buckets = new HashNodeSV*[tableSize];
    for (int i = 0; i < tableSize; ++i) {
        ht.buckets[i] = nullptr;
    }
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
    if (ht.buckets == nullptr || ht.tableSize <= 0) {
        initHashTable(ht, HASH_TABLE_SIZE);
    }

    int idx = hornerHash(sv.mssv, ht.tableSize);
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

SinhVien* findSinhVien(const HashTableSV& ht, const std::string& mssv, int* outProbes) {
    if (outProbes != nullptr) {
        *outProbes = 0;
    }
    if (ht.buckets == nullptr || ht.tableSize <= 0) {
        return nullptr;
    }

    int idx = hornerHash(mssv, ht.tableSize);
    HashNodeSV* curr = ht.buckets[idx];
    int probes = 0;
    while (curr != nullptr) {
        probes++;
        if (curr->data.mssv == mssv) {
            if (outProbes != nullptr) {
                *outProbes = probes;
            }
            return &(curr->data);
        }
        curr = curr->next;
    }
    if (outProbes != nullptr) {
        *outProbes = probes;
    }
    return nullptr;
}

bool removeSinhVien(HashTableSV& ht, const std::string& mssv) {
    if (ht.buckets == nullptr || ht.tableSize <= 0) {
        return false;
    }

    int idx = hornerHash(mssv, ht.tableSize);
    HashNodeSV* curr = ht.buckets[idx];
    HashNodeSV* prev = nullptr;

    while (curr != nullptr) {
        if (curr->data.mssv == mssv) {
            if (prev == nullptr) {
                ht.buckets[idx] = curr->next;
            } else {
                prev->next = curr->next;
            }
            freeCompletedCourses(curr->data.dsHPDaHoc);
            delete curr;
            ht.count--;
            return true;
        }
        prev = curr;
        curr = curr->next;
    }
    return false;
}

void traverseHashTable(const HashTableSV& ht, SinhVienVisitor visitor, void* userData) {
    if (ht.buckets == nullptr || ht.tableSize <= 0 || visitor == nullptr) {
        return;
    }
    for (int i = 0; i < ht.tableSize; ++i) {
        const HashNodeSV* curr = ht.buckets[i];
        while (curr != nullptr) {
            visitor(curr->data, i, userData);
            curr = curr->next;
        }
    }
}

void printHashTable(const HashTableSV& ht, std::ostream& os) {
    os << "=== DANH SACH SINH VIEN (Tong: " << ht.count
       << ", Kich thuoc bang: " << ht.tableSize
       << ", He so tai: " << std::fixed << std::setprecision(3)
       << getHashTableLoadFactor(ht) << ") ===\n";
    if (ht.buckets == nullptr || ht.tableSize <= 0) {
        return;
    }
    for (int i = 0; i < ht.tableSize; ++i) {
        const HashNodeSV* curr = ht.buckets[i];
        while (curr != nullptr) {
            os << "[Bucket " << std::setw(3) << i << "] "
               << curr->data.mssv << " | "
               << curr->data.hoTen << " | Nam " << curr->data.namHoc << " | Da hoc: ";
            const MaHPNode* hp = curr->data.dsHPDaHoc;
            if (hp == nullptr) {
                os << "NONE";
            } else {
                bool first = true;
                while (hp != nullptr) {
                    if (!first) {
                        os << ",";
                    }
                    os << hp->maHP;
                    first = false;
                    hp = hp->next;
                }
            }
            os << "\n";
            curr = curr->next;
        }
    }
}

double getHashTableLoadFactor(const HashTableSV& ht) {
    if (ht.tableSize <= 0) {
        return 0.0;
    }
    return static_cast<double>(ht.count) / static_cast<double>(ht.tableSize);
}

HashTableStats getHashTableStats(const HashTableSV& ht) {
    HashTableStats stats;
    stats.count = ht.count;
    stats.tableSize = ht.tableSize;
    stats.usedBuckets = 0;
    stats.maxChainLength = 0;
    stats.loadFactor = getHashTableLoadFactor(ht);
    stats.avgProbesSuccess = 0.0;

    if (ht.buckets == nullptr || ht.tableSize <= 0) {
        return stats;
    }

    long long totalProbes = 0;
    for (int i = 0; i < ht.tableSize; ++i) {
        int chainLen = 0;
        const HashNodeSV* curr = ht.buckets[i];
        while (curr != nullptr) {
            chainLen++;
            totalProbes += chainLen;
            curr = curr->next;
        }
        if (chainLen > 0) {
            stats.usedBuckets++;
            if (chainLen > stats.maxChainLength) {
                stats.maxChainLength = chainLen;
            }
        }
    }

    if (ht.count > 0) {
        stats.avgProbesSuccess = static_cast<double>(totalProbes) / static_cast<double>(ht.count);
    }
    return stats;
}

void freeHashTable(HashTableSV& ht) {
    if (ht.buckets != nullptr) {
        for (int i = 0; i < ht.tableSize; ++i) {
            HashNodeSV* curr = ht.buckets[i];
            while (curr != nullptr) {
                HashNodeSV* temp = curr;
                curr = curr->next;
                freeCompletedCourses(temp->data.dsHPDaHoc);
                delete temp;
            }
            ht.buckets[i] = nullptr;
        }
        delete[] ht.buckets;
        ht.buckets = nullptr;
    }
    ht.tableSize = 0;
    ht.count = 0;
}
