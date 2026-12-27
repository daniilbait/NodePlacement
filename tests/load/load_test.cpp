#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#include <filesystem>
#include <chrono>
#include <iostream>
#include <iomanip>
#include <string>
#include <algorithm>
#pragma comment(lib, "psapi.lib")

namespace fs = std::filesystem;

int main(int argc, char** argv) try
{
    if (argc != 2 && argc != 3)
    {
        std::cout << "Usage: load_test.exe 10|100|1000|10000 [path to NodesPlacement.exe]\n";
        return 2;
    }
    const std::string count = argv[1];
    if (count != "10" && count != "100" && count != "1000" && count != "10000")
    {
        std::cerr << "Invalid number of obstacles\n";
        return 2;
    }

    wchar_t buffer[32768];
    const DWORD length = GetModuleFileNameW(nullptr, buffer, 32768);
    if (length == 0 || length == 32768)
        return 2;
    const auto folder = fs::path(buffer).parent_path();
    const auto program = argc == 3 ? fs::absolute(fs::path(argv[2])) :
        folder / "NodesPlacement.exe";
    const auto map = folder / "maps" / ("load" + count + ".txt");

    if (!fs::is_regular_file(program) || !fs::is_regular_file(map))
    {
        std::cerr << "Missing program or map: " << program << ", " << map << '\n';
        return 2;
    }
    std::cout << "Program: " << program << '\n'
              << "Map: " << map << std::endl;

    for (int run = 1; run <= 3; ++run)
    {
        const auto dir = fs::temp_directory_path() /
            ("NodesLoad_" + std::to_string(GetCurrentProcessId()) + "_" +
             std::to_string(GetTickCount64()) + "_" + std::to_string(run));
        if (!fs::create_directory(dir))
            return 2;
        fs::create_directories(dir / "data" / "maps");
        const auto executable = dir / "NodesPlacement.exe";
        fs::copy_file(program, executable);
        fs::copy_file(map, dir / "data" / "maps" / map.filename());

        std::cout << "\nObstacles: " << count << "   Run: " << run << "/3\n" << std::flush;
        std::wstring command = L"\"" + executable.wstring() +
            L"\" mode=single map_file=" + map.filename().wstring() +
            L" n=50 r=15 cells_per_r=15 iterations_per_node=4000 seed_alg=1";
        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        PROCESS_INFORMATION process{};

        const auto start = std::chrono::steady_clock::now();
        if (!CreateProcessW(executable.c_str(), command.data(), nullptr, nullptr,
                            FALSE, 0, nullptr, dir.c_str(), &startup, &process))
        {
            std::cerr << "Cannot launch program. Win32 error: " << GetLastError() << '\n';
            return 2;
        }
        CloseHandle(process.hThread);

        SIZE_T peak = 0;
        DWORD wait;
        do
        {
            PROCESS_MEMORY_COUNTERS memory{};
            memory.cb = sizeof(memory);
            if (GetProcessMemoryInfo(process.hProcess, &memory, sizeof(memory)))
                peak = std::max(peak, memory.PeakWorkingSetSize);
            wait = WaitForSingleObject(process.hProcess, 10);
        } while (wait == WAIT_TIMEOUT);

        const double seconds = std::chrono::duration<double>(
            std::chrono::steady_clock::now() - start).count();

        // The last sample may be available even when the process has terminated.
        PROCESS_MEMORY_COUNTERS memory{};
        memory.cb = sizeof(memory);
        if (GetProcessMemoryInfo(process.hProcess, &memory, sizeof(memory)))
            peak = std::max(peak, memory.PeakWorkingSetSize);

        DWORD code{};
        const bool finished = wait == WAIT_OBJECT_0 && GetExitCodeProcess(process.hProcess, &code);
        CloseHandle(process.hProcess);
        if (!finished)
        {
            std::cerr << "Cannot read process exit code\n";
            return 2;
        }

        const bool passed = code == 0 && peak > 0;
        std::cout << std::fixed << std::setprecision(6)
                  << "Elapsed time (s): " << seconds << '\n'
                  << "Peak working set (MiB): " << peak / (1024.0 * 1024) << '\n'
                  << "Peak working set (bytes): " << peak << '\n'
                  << "Exit code: expected 0   Actual: " << code << '\n'
                  << (passed ? "PASS" : "FAIL") << std::endl;

        if (!passed)
        {
            std::cerr << "Files retained at: " << dir << '\n';
            return 1;
        }
        fs::remove_all(dir);
    }
    return 0;
}
catch (const std::exception& e)
{
    std::cerr << e.what() << '\n';
    return 2;
}
