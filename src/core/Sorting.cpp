#include "Sorting.h"

static void splitList(LopHPNode* source, LopHPNode*& frontRef, LopHPNode*& backRef) {
    if (source == nullptr || source->next == nullptr) {
        frontRef = source;
        backRef = nullptr;
        return;
    }
    LopHPNode* slow = source;
    LopHPNode* fast = source->next;
    while (fast != nullptr) {
        fast = fast->next;
        if (fast != nullptr) {
            slow = slow->next;
            fast = fast->next;
        }
    }
    frontRef = source;
    backRef = slow->next;
    slow->next = nullptr;
}

static std::string getCourseNameOrCode(const HocPhanNode* dsHocPhan, const std::string& maHP) {
    const HocPhan* hp = findHocPhan(dsHocPhan, maHP);
    if (hp != nullptr) {
        return hp->tenHP;
    }
    return maHP;
}

static bool compareByTenHP(
    const LopHocPhan& a,
    const LopHocPhan& b,
    const HocPhanNode* dsHocPhan,
    bool ascending
) {
    std::string nameA = getCourseNameOrCode(dsHocPhan, a.maHP);
    std::string nameB = getCourseNameOrCode(dsHocPhan, b.maHP);
    if (nameA == nameB) {
        return ascending ? (a.maLop <= b.maLop) : (a.maLop >= b.maLop);
    }
    return ascending ? (nameA < nameB) : (nameA > nameB);
}

static LopHPNode* mergeByTenHP(
    LopHPNode* a,
    LopHPNode* b,
    const HocPhanNode* dsHocPhan,
    bool ascending
) {
    if (a == nullptr) return b;
    if (b == nullptr) return a;

    LopHPNode* result = nullptr;
    if (compareByTenHP(a->data, b->data, dsHocPhan, ascending)) {
        result = a;
        result->next = mergeByTenHP(a->next, b, dsHocPhan, ascending);
    } else {
        result = b;
        result->next = mergeByTenHP(a, b->next, dsHocPhan, ascending);
    }
    return result;
}

void sortLopHPByTenHP(LopHPNode*& head, const HocPhanNode* dsHocPhan, bool ascending) {
    if (head == nullptr || head->next == nullptr) {
        return;
    }
    LopHPNode* a = nullptr;
    LopHPNode* b = nullptr;
    splitList(head, a, b);

    sortLopHPByTenHP(a, dsHocPhan, ascending);
    sortLopHPByTenHP(b, dsHocPhan, ascending);
    head = mergeByTenHP(a, b, dsHocPhan, ascending);
}

static LopHPNode* mergeByMaLop(LopHPNode* a, LopHPNode* b, bool ascending) {
    if (a == nullptr) return b;
    if (b == nullptr) return a;

    LopHPNode* result = nullptr;
    bool takeA = ascending ? (a->data.maLop <= b->data.maLop) : (a->data.maLop >= b->data.maLop);
    if (takeA) {
        result = a;
        result->next = mergeByMaLop(a->next, b, ascending);
    } else {
        result = b;
        result->next = mergeByMaLop(a, b->next, ascending);
    }
    return result;
}

void sortLopHPByMaLop(LopHPNode*& head, bool ascending) {
    if (head == nullptr || head->next == nullptr) {
        return;
    }
    LopHPNode* a = nullptr;
    LopHPNode* b = nullptr;
    splitList(head, a, b);

    sortLopHPByMaLop(a, ascending);
    sortLopHPByMaLop(b, ascending);
    head = mergeByMaLop(a, b, ascending);
}
