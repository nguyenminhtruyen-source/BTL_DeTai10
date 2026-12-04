#include "FileIO.h"
#include "Queue.h"
#include <cstdlib>
#include <ctime>
#include <fstream>

static void resetStats(FileLoadStats* stats) {
    if (stats != nullptr) {
        stats->fileOpened = false;
        stats->linesRead = 0;
        stats->recordsLoaded = 0;
        stats->skippedInvalid = 0;
        stats->skippedDuplicate = 0;
    }
}

static std::string stripUtf8Bom(const std::string& s) {
    if (s.length() >= 3 &&
        static_cast<unsigned char>(s[0]) == 0xEF &&
        static_cast<unsigned char>(s[1]) == 0xBB &&
        static_cast<unsigned char>(s[2]) == 0xBF) {
        return s.substr(3);
    }
    return s;
}

static std::string trimLine(const std::string& s) {
    std::size_t start = 0;
    while (start < s.length() && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r' || s[start] == '\n')) {
        start++;
    }
    std::size_t end = s.length();
    while (end > start && (s[end - 1] == ' ' || s[end - 1] == '\t' || s[end - 1] == '\r' || s[end - 1] == '\n')) {
        end--;
    }
    return s.substr(start, end - start);
}

static bool extractField(const std::string& line, std::size_t& pos, std::string& outField) {
    if (pos > line.length()) {
        return false;
    }
    std::size_t sep = line.find('|', pos);
    if (sep == std::string::npos) {
        outField = trimLine(line.substr(pos));
        pos = line.length() + 1;
    } else {
        outField = trimLine(line.substr(pos, sep - pos));
        pos = sep + 1;
    }
    return true;
}

static bool parseIntStrict(const std::string& s, int& outVal) {
    if (s.empty()) {
        return false;
    }
    std::size_t i = 0;
    bool negative = false;
    if (s[0] == '-') {
        negative = true;
        i = 1;
    } else if (s[0] == '+') {
        i = 1;
    }
    if (i >= s.length()) {
        return false;
    }
    long long acc = 0;
    for (; i < s.length(); ++i) {
        char ch = s[i];
        if (ch < '0' || ch > '9') {
            return false;
        }
        acc = acc * 10 + (ch - '0');
        if (acc > 1000000000LL) {
            return false;
        }
    }
    outVal = static_cast<int>(negative ? -acc : acc);
    return true;
}

std::string resolveDataPath(const std::string& filename) {
    const std::string candidates[3] = {
        "data/" + filename,
        "../data/" + filename,
        "../../data/" + filename
    };
    for (int i = 0; i < 3; ++i) {
        std::ifstream testFile(candidates[i].c_str());
        if (testFile.is_open()) {
            return candidates[i];
        }
    }
    return "data/" + filename;
}

bool loadHocPhan(const std::string& filePath, HocPhanNode*& dsHocPhan, FileLoadStats* outStats) {
    resetStats(outStats);
    std::ifstream fin(filePath.c_str());
    if (!fin.is_open()) {
        return false;
    }
    if (outStats != nullptr) {
        outStats->fileOpened = true;
    }

    std::string line;
    bool firstLine = true;
    while (std::getline(fin, line)) {
        if (firstLine) {
            line = stripUtf8Bom(line);
            firstLine = false;
        }
        line = trimLine(line);
        if (line.empty() || line[0] == '#') {
            continue;
        }
        if (outStats != nullptr) {
            outStats->linesRead++;
        }

        std::size_t pos = 0;
        std::string maHP, tenHP, tinChiStr, tienQuyet;
        if (!extractField(line, pos, maHP) ||
            !extractField(line, pos, tenHP) ||
            !extractField(line, pos, tinChiStr)) {
            if (outStats != nullptr) outStats->skippedInvalid++;
            continue;
        }
        if (!extractField(line, pos, tienQuyet)) {
            tienQuyet = "NONE";
        }

        int soTinChi = 0;
        if (maHP.empty() || tenHP.empty() || !parseIntStrict(tinChiStr, soTinChi) ||
            soTinChi < 1 || soTinChi > 10) {
            if (outStats != nullptr) outStats->skippedInvalid++;
            continue;
        }

        if (findHocPhan(dsHocPhan, maHP) != nullptr) {
            if (outStats != nullptr) outStats->skippedDuplicate++;
            continue;
        }

        HocPhan hp;
        hp.maHP = maHP;
        hp.tenHP = tenHP;
        hp.soTinChi = soTinChi;
        hp.maHPTienQuyet = tienQuyet.empty() ? "NONE" : tienQuyet;
        appendHocPhan(dsHocPhan, hp);

        if (outStats != nullptr) {
            outStats->recordsLoaded++;
        }
    }
    return true;
}

bool loadSinhVien(const std::string& filePath, HashTableSV& htSinhVien, FileLoadStats* outStats) {
    resetStats(outStats);
    std::ifstream fin(filePath.c_str());
    if (!fin.is_open()) {
        return false;
    }
    if (outStats != nullptr) {
        outStats->fileOpened = true;
    }

    std::string line;
    bool firstLine = true;
    while (std::getline(fin, line)) {
        if (firstLine) {
            line = stripUtf8Bom(line);
            firstLine = false;
        }
        line = trimLine(line);
        if (line.empty() || line[0] == '#') {
            continue;
        }
        if (outStats != nullptr) {
            outStats->linesRead++;
        }

        std::size_t pos = 0;
        std::string mssv, hoTen, namHocStr, dsDaHocStr;
        if (!extractField(line, pos, mssv) ||
            !extractField(line, pos, hoTen) ||
            !extractField(line, pos, namHocStr)) {
            if (outStats != nullptr) outStats->skippedInvalid++;
            continue;
        }
        if (!extractField(line, pos, dsDaHocStr)) {
            dsDaHocStr = "NONE";
        }

        int namHoc = 0;
        if (mssv.empty() || hoTen.empty() || !parseIntStrict(namHocStr, namHoc) ||
            namHoc < 1 || namHoc > 6) {
            if (outStats != nullptr) outStats->skippedInvalid++;
            continue;
        }

        if (findSinhVien(htSinhVien, mssv) != nullptr) {
            if (outStats != nullptr) outStats->skippedDuplicate++;
            continue;
        }

        SinhVien sv;
        sv.mssv = mssv;
        sv.hoTen = hoTen;
        sv.namHoc = namHoc;
        sv.dsHPDaHoc = nullptr;

        if (!dsDaHocStr.empty() && dsDaHocStr != "NONE") {
            std::size_t cpos = 0;
            while (cpos <= dsDaHocStr.length()) {
                std::size_t comma = dsDaHocStr.find(',', cpos);
                std::string code;
                if (comma == std::string::npos) {
                    code = trimLine(dsDaHocStr.substr(cpos));
                    cpos = dsDaHocStr.length() + 1;
                } else {
                    code = trimLine(dsDaHocStr.substr(cpos, comma - cpos));
                    cpos = comma + 1;
                }
                if (!code.empty() && code != "NONE") {
                    addCompletedCourse(sv, code);
                }
            }
        }

        insertSinhVien(htSinhVien, sv);
        freeCompletedCourses(sv.dsHPDaHoc);

        if (outStats != nullptr) {
            outStats->recordsLoaded++;
        }
    }
    return true;
}

bool loadLopHocPhan(
    const std::string& filePath,
    LopHPNode*& dsLopHP,
    const HocPhanNode* dsHocPhan,
    const HashTableSV* htSinhVien,
    FileLoadStats* outStats
) {
    resetStats(outStats);
    std::ifstream fin(filePath.c_str());
    if (!fin.is_open()) {
        return false;
    }
    if (outStats != nullptr) {
        outStats->fileOpened = true;
    }

    std::string line;
    bool firstLine = true;
    while (std::getline(fin, line)) {
        if (firstLine) {
            line = stripUtf8Bom(line);
            firstLine = false;
        }
        line = trimLine(line);
        if (line.empty() || line[0] == '#') {
            continue;
        }
        if (outStats != nullptr) {
            outStats->linesRead++;
        }

        std::size_t pos = 0;
        std::string maLop, maHP, thuStr, tietBDStr, soTietStr, siSoMaxStr, daDKStr;
        std::string dsSVStr, dsChoStr;
        if (!extractField(line, pos, maLop) ||
            !extractField(line, pos, maHP) ||
            !extractField(line, pos, thuStr) ||
            !extractField(line, pos, tietBDStr) ||
            !extractField(line, pos, soTietStr) ||
            !extractField(line, pos, siSoMaxStr)) {
            if (outStats != nullptr) outStats->skippedInvalid++;
            continue;
        }
        if (!extractField(line, pos, daDKStr)) {
            daDKStr = "0";
        }
        if (!extractField(line, pos, dsSVStr)) {
            dsSVStr = "NONE";
        }
        if (!extractField(line, pos, dsChoStr)) {
            dsChoStr = "NONE";
        }

        int thu = 0, tietBD = 0, soTiet = 0, siSoMax = 0, daDK = 0;
        if (maLop.empty() || maHP.empty() ||
            !parseIntStrict(thuStr, thu) ||
            !parseIntStrict(tietBDStr, tietBD) ||
            !parseIntStrict(soTietStr, soTiet) ||
            !parseIntStrict(siSoMaxStr, siSoMax) ||
            !parseIntStrict(daDKStr, daDK)) {
            if (outStats != nullptr) outStats->skippedInvalid++;
            continue;
        }

        // Kiểm tra miền giá trị hợp lệ
        if (thu < 2 || thu > 7 ||
            tietBD < 1 || tietBD > 12 ||
            soTiet < 1 || tietBD + soTiet - 1 > 15 ||
            siSoMax <= 0 || siSoMax > 500 ||
            daDK < 0 || daDK > siSoMax) {
            if (outStats != nullptr) outStats->skippedInvalid++;
            continue;
        }

        // Nếu có danh mục học phần, kiểm tra maHP phải tồn tại
        const HocPhan* hp = nullptr;
        if (dsHocPhan != nullptr) {
            hp = findHocPhan(dsHocPhan, maHP);
            if (hp == nullptr) {
                if (outStats != nullptr) outStats->skippedInvalid++;
                continue;
            }
        }

        if (findLopHP(dsLopHP, maLop) != nullptr) {
            if (outStats != nullptr) outStats->skippedDuplicate++;
            continue;
        }

        LopHocPhan lop;
        lop.maLop = maLop;
        lop.maHP = maHP;
        lop.tenHP = (hp != nullptr) ? hp->tenHP : "";
        lop.soTinChi = (hp != nullptr) ? hp->soTinChi : 0;
        lop.maHPTienQuyet = (hp != nullptr) ? hp->maHPTienQuyet : "NONE";
        lop.thu = thu;
        lop.tietBatDau = tietBD;
        lop.soTiet = soTiet;
        lop.siSoMax = siSoMax;
        lop.soLuongDaDK = daDK;
        lop.dsSinhVienDK = nullptr;
        initWaitQueue(lop.hangDoiFront, lop.hangDoiRear);

        // Khôi phục danh sách SV đã đăng ký nếu tệp có cột thứ 8 và đã nạp bảng băm SV
        if (htSinhVien != nullptr && !dsSVStr.empty() && dsSVStr != "NONE") {
            int restoredCount = 0;
            std::size_t cpos = 0;
            while (cpos <= dsSVStr.length()) {
                std::size_t comma = dsSVStr.find(',', cpos);
                std::string mssv;
                if (comma == std::string::npos) {
                    mssv = trimLine(dsSVStr.substr(cpos));
                    cpos = dsSVStr.length() + 1;
                } else {
                    mssv = trimLine(dsSVStr.substr(cpos, comma - cpos));
                    cpos = comma + 1;
                }
                if (!mssv.empty() && mssv != "NONE" && restoredCount < lop.siSoMax) {
                    SinhVien* sv = findSinhVien(*htSinhVien, mssv);
                    if (sv != nullptr && !isStudentInClass(lop.dsSinhVienDK, mssv)) {
                        addStudentToClassList(lop.dsSinhVienDK, sv->mssv, sv->hoTen, sv->namHoc);
                        restoredCount++;
                    }
                }
            }
            if (restoredCount > lop.soLuongDaDK) {
                lop.soLuongDaDK = restoredCount;
            }
        }

        // Khôi phục hàng đợi chờ nếu tệp có cột thứ 9 và đã nạp bảng băm SV
        if (htSinhVien != nullptr && !dsChoStr.empty() && dsChoStr != "NONE") {
            std::size_t cpos = 0;
            while (cpos <= dsChoStr.length()) {
                std::size_t comma = dsChoStr.find(',', cpos);
                std::string mssv;
                if (comma == std::string::npos) {
                    mssv = trimLine(dsChoStr.substr(cpos));
                    cpos = dsChoStr.length() + 1;
                } else {
                    mssv = trimLine(dsChoStr.substr(cpos, comma - cpos));
                    cpos = comma + 1;
                }
                if (!mssv.empty() && mssv != "NONE") {
                    SinhVien* sv = findSinhVien(*htSinhVien, mssv);
                    if (sv != nullptr &&
                        !isStudentInClass(lop.dsSinhVienDK, mssv) &&
                        !isInWaitQueue(lop.hangDoiFront, mssv)) {
                        // Giữ nguyên thứ tự đã lưu trong tệp (FIFO)
                        enqueueWaitStudent(lop.hangDoiFront, lop.hangDoiRear, sv->mssv, sv->hoTen, sv->namHoc, false);
                    }
                }
            }
        }

        appendLopHP(dsLopHP, lop);
        if (outStats != nullptr) {
            outStats->recordsLoaded++;
        }
    }
    return true;
}

bool saveHocPhan(const std::string& filePath, const HocPhanNode* dsHocPhan) {
    std::ofstream fout(filePath.c_str());
    if (!fout.is_open()) {
        return false;
    }

    const HocPhanNode* curr = dsHocPhan;
    while (curr != nullptr) {
        const HocPhan& hp = curr->data;
        fout << hp.maHP << "|"
             << hp.tenHP << "|"
             << hp.soTinChi << "|"
             << (hp.maHPTienQuyet.empty() ? "NONE" : hp.maHPTienQuyet) << "\n";
        curr = curr->next;
    }
    return fout.good();
}

bool saveSinhVien(const std::string& filePath, const HashTableSV& htSinhVien) {
    std::ofstream fout(filePath.c_str());
    if (!fout.is_open()) {
        return false;
    }

    if (htSinhVien.buckets == nullptr || htSinhVien.tableSize <= 0) {
        return fout.good();
    }

    for (int i = 0; i < htSinhVien.tableSize; ++i) {
        const HashNodeSV* curr = htSinhVien.buckets[i];
        while (curr != nullptr) {
            const SinhVien& sv = curr->data;
            fout << sv.mssv << "|"
                 << sv.hoTen << "|"
                 << sv.namHoc << "|";

            const MaHPNode* hp = sv.dsHPDaHoc;
            if (hp == nullptr) {
                fout << "NONE";
            } else {
                bool first = true;
                while (hp != nullptr) {
                    if (!first) {
                        fout << ",";
                    }
                    fout << hp->maHP;
                    first = false;
                    hp = hp->next;
                }
            }
            fout << "\n";
            curr = curr->next;
        }
    }
    return fout.good();
}

bool saveLopHocPhan(const std::string& filePath, const LopHPNode* dsLopHP) {
    std::ofstream fout(filePath.c_str());
    if (!fout.is_open()) {
        return false;
    }

    const LopHPNode* curr = dsLopHP;
    while (curr != nullptr) {
        const LopHocPhan& lop = curr->data;
        fout << lop.maLop << "|"
             << lop.maHP << "|"
             << lop.thu << "|"
             << lop.tietBatDau << "|"
             << lop.soTiet << "|"
             << lop.siSoMax << "|"
             << lop.soLuongDaDK << "|";

        // Cột 8: danh sách MSSV đã đăng ký
        if (lop.dsSinhVienDK == nullptr) {
            fout << "NONE";
        } else {
            const SVDangKyNode* sv = lop.dsSinhVienDK;
            bool first = true;
            while (sv != nullptr) {
                if (!first) fout << ",";
                fout << sv->mssv;
                first = false;
                sv = sv->next;
            }
        }
        fout << "|";

        // Cột 9: danh sách MSSV trong hàng đợi chờ
        if (lop.hangDoiFront == nullptr) {
            fout << "NONE";
        } else {
            const WaitNode* w = lop.hangDoiFront;
            bool first = true;
            while (w != nullptr) {
                if (!first) fout << ",";
                fout << w->mssv;
                first = false;
                w = w->next;
            }
        }
        fout << "\n";
        curr = curr->next;
    }
    return fout.good();
}

bool loadAllData(
    const std::string& pathHP,
    const std::string& pathSV,
    const std::string& pathLHP,
    HocPhanNode*& dsHocPhan,
    HashTableSV& htSinhVien,
    LopHPNode*& dsLopHP,
    FileLoadStats* statsHP,
    FileLoadStats* statsSV,
    FileLoadStats* statsLHP
) {
    bool okHP = loadHocPhan(pathHP, dsHocPhan, statsHP);
    bool okSV = loadSinhVien(pathSV, htSinhVien, statsSV);
    bool okLHP = loadLopHocPhan(pathLHP, dsLopHP, dsHocPhan, &htSinhVien, statsLHP);
    return okHP && okSV && okLHP;
}

bool saveAllData(
    const std::string& pathHP,
    const std::string& pathSV,
    const std::string& pathLHP,
    const HocPhanNode* dsHocPhan,
    const HashTableSV& htSinhVien,
    const LopHPNode* dsLopHP
) {
    bool okHP = saveHocPhan(pathHP, dsHocPhan);
    bool okSV = saveSinhVien(pathSV, htSinhVien);
    bool okLHP = saveLopHocPhan(pathLHP, dsLopHP);
    return okHP && okSV && okLHP;
}

// Bộ sinh số giả ngẫu nhiên Xorshift64 dùng cho sinh dữ liệu thực nghiệm
static unsigned long long ioNextRand64(unsigned long long& state) {
    unsigned long long x = state;
    x ^= (x << 13);
    x ^= (x >> 7);
    x ^= (x << 17);
    state = x;
    return x;
}

static int ioRandInt(unsigned long long& state, int minVal, int maxVal) {
    if (maxVal <= minVal) {
        return minVal;
    }
    unsigned long long span = static_cast<unsigned long long>(maxVal - minVal + 1);
    return minVal + static_cast<int>(ioNextRand64(state) % span);
}

static std::string ioFormatCode(const std::string& prefix, int num, int width) {
    std::string s = std::to_string(num);
    while (static_cast<int>(s.length()) < width) {
        s = "0" + s;
    }
    return prefix + s;
}

bool generateSimulationDataset(
    const std::string& hpPath,
    const std::string& svPath,
    const std::string& lhpPath,
    int numStudents,
    int numCourses,
    int classesPerCourse,
    int classCapacity,
    unsigned long long seed
) {
    if (numStudents <= 0) numStudents = 10000;
    if (numCourses <= 0) numCourses = 40;
    if (classesPerCourse <= 0) classesPerCourse = 5;
    if (classCapacity <= 0) classCapacity = 80;

    unsigned long long rng = seed;
    if (rng == 0ULL) {
        rng = static_cast<unsigned long long>(std::time(nullptr)) ^ 0x9E3779B97F4A7C15ULL;
    }
    if (rng == 0ULL) {
        rng = 123456789012345ULL;
    }

    // 1. Sinh tệp học phần
    std::ofstream fHP(hpPath.c_str());
    if (!fHP.is_open()) {
        return false;
    }
    std::string* courseCodes = new std::string[numCourses];
    for (int c = 0; c < numCourses; ++c) {
        courseCodes[c] = ioFormatCode("HP", c + 1, 3);
        int tinChi = 2 + (c % 3); // 2..4 tín chỉ
        std::string tienQuyet = "NONE";
        if (c >= 10 && (c % 3 == 0)) {
            tienQuyet = courseCodes[c % 10];
        }
        fHP << courseCodes[c] << "|Hoc phan " << courseCodes[c] << "|"
            << tinChi << "|" << tienQuyet << "\n";
    }
    fHP.close();

    // 2. Sinh tệp 10.000+ sinh viên
    std::ofstream fSV(svPath.c_str());
    if (!fSV.is_open()) {
        delete[] courseCodes;
        return false;
    }
    const char* hoArr[8] = {"Nguyen", "Tran", "Le", "Pham", "Huynh", "Vo", "Dang", "Bui"};
    const char* demArr[6] = {"Minh", "Hoang", "Ngoc", "Gia", "Thanh", "Bao"};
    const char* tenArr[8] = {"Tuan", "Anh", "Nam", "Han", "Thinh", "Thao", "Khang", "Linh"};

    int baseCourses = (numCourses < 10) ? numCourses : 10;
    for (int s = 0; s < numStudents; ++s) {
        std::string mssv = ioFormatCode("2551", s + 1, 6);
        std::string hoTen = std::string(hoArr[ioRandInt(rng, 0, 7)]) + " " +
                            std::string(demArr[ioRandInt(rng, 0, 5)]) + " " +
                            std::string(tenArr[ioRandInt(rng, 0, 7)]);
        int namHoc = ioRandInt(rng, 1, 4);
        int completedCount = namHoc * 2 + ioRandInt(rng, 0, 2);
        if (completedCount > baseCourses) {
            completedCount = baseCourses;
        }

        fSV << mssv << "|" << hoTen << "|" << namHoc << "|";
        if (completedCount == 0) {
            fSV << "NONE";
        } else {
            for (int m = 0; m < completedCount; ++m) {
                if (m > 0) fSV << ",";
                fSV << courseCodes[m];
            }
        }
        fSV << "\n";
    }
    fSV.close();

    // 3. Sinh tệp lớp học phần
    std::ofstream fLHP(lhpPath.c_str());
    if (!fLHP.is_open()) {
        delete[] courseCodes;
        return false;
    }
    const int startSlots[4] = {1, 4, 7, 10};
    int idx = 0;
    for (int c = 0; c < numCourses; ++c) {
        for (int k = 0; k < classesPerCourse; ++k) {
            std::string maLop = ioFormatCode("SLHP", idx + 1, 4);
            int thu = 2 + (idx % 6);
            int tietBD = startSlots[(idx / 6) % 4];
            int soTiet = 3;
            fLHP << maLop << "|" << courseCodes[c] << "|"
                 << thu << "|" << tietBD << "|" << soTiet << "|"
                 << classCapacity << "|0|NONE|NONE\n";
            idx++;
        }
    }
    fLHP.close();

    delete[] courseCodes;
    return true;
}
