#include "LinkedList.h"
#include "Queue.h"
#include <fstream>
#include <iomanip>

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

void syncLopHPWithHocPhan(LopHPNode* dsLopHP, const HocPhanNode* dsHocPhan) {
    if (dsHocPhan == nullptr) {
        return;
    }
    LopHPNode* curr = dsLopHP;
    while (curr != nullptr) {
        const HocPhan* hp = findHocPhan(dsHocPhan, curr->data.maHP);
        if (hp != nullptr) {
            if (curr->data.tenHP.empty()) {
                curr->data.tenHP = hp->tenHP;
            }
            if (curr->data.soTinChi <= 0) {
                curr->data.soTinChi = hp->soTinChi;
            }
            if (curr->data.maHPTienQuyet.empty() || curr->data.maHPTienQuyet == "NONE") {
                curr->data.maHPTienQuyet = hp->maHPTienQuyet;
            }
        }
        curr = curr->next;
    }
}

std::string getLopTenHP(const LopHocPhan& lop, const HocPhanNode* dsHP) {
    if (!lop.tenHP.empty()) {
        return lop.tenHP;
    }
    const HocPhan* hp = findHocPhan(dsHP, lop.maHP);
    if (hp != nullptr) {
        return hp->tenHP;
    }
    return lop.maHP;
}

int getLopSoTinChi(const LopHocPhan& lop, const HocPhanNode* dsHP) {
    if (lop.soTinChi > 0) {
        return lop.soTinChi;
    }
    const HocPhan* hp = findHocPhan(dsHP, lop.maHP);
    if (hp != nullptr) {
        return hp->soTinChi;
    }
    return 0;
}

std::string getLopTienQuyet(const LopHocPhan& lop, const HocPhanNode* dsHP) {
    if (!lop.maHPTienQuyet.empty() && lop.maHPTienQuyet != "NONE") {
        return lop.maHPTienQuyet;
    }
    const HocPhan* hp = findHocPhan(dsHP, lop.maHP);
    if (hp != nullptr && !hp->maHPTienQuyet.empty() && hp->maHPTienQuyet != "NONE") {
        return hp->maHPTienQuyet;
    }
    return "NONE";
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

int getStudentRegisteredCredits(const LopHPNode* dsLop, const HocPhanNode* dsHP, const std::string& mssv) {
    int totalCredits = 0;
    const LopHPNode* curr = dsLop;
    while (curr != nullptr) {
        if (isStudentInClass(curr->data.dsSinhVienDK, mssv)) {
            totalCredits += getLopSoTinChi(curr->data, dsHP);
        }
        curr = curr->next;
    }
    return totalCredits;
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

bool openNewLopHocPhan(
    LopHPNode*& dsLop,
    const HocPhanNode* dsHP,
    const LopHocPhan& newLop,
    std::string& outMessage
) {
    if (newLop.maLop.empty() || newLop.maHP.empty()) {
        outMessage = "Mã lớp và Mã học phần không được để trống!";
        return false;
    }
    if (findLopHP(dsLop, newLop.maLop) != nullptr) {
        outMessage = "Mã lớp " + newLop.maLop + " đã tồn tại!";
        return false;
    }
    if (newLop.thu < 2 || newLop.thu > 7) {
        outMessage = "Thứ học không hợp lệ (phải từ 2 đến 7)!";
        return false;
    }
    if (newLop.tietBatDau < 1 || newLop.tietBatDau > 12 || newLop.soTiet < 1) {
        outMessage = "Tiết bắt đầu hoặc số tiết không hợp lệ!";
        return false;
    }
    if (newLop.siSoMax <= 0) {
        outMessage = "Sĩ số tối đa phải lớn hơn 0!";
        return false;
    }

    LopHocPhan lop = newLop;
    const HocPhan* hp = findHocPhan(dsHP, lop.maHP);
    if (hp != nullptr) {
        if (lop.tenHP.empty()) {
            lop.tenHP = hp->tenHP;
        }
        if (lop.soTinChi <= 0) {
            lop.soTinChi = hp->soTinChi;
        }
        if (lop.maHPTienQuyet.empty() || lop.maHPTienQuyet == "NONE") {
            lop.maHPTienQuyet = hp->maHPTienQuyet;
        }
    }
    if (lop.maHPTienQuyet.empty()) {
        lop.maHPTienQuyet = "NONE";
    }
    lop.soLuongDaDK = 0;
    lop.dsSinhVienDK = nullptr;
    initWaitQueue(lop.hangDoiFront, lop.hangDoiRear);

    appendLopHP(dsLop, lop);
    outMessage = "Đã mở lớp học phần mới: " + lop.maLop + " (" + lop.maHP + ").";
    return true;
}

void filterAvailableClassesByHocPhan(
    const LopHPNode* dsLop,
    const std::string& maHP,
    const LopHocPhan**& outList,
    int& outCount
) {
    outList = nullptr;
    outCount = 0;

    const LopHPNode* curr = dsLop;
    while (curr != nullptr) {
        bool matchHP = (maHP.empty() || curr->data.maHP == maHP);
        if (matchHP && curr->data.soLuongDaDK < curr->data.siSoMax) {
            outCount++;
        }
        curr = curr->next;
    }

    if (outCount == 0) {
        return;
    }

    outList = new const LopHocPhan*[outCount];
    int idx = 0;
    curr = dsLop;
    while (curr != nullptr) {
        bool matchHP = (maHP.empty() || curr->data.maHP == maHP);
        if (matchHP && curr->data.soLuongDaDK < curr->data.siSoMax) {
            outList[idx++] = &(curr->data);
        }
        curr = curr->next;
    }
}

void freeFilteredClasses(const LopHocPhan**& list) {
    delete[] list;
    list = nullptr;
}

void printAvailableClassesByHocPhan(
    const LopHPNode* dsLop,
    const HocPhanNode* dsHP,
    const std::string& maHP,
    std::ostream& os
) {
    const LopHocPhan** list = nullptr;
    int count = 0;
    filterAvailableClassesByHocPhan(dsLop, maHP, list, count);

    os << "=== DANH SACH LOP CON CHO";
    if (!maHP.empty()) {
        os << " (Hoc phan: " << maHP << ")";
    }
    os << " - Tong: " << count << " lop ===\n";

    for (int i = 0; i < count; ++i) {
        const LopHocPhan* lop = list[i];
        int tietKT = lop->tietBatDau + lop->soTiet - 1;
        os << std::left << std::setw(8) << lop->maLop
           << " | " << std::setw(7) << lop->maHP
           << " | " << std::setw(32) << getLopTenHP(*lop, dsHP)
           << " | TC: " << getLopSoTinChi(*lop, dsHP)
           << " | Thu " << lop->thu << " (" << lop->tietBatDau << "-" << tietKT << ")"
           << " | Si so: " << lop->soLuongDaDK << "/" << lop->siSoMax << "\n";
    }

    freeFilteredClasses(list);
}

static bool isEligibleToEnroll(
    const HashTableSV& htSV,
    const HocPhanNode* dsHP,
    const LopHPNode* dsLop,
    const LopHocPhan& lop,
    const std::string& mssv,
    std::string& outReason
) {
    SinhVien* sv = findSinhVien(htSV, mssv);
    if (sv == nullptr) {
        outReason = "Không tìm thấy sinh viên có MSSV: " + mssv;
        return false;
    }

    if (isStudentInClass(lop.dsSinhVienDK, mssv)) {
        outReason = "Sinh viên đã đăng ký lớp " + lop.maLop + " trước đó.";
        return false;
    }

    if (isRegisteredSameCourse(dsLop, mssv, lop.maHP)) {
        outReason = "Sinh viên đã đăng ký một lớp khác của học phần " + lop.maHP + ".";
        return false;
    }

    std::string tienQuyet = getLopTienQuyet(lop, dsHP);
    if (!tienQuyet.empty() && tienQuyet != "NONE") {
        if (!hasCompletedCourse(sv, tienQuyet)) {
            outReason = "Chưa đạt học phần tiên quyết (" + tienQuyet + ") cho môn " +
                        getLopTenHP(lop, dsHP) + ".";
            return false;
        }
    }

    if (hasScheduleConflict(dsLop, mssv, lop)) {
        outReason = "Trùng lịch học (Thứ " + std::to_string(lop.thu) + ", tiết " +
                    std::to_string(lop.tietBatDau) + ") với lớp đã đăng ký!";
        return false;
    }

    int currentCredits = getStudentRegisteredCredits(dsLop, dsHP, mssv);
    int lopCredits = getLopSoTinChi(lop, dsHP);
    if (currentCredits + lopCredits > MAX_CREDITS_PER_SEMESTER) {
        outReason = "Vượt quá giới hạn " + std::to_string(MAX_CREDITS_PER_SEMESTER) +
                    " tín chỉ (hiện tại " + std::to_string(currentCredits) +
                    " + " + std::to_string(lopCredits) + " TC).";
        return false;
    }

    return true;
}

KetQuaDK registerStudentToClass(
    const HashTableSV& htSV,
    const HocPhanNode* dsHP,
    LopHPNode* dsLop,
    const std::string& mssv,
    const std::string& maLop,
    std::string& outMessage,
    bool uuTienNamCuoi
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

    std::string reason;
    if (!isEligibleToEnroll(htSV, dsHP, dsLop, *lop, mssv, reason)) {
        outMessage = reason;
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

    enqueueWaitStudent(lop->hangDoiFront, lop->hangDoiRear, sv->mssv, sv->hoTen, sv->namHoc, uuTienNamCuoi);
    if (uuTienNamCuoi && sv->namHoc >= 4) {
        outMessage = "Lớp " + maLop + " đã đầy! Đã đưa " + sv->hoTen + " vào hàng đợi (ƯU TIÊN năm cuối).";
    } else {
        outMessage = "Lớp " + maLop + " đã đầy! Đã đưa " + sv->hoTen + " vào hàng đợi chờ (FIFO).";
    }
    return KetQuaDK::VaoHangDoi;
}

static bool promoteEligibleFromWaitQueue(
    const HashTableSV& htSV,
    const HocPhanNode* dsHP,
    const LopHPNode* dsLop,
    LopHocPhan& lop,
    bool uuTienNamCuoi,
    std::string& outMssv,
    std::string& outHoTen
) {
    // Nếu bật ưu tiên năm cuối: xét lượt 1 cho SV năm cuối (namHoc >= 4),
    // sau đó mới xét lượt 2 cho SV năm dưới (namHoc < 4).
    // Nếu tắt ưu tiên: xét 1 lượt duy nhất theo đúng thứ tự FIFO.
    int maxPass = uuTienNamCuoi ? 2 : 1;
    for (int pass = 0; pass < maxPass; ++pass) {
        const WaitNode* curr = lop.hangDoiFront;
        while (curr != nullptr) {
            bool matchGroup = true;
            if (uuTienNamCuoi) {
                matchGroup = (pass == 0) ? (curr->namHoc >= 4) : (curr->namHoc < 4);
            }
            if (matchGroup) {
                std::string dummyReason;
                if (isEligibleToEnroll(htSV, dsHP, dsLop, lop, curr->mssv, dummyReason)) {
                    std::string chosenMssv = curr->mssv;
                    std::string chosenHoTen = curr->hoTen;
                    int chosenNamHoc = curr->namHoc;

                    removeFromWaitQueue(lop.hangDoiFront, lop.hangDoiRear, chosenMssv);
                    addStudentToClassList(lop.dsSinhVienDK, chosenMssv, chosenHoTen, chosenNamHoc);
                    lop.soLuongDaDK++;

                    outMssv = chosenMssv;
                    outHoTen = chosenHoTen;
                    return true;
                }
            }
            curr = curr->next;
        }
    }
    return false;
}

KetQuaDK cancelStudentFromClass(
    const HashTableSV& htSV,
    LopHPNode* dsLop,
    const std::string& mssv,
    const std::string& maLop,
    std::string& outMessage,
    const HocPhanNode* dsHP,
    bool uuTienNamCuoi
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

        // Tự động xét sinh viên trong hàng đợi và chuyển vào lớp nếu thỏa điều kiện
        std::string nextMssv;
        std::string nextHoTen;
        if (lop->soLuongDaDK < lop->siSoMax &&
            promoteEligibleFromWaitQueue(htSV, dsHP, dsLop, *lop, uuTienNamCuoi, nextMssv, nextHoTen)) {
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

static bool compareTimetableSlot(const LopHocPhan* a, const LopHocPhan* b) {
    if (a->thu != b->thu) {
        return a->thu < b->thu;
    }
    if (a->tietBatDau != b->tietBatDau) {
        return a->tietBatDau < b->tietBatDau;
    }
    return a->maLop < b->maLop;
}

static void quickSortTimetable(const LopHocPhan** arr, int left, int right) {
    if (left >= right) {
        return;
    }
    const LopHocPhan* pivot = arr[left + (right - left) / 2];
    int i = left;
    int j = right;
    while (i <= j) {
        while (compareTimetableSlot(arr[i], pivot)) {
            i++;
        }
        while (compareTimetableSlot(pivot, arr[j])) {
            j--;
        }
        if (i <= j) {
            const LopHocPhan* temp = arr[i];
            arr[i] = arr[j];
            arr[j] = temp;
            i++;
            j--;
        }
    }
    if (left < j) {
        quickSortTimetable(arr, left, j);
    }
    if (i < right) {
        quickSortTimetable(arr, i, right);
    }
}

void printStudentTimetable(
    const HashTableSV& htSV,
    const HocPhanNode* dsHP,
    const LopHPNode* dsLop,
    const std::string& mssv,
    std::ostream& os
) {
    SinhVien* sv = findSinhVien(htSV, mssv);
    if (sv == nullptr) {
        os << "Không tìm thấy sinh viên có MSSV: " << mssv << "\n";
        return;
    }

    int count = 0;
    const LopHPNode* curr = dsLop;
    while (curr != nullptr) {
        if (isStudentInClass(curr->data.dsSinhVienDK, mssv)) {
            count++;
        }
        curr = curr->next;
    }

    os << "================ THOI KHOA BIEU SINH VIEN ================\n";
    os << "MSSV   : " << sv->mssv << "\n";
    os << "Ho ten : " << sv->hoTen << " (Nam " << sv->namHoc << ")\n";

    if (count == 0) {
        os << "(Chua dang ky lop hoc phan nao)\n";
        os << "Tong so tin chi: 0 / " << MAX_CREDITS_PER_SEMESTER << "\n";
        os << "==========================================================\n";
        return;
    }

    const LopHocPhan** classes = new const LopHocPhan*[count];
    int idx = 0;
    curr = dsLop;
    while (curr != nullptr) {
        if (isStudentInClass(curr->data.dsSinhVienDK, mssv)) {
            classes[idx++] = &(curr->data);
        }
        curr = curr->next;
    }

    quickSortTimetable(classes, 0, count - 1);

    int totalCredits = 0;
    for (int i = 0; i < count; ++i) {
        const LopHocPhan* lop = classes[i];
        int soTC = getLopSoTinChi(*lop, dsHP);
        int tietKT = lop->tietBatDau + lop->soTiet - 1;
        totalCredits += soTC;
        os << "Thu " << lop->thu
           << " | Tiet " << std::setw(2) << lop->tietBatDau << "-" << std::setw(2) << tietKT
           << " | " << std::left << std::setw(8) << lop->maLop
           << " | " << std::setw(7) << lop->maHP
           << " | " << std::setw(32) << getLopTenHP(*lop, dsHP)
           << " | " << soTC << " TC\n";
    }

    os << "----------------------------------------------------------\n";
    os << "Tong so lop: " << count << " | Tong so tin chi: " << totalCredits
       << " / " << MAX_CREDITS_PER_SEMESTER << "\n";
    os << "==========================================================\n";

    delete[] classes;
}

bool exportStudentTimetable(
    const HashTableSV& htSV,
    const HocPhanNode* dsHP,
    const LopHPNode* dsLop,
    const std::string& mssv,
    const std::string& filePath
) {
    std::ofstream fout(filePath.c_str());
    if (!fout.is_open()) {
        return false;
    }
    printStudentTimetable(htSV, dsHP, dsLop, mssv, fout);
    return fout.good();
}

static void quickSortLowEnrollment(LowEnrollmentClass* arr, int left, int right) {
    if (left >= right) {
        return;
    }
    double pivot = arr[left + (right - left) / 2].tiLe;
    int i = left;
    int j = right;
    while (i <= j) {
        while (arr[i].tiLe < pivot) {
            i++;
        }
        while (arr[j].tiLe > pivot) {
            j--;
        }
        if (i <= j) {
            LowEnrollmentClass temp = arr[i];
            arr[i] = arr[j];
            arr[j] = temp;
            i++;
            j--;
        }
    }
    if (left < j) {
        quickSortLowEnrollment(arr, left, j);
    }
    if (i < right) {
        quickSortLowEnrollment(arr, i, right);
    }
}

void getLowEnrollmentClasses(
    const LopHPNode* dsLop,
    const HocPhanNode* dsHP,
    double thresholdRatio,
    LowEnrollmentClass*& outList,
    int& outCount
) {
    outList = nullptr;
    outCount = 0;

    const LopHPNode* curr = dsLop;
    while (curr != nullptr) {
        if (curr->data.siSoMax > 0) {
            double ratio = static_cast<double>(curr->data.soLuongDaDK) /
                           static_cast<double>(curr->data.siSoMax);
            if (ratio < thresholdRatio) {
                outCount++;
            }
        }
        curr = curr->next;
    }

    if (outCount == 0) {
        return;
    }

    outList = new LowEnrollmentClass[outCount];
    int idx = 0;
    curr = dsLop;
    while (curr != nullptr) {
        if (curr->data.siSoMax > 0) {
            double ratio = static_cast<double>(curr->data.soLuongDaDK) /
                           static_cast<double>(curr->data.siSoMax);
            if (ratio < thresholdRatio) {
                outList[idx].maLop = curr->data.maLop;
                outList[idx].maHP = curr->data.maHP;
                outList[idx].tenHP = getLopTenHP(curr->data, dsHP);
                outList[idx].soLuongDaDK = curr->data.soLuongDaDK;
                outList[idx].siSoMax = curr->data.siSoMax;
                outList[idx].tiLe = ratio;
                idx++;
            }
        }
        curr = curr->next;
    }

    quickSortLowEnrollment(outList, 0, outCount - 1);
}

void freeLowEnrollmentClasses(LowEnrollmentClass*& list) {
    delete[] list;
    list = nullptr;
}

void printLowEnrollmentReport(
    const LopHPNode* dsLop,
    const HocPhanNode* dsHP,
    double thresholdRatio,
    std::ostream& os
) {
    LowEnrollmentClass* list = nullptr;
    int count = 0;
    getLowEnrollmentClasses(dsLop, dsHP, thresholdRatio, list, count);

    os << "=== THONG KE LOP CO TI LE DANG KY THAP (< "
       << std::fixed << std::setprecision(1) << (thresholdRatio * 100.0)
       << "%) - DE XUAT HUY LOP ===\n";
    os << "Tong so lop de xuat huy: " << count << "\n";

    for (int i = 0; i < count; ++i) {
        os << std::left << std::setw(8) << list[i].maLop
           << " | " << std::setw(7) << list[i].maHP
           << " | " << std::setw(32) << list[i].tenHP
           << " | Si so: " << std::setw(2) << list[i].soLuongDaDK
           << "/" << std::setw(2) << list[i].siSoMax
           << " (" << std::fixed << std::setprecision(1) << (list[i].tiLe * 100.0) << "%)\n";
    }

    freeLowEnrollmentClasses(list);
}
