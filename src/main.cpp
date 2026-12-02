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
        1280,
        760,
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

    bool okHP = loadHocPhan(pathHP, dsHocPhan);
    bool okSV = loadSinhVien(pathSV, htSinhVien);
    bool okLHP = loadLopHocPhan(pathLHP, dsLopHP);

    char mssvInput[32] = "2251120001";
    char maLopInput[32] = "LHP003";

    std::string statusMessage;
    KetQuaDK statusLevel = KetQuaDK::ThanhCong;

    if (okHP && okSV && okLHP) {
        statusMessage = "Đã nạp dữ liệu thành công (" +
                        std::to_string(htSinhVien.count) + " sinh viên, " +
                        std::to_string(countLopHP(dsLopHP)) + " lớp học phần).";
        statusLevel = KetQuaDK::ThanhCong;
    } else {
        statusMessage = "Cảnh báo: Không tìm thấy đủ tệp dữ liệu trong thư mục data/!";
        statusLevel = KetQuaDK::Loi;
    }

    bool sortTenAsc = true;
    bool sortMaAsc = true;

    // Vòng lặp giao diện chính
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // 1. Cửa sổ Form nhập đăng ký / hủy đăng ký
        ImGui::SetNextWindowPos(ImVec2(20, 20), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(410, 360), ImGuiCond_FirstUseEver);
        ImGui::Begin("Đăng ký / Hủy Học phần");

        ImGui::TextWrapped("Nhập MSSV và Mã lớp học phần (hoặc bấm chọn trực tiếp ở bảng bên phải):");
        ImGui::Separator();
        ImGui::Spacing();

        ImGui::InputText("MSSV", mssvInput, sizeof(mssvInput));
        ImGui::InputText("Mã lớp", maLopInput, sizeof(maLopInput));

        // Hiển thị nhanh thông tin sinh viên tra từ HashTableSV
        SinhVien* previewSV = findSinhVien(htSinhVien, std::string(mssvInput));
        if (previewSV != nullptr) {
            ImGui::TextColored(
                ImVec4(0.55f, 0.85f, 1.0f, 1.0f),
                "SV: %s (Năm %d%s)",
                previewSV->hoTen.c_str(),
                previewSV->namHoc,
                (previewSV->namHoc >= 4 ? " - Ưu tiên năm cuối" : "")
            );
        } else {
            ImGui::TextColored(ImVec4(0.65f, 0.65f, 0.65f, 1.0f), "SV: (Chưa khớp MSSV trong bảng băm)");
        }

        ImGui::Spacing();

        if (ImGui::Button("Đăng ký học phần", ImVec2(180, 36))) {
            statusLevel = registerStudentToClass(
                htSinhVien,
                dsHocPhan,
                dsLopHP,
                std::string(mssvInput),
                std::string(maLopInput),
                statusMessage
            );
        }
        ImGui::SameLine();
        if (ImGui::Button("Hủy đăng ký", ImVec2(160, 36))) {
            statusLevel = cancelStudentFromClass(
                htSinhVien,
                dsLopHP,
                std::string(mssvInput),
                std::string(maLopInput),
                statusMessage
            );
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Text("Trạng thái:");
        ImGui::PushStyleColor(ImGuiCol_Text, getStatusColor(statusLevel));
        ImGui::TextWrapped("%s", statusMessage.c_str());
        ImGui::PopStyleColor();

        // Hiển thị danh sách chờ của lớp đang chọn (nếu có)
        LopHocPhan* selectedLop = findLopHP(dsLopHP, std::string(maLopInput));
        if (selectedLop != nullptr && selectedLop->hangDoiFront != nullptr) {
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Text("Hàng đợi ưu tiên lớp %s (%d SV):",
                        selectedLop->maLop.c_str(),
                        countWaitQueue(selectedLop->hangDoiFront));
            const WaitNode* w = selectedLop->hangDoiFront;
            int idx = 1;
            while (w != nullptr) {
                ImGui::BulletText("%d. %s - %s (Năm %d)",
                                  idx++, w->mssv.c_str(), w->hoTen.c_str(), w->namHoc);
                w = w->next;
            }
        }

        ImGui::End();

        // 2. Cửa sổ Bảng danh sách lớp đọc trực tiếp từ DSLK đơn tự cài đặt
        ImGui::SetNextWindowPos(ImVec2(450, 20), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(805, 710), ImGuiCond_FirstUseEver);
        ImGui::Begin("Danh sách Lớp Học phần (DSLK Đơn)");

        if (ImGui::Button("Sắp xếp theo Tên HP")) {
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

        if (ImGui::BeginTable("BangLopHocPhan", 9, tableFlags)) {
            ImGui::TableSetupScrollFreeze(0, 1);
            ImGui::TableSetupColumn("Mã lớp", ImGuiTableColumnFlags_WidthFixed, 72.0f);
            ImGui::TableSetupColumn("Mã HP", ImGuiTableColumnFlags_WidthFixed, 68.0f);
            ImGui::TableSetupColumn("Tên học phần", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn("TC", ImGuiTableColumnFlags_WidthFixed, 34.0f);
            ImGui::TableSetupColumn("Thứ", ImGuiTableColumnFlags_WidthFixed, 42.0f);
            ImGui::TableSetupColumn("Tiết BĐ", ImGuiTableColumnFlags_WidthFixed, 58.0f);
            ImGui::TableSetupColumn("Số tiết", ImGuiTableColumnFlags_WidthFixed, 58.0f);
            ImGui::TableSetupColumn("Đã ĐK / Max", ImGuiTableColumnFlags_WidthFixed, 92.0f);
            ImGui::TableSetupColumn("Hàng đợi", ImGuiTableColumnFlags_WidthFixed, 72.0f);
            ImGui::TableHeadersRow();

            // Duyệt trực tiếp DSLK đơn LopHPNode*
            const LopHPNode* curr = dsLopHP;
            while (curr != nullptr) {
                const LopHocPhan& lop = curr->data;
                const HocPhan* hp = findHocPhan(dsHocPhan, lop.maHP);
                std::string tenHP = (hp != nullptr) ? hp->tenHP : "(Không rõ)";
                int soTC = (hp != nullptr) ? hp->soTinChi : 0;
                int soCho = countWaitQueue(lop.hangDoiFront);
                bool isFull = (lop.soLuongDaDK >= lop.siSoMax);

                ImGui::TableNextRow();

                ImGui::TableSetColumnIndex(0);
                bool isSelected = (std::string(maLopInput) == lop.maLop);
                if (ImGui::Selectable(lop.maLop.c_str(), isSelected, ImGuiSelectableFlags_SpanAllColumns)) {
                    std::strncpy(maLopInput, lop.maLop.c_str(), sizeof(maLopInput) - 1);
                    maLopInput[sizeof(maLopInput) - 1] = '\0';
                }

                ImGui::TableSetColumnIndex(1);
                ImGui::Text("%s", lop.maHP.c_str());

                ImGui::TableSetColumnIndex(2);
                ImGui::Text("%s", tenHP.c_str());

                ImGui::TableSetColumnIndex(3);
                ImGui::Text("%d", soTC);

                ImGui::TableSetColumnIndex(4);
                ImGui::Text("Thứ %d", lop.thu);

                ImGui::TableSetColumnIndex(5);
                ImGui::Text("%d", lop.tietBatDau);

                ImGui::TableSetColumnIndex(6);
                ImGui::Text("%d", lop.soTiet);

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

                curr = curr->next;
            }

            ImGui::EndTable();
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
