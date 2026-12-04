#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include <GLFW/glfw3.h>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <string>

#include "core/DataTypes.h"
#include "core/FileIO.h"
#include "core/HashTable.h"
#include "core/LinkedList.h"
#include "core/Queue.h"
#include "core/Simulation.h"
#include "core/Sorting.h"

static void glfwErrorCallback(int error, const char* description) {
    std::cerr << "GLFW Error " << error << ": " << description << "\n";
}

static ImVec4 getStatusColor(KetQuaDK status) {
    switch (status) {
        case KetQuaDK::ThanhCong:
            return ImVec4(0.20f, 0.85f, 0.35f, 1.0f); // Xanh lá
        case KetQuaDK::VaoHangDoi:
            return ImVec4(1.00f, 0.65f, 0.15f, 1.0f); // Cam
        case KetQuaDK::CanhBao:
            return ImVec4(0.95f, 0.85f, 0.20f, 1.0f); // Vàng
        case KetQuaDK::Loi:
        default:
            return ImVec4(1.00f, 0.30f, 0.30f, 1.0f); // Đỏ
    }
}

static void copyStringToBuf(char* dst, std::size_t dstSize, const std::string& src) {
    if (dstSize == 0) {
        return;
    }
    std::strncpy(dst, src.c_str(), dstSize - 1);
    dst[dstSize - 1] = '\0';
}

int main() {
    glfwSetErrorCallback(glfwErrorCallback);
    if (!glfwInit()) {
        std::cerr << "Không thể khởi tạo GLFW!\n";
        return 1;
    }

    const char* glslVersion = "#version 130";
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);

    GLFWwindow* window = glfwCreateWindow(
        1360,
        820,
        "Hệ thống Đăng ký Học phần - UTH (Đề tài 10)",
        nullptr,
        nullptr
    );
    if (window == nullptr) {
        std::cerr << "Không thể tạo cửa sổ GLFW/OpenGL!\n";
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    // Khởi tạo Dear ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    ImGui::StyleColorsDark();

    // Nạp font tiếng Việt từ Windows (segoeui.ttf)
    const char* fontPath = "C:/Windows/Fonts/segoeui.ttf";
    FILE* fontFile = std::fopen(fontPath, "rb");
    if (fontFile != nullptr) {
        std::fclose(fontFile);
        io.Fonts->AddFontFromFileTTF(
            fontPath,
            18.0f,
            nullptr,
            io.Fonts->GetGlyphRangesVietnamese()
        );
    } else {
        io.Fonts->AddFontDefault();
    }

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init(glslVersion);

    // Khởi tạo và nạp dữ liệu phần lõi (thuần cấu trúc tự cài đặt)
    HashTableSV htSinhVien;
    initHashTable(htSinhVien);

    HocPhanNode* dsHocPhan = nullptr;
    LopHPNode* dsLopHP = nullptr;

    std::string pathHP = resolveDataPath("hocphan.txt");
    std::string pathSV = resolveDataPath("sinhvien.txt");
    std::string pathLHP = resolveDataPath("lophocphan.txt");

    FileLoadStats statsHP, statsSV, statsLHP;
    bool okAll = loadAllData(
        pathHP,
        pathSV,
        pathLHP,
        dsHocPhan,
        htSinhVien,
        dsLopHP,
        &statsHP,
        &statsSV,
        &statsLHP
    );

    // Trạng thái nhập liệu Tab 1 (Đăng ký / Hủy)
    char mssvInput[32] = "2251120001";
    char maLopInput[32] = "LHP003";
    bool uuTienNamCuoi = true;

    // Trạng thái nhập liệu Tab 2 (Mở lớp mới, Lọc lớp, Thời khóa biểu)
    char newMaLop[32] = "LHP040";
    char newMaHP[32] = "IT003";
    int newThu = 4;
    int newTietBD = 1;
    int newSoTiet = 4;
    int newSiSoMax = 40;

    char filterMaHP[32] = "";
    bool onlyAvailable = true;
    char tkbMssvInput[32] = "2251120006";

    // Trạng thái Tab 3 (Thống kê lớp thấp & Mô phỏng 10.000 SV)
    float lowThresholdPercent = 30.0f;
    SimulationConfig simConfig = makeDefaultSimulationConfig();
    bool hasSimResult = false;
    SimulationResult lastSimResult;
    lastSimResult.numStudents = 0;
    lastSimResult.numClasses = 0;
    lastSimResult.totalRequests = 0;
    lastSimResult.successCount = 0;
    lastSimResult.waitlistCount = 0;
    lastSimResult.failedCount = 0;
    lastSimResult.studentsWithSuccess = 0;
    lastSimResult.requestSuccessRate = 0.0;
    lastSimResult.waitlistRate = 0.0;
    lastSimResult.studentSuccessRate = 0.0;
    lastSimResult.elapsedMs = 0.0;
    lastSimResult.hashStats = {0, 0, 0, 0, 0.0, 0.0};

    bool sortTenAsc = true;
    bool sortMaAsc = true;

    std::string statusMessage;
    KetQuaDK statusLevel = KetQuaDK::ThanhCong;

    if (okAll) {
        int skipped = statsHP.skippedInvalid + statsHP.skippedDuplicate +
                      statsSV.skippedInvalid + statsSV.skippedDuplicate +
                      statsLHP.skippedInvalid + statsLHP.skippedDuplicate;
        statusMessage = "Đã nạp dữ liệu thành công (" +
                        std::to_string(htSinhVien.count) + " sinh viên, " +
                        std::to_string(countLopHP(dsLopHP)) + " lớp học phần";
        if (skipped > 0) {
            statusMessage += ", bỏ qua " + std::to_string(skipped) + " dòng lỗi/trùng";
        }
        statusMessage += ").";
        statusLevel = KetQuaDK::ThanhCong;
    } else {
        statusMessage = "Cảnh báo: Không tìm thấy đủ tệp dữ liệu trong thư mục data/!";
        statusLevel = KetQuaDK::Loi;
    }

    // Vòng lặp giao diện chính
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // Cửa sổ chính phủ toàn bộ viewport
        ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Always);
        ImGui::SetNextWindowSize(io.DisplaySize, ImGuiCond_Always);
        ImGuiWindowFlags rootFlags = ImGuiWindowFlags_NoResize |
                                     ImGuiWindowFlags_NoMove |
                                     ImGuiWindowFlags_NoCollapse |
                                     ImGuiWindowFlags_NoTitleBar;

        ImGui::Begin("AppDKHP_Root", nullptr, rootFlags);

        // Thanh tiêu đề & Lưu dữ liệu nhanh
        ImGui::TextColored(
            ImVec4(0.45f, 0.85f, 1.0f, 1.0f),
            "HỆ THỐNG ĐĂNG KÝ HỌC PHẦN - ĐỀ TÀI 10 (CTDL & GT)"
        );
        ImGui::SameLine();
        ImGui::SetCursorPosX(io.DisplaySize.x - 190.0f);
        if (ImGui::Button("Lưu dữ liệu ra tệp", ImVec2(170.0f, 28.0f))) {
            if (saveAllData(pathHP, pathSV, pathLHP, dsHocPhan, htSinhVien, dsLopHP)) {
                statusMessage = "Đã lưu toàn bộ dữ liệu (học phần, sinh viên, lớp & hàng đợi) vào data/.";
                statusLevel = KetQuaDK::ThanhCong;
            } else {
                statusMessage = "Lỗi: Không thể ghi dữ liệu ra thư mục data/!";
                statusLevel = KetQuaDK::Loi;
            }
        }

        // Thanh trạng thái / thông báo lỗi luôn hiển thị rõ ràng
        ImGui::Separator();
        ImGui::Text("Trạng thái:");
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Text, getStatusColor(statusLevel));
        ImGui::TextWrapped("%s", statusMessage.c_str());
        ImGui::PopStyleColor();
        ImGui::Separator();
        ImGui::Spacing();

        if (ImGui::BeginTabBar("MainTabs")) {
            // =========================================================================
            // TAB 1: ĐĂNG KÝ / HỦY ĐĂNG KÝ, XEM SV ĐÃ ĐK & HÀNG ĐỢI CHỜ
            // =========================================================================
            if (ImGui::BeginTabItem("1. Đăng ký / Hủy Học phần")) {
                float availHeight = ImGui::GetContentRegionAvail().y;
                float leftWidth = 440.0f;

                // Cột trái: Form đăng ký/hủy + Chi tiết lớp đang chọn
                ImGui::BeginChild("Tab1_Left", ImVec2(leftWidth, availHeight), ImGuiChildFlags_Borders);

                ImGui::TextColored(ImVec4(0.6f, 0.9f, 1.0f, 1.0f), "Thao tác Đăng ký / Hủy đăng ký");
                ImGui::Separator();
                ImGui::Spacing();

                ImGui::InputText("MSSV", mssvInput, sizeof(mssvInput));
                ImGui::InputText("Mã lớp", maLopInput, sizeof(maLopInput));
                ImGui::Checkbox("Ưu tiên sinh viên năm cuối (Năm >= 4)", &uuTienNamCuoi);

                // Tra cứu nhanh sinh viên trực tiếp từ HashTableSV
                int probes = 0;
                SinhVien* previewSV = findSinhVien(htSinhVien, std::string(mssvInput), &probes);
                if (previewSV != nullptr) {
                    int svCredits = getStudentRegisteredCredits(dsLopHP, dsHocPhan, previewSV->mssv);
                    ImGui::TextColored(
                        ImVec4(0.55f, 0.85f, 1.0f, 1.0f),
                        "SV: %s (Năm %d%s)",
                        previewSV->hoTen.c_str(),
                        previewSV->namHoc,
                        (previewSV->namHoc >= 4 ? " - Năm cuối" : "")
                    );
                    ImGui::Text(
                        "Tín chỉ đã ĐK: %d / %d  |  Số lần dò bảng băm: %d",
                        svCredits,
                        MAX_CREDITS_PER_SEMESTER,
                        probes
                    );
                } else {
                    ImGui::TextColored(
                        ImVec4(0.70f, 0.70f, 0.70f, 1.0f),
                        "SV: (Không tìm thấy MSSV trong bảng băm)"
                    );
                }

                ImGui::Spacing();
                if (ImGui::Button("Đăng ký học phần", ImVec2(195.0f, 36.0f))) {
                    statusLevel = registerStudentToClass(
                        htSinhVien,
                        dsHocPhan,
                        dsLopHP,
                        std::string(mssvInput),
                        std::string(maLopInput),
                        statusMessage,
                        uuTienNamCuoi
                    );
                }
                ImGui::SameLine();
                if (ImGui::Button("Hủy đăng ký", ImVec2(195.0f, 36.0f))) {
                    statusLevel = cancelStudentFromClass(
                        htSinhVien,
                        dsLopHP,
                        std::string(mssvInput),
                        std::string(maLopInput),
                        statusMessage,
                        dsHocPhan,
                        uuTienNamCuoi
                    );
                }

                ImGui::Spacing();
                ImGui::Separator();

                // Chi tiết lớp đang chọn: Danh sách SV đã ĐK & Hàng đợi chờ
                LopHocPhan* selectedLop = findLopHP(dsLopHP, std::string(maLopInput));
                if (selectedLop != nullptr) {
                    std::string tenHP = getLopTenHP(*selectedLop, dsHocPhan);
                    std::string tienQuyet = getLopTienQuyet(*selectedLop, dsHocPhan);
                    int soTC = getLopSoTinChi(*selectedLop, dsHocPhan);
                    int tietKT = selectedLop->tietBatDau + selectedLop->soTiet - 1;

                    ImGui::TextColored(
                        ImVec4(0.95f, 0.85f, 0.45f, 1.0f),
                        "Lớp %s - %s (%s)",
                        selectedLop->maLop.c_str(),
                        selectedLop->maHP.c_str(),
                        tenHP.c_str()
                    );
                    ImGui::Text(
                        "TC: %d | Thứ %d (Tiết %d-%d) | Tiên quyết: %s",
                        soTC,
                        selectedLop->thu,
                        selectedLop->tietBatDau,
                        tietKT,
                        tienQuyet.c_str()
                    );
                    ImGui::Text(
                        "Sĩ số: %d / %d | Đang chờ: %d SV",
                        selectedLop->soLuongDaDK,
                        selectedLop->siSoMax,
                        countWaitQueue(selectedLop->hangDoiFront)
                    );

                    ImGui::Spacing();
                    ImGui::TextColored(ImVec4(0.35f, 0.90f, 0.45f, 1.0f), "Danh sách SV đã đăng ký (DSLK đơn):");
                    ImGui::BeginChild("ListEnrolled", ImVec2(0.0f, 150.0f), ImGuiChildFlags_Borders);
                    const SVDangKyNode* svNode = selectedLop->dsSinhVienDK;
                    if (svNode == nullptr) {
                        ImGui::TextDisabled("(Chưa có bản ghi SV chi tiết trong danh sách lớp)");
                    } else {
                        int idx = 1;
                        while (svNode != nullptr) {
                            ImGui::BulletText(
                                "%d. %s - %s (Năm %d)",
                                idx++,
                                svNode->mssv.c_str(),
                                svNode->hoTen.c_str(),
                                svNode->namHoc
                            );
                            svNode = svNode->next;
                        }
                    }
                    ImGui::EndChild();

                    ImGui::Spacing();
                    ImGui::TextColored(
                        ImVec4(1.00f, 0.70f, 0.25f, 1.0f),
                        "Hàng đợi chờ (%s):",
                        uuTienNamCuoi ? "Ưu tiên năm cuối" : "FIFO chuẩn"
                    );
                    ImGui::BeginChild("ListWaitQueue", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders);
                    const WaitNode* wNode = selectedLop->hangDoiFront;
                    if (wNode == nullptr) {
                        ImGui::TextDisabled("(Hàng đợi đang rỗng)");
                    } else {
                        int idx = 1;
                        while (wNode != nullptr) {
                            ImGui::BulletText(
                                "%d. %s - %s (Năm %d%s)",
                                idx++,
                                wNode->mssv.c_str(),
                                wNode->hoTen.c_str(),
                                wNode->namHoc,
                                (wNode->namHoc >= 4 ? " - Ưu tiên" : "")
                            );
                            wNode = wNode->next;
                        }
                    }
                    ImGui::EndChild();
                } else {
                    ImGui::TextDisabled("Chọn một lớp ở bảng bên phải để xem SV đã đăng ký và hàng đợi.");
                }

                ImGui::EndChild();
                ImGui::SameLine();

                // Cột phải: Bảng danh sách lớp duyệt trực tiếp từ LopHPNode*
                ImGui::BeginChild("Tab1_Right", ImVec2(0.0f, availHeight), ImGuiChildFlags_Borders);

                if (ImGui::Button("Sắp xếp theo Tên HP (Merge Sort)")) {
                    sortLopHPByTenHP(dsLopHP, dsHocPhan, sortTenAsc);
                    sortTenAsc = !sortTenAsc;
                }
                ImGui::SameLine();
                if (ImGui::Button("Sắp xếp theo Mã lớp")) {
                    sortLopHPByMaLop(dsLopHP, sortMaAsc);
                    sortMaAsc = !sortMaAsc;
                }
                ImGui::SameLine();
                ImGui::Text("Tổng số lớp: %d", countLopHP(dsLopHP));
                ImGui::Spacing();

                ImGuiTableFlags tableFlags = ImGuiTableFlags_Borders |
                                             ImGuiTableFlags_RowBg |
                                             ImGuiTableFlags_Resizable |
                                             ImGuiTableFlags_ScrollY;

                if (ImGui::BeginTable("BangLopHP_Tab1", 10, tableFlags)) {
                    ImGui::TableSetupScrollFreeze(0, 1);
                    ImGui::TableSetupColumn("Mã lớp", ImGuiTableColumnFlags_WidthFixed, 72.0f);
                    ImGui::TableSetupColumn("Mã HP", ImGuiTableColumnFlags_WidthFixed, 64.0f);
                    ImGui::TableSetupColumn("Tên học phần", ImGuiTableColumnFlags_WidthStretch);
                    ImGui::TableSetupColumn("TC", ImGuiTableColumnFlags_WidthFixed, 32.0f);
                    ImGui::TableSetupColumn("Tiên quyết", ImGuiTableColumnFlags_WidthFixed, 76.0f);
                    ImGui::TableSetupColumn("Thứ", ImGuiTableColumnFlags_WidthFixed, 46.0f);
                    ImGui::TableSetupColumn("Tiết", ImGuiTableColumnFlags_WidthFixed, 54.0f);
                    ImGui::TableSetupColumn("Đã ĐK / Max", ImGuiTableColumnFlags_WidthFixed, 88.0f);
                    ImGui::TableSetupColumn("Chờ", ImGuiTableColumnFlags_WidthFixed, 52.0f);
                    ImGui::TableSetupColumn("Trạng thái", ImGuiTableColumnFlags_WidthFixed, 72.0f);
                    ImGui::TableHeadersRow();

                    const LopHPNode* curr = dsLopHP;
                    while (curr != nullptr) {
                        const LopHocPhan& lop = curr->data;
                        std::string tenHP = getLopTenHP(lop, dsHocPhan);
                        int soTC = getLopSoTinChi(lop, dsHocPhan);
                        std::string tq = getLopTienQuyet(lop, dsHocPhan);
                        int soCho = countWaitQueue(lop.hangDoiFront);
                        bool isFull = (lop.soLuongDaDK >= lop.siSoMax);
                        int tietKT = lop.tietBatDau + lop.soTiet - 1;

                        ImGui::TableNextRow();
                        ImGui::PushID(lop.maLop.c_str());

                        ImGui::TableSetColumnIndex(0);
                        bool isSelected = (std::string(maLopInput) == lop.maLop);
                        if (ImGui::Selectable(lop.maLop.c_str(), isSelected, ImGuiSelectableFlags_SpanAllColumns)) {
                            copyStringToBuf(maLopInput, sizeof(maLopInput), lop.maLop);
                        }

                        ImGui::TableSetColumnIndex(1);
                        ImGui::Text("%s", lop.maHP.c_str());

                        ImGui::TableSetColumnIndex(2);
                        ImGui::Text("%s", tenHP.c_str());

                        ImGui::TableSetColumnIndex(3);
                        ImGui::Text("%d", soTC);

                        ImGui::TableSetColumnIndex(4);
                        ImGui::Text("%s", tq.c_str());

                        ImGui::TableSetColumnIndex(5);
                        ImGui::Text("Thứ %d", lop.thu);

                        ImGui::TableSetColumnIndex(6);
                        ImGui::Text("%d-%d", lop.tietBatDau, tietKT);

                        ImGui::TableSetColumnIndex(7);
                        if (isFull) {
                            ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f), "%d / %d", lop.soLuongDaDK, lop.siSoMax);
                        } else {
                            ImGui::TextColored(ImVec4(0.35f, 0.90f, 0.45f, 1.0f), "%d / %d", lop.soLuongDaDK, lop.siSoMax);
                        }

                        ImGui::TableSetColumnIndex(8);
                        if (soCho > 0) {
                            ImGui::TextColored(ImVec4(1.0f, 0.70f, 0.20f, 1.0f), "%d SV", soCho);
                        } else {
                            ImGui::Text("0");
                        }

                        ImGui::TableSetColumnIndex(9);
                        if (isFull) {
                            ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f), "Đầy");
                        } else {
                            ImGui::TextColored(ImVec4(0.35f, 0.90f, 0.45f, 1.0f), "Còn chỗ");
                        }

                        ImGui::PopID();
                        curr = curr->next;
                    }

                    ImGui::EndTable();
                }

                ImGui::EndChild();
                ImGui::EndTabItem();
            }

            // =========================================================================
            // TAB 2: MỞ LỚP MỚI, LỌC LỚP CÒN CHỖ, SẮP XẾP & THỜI KHÓA BIỂU SINH VIÊN
            // =========================================================================
            if (ImGui::BeginTabItem("2. Quản lý Lớp & Thời khóa biểu")) {
                float availHeight = ImGui::GetContentRegionAvail().y;
                float leftWidth = 430.0f;

                // Cột trái: Form mở lớp mới + Tra cứu Thời khóa biểu SV
                ImGui::BeginChild("Tab2_Left", ImVec2(leftWidth, availHeight), ImGuiChildFlags_Borders);

                ImGui::TextColored(ImVec4(0.6f, 0.9f, 1.0f, 1.0f), "Mở lớp học phần mới");
                ImGui::Separator();
                ImGui::InputText("Mã lớp mới", newMaLop, sizeof(newMaLop));
                ImGui::InputText("Mã học phần", newMaHP, sizeof(newMaHP));

                const HocPhan* previewHP = findHocPhan(dsHocPhan, std::string(newMaHP));
                if (previewHP != nullptr) {
                    ImGui::TextColored(
                        ImVec4(0.55f, 0.90f, 0.65f, 1.0f),
                        "HP: %s (%d TC, Tiên quyết: %s)",
                        previewHP->tenHP.c_str(),
                        previewHP->soTinChi,
                        previewHP->maHPTienQuyet.c_str()
                    );
                } else {
                    ImGui::TextColored(ImVec4(0.95f, 0.70f, 0.30f, 1.0f), "HP: (Chưa có trong danh mục hocphan.txt)");
                }

                ImGui::InputInt("Thứ (2..7)", &newThu);
                ImGui::InputInt("Tiết bắt đầu (1..12)", &newTietBD);
                ImGui::InputInt("Số tiết (1..6)", &newSoTiet);
                ImGui::InputInt("Sĩ số tối đa", &newSiSoMax);

                if (ImGui::Button("Mở lớp học phần", ImVec2(200.0f, 34.0f))) {
                    LopHocPhan lopMoi;
                    lopMoi.maLop = std::string(newMaLop);
                    lopMoi.maHP = std::string(newMaHP);
                    lopMoi.tenHP = "";
                    lopMoi.soTinChi = 0;
                    lopMoi.maHPTienQuyet = "NONE";
                    lopMoi.thu = newThu;
                    lopMoi.tietBatDau = newTietBD;
                    lopMoi.soTiet = newSoTiet;
                    lopMoi.siSoMax = newSiSoMax;
                    lopMoi.soLuongDaDK = 0;
                    lopMoi.dsSinhVienDK = nullptr;
                    initWaitQueue(lopMoi.hangDoiFront, lopMoi.hangDoiRear);

                    if (openNewLopHocPhan(dsLopHP, dsHocPhan, lopMoi, statusMessage)) {
                        statusLevel = KetQuaDK::ThanhCong;
                    } else {
                        statusLevel = KetQuaDK::Loi;
                    }
                }

                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();

                // Thời khóa biểu chi tiết của từng sinh viên
                ImGui::TextColored(ImVec4(0.6f, 0.9f, 1.0f, 1.0f), "Thời khóa biểu Sinh viên");
                ImGui::Separator();
                ImGui::InputText("MSSV xem TKB", tkbMssvInput, sizeof(tkbMssvInput));

                SinhVien* tkbSV = findSinhVien(htSinhVien, std::string(tkbMssvInput));
                if (tkbSV != nullptr) {
                    int totalTC = getStudentRegisteredCredits(dsLopHP, dsHocPhan, tkbSV->mssv);
                    ImGui::Text("Họ tên: %s (Năm %d)", tkbSV->hoTen.c_str(), tkbSV->namHoc);
                    ImGui::Text("Tổng tín chỉ đã ĐK: %d / %d", totalTC, MAX_CREDITS_PER_SEMESTER);

                    if (ImGui::Button("Xuất TKB ra tệp", ImVec2(170.0f, 28.0f))) {
                        std::string outPath = "data/tkb_" + tkbSV->mssv + ".txt";
                        if (exportStudentTimetable(htSinhVien, dsHocPhan, dsLopHP, tkbSV->mssv, outPath)) {
                            statusMessage = "Đã xuất thời khóa biểu của " + tkbSV->mssv + " ra " + outPath + ".";
                            statusLevel = KetQuaDK::ThanhCong;
                        } else {
                            statusMessage = "Lỗi: Không thể xuất tệp thời khóa biểu " + outPath + "!";
                            statusLevel = KetQuaDK::Loi;
                        }
                    }

                    ImGui::Spacing();
                    ImGuiTableFlags tkbFlags = ImGuiTableFlags_Borders |
                                               ImGuiTableFlags_RowBg |
                                               ImGuiTableFlags_ScrollY;
                    if (ImGui::BeginTable("BangTKB", 5, tkbFlags)) {
                        ImGui::TableSetupScrollFreeze(0, 1);
                        ImGui::TableSetupColumn("Thứ", ImGuiTableColumnFlags_WidthFixed, 46.0f);
                        ImGui::TableSetupColumn("Tiết", ImGuiTableColumnFlags_WidthFixed, 50.0f);
                        ImGui::TableSetupColumn("Mã lớp", ImGuiTableColumnFlags_WidthFixed, 68.0f);
                        ImGui::TableSetupColumn("Tên học phần", ImGuiTableColumnFlags_WidthStretch);
                        ImGui::TableSetupColumn("TC", ImGuiTableColumnFlags_WidthFixed, 30.0f);
                        ImGui::TableHeadersRow();

                        // Duyệt trực tiếp DSLK dsLopHP theo thứ tự Thứ 2..7 và Tiết 1..12 (không dùng container UI)
                        for (int thu = 2; thu <= 7; ++thu) {
                            for (int tiet = 1; tiet <= 12; ++tiet) {
                                const LopHPNode* curr = dsLopHP;
                                while (curr != nullptr) {
                                    const LopHocPhan& lop = curr->data;
                                    if (lop.thu == thu &&
                                        lop.tietBatDau == tiet &&
                                        isStudentInClass(lop.dsSinhVienDK, tkbSV->mssv)) {
                                        int tietKT = lop.tietBatDau + lop.soTiet - 1;
                                        ImGui::TableNextRow();
                                        ImGui::TableSetColumnIndex(0);
                                        ImGui::Text("Thứ %d", lop.thu);
                                        ImGui::TableSetColumnIndex(1);
                                        ImGui::Text("%d-%d", lop.tietBatDau, tietKT);
                                        ImGui::TableSetColumnIndex(2);
                                        ImGui::Text("%s", lop.maLop.c_str());
                                        ImGui::TableSetColumnIndex(3);
                                        ImGui::Text("%s", getLopTenHP(lop, dsHocPhan).c_str());
                                        ImGui::TableSetColumnIndex(4);
                                        ImGui::Text("%d", getLopSoTinChi(lop, dsHocPhan));
                                    }
                                    curr = curr->next;
                                }
                            }
                        }

                        ImGui::EndTable();
                    }
                } else {
                    ImGui::TextDisabled("Nhập MSSV hợp lệ để xem thời khóa biểu.");
                }

                ImGui::EndChild();
                ImGui::SameLine();

                // Cột phải: Lọc lớp còn chỗ theo học phần & Sắp xếp theo tên
                ImGui::BeginChild("Tab2_Right", ImVec2(0.0f, availHeight), ImGuiChildFlags_Borders);

                ImGui::TextColored(ImVec4(0.6f, 0.9f, 1.0f, 1.0f), "Lọc danh sách lớp học phần");
                ImGui::Separator();

                ImGui::SetNextItemWidth(160.0f);
                ImGui::InputText("Lọc theo Mã HP (trống = tất cả)", filterMaHP, sizeof(filterMaHP));
                ImGui::SameLine();
                ImGui::Checkbox("Chỉ hiện lớp còn chỗ", &onlyAvailable);

                if (ImGui::Button("Sắp xếp theo Tên HP")) {
                    sortLopHPByTenHP(dsLopHP, dsHocPhan, sortTenAsc);
                    sortTenAsc = !sortTenAsc;
                }
                ImGui::SameLine();
                if (ImGui::Button("Sắp xếp theo Mã lớp")) {
                    sortLopHPByMaLop(dsLopHP, sortMaAsc);
                    sortMaAsc = !sortMaAsc;
                }

                ImGui::Spacing();
                ImGuiTableFlags filterTableFlags = ImGuiTableFlags_Borders |
                                                   ImGuiTableFlags_RowBg |
                                                   ImGuiTableFlags_Resizable |
                                                   ImGuiTableFlags_ScrollY;

                if (onlyAvailable) {
                    const LopHocPhan** availList = nullptr;
                    int availCount = 0;
                    filterAvailableClassesByHocPhan(dsLopHP, std::string(filterMaHP), availList, availCount);

                    ImGui::Text("Kết quả lọc lớp còn chỗ: %d lớp", availCount);
                    if (ImGui::BeginTable("BangLocLop", 7, filterTableFlags)) {
                        ImGui::TableSetupScrollFreeze(0, 1);
                        ImGui::TableSetupColumn("Mã lớp", ImGuiTableColumnFlags_WidthFixed, 76.0f);
                        ImGui::TableSetupColumn("Mã HP", ImGuiTableColumnFlags_WidthFixed, 68.0f);
                        ImGui::TableSetupColumn("Tên học phần", ImGuiTableColumnFlags_WidthStretch);
                        ImGui::TableSetupColumn("TC", ImGuiTableColumnFlags_WidthFixed, 34.0f);
                        ImGui::TableSetupColumn("Lịch học", ImGuiTableColumnFlags_WidthFixed, 105.0f);
                        ImGui::TableSetupColumn("Còn trống", ImGuiTableColumnFlags_WidthFixed, 78.0f);
                        ImGui::TableSetupColumn("Đã ĐK / Max", ImGuiTableColumnFlags_WidthFixed, 92.0f);
                        ImGui::TableHeadersRow();

                        for (int i = 0; i < availCount; ++i) {
                            const LopHocPhan* lop = availList[i];
                            int tietKT = lop->tietBatDau + lop->soTiet - 1;
                            ImGui::TableNextRow();
                            ImGui::TableSetColumnIndex(0);
                            ImGui::Text("%s", lop->maLop.c_str());
                            ImGui::TableSetColumnIndex(1);
                            ImGui::Text("%s", lop->maHP.c_str());
                            ImGui::TableSetColumnIndex(2);
                            ImGui::Text("%s", getLopTenHP(*lop, dsHocPhan).c_str());
                            ImGui::TableSetColumnIndex(3);
                            ImGui::Text("%d", getLopSoTinChi(*lop, dsHocPhan));
                            ImGui::TableSetColumnIndex(4);
                            ImGui::Text("Thứ %d (%d-%d)", lop->thu, lop->tietBatDau, tietKT);
                            ImGui::TableSetColumnIndex(5);
                            ImGui::TextColored(ImVec4(0.35f, 0.90f, 0.45f, 1.0f), "%d chỗ", lop->siSoMax - lop->soLuongDaDK);
                            ImGui::TableSetColumnIndex(6);
                            ImGui::Text("%d / %d", lop->soLuongDaDK, lop->siSoMax);
                        }
                        ImGui::EndTable();
                    }
                    freeFilteredClasses(availList);
                } else {
                    std::string filterStr(filterMaHP);
                    if (ImGui::BeginTable("BangLocLopAll", 7, filterTableFlags)) {
                        ImGui::TableSetupScrollFreeze(0, 1);
                        ImGui::TableSetupColumn("Mã lớp", ImGuiTableColumnFlags_WidthFixed, 76.0f);
                        ImGui::TableSetupColumn("Mã HP", ImGuiTableColumnFlags_WidthFixed, 68.0f);
                        ImGui::TableSetupColumn("Tên học phần", ImGuiTableColumnFlags_WidthStretch);
                        ImGui::TableSetupColumn("TC", ImGuiTableColumnFlags_WidthFixed, 34.0f);
                        ImGui::TableSetupColumn("Lịch học", ImGuiTableColumnFlags_WidthFixed, 105.0f);
                        ImGui::TableSetupColumn("Còn trống", ImGuiTableColumnFlags_WidthFixed, 78.0f);
                        ImGui::TableSetupColumn("Đã ĐK / Max", ImGuiTableColumnFlags_WidthFixed, 92.0f);
                        ImGui::TableHeadersRow();

                        const LopHPNode* curr = dsLopHP;
                        while (curr != nullptr) {
                            const LopHocPhan& lop = curr->data;
                            if (filterStr.empty() || lop.maHP == filterStr) {
                                int tietKT = lop.tietBatDau + lop.soTiet - 1;
                                int remain = lop.siSoMax - lop.soLuongDaDK;
                                ImGui::TableNextRow();
                                ImGui::TableSetColumnIndex(0);
                                ImGui::Text("%s", lop.maLop.c_str());
                                ImGui::TableSetColumnIndex(1);
                                ImGui::Text("%s", lop.maHP.c_str());
                                ImGui::TableSetColumnIndex(2);
                                ImGui::Text("%s", getLopTenHP(lop, dsHocPhan).c_str());
                                ImGui::TableSetColumnIndex(3);
                                ImGui::Text("%d", getLopSoTinChi(lop, dsHocPhan));
                                ImGui::TableSetColumnIndex(4);
                                ImGui::Text("Thứ %d (%d-%d)", lop.thu, lop.tietBatDau, tietKT);
                                ImGui::TableSetColumnIndex(5);
                                if (remain > 0) {
                                    ImGui::TextColored(ImVec4(0.35f, 0.90f, 0.45f, 1.0f), "%d chỗ", remain);
                                } else {
                                    ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f), "Đầy");
                                }
                                ImGui::TableSetColumnIndex(6);
                                ImGui::Text("%d / %d", lop.soLuongDaDK, lop.siSoMax);
                            }
                            curr = curr->next;
                        }
                        ImGui::EndTable();
                    }
                }

                ImGui::EndChild();
                ImGui::EndTabItem();
            }

            // =========================================================================
            // TAB 3: THỐNG KÊ LỚP ĐĂNG KÝ THẤP & MÔ PHỎNG 10.000 SINH VIÊN
            // =========================================================================
            if (ImGui::BeginTabItem("3. Thống kê & Mô phỏng 10.000 SV")) {
                float availHeight = ImGui::GetContentRegionAvail().y;
                float leftWidth = 680.0f;

                // Cột trái: Thống kê lớp có tỉ lệ đăng ký thấp đề xuất hủy + Bảng băm
                ImGui::BeginChild("Tab3_Left", ImVec2(leftWidth, availHeight), ImGuiChildFlags_Borders);

                HashTableStats htStats = getHashTableStats(htSinhVien);
                ImGui::TextColored(ImVec4(0.6f, 0.9f, 1.0f, 1.0f), "Thống kê Bảng băm Sinh viên (Separate Chaining)");
                ImGui::Text(
                    "Tổng SV: %d | Kích thước bảng: %d | Bucket đã dùng: %d | Hệ số tải: %.3f | Chuỗi max: %d | Dò TB: %.3f",
                    htStats.count,
                    htStats.tableSize,
                    htStats.usedBuckets,
                    htStats.loadFactor,
                    htStats.maxChainLength,
                    htStats.avgProbesSuccess
                );

                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();

                ImGui::TextColored(ImVec4(1.0f, 0.70f, 0.30f, 1.0f), "Thống kê lớp có tỉ lệ đăng ký thấp (Đề xuất hủy lớp)");
                ImGui::SetNextItemWidth(260.0f);
                ImGui::SliderFloat("Ngưỡng tỉ lệ đề xuất hủy (%)", &lowThresholdPercent, 5.0f, 80.0f, "%.0f%%");

                LowEnrollmentClass* lowList = nullptr;
                int lowCount = 0;
                getLowEnrollmentClasses(
                    dsLopHP,
                    dsHocPhan,
                    static_cast<double>(lowThresholdPercent) / 100.0,
                    lowList,
                    lowCount
                );

                ImGui::Text("Số lớp dưới %.0f%% sĩ số: %d lớp", static_cast<double>(lowThresholdPercent), lowCount);
                ImGui::Spacing();

                ImGuiTableFlags statTableFlags = ImGuiTableFlags_Borders |
                                                 ImGuiTableFlags_RowBg |
                                                 ImGuiTableFlags_ScrollY;
                if (ImGui::BeginTable("BangLopThap", 6, statTableFlags)) {
                    ImGui::TableSetupScrollFreeze(0, 1);
                    ImGui::TableSetupColumn("Mã lớp", ImGuiTableColumnFlags_WidthFixed, 72.0f);
                    ImGui::TableSetupColumn("Mã HP", ImGuiTableColumnFlags_WidthFixed, 64.0f);
                    ImGui::TableSetupColumn("Tên học phần", ImGuiTableColumnFlags_WidthStretch);
                    ImGui::TableSetupColumn("Sĩ số", ImGuiTableColumnFlags_WidthFixed, 76.0f);
                    ImGui::TableSetupColumn("Tỉ lệ", ImGuiTableColumnFlags_WidthFixed, 68.0f);
                    ImGui::TableSetupColumn("Đề xuất", ImGuiTableColumnFlags_WidthFixed, 90.0f);
                    ImGui::TableHeadersRow();

                    for (int i = 0; i < lowCount; ++i) {
                        ImGui::TableNextRow();
                        ImGui::TableSetColumnIndex(0);
                        ImGui::Text("%s", lowList[i].maLop.c_str());
                        ImGui::TableSetColumnIndex(1);
                        ImGui::Text("%s", lowList[i].maHP.c_str());
                        ImGui::TableSetColumnIndex(2);
                        ImGui::Text("%s", lowList[i].tenHP.c_str());
                        ImGui::TableSetColumnIndex(3);
                        ImGui::Text("%d / %d", lowList[i].soLuongDaDK, lowList[i].siSoMax);
                        ImGui::TableSetColumnIndex(4);
                        ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.35f, 1.0f), "%.1f%%", lowList[i].tiLe * 100.0);
                        ImGui::TableSetColumnIndex(5);
                        ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f), "Đề xuất hủy");
                    }
                    ImGui::EndTable();
                }
                freeLowEnrollmentClasses(lowList);

                ImGui::EndChild();
                ImGui::SameLine();

                // Cột phải: Mô phỏng 10.000 sinh viên đăng ký đồng thời
                ImGui::BeginChild("Tab3_Right", ImVec2(0.0f, availHeight), ImGuiChildFlags_Borders);

                ImGui::TextColored(ImVec4(0.6f, 0.9f, 1.0f, 1.0f), "Mô phỏng 10.000 Sinh viên đăng ký đồng thời");
                ImGui::Separator();
                ImGui::Spacing();

                ImGui::InputInt("Số sinh viên", &simConfig.numStudents);
                if (simConfig.numStudents < 100) simConfig.numStudents = 100;
                ImGui::InputInt("Số nguyện vọng / SV", &simConfig.requestsPerStudent);
                if (simConfig.requestsPerStudent < 1) simConfig.requestsPerStudent = 1;
                ImGui::InputInt("Số học phần", &simConfig.numCourses);
                if (simConfig.numCourses < 5) simConfig.numCourses = 5;
                ImGui::InputInt("Số lớp / học phần", &simConfig.classesPerCourse);
                if (simConfig.classesPerCourse < 1) simConfig.classesPerCourse = 1;
                ImGui::InputInt("Sĩ số tối đa / lớp", &simConfig.classCapacity);
                if (simConfig.classCapacity < 10) simConfig.classCapacity = 10;
                ImGui::Checkbox("Bật ưu tiên năm cuối khi mô phỏng", &simConfig.uuTienNamCuoi);

                ImGui::Spacing();
                if (ImGui::Button("Chạy mô phỏng 10.000 SV (RAM)", ImVec2(270.0f, 36.0f))) {
                    lastSimResult = runConcurrentRegistrationSimulation(simConfig);
                    hasSimResult = true;
                    statusMessage = "Hoàn tất mô phỏng " + std::to_string(lastSimResult.numStudents) +
                                    " sinh viên trong " + std::to_string(static_cast<int>(lastSimResult.elapsedMs)) + " ms.";
                    statusLevel = KetQuaDK::ThanhCong;
                }

                if (ImGui::Button("Chạy mô phỏng từ data/sim_*.txt", ImVec2(270.0f, 32.0f))) {
                    std::string simHP = resolveDataPath("sim_hocphan.txt");
                    std::string simSV = resolveDataPath("sim_sinhvien.txt");
                    std::string simLHP = resolveDataPath("sim_lophocphan.txt");
                    lastSimResult = runSimulationFromFiles(
                        simHP,
                        simSV,
                        simLHP,
                        simConfig.requestsPerStudent,
                        simConfig.uuTienNamCuoi,
                        42ULL
                    );
                    if (lastSimResult.numStudents > 0) {
                        hasSimResult = true;
                        statusMessage = "Hoàn tất mô phỏng từ tệp data/sim_*.txt (" +
                                        std::to_string(lastSimResult.numStudents) + " SV).";
                        statusLevel = KetQuaDK::ThanhCong;
                    } else {
                        statusMessage = "Lỗi: Không tìm thấy bộ tệp data/sim_hocphan.txt, sim_sinhvien.txt, sim_lophocphan.txt!";
                        statusLevel = KetQuaDK::Loi;
                    }
                }

                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();

                if (hasSimResult) {
                    ImGui::TextColored(ImVec4(0.35f, 0.90f, 0.45f, 1.0f), "KẾT QUẢ THỰC NGHIỆM:");
                    ImGui::BulletText("Số sinh viên: %d", lastSimResult.numStudents);
                    ImGui::BulletText("Số lớp học phần: %d", lastSimResult.numClasses);
                    ImGui::BulletText("Tổng lượt đăng ký: %d", lastSimResult.totalRequests);
                    ImGui::BulletText(
                        "Thành công: %d lượt (%.2f%%)",
                        lastSimResult.successCount,
                        lastSimResult.requestSuccessRate
                    );
                    ImGui::BulletText(
                        "Vào hàng đợi: %d lượt (%.2f%%)",
                        lastSimResult.waitlistCount,
                        lastSimResult.waitlistRate
                    );
                    ImGui::BulletText("Thất bại / Vi phạm ràng buộc: %d lượt", lastSimResult.failedCount);
                    ImGui::BulletText(
                        "SV có ít nhất 1 lớp: %d / %d (%.2f%%)",
                        lastSimResult.studentsWithSuccess,
                        lastSimResult.numStudents,
                        lastSimResult.studentSuccessRate
                    );
                    ImGui::BulletText("Thời gian thực thi: %.2f ms", lastSimResult.elapsedMs);
                    ImGui::Spacing();
                    ImGui::TextColored(ImVec4(0.6f, 0.85f, 1.0f, 1.0f), "Hiệu năng Bảng băm mô phỏng:");
                    ImGui::BulletText("Kích thước bảng: %d (bucket dùng: %d)", lastSimResult.hashStats.tableSize, lastSimResult.hashStats.usedBuckets);
                    ImGui::BulletText("Hệ số tải (Load Factor): %.3f", lastSimResult.hashStats.loadFactor);
                    ImGui::BulletText("Số lần dò trung bình: %.3f | Chuỗi dài nhất: %d", lastSimResult.hashStats.avgProbesSuccess, lastSimResult.hashStats.maxChainLength);
                } else {
                    ImGui::TextDisabled("Nhấn nút phía trên để chạy mô phỏng 10.000 sinh viên và xem kết quả.");
                }

                ImGui::EndChild();
                ImGui::EndTabItem();
            }

            ImGui::EndTabBar();
        }

        ImGui::End();

        // Render khung hình
        ImGui::Render();
        int displayW = 0;
        int displayH = 0;
        glfwGetFramebufferSize(window, &displayW, &displayH);
        glViewport(0, 0, displayW, displayH);
        glClearColor(0.11f, 0.13f, 0.16f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
    }

    // Tự động lưu dữ liệu trước khi thoát (chỉ lưu khi nạp ban đầu hợp lệ)
    if (okAll) {
        saveAllData(pathHP, pathSV, pathLHP, dsHocPhan, htSinhVien, dsLopHP);
    }

    // Dọn dẹp toàn bộ Dear ImGui & GLFW
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();

    // Giải phóng toàn bộ bộ nhớ động trong phần lõi trước khi thoát
    freeLopHPList(dsLopHP);
    freeHocPhanList(dsHocPhan);
    freeHashTable(htSinhVien);

    return 0;
}
