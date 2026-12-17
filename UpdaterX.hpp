/* UpdaterX is a open source tool used to make updating you .exe very easy, Furthermore UpdaterX.hpp is dual licensed under GNU GPL v3.0 and under SuperShow's closed source license for implementation in SuperShow projects
The SuperShow closed source license is ONLY applicable for implementation in SuperShow by XRK Digital Dynamics LLC.
For Everybody but XRK GNU GPL v3.0 is the applicable license */

#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <windows.h>
#include <wininet.h>
#include <urlmon.h>
#include <shellapi.h>
#include <string>
#include <vector>
#include <sstream>
#include <thread>
#include <functional>

#pragma comment(lib, "wininet.lib")
#pragma comment(lib, "urlmon.lib")
#pragma comment(lib, "version.lib")
#pragma comment(lib, "shell32.lib")

namespace UpdaterX {

    struct Config {
        std::wstring versionTxtUrl;                        // Raw GitHub URL to version.txt
        std::wstring appName = L"Application";             // App name shown in dialogs
        std::wstring installerArgs = L"/SILENT";           // Silent flag (InstallForge/Inno: /SILENT, NSIS: /S)
        std::wstring currentVersion = L"";                 // Leave empty to auto-read from .rc FileVersion
        bool promptUser = true;                            // Ask user before downloading/installing
        bool relaunchAfterUpdate = true;                   // Relaunch the app after installer finishes
        std::function<void()> onShutdownRequest = nullptr; // Clean shutdown callback (e.g., WinUI 3 Exit())
    };

    namespace detail {

        inline std::wstring GetExecutableVersion() {
            wchar_t path[MAX_PATH]{};
            if (GetModuleFileNameW(NULL, path, MAX_PATH) == 0) return L"0.0.0";

            DWORD dummy = 0;
            DWORD size = GetFileVersionInfoSizeW(path, &dummy);
            if (size == 0) return L"0.0.0";

            std::vector<BYTE> data(size);
            if (!GetFileVersionInfoW(path, 0, size, data.data())) return L"0.0.0";

            VS_FIXEDFILEINFO* info = nullptr;
            UINT len = 0;
            if (VerQueryValueW(data.data(), L"\\", reinterpret_cast<LPVOID*>(&info), &len) && info) {
                return std::to_wstring(HIWORD(info->dwFileVersionMS)) + L"." +
                       std::to_wstring(LOWORD(info->dwFileVersionMS)) + L"." +
                       std::to_wstring(HIWORD(info->dwFileVersionLS));
            }
            return L"0.0.0";
        }

        inline bool IsNewerVersion(const std::wstring& localVer, const std::wstring& remoteVer) {
            auto parse = [](const std::wstring& s) {
                std::vector<int> parts;
                std::wstringstream ss(s);
                std::wstring item;
                while (std::getline(ss, item, L'.')) {
                    try {
                        parts.push_back(std::stoi(item));
                    } catch (...) {
                        parts.push_back(0);
                    }
                }
                while (parts.size() < 4) parts.push_back(0);
                return parts;
            };
            return parse(remoteVer) > parse(localVer);
        }

        inline std::string FetchUrlText(const std::wstring& url) {
            HINTERNET hNet = InternetOpenW(L"UpdaterX/1.0", INTERNET_OPEN_TYPE_PRECONFIG, NULL, NULL, 0);
            if (!hNet) return "";

            HINTERNET hUrl = InternetOpenUrlW(
                hNet,
                url.c_str(),
                NULL,
                0,
                INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE | INTERNET_FLAG_PRAGMA_NOCACHE,
                0
            );
            if (!hUrl) {
                InternetCloseHandle(hNet);
                return "";
            }

            std::string content;
            char buffer[2048];
            DWORD bytesRead = 0;
            while (InternetReadFile(hUrl, buffer, sizeof(buffer), &bytesRead) && bytesRead > 0) {
                content.append(buffer, bytesRead);
            }

            InternetCloseHandle(hUrl);
            InternetCloseHandle(hNet);
            return content;
        }

        inline std::wstring Trim(const std::string& str) {
            size_t first = str.find_first_not_of(" \t\r\n");
            if (first == std::string::npos) return L"";
            size_t last = str.find_last_not_of(" \t\r\n");
            std::string trimmed = str.substr(first, (last - first + 1));
            return std::wstring(trimmed.begin(), trimmed.end());
        }

        inline bool LaunchInstallerAfterExit(
            const std::wstring& installerPath,
            const std::wstring& installerArgs,
            const std::wstring& relaunchExePath
        ) {
            DWORD pid = GetCurrentProcessId();
            std::wstring pidStr = std::to_wstring(pid);

            // 1. Wait for this PID to exit so all files are unlocked
            // 2. Run installer silently and wait for completion
            // 3. Delete temp installer
            // 4. Relaunch updated executable if requested
            std::wstring cmdArgs = L"/c \"";
            cmdArgs += L":loop & tasklist /FI \"PID eq " + pidStr + L"\" 2>NUL | find /I \"" + pidStr + L"\" >NUL && (timeout /t 1 /nobreak >NUL & goto loop) & ";
            cmdArgs += L"start \"\" /wait \"" + installerPath + L"\" " + installerArgs + L" & ";
            cmdArgs += L"del /f /q \"" + installerPath + L"\"";

            if (!relaunchExePath.empty()) {
                cmdArgs += L" & start \"\" \"" + relaunchExePath + L"\"";
            }
            cmdArgs += L"\"";

            SHELLEXECUTEINFOW sei{};
            sei.cbSize = sizeof(sei);
            sei.fMask = SEE_MASK_NOCLOSEPROCESS;
            sei.lpVerb = L"open";
            sei.lpFile = L"cmd.exe";
            sei.lpParameters = cmdArgs.c_str();
            sei.nShow = SW_HIDE;

            return ShellExecuteExW(&sei) == TRUE;
        }

        inline void RunUpdateCheck(Config cfg, bool showNoUpdateDialog) {
            std::string raw = FetchUrlText(cfg.versionTxtUrl);
            if (raw.empty()) {
                if (showNoUpdateDialog) {
                    MessageBoxW(NULL, L"Could not check for updates. Please check your internet connection.",
                                cfg.appName.c_str(), MB_OK | MB_ICONWARNING);
                }
                return;
            }

            std::istringstream stream(raw);
            std::string verLine, urlLine;
            std::getline(stream, verLine);
            std::getline(stream, urlLine);

            std::wstring remoteVer = Trim(verLine);
            std::wstring downloadUrl = Trim(urlLine);
            if (remoteVer.empty() || downloadUrl.empty()) return;

            std::wstring localVer = cfg.currentVersion.empty() ? GetExecutableVersion() : cfg.currentVersion;

            if (!IsNewerVersion(localVer, remoteVer)) {
                if (showNoUpdateDialog) {
                    std::wstring msg = L"You are already running the latest version (" + localVer + L").";
                    MessageBoxW(NULL, msg.c_str(), cfg.appName.c_str(), MB_OK | MB_ICONINFORMATION);
                }
                return;
            }

            if (cfg.promptUser) {
                std::wstring msg = L"A new version (" + remoteVer + L") is available!\n"
                                   L"Current version: " + localVer + L"\n\n"
                                   L"Would you like to download and install it now?";
                std::wstring title = cfg.appName + L" - Update Available";
                if (MessageBoxW(NULL, msg.c_str(), title.c_str(), MB_YESNO | MB_ICONINFORMATION) != IDYES) {
                    return;
                }
            }

            wchar_t tempDir[MAX_PATH]{};
            GetTempPathW(MAX_PATH, tempDir);
            std::wstring installerPath = std::wstring(tempDir) + cfg.appName + L"_UpdateSetup.exe";
            DeleteFileW(installerPath.c_str());

            if (FAILED(URLDownloadToFileW(NULL, downloadUrl.c_str(), installerPath.c_str(), 0, NULL))) {
                MessageBoxW(NULL, L"Failed to download the update.",
                            cfg.appName.c_str(), MB_OK | MB_ICONERROR);
                return;
            }

            wchar_t selfPath[MAX_PATH]{};
            if (cfg.relaunchAfterUpdate) {
                GetModuleFileNameW(NULL, selfPath, MAX_PATH);
            }

            if (LaunchInstallerAfterExit(installerPath, cfg.installerArgs, selfPath)) {
                if (cfg.onShutdownRequest) {
                    cfg.onShutdownRequest();
                } else {
                    ExitProcess(0);
                }
            } else {
                MessageBoxW(NULL, L"Failed to launch the update installer.",
                            cfg.appName.c_str(), MB_OK | MB_ICONERROR);
            }
        }

    } // namespace detail

    // Non-blocking check (recommended for UI apps at startup)
    inline void CheckForUpdatesAsync(const Config& cfg, bool showNoUpdateDialog = false) {
        std::thread([cfg, showNoUpdateDialog]() {
            detail::RunUpdateCheck(cfg, showNoUpdateDialog);
        }).detach();
    }

    // Blocking check (for console apps or custom worker threads)
    inline void CheckForUpdatesSync(const Config& cfg, bool showNoUpdateDialog = false) {
        detail::RunUpdateCheck(cfg, showNoUpdateDialog);
    }

} // namespace UpdaterX
