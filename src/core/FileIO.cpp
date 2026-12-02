#include "FileIO.h"
#include "Queue.h"
#include <cstdlib>
#include <fstream>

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

bool loadHocPhan(const std::string& filePath, HocPhanNode*& dsHocPhan) {
    std::ifstream fin(filePath.c_str());
    if (!fin.is_open()) {
        return false;
    }

    std::string line;
    while (std::getline(fin, line)) {
        line = trimLine(line);
        if (line.empty()) {
            continue;
        }
        std::size_t pos = 0;
        std::string maHP, tenHP, tinChiStr, tienQuyet;
        if (!extractField(line, pos, maHP)) continue;
        if (!extractField(line, pos, tenHP)) continue;
        if (!extractField(line, pos, tinChiStr)) continue;
        if (!extractField(line, pos, tienQuyet)) tienQuyet = "NONE";

        HocPhan hp;
        hp.maHP = maHP;
        hp.tenHP = tenHP;
        hp.soTinChi = std::atoi(tinChiStr.c_str());
        hp.maHPTienQuyet = tienQuyet.empty() ? "NONE" : tienQuyet;
        appendHocPhan(dsHocPhan, hp);
    }
    return true;
}

bool loadSinhVien(const std::string& filePath, HashTableSV& htSinhVien) {
    std::ifstream fin(filePath.c_str());
    if (!fin.is_open()) {
        return false;
    }

    std::string line;
    while (std::getline(fin, line)) {
        line = trimLine(line);
        if (line.empty()) {
            continue;
        }
        std::size_t pos = 0;
        std::string mssv, hoTen, namHocStr, dsDaHocStr;
        if (!extractField(line, pos, mssv)) continue;
        if (!extractField(line, pos, hoTen)) continue;
        if (!extractField(line, pos, namHocStr)) continue;
        if (!extractField(line, pos, dsDaHocStr)) dsDaHocStr = "NONE";

        SinhVien sv;
        sv.mssv = mssv;
        sv.hoTen = hoTen;
        sv.namHoc = std::atoi(namHocStr.c_str());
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
    }
    return true;
}

bool loadLopHocPhan(const std::string& filePath, LopHPNode*& dsLopHP) {
    std::ifstream fin(filePath.c_str());
    if (!fin.is_open()) {
        return false;
    }

    std::string line;
    while (std::getline(fin, line)) {
        line = trimLine(line);
        if (line.empty()) {
            continue;
        }
        std::size_t pos = 0;
        std::string maLop, maHP, thuStr, tietBDStr, soTietStr, siSoMaxStr, daDKStr;
        if (!extractField(line, pos, maLop)) continue;
        if (!extractField(line, pos, maHP)) continue;
        if (!extractField(line, pos, thuStr)) continue;
        if (!extractField(line, pos, tietBDStr)) continue;
        if (!extractField(line, pos, soTietStr)) continue;
        if (!extractField(line, pos, siSoMaxStr)) continue;
        if (!extractField(line, pos, daDKStr)) daDKStr = "0";

        LopHocPhan lop;
        lop.maLop = maLop;
        lop.maHP = maHP;
        lop.thu = std::atoi(thuStr.c_str());
        lop.tietBatDau = std::atoi(tietBDStr.c_str());
        lop.soTiet = std::atoi(soTietStr.c_str());
        lop.siSoMax = std::atoi(siSoMaxStr.c_str());
        lop.soLuongDaDK = std::atoi(daDKStr.c_str());
        lop.dsSinhVienDK = nullptr;
        initWaitQueue(lop.hangDoiFront, lop.hangDoiRear);

        appendLopHP(dsLopHP, lop);
    }
    return true;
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
             << lop.soLuongDaDK << "\n";
        curr = curr->next;
    }
    return true;
}
