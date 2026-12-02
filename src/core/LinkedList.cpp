#include "LinkedList.h"
#include "Queue.h"

void appendHocPhan(HocPhanNode*& head, const HocPhan& hp) {
    HocPhanNode* newNode = new HocPhanNode{hp, nullptr};
    if (head == nullptr) {
        head = newNode;
        return;
    }
    HocPhanNode* curr = head;
    while (curr->next != nullptr) {
        curr = curr->next;
    }
    curr->next = newNode;
}

const HocPhan* findHocPhan(const HocPhanNode* head, const std::string& maHP) {
    const HocPhanNode* curr = head;
    while (curr != nullptr) {
        if (curr->data.maHP == maHP) {
            return &(curr->data);
        }
        curr = curr->next;
    }
    return nullptr;
}

void freeHocPhanList(HocPhanNode*& head) {
    while (head != nullptr) {
        HocPhanNode* temp = head;
        head = head->next;
        delete temp;
    }
}

bool isStudentInClass(const SVDangKyNode* head, const std::string& mssv) {
    const SVDangKyNode* curr = head;
    while (curr != nullptr) {
        if (curr->mssv == mssv) {
            return true;
        }
        curr = curr->next;
    }
    return false;
}

void addStudentToClassList(
    SVDangKyNode*& head,
    const std::string& mssv,
    const std::string& hoTen,
    int namHoc
) {
    SVDangKyNode* newNode = new SVDangKyNode{mssv, hoTen, namHoc, nullptr};
    if (head == nullptr) {
        head = newNode;
        return;
    }
    SVDangKyNode* curr = head;
    while (curr->next != nullptr) {
        curr = curr->next;
    }
    curr->next = newNode;
}

bool removeStudentFromClassList(SVDangKyNode*& head, const std::string& mssv) {
    SVDangKyNode* curr = head;
    SVDangKyNode* prev = nullptr;

    while (curr != nullptr) {
        if (curr->mssv == mssv) {
            if (prev == nullptr) {
                head = curr->next;
            } else {
                prev->next = curr->next;
            }
            delete curr;
            return true;
        }
        prev = curr;
        curr = curr->next;
    }
    return false;
}

void freeStudentClassList(SVDangKyNode*& head) {
    while (head != nullptr) {
        SVDangKyNode* temp = head;
        head = head->next;
        delete temp;
    }
}

void appendLopHP(LopHPNode*& head, const LopHocPhan& lop) {
    LopHPNode* newNode = new LopHPNode{lop, nullptr};
    if (head == nullptr) {
        head = newNode;
        return;
    }
    LopHPNode* curr = head;
    while (curr->next != nullptr) {
        curr = curr->next;
    }
    curr->next = newNode;
}

LopHocPhan* findLopHP(LopHPNode* head, const std::string& maLop) {
    LopHPNode* curr = head;
    while (curr != nullptr) {
        if (curr->data.maLop == maLop) {
            return &(curr->data);
        }
        curr = curr->next;
    }
    return nullptr;
}

int countLopHP(const LopHPNode* head) {
    int count = 0;
    const LopHPNode* curr = head;
    while (curr != nullptr) {
        count++;
        curr = curr->next;
    }
    return count;
}

bool hasScheduleConflict(const LopHPNode* dsLop, const std::string& mssv, const LopHocPhan& targetLop) {
    int targetStart = targetLop.tietBatDau;
    int targetEnd = targetLop.tietBatDau + targetLop.soTiet - 1;

    const LopHPNode* curr = dsLop;
    while (curr != nullptr) {
        if (curr->data.maLop != targetLop.maLop &&
            curr->data.thu == targetLop.thu &&
            isStudentInClass(curr->data.dsSinhVienDK, mssv)) {
            int existStart = curr->data.tietBatDau;
            int existEnd = curr->data.tietBatDau + curr->data.soTiet - 1;
            if (!(targetEnd < existStart || existEnd < targetStart)) {
                return true;
            }
        }
        curr = curr->next;
    }
    return false;
}

void freeLopHPList(LopHPNode*& head) {
    while (head != nullptr) {
        LopHPNode* temp = head;
        head = head->next;
        freeStudentClassList(temp->data.dsSinhVienDK);
        freeWaitQueue(temp->data.hangDoiFront, temp->data.hangDoiRear);
        delete temp;
    }
}

static bool isRegisteredSameCourse(const LopHPNode* dsLop, const std::string& mssv, const std::string& maHP) {
    const LopHPNode* curr = dsLop;
    while (curr != nullptr) {
        if (curr->data.maHP == maHP && isStudentInClass(curr->data.dsSinhVienDK, mssv)) {
            return true;
        }
        curr = curr->next;
    }
    return false;
}

KetQuaDK registerStudentToClass(
    const HashTableSV& htSV,
    const HocPhanNode* dsHP,
    LopHPNode* dsLop,
    const std::string& mssv,
    const std::string& maLop,
    std::string& outMessage
) {
    if (mssv.empty() || maLop.empty()) {
        outMessage = "Vui lòng nhập đầy đủ MSSV và Mã lớp!";
        return KetQuaDK::Loi;
    }

    SinhVien* sv = findSinhVien(htSV, mssv);
    if (sv == nullptr) {
        outMessage = "Không tìm thấy sinh viên có MSSV: " + mssv;
        return KetQuaDK::Loi;
    }

    LopHocPhan* lop = findLopHP(dsLop, maLop);
    if (lop == nullptr) {
        outMessage = "Không tìm thấy lớp học phần: " + maLop;
        return KetQuaDK::Loi;
    }

    if (isStudentInClass(lop->dsSinhVienDK, mssv)) {
        outMessage = "Sinh viên " + sv->hoTen + " (" + mssv + ") đã đăng ký lớp " + maLop + " trước đó.";
        return KetQuaDK::CanhBao;
    }

    if (isRegisteredSameCourse(dsLop, mssv, lop->maHP)) {
        outMessage = "Sinh viên đã đăng ký một lớp khác của học phần " + lop->maHP + ".";
        return KetQuaDK::Loi;
    }

    const HocPhan* hp = findHocPhan(dsHP, lop->maHP);
    if (hp != nullptr && !hp->maHPTienQuyet.empty() && hp->maHPTienQuyet != "NONE") {
        if (!hasCompletedCourse(sv, hp->maHPTienQuyet)) {
            outMessage = "Chưa đạt học phần tiên quyết (" + hp->maHPTienQuyet + ") cho môn " + hp->tenHP + ".";
            return KetQuaDK::Loi;
        }
    }

    if (hasScheduleConflict(dsLop, mssv, *lop)) {
        outMessage = "Trùng lịch học (Thứ " + std::to_string(lop->thu) + ", tiết " +
                     std::to_string(lop->tietBatDau) + ") với lớp đã đăng ký!";
        return KetQuaDK::Loi;
    }

    if (lop->soLuongDaDK < lop->siSoMax) {
        addStudentToClassList(lop->dsSinhVienDK, sv->mssv, sv->hoTen, sv->namHoc);
        lop->soLuongDaDK++;
        outMessage = "Đăng ký thành công: " + sv->hoTen + " (" + mssv + ") -> lớp " + maLop + ".";
        return KetQuaDK::ThanhCong;
    }

    if (isInWaitQueue(lop->hangDoiFront, mssv)) {
        outMessage = "Sinh viên " + mssv + " đã có mặt trong hàng đợi của lớp " + maLop + ".";
        return KetQuaDK::CanhBao;
    }

    enqueueWaitStudent(lop->hangDoiFront, lop->hangDoiRear, sv->mssv, sv->hoTen, sv->namHoc);
    if (sv->namHoc >= 4) {
        outMessage = "Lớp " + maLop + " đã đầy! Đã đưa " + sv->hoTen + " vào hàng đợi (ƯU TIÊN năm cuối).";
    } else {
        outMessage = "Lớp " + maLop + " đã đầy! Đã đưa " + sv->hoTen + " vào cuối hàng đợi.";
    }
    return KetQuaDK::VaoHangDoi;
}

KetQuaDK cancelStudentFromClass(
    const HashTableSV& htSV,
    LopHPNode* dsLop,
    const std::string& mssv,
    const std::string& maLop,
    std::string& outMessage
) {
    if (mssv.empty() || maLop.empty()) {
        outMessage = "Vui lòng nhập đầy đủ MSSV và Mã lớp!";
        return KetQuaDK::Loi;
    }

    SinhVien* sv = findSinhVien(htSV, mssv);
    if (sv == nullptr) {
        outMessage = "Không tìm thấy sinh viên có MSSV: " + mssv;
        return KetQuaDK::Loi;
    }

    LopHocPhan* lop = findLopHP(dsLop, maLop);
    if (lop == nullptr) {
        outMessage = "Không tìm thấy lớp học phần: " + maLop;
        return KetQuaDK::Loi;
    }

    if (removeStudentFromClassList(lop->dsSinhVienDK, mssv)) {
        if (lop->soLuongDaDK > 0) {
            lop->soLuongDaDK--;
        }

        // Nếu hàng đợi có sinh viên chờ, tự động đôn sinh viên đầu hàng đợi vào lớp
        std::string nextMssv;
        std::string nextHoTen;
        int nextNamHoc = 0;
        if (dequeueWaitStudent(lop->hangDoiFront, lop->hangDoiRear, nextMssv, nextHoTen, nextNamHoc)) {
            addStudentToClassList(lop->dsSinhVienDK, nextMssv, nextHoTen, nextNamHoc);
            lop->soLuongDaDK++;
            outMessage = "Đã hủy lớp " + maLop + " cho " + sv->hoTen +
                         ". Tự động chuyển SV chờ " + nextHoTen + " (" + nextMssv + ") vào lớp!";
        } else {
            outMessage = "Hủy đăng ký thành công lớp " + maLop + " cho " + sv->hoTen + " (" + mssv + ").";
        }
        return KetQuaDK::ThanhCong;
    }

    if (removeFromWaitQueue(lop->hangDoiFront, lop->hangDoiRear, mssv)) {
        outMessage = "Đã rút sinh viên " + sv->hoTen + " khỏi hàng đợi lớp " + maLop + ".";
        return KetQuaDK::ThanhCong;
    }

    outMessage = "Sinh viên " + sv->hoTen + " (" + mssv + ") chưa đăng ký hoặc chưa chờ lớp " + maLop + ".";
    return KetQuaDK::CanhBao;
}
