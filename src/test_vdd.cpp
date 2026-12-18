#include <iostream>
#include <filesystem>
#include "parsec-vdd.h"
#include "resource.h"
#include <windows.h>
#include <atomic>
#include <thread>
#include <fstream>  

namespace fs = std::filesystem;
using namespace parsec_vdd;


bool is_driver_ready() {
    DeviceStatus status = QueryDeviceStatus(&VDD_CLASS_GUID, VDD_HARDWARE_ID);
    return status == DEVICE_OK;
};

bool ensure_driver_installed(const fs::path& installer_path) {
    if (is_driver_ready()) {
        std::cout << "parsec vdd is installed" << std::endl;
        return true;
    };

    if (!fs::exists(installer_path)) {
        std::cerr << "can not find the installer path: " << installer_path.string() << std::endl;
        return false;
    };

    std::cout << "preparing to install the driver" << std::endl;

    std::wstring exe_wstr = fs::absolute(installer_path).wstring();
    SHELLEXECUTEINFOW sei{};
    sei.cbSize = sizeof(sei);
    sei.fMask = SEE_MASK_NOCLOSEPROCESS;
    sei.lpVerb = L"runas";
    sei.lpFile = exe_wstr.c_str();
    sei.lpParameters = L"/S";
    sei.nShow = SW_HIDE;

    if (!ShellExecuteExW(&sei)) {
        std::cerr << "failed to execute. err code: " << GetLastError() << std::endl;
        return false;
    }

    if (sei.hProcess != nullptr) {
        std::cout << "installing the driver..." << std::endl;
        WaitForSingleObject(sei.hProcess, 20000); 
        CloseHandle(sei.hProcess);
    }

    std::this_thread::sleep_for(std::chrono::seconds(1));

    if (is_driver_ready()) {
        std::cout << "driver is installed successfully" << std::endl;
        return true;
    } else {
        std::cerr << "driver is not ready after installing" << std::endl;
        return false;
    }
}

fs::path extract_embedded_installer() {
    HRSRC res_info = FindResourceW(nullptr, MAKEINTRESOURCEW(IDR_DRIVER_SETUP), RT_RCDATA);
    if (!res_info) return {};

    HGLOBAL res_data = LoadResource(nullptr, res_info);
    if (!res_data) return {};

    DWORD res_size = SizeofResource(nullptr, res_info);
    const void* raw_bytes = LockResource(res_data);
    if (!raw_bytes || res_size == 0) return {};

    fs::path temp_exe = fs::temp_directory_path() / L"parsec-vdd-0.45.0.0.exe";
    std::ofstream ofs(temp_exe, std::ios::binary | std::ios::trunc);
    if (!ofs) return {};

    ofs.write(static_cast<const char*>(raw_bytes), res_size);
    ofs.close();
    return temp_exe;
}

int main() {
    SetConsoleOutputCP(CP_UTF8);

     if (!is_driver_ready()) {
        fs::path temp_installer = extract_embedded_installer();
        if (temp_installer.empty()) {
            std::cerr << "failed to extract embedded driver installer" << std::endl;
            return 1;
        }

        bool installed = ensure_driver_installed(temp_installer);

        std::error_code ec;
        fs::remove(temp_installer, ec);

        if (!installed) {
            return 1;
        }
    } else {
        std::cout << "parsec vdd is installed" << std::endl;
    }

    HANDLE vdd_handle = OpenDeviceHandle(&VDD_ADAPTER_GUID);
        if (vdd_handle == INVALID_HANDLE_VALUE) {
        std::cerr << "failed to open VDD device handle. err code: " << GetLastError() << std::endl;
        return 1;
    }

    int display_index = VddAddDisplay(vdd_handle);
    if (display_index < 0) {
        std::cerr << "failed to add virtual display" << std::endl;
        CloseDeviceHandle(vdd_handle);
        return 1;
    }
    std::cout << "virtual secondary display plugged in. display index: " << display_index << std::endl;

    std::atomic<bool> keep_alive{true};
    std::thread ping_thread([&]() {
        while (keep_alive) {
            VddUpdate(vdd_handle);
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    });


    std::cout << "\nVirtual secondary display activated. open windows display settings to check if an extra screen appears." << std::endl;
    std::cout << "press Enter to unplug the virtual secondary display and exit..." << std::endl;
    std::cin.get();

    // stop heartbeat and safely unplug the virtual secondary display
    std::cout << "unplugging the virtual secondary display and cleaning up resources..." << std::endl;
    keep_alive = false;
    if (ping_thread.joinable()) {
        ping_thread.join();
    }

    VddRemoveDisplay(vdd_handle, display_index);
    CloseDeviceHandle(vdd_handle);

    std::cout << "the system has been restored to single-screen mode." << std::endl;
    return 0;
}