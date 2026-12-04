#include "Simulation.h"
#include "FileIO.h"
#include "LinkedList.h"
#include "Queue.h"
#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <string>

// Bộ sinh số giả ngẫu nhiên Xorshift64 tự cài đặt (không phụ thuộc <random>, vượt giới hạn RAND_MAX)
static unsigned long long nextRandom64(unsigned long long& state) {
    unsigned long long x = state;
    x ^= (x << 13);
    x ^= (x >> 7);
    x ^= (x << 17);
    state = x;
    return x;
}

static int randomInt(unsigned long long& state, int minVal, int maxVal) {
    if (maxVal <= minVal) {
        return minVal;
    }
    unsigned long long span = static_cast<unsigned long long>(maxVal - minVal + 1);
    return minVal + static_cast<int>(nextRandom64(state) % span);
}

static std::string formatIndex(const std::string& prefix, int num, int width) {
    std::string s = std::to_string(num);
    while (static_cast<int>(s.length()) < width) {
        s = "0" + s;
    }
    return prefix + s;
}

struct SimRequest {
    int studentIdx;
    int classIdx;
};

SimulationConfig makeDefaultSimulationConfig() {
    SimulationConfig cfg;
    cfg.numStudents = 10000;
    cfg.requestsPerStudent = 3;
    cfg.numCourses = 40;
    cfg.classesPerCourse = 5;
    cfg.classCapacity = 80;
    cfg.uuTienNamCuoi = true;
    cfg.seed = 0ULL;
    return cfg;
}

SimulationResult runConcurrentRegistrationSimulation(const SimulationConfig& config) {
    SimulationResult res;
    res.numStudents = (config.numStudents > 0) ? config.numStudents : 10000;
    int reqPerSV = (config.requestsPerStudent > 0) ? config.requestsPerStudent : 1;
    int numCourses = (config.numCourses > 0) ? config.numCourses : 40;
    int classesPerCourse = (config.classesPerCourse > 0) ? config.classesPerCourse : 5;
    int classCapacity = (config.classCapacity > 0) ? config.classCapacity : 60;

    res.numClasses = numCourses * classesPerCourse;
    res.totalRequests = res.numStudents * reqPerSV;
    res.successCount = 0;
    res.waitlistCount = 0;
    res.failedCount = 0;
    res.studentsWithSuccess = 0;
    res.requestSuccessRate = 0.0;
    res.waitlistRate = 0.0;
    res.studentSuccessRate = 0.0;
    res.elapsedMs = 0.0;

    unsigned long long rngState = config.seed;
    if (rngState == 0ULL) {
        rngState = static_cast<unsigned long long>(std::time(nullptr)) ^ 0x9E3779B97F4A7C15ULL;
    }
    if (rngState == 0ULL) {
        rngState = 88172645463325252ULL;
    }

    // Dùng số nguyên tố lớn hơn numStudents để bảng băm đạt hệ số tải ~1.0
    int hashSize = 10007;
    if (res.numStudents > 10000) {
        hashSize = res.numStudents * 2 + 1;
    }

    HashTableSV htSV;
    initHashTable(htSV, hashSize);

    HocPhanNode* dsHP = nullptr;
    LopHPNode* dsLop = nullptr;

    // 1. Tạo danh mục học phần
    std::string* courseCodes = new std::string[numCourses];
    for (int c = 0; c < numCourses; ++c) {
        HocPhan hp;
        hp.maHP = formatIndex("HP", c + 1, 3);
        hp.tenHP = "Hoc phan " + hp.maHP;
        hp.soTinChi = 2 + (c % 3); // 2..4 tín chỉ
        // 30% học phần sau có môn tiên quyết là một học phần nền tảng (HP001..HP010)
        if (c >= 10 && (c % 3 == 0)) {
            hp.maHPTienQuyet = courseCodes[c % 10];
        } else {
            hp.maHPTienQuyet = "NONE";
        }
        courseCodes[c] = hp.maHP;
        appendHocPhan(dsHP, hp);
    }

    // 2. Mở danh sách lớp học phần trải đều các ca học (Thứ 2..7, tiết 1, 4, 7, 10)
    const int startSlots[4] = {1, 4, 7, 10};
    std::string* classCodes = new std::string[res.numClasses];
    int classIdxCounter = 0;
    for (int c = 0; c < numCourses; ++c) {
        const HocPhan* hp = findHocPhan(dsHP, courseCodes[c]);
        for (int k = 0; k < classesPerCourse; ++k) {
            LopHocPhan lop;
            lop.maLop = formatIndex("SIM", classIdxCounter + 1, 4);
            lop.maHP = courseCodes[c];
            lop.tenHP = (hp != nullptr) ? hp->tenHP : courseCodes[c];
            lop.soTinChi = (hp != nullptr) ? hp->soTinChi : 3;
            lop.maHPTienQuyet = (hp != nullptr) ? hp->maHPTienQuyet : "NONE";
            lop.thu = 2 + (classIdxCounter % 6);          // Thứ 2..7
            lop.tietBatDau = startSlots[(classIdxCounter / 6) % 4];
            lop.soTiet = 3;
            lop.siSoMax = classCapacity;
            lop.soLuongDaDK = 0;
            lop.dsSinhVienDK = nullptr;
            initWaitQueue(lop.hangDoiFront, lop.hangDoiRear);

            classCodes[classIdxCounter] = lop.maLop;
            appendLopHP(dsLop, lop);
            classIdxCounter++;
        }
    }

    // 3. Khởi tạo 10.000 sinh viên vào bảng băm
    std::string* studentIds = new std::string[res.numStudents];
    for (int s = 0; s < res.numStudents; ++s) {
        SinhVien sv;
        sv.mssv = formatIndex("SV", s + 1, 5);
        sv.hoTen = "Sinh vien " + std::to_string(s + 1);
        sv.namHoc = randomInt(rngState, 1, 4);
        sv.dsHPDaHoc = nullptr;

        // Sinh viên năm càng cao có xác suất đã hoàn thành nhiều môn nền tảng (HP001..HP010) hơn
        int baseCount = (numCourses < 10) ? numCourses : 10;
        int completedCount = sv.namHoc * 2 + randomInt(rngState, 0, 2);
        if (completedCount > baseCount) {
            completedCount = baseCount;
        }
        for (int m = 0; m < completedCount; ++m) {
            addCompletedCourse(sv, courseCodes[m]);
        }

        studentIds[s] = sv.mssv;
        insertSinhVien(htSV, sv);
        freeCompletedCourses(sv.dsHPDaHoc);
    }

    // 4. Tạo mảng các yêu cầu đăng ký và xáo trộn ngẫu nhiên (Fisher-Yates) để mô phỏng đăng ký đồng thời
    SimRequest* requests = new SimRequest[res.totalRequests];
    int reqPos = 0;
    for (int s = 0; s < res.numStudents; ++s) {
        for (int r = 0; r < reqPerSV; ++r) {
            requests[reqPos].studentIdx = s;
            requests[reqPos].classIdx = randomInt(rngState, 0, res.numClasses - 1);
            reqPos++;
        }
    }

    for (int i = res.totalRequests - 1; i > 0; --i) {
        int j = randomInt(rngState, 0, i);
        SimRequest temp = requests[i];
        requests[i] = requests[j];
        requests[j] = temp;
    }

    bool* studentGotSeat = new bool[res.numStudents];
    for (int s = 0; s < res.numStudents; ++s) {
        studentGotSeat[s] = false;
    }

    // 5. Thực thi mô phỏng và đo thời gian
    std::clock_t tStart = std::clock();
    std::string msg;
    for (int i = 0; i < res.totalRequests; ++i) {
        int sIdx = requests[i].studentIdx;
        int cIdx = requests[i].classIdx;
        KetQuaDK kq = registerStudentToClass(
            htSV,
            dsHP,
            dsLop,
            studentIds[sIdx],
            classCodes[cIdx],
            msg,
            config.uuTienNamCuoi
        );

        if (kq == KetQuaDK::ThanhCong) {
            res.successCount++;
            if (!studentGotSeat[sIdx]) {
                studentGotSeat[sIdx] = true;
                res.studentsWithSuccess++;
            }
        } else if (kq == KetQuaDK::VaoHangDoi) {
            res.waitlistCount++;
        } else {
            res.failedCount++;
        }
    }
    std::clock_t tEnd = std::clock();

    res.elapsedMs = 1000.0 * static_cast<double>(tEnd - tStart) / static_cast<double>(CLOCKS_PER_SEC);
    if (res.totalRequests > 0) {
        res.requestSuccessRate = 100.0 * static_cast<double>(res.successCount) / static_cast<double>(res.totalRequests);
        res.waitlistRate = 100.0 * static_cast<double>(res.waitlistCount) / static_cast<double>(res.totalRequests);
    }
    if (res.numStudents > 0) {
        res.studentSuccessRate = 100.0 * static_cast<double>(res.studentsWithSuccess) / static_cast<double>(res.numStudents);
    }
    res.hashStats = getHashTableStats(htSV);

    // 6. Giải phóng sạch toàn bộ bộ nhớ động
    delete[] studentGotSeat;
    delete[] requests;
    delete[] studentIds;
    delete[] classCodes;
    delete[] courseCodes;

    freeLopHPList(dsLop);
    freeHocPhanList(dsHP);
    freeHashTable(htSV);

    return res;
}

struct StudentIdCollector {
    std::string* ids;
    int index;
    int capacity;
};

static void collectStudentIdVisitor(const SinhVien& sv, int, void* userData) {
    StudentIdCollector* col = static_cast<StudentIdCollector*>(userData);
    if (col->index < col->capacity) {
        col->ids[col->index++] = sv.mssv;
    }
}

SimulationResult runSimulationFromFiles(
    const std::string& hpPath,
    const std::string& svPath,
    const std::string& lhpPath,
    int requestsPerStudent,
    bool uuTienNamCuoi,
    unsigned long long seed
) {
    SimulationResult res;
    res.numStudents = 0;
    res.numClasses = 0;
    res.totalRequests = 0;
    res.successCount = 0;
    res.waitlistCount = 0;
    res.failedCount = 0;
    res.studentsWithSuccess = 0;
    res.requestSuccessRate = 0.0;
    res.waitlistRate = 0.0;
    res.studentSuccessRate = 0.0;
    res.elapsedMs = 0.0;
    res.hashStats = {0, 0, 0, 0, 0.0, 0.0};

    if (requestsPerStudent <= 0) {
        requestsPerStudent = 1;
    }

    unsigned long long rngState = seed;
    if (rngState == 0ULL) {
        rngState = static_cast<unsigned long long>(std::time(nullptr)) ^ 0x9E3779B97F4A7C15ULL;
    }
    if (rngState == 0ULL) {
        rngState = 88172645463325252ULL;
    }

    HashTableSV htSV;
    initHashTable(htSV, 10007);
    HocPhanNode* dsHP = nullptr;
    LopHPNode* dsLop = nullptr;

    std::clock_t tStart = std::clock();
    bool loaded = loadAllData(hpPath, svPath, lhpPath, dsHP, htSV, dsLop);
    if (!loaded || htSV.count <= 0 || countLopHP(dsLop) <= 0) {
        freeLopHPList(dsLop);
        freeHocPhanList(dsHP);
        freeHashTable(htSV);
        return res;
    }

    res.numStudents = htSV.count;
    res.numClasses = countLopHP(dsLop);
    res.totalRequests = res.numStudents * requestsPerStudent;

    std::string* studentIds = new std::string[res.numStudents];
    StudentIdCollector collector{studentIds, 0, res.numStudents};
    traverseHashTable(htSV, collectStudentIdVisitor, &collector);

    std::string* classCodes = new std::string[res.numClasses];
    int cIdx = 0;
    const LopHPNode* curr = dsLop;
    while (curr != nullptr && cIdx < res.numClasses) {
        classCodes[cIdx++] = curr->data.maLop;
        curr = curr->next;
    }

    SimRequest* requests = new SimRequest[res.totalRequests];
    int reqPos = 0;
    for (int s = 0; s < res.numStudents; ++s) {
        for (int r = 0; r < requestsPerStudent; ++r) {
            requests[reqPos].studentIdx = s;
            requests[reqPos].classIdx = randomInt(rngState, 0, res.numClasses - 1);
            reqPos++;
        }
    }

    for (int i = res.totalRequests - 1; i > 0; --i) {
        int j = randomInt(rngState, 0, i);
        SimRequest temp = requests[i];
        requests[i] = requests[j];
        requests[j] = temp;
    }

    bool* studentGotSeat = new bool[res.numStudents];
    for (int s = 0; s < res.numStudents; ++s) {
        studentGotSeat[s] = false;
    }

    std::string msg;
    for (int i = 0; i < res.totalRequests; ++i) {
        int sIdx = requests[i].studentIdx;
        int clIdx = requests[i].classIdx;
        KetQuaDK kq = registerStudentToClass(
            htSV,
            dsHP,
            dsLop,
            studentIds[sIdx],
            classCodes[clIdx],
            msg,
            uuTienNamCuoi
        );
        if (kq == KetQuaDK::ThanhCong) {
            res.successCount++;
            if (!studentGotSeat[sIdx]) {
                studentGotSeat[sIdx] = true;
                res.studentsWithSuccess++;
            }
        } else if (kq == KetQuaDK::VaoHangDoi) {
            res.waitlistCount++;
        } else {
            res.failedCount++;
        }
    }
    std::clock_t tEnd = std::clock();

    res.elapsedMs = 1000.0 * static_cast<double>(tEnd - tStart) / static_cast<double>(CLOCKS_PER_SEC);
    if (res.totalRequests > 0) {
        res.requestSuccessRate = 100.0 * static_cast<double>(res.successCount) / static_cast<double>(res.totalRequests);
        res.waitlistRate = 100.0 * static_cast<double>(res.waitlistCount) / static_cast<double>(res.totalRequests);
    }
    if (res.numStudents > 0) {
        res.studentSuccessRate = 100.0 * static_cast<double>(res.studentsWithSuccess) / static_cast<double>(res.numStudents);
    }
    res.hashStats = getHashTableStats(htSV);

    delete[] studentGotSeat;
    delete[] requests;
    delete[] classCodes;
    delete[] studentIds;

    freeLopHPList(dsLop);
    freeHocPhanList(dsHP);
    freeHashTable(htSV);

    return res;
}

void printSimulationReport(const SimulationResult& result, std::ostream& os) {
    os << "========== KET QUA MO PHONG DANG KY DONG THOI ==========\n";
    os << "So sinh vien        : " << result.numStudents << "\n";
    os << "So lop hoc phan     : " << result.numClasses << "\n";
    os << "Tong luot dang ky   : " << result.totalRequests << "\n";
    os << "  - Thanh cong      : " << result.successCount
       << " (" << std::fixed << std::setprecision(2) << result.requestSuccessRate << "%)\n";
    os << "  - Vao hang doi    : " << result.waitlistCount
       << " (" << std::fixed << std::setprecision(2) << result.waitlistRate << "%)\n";
    os << "  - That bai/Bo qua : " << result.failedCount << "\n";
    os << "SV co it nhat 1 lop : " << result.studentsWithSuccess << " / " << result.numStudents
       << " (" << std::fixed << std::setprecision(2) << result.studentSuccessRate << "%)\n";
    os << "Thoi gian thuc thi  : " << std::fixed << std::setprecision(2) << result.elapsedMs << " ms\n";
    os << "Bang bam SV         : kich thuoc=" << result.hashStats.tableSize
       << ", he so tai=" << std::fixed << std::setprecision(3) << result.hashStats.loadFactor
       << ", do TB=" << std::setprecision(3) << result.hashStats.avgProbesSuccess
       << ", chuoi max=" << result.hashStats.maxChainLength << "\n";
    os << "========================================================\n";
}
