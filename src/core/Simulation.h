#ifndef CORE_SIMULATION_H
#define CORE_SIMULATION_H

#include "HashTable.h"
#include <iostream>

// Cấu hình mô phỏng đăng ký học phần đồng thời
struct SimulationConfig {
    int numStudents;         // Mặc định 10.000 sinh viên
    int requestsPerStudent;  // Số nguyện vọng mỗi sinh viên thử đăng ký
    int numCourses;          // Số lượng học phần
    int classesPerCourse;    // Số lớp mở cho mỗi học phần
    int classCapacity;       // Sĩ số tối đa mỗi lớp
    bool uuTienNamCuoi;      // Bật/tắt ưu tiên sinh viên năm cuối trong hàng đợi
    unsigned long long seed; // Hạt giống ngẫu nhiên (0 = dùng std::time(nullptr))
};

// Kết quả thống kê mô phỏng
struct SimulationResult {
    int numStudents;
    int numClasses;
    int totalRequests;
    int successCount;
    int waitlistCount;
    int failedCount;
    int studentsWithSuccess;
    double requestSuccessRate; // % lượt đăng ký thành công
    double waitlistRate;       // % lượt vào hàng đợi
    double studentSuccessRate; // % sinh viên đăng ký thành công ít nhất 1 lớp
    double elapsedMs;          // Thời gian thực thi (ms)
    HashTableStats hashStats;  // Thống kê bảng băm với 10.000 SV
};

// Tạo cấu hình mặc định cho mô phỏng 10.000 sinh viên
SimulationConfig makeDefaultSimulationConfig();

// Chạy mô phỏng đăng ký đồng thời theo thứ tự ngẫu nhiên (tự sinh dữ liệu trong RAM và giải phóng sạch)
SimulationResult runConcurrentRegistrationSimulation(const SimulationConfig& config);

// Chạy mô phỏng đăng ký đồng thời từ bộ tệp dữ liệu trên đĩa (ví dụ data/sim_*.txt >= 10.000 SV)
SimulationResult runSimulationFromFiles(
    const std::string& hpPath,
    const std::string& svPath,
    const std::string& lhpPath,
    int requestsPerStudent = 3,
    bool uuTienNamCuoi = true,
    unsigned long long seed = 0ULL
);

// In báo cáo kết quả mô phỏng ra luồng xuất
void printSimulationReport(const SimulationResult& result, std::ostream& os);

#endif // CORE_SIMULATION_H
