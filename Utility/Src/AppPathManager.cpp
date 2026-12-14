/**
 * @file AppPathManager.cpp
 * @brief 应用程序路径管理器实现
 *
 * 所有应用数据路径都从 appLocalDataDir() 派生，确保路径统一管理。
 * 本文件只使用标准 C++ 和平台 API，不依赖 Qt。
 */

#include "AppPathManager.h"

#include <algorithm>
#include <cstdlib>
#include <string>
#include <system_error>

#ifdef _WIN32
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #include <windows.h>
    #include <shlobj.h>
#elif defined(__APPLE__)
    #include <mach-o/dyld.h>
    #include <unistd.h>
    #include <climits>
#else
    #include <unistd.h>
    #include <climits>
#endif

namespace
{
    constexpr const char* kAppName = "April";
#ifndef _WIN32
    constexpr const char* kDataDirOverrideEnv = "APR_APP_DATA_DIR";
#endif

    std::filesystem::path executablePath()
    {
#ifdef _WIN32
        std::wstring buffer(32768, L'\0');
        const DWORD length = GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
        if (length == 0 || length >= buffer.size())
        {
            return {};
        }
        buffer.resize(length);
        return std::filesystem::path(buffer);
#elif defined(__APPLE__)
        uint32_t size = 0;
        _NSGetExecutablePath(nullptr, &size);
        if (size == 0)
        {
            return {};
        }

        std::string buffer(size, '\0');
        if (_NSGetExecutablePath(buffer.data(), &size) != 0)
        {
            return {};
        }
        buffer.resize(size);
        if (!buffer.empty() && buffer.back() == '\0')
        {
            buffer.pop_back();
        }

        std::error_code ec;
        const std::filesystem::path canonical = std::filesystem::canonical(buffer, ec);
        return ec ? std::filesystem::path(buffer) : canonical;
#else
        std::error_code ec;
        const std::filesystem::path procExe = "/proc/self/exe";
        std::filesystem::path resolved = std::filesystem::read_symlink(procExe, ec);
        if (!ec && !resolved.empty())
        {
            return resolved;
        }

        char buffer[PATH_MAX + 1] = {};
        const ssize_t length = readlink(procExe.c_str(), buffer, PATH_MAX);
        if (length > 0)
        {
            return std::filesystem::path(std::string(buffer, static_cast<size_t>(length)));
        }
        return {};
#endif
    }

    std::filesystem::path executableDir()
    {
        const std::filesystem::path exe = executablePath();
        return exe.empty() ? std::filesystem::path() : exe.parent_path();
    }

    std::filesystem::path temporaryDir()
    {
#ifdef _WIN32
        std::wstring buffer(32768, L'\0');
        const DWORD length = GetTempPathW(static_cast<DWORD>(buffer.size()), buffer.data());
        if (length > 0 && length < buffer.size())
        {
            buffer.resize(length);
            return std::filesystem::path(buffer);
        }
#endif

        if (const char* temp = std::getenv("TMPDIR"))
        {
            if (*temp != '\0')
            {
                return std::filesystem::path(temp);
            }
        }
        if (const char* temp = std::getenv("TMP"))
        {
            if (*temp != '\0')
            {
                return std::filesystem::path(temp);
            }
        }
        if (const char* temp = std::getenv("TEMP"))
        {
            if (*temp != '\0')
            {
                return std::filesystem::path(temp);
            }
        }
        std::error_code ec;
        const std::filesystem::path systemTemp = std::filesystem::temp_directory_path(ec);
        return ec ? std::filesystem::path() : systemTemp;
    }

#ifndef _WIN32
    std::filesystem::path homeDir()
    {
        if (const char* home = std::getenv("HOME"))
        {
            if (*home != '\0')
            {
                return std::filesystem::path(home);
            }
        }
        return {};
    }
#endif

    std::filesystem::path defaultLocalDataDir()
    {
#ifdef _WIN32
        // Qt 的 GenericDataLocation 在 Windows 指向 LocalAppData。
        wchar_t* localAppData = nullptr;
        if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &localAppData)) &&
            localAppData != nullptr)
        {
            std::filesystem::path result(localAppData);
            CoTaskMemFree(localAppData);
            return result / kAppName;
        }
        if (localAppData != nullptr)
        {
            CoTaskMemFree(localAppData);
        }
#else
#ifdef __APPLE__
        const std::filesystem::path home = homeDir();
        if (!home.empty())
        {
            return home / "Library" / "Application Support" / kAppName;
        }
#else
        // 与原 QStandardPaths::AppLocalDataLocation 的最终裁剪结果保持一致：
        // 优先 XDG_DATA_HOME，否则 ~/.local/share，最后再追加统一的 April。
        if (const char* xdgDataHome = std::getenv("XDG_DATA_HOME"))
        {
            if (*xdgDataHome != '\0')
            {
                return std::filesystem::path(xdgDataHome) / kAppName;
            }
        }

        const std::filesystem::path home = homeDir();
        if (!home.empty())
        {
            return home / ".local" / "share" / kAppName;
        }
#endif
#endif

        const std::filesystem::path appDir = executableDir();
        if (!appDir.empty())
        {
            return appDir / kAppName;
        }
        return {};
    }

    std::filesystem::path child(const std::filesystem::path& parent, const char* name)
    {
        return parent.empty() ? std::filesystem::path() : parent / name;
    }
}  // namespace

std::filesystem::path AppPathManager::appLocalDataDir()
{
#ifdef _WIN32
    // 宽字符优先，避免中文路径经 getenv 的 ANSI 编码转换后损坏。
    const DWORD length = GetEnvironmentVariableW(L"APR_APP_DATA_DIR", nullptr, 0);
    if (length > 0)
    {
        std::wstring buffer(length, L'\0');
        const DWORD written = GetEnvironmentVariableW(L"APR_APP_DATA_DIR", buffer.data(), length);
        if (written > 0 && written < length)
        {
            buffer.resize(written);
            return std::filesystem::path(buffer);
        }
    }
#else
    if (const char* overrideDir = std::getenv(kDataDirOverrideEnv))
    {
        if (*overrideDir != '\0')
        {
            return std::filesystem::path(overrideDir);
        }
    }
#endif

    return defaultLocalDataDir();
}

std::filesystem::path AppPathManager::configDir()
{
    return child(appLocalDataDir(), "config");
}

std::vector<std::filesystem::path> AppPathManager::runtimeDataDirs()
{
    const std::filesystem::path appDir = executableDir();
    std::vector<std::filesystem::path> roots;
    if (appDir.empty())
        return roots;

    roots.push_back(appDir);
#ifdef __APPLE__
    roots.push_back((appDir / "../Resources").lexically_normal());
    roots.push_back((appDir / "../Resources/share/april").lexically_normal());
#elif !defined(_WIN32)
    roots.push_back((appDir / "../share/april").lexically_normal());
#endif

    std::error_code ec;
    std::vector<std::filesystem::path> uniqueRoots;
    for (const auto& root : roots)
    {
        const auto normalized = root.lexically_normal();
        if (std::find(uniqueRoots.begin(), uniqueRoots.end(), normalized) == uniqueRoots.end())
            uniqueRoots.push_back(normalized);
    }
    return uniqueRoots;
}

std::filesystem::path AppPathManager::resourcesDir()
{
    const auto roots = runtimeDataDirs();
    for (const auto& root : roots)
    {
        const auto candidate = root / "resources";
        std::error_code ec;
        if (std::filesystem::is_directory(candidate, ec))
            return candidate;
    }
    return roots.empty() ? std::filesystem::path() : roots.front() / "resources";
}

std::filesystem::path AppPathManager::pluginsDir()
{
    const std::filesystem::path appDir = executableDir();
    std::vector<std::filesystem::path> candidates;
    if (!appDir.empty())
    {
        candidates.push_back(appDir / "plugins");
#ifdef __APPLE__
        candidates.push_back((appDir / "../PlugIns").lexically_normal());
#else
        candidates.push_back((appDir / "../lib/plugins").lexically_normal());
#endif
    }

    for (const auto& candidate : candidates)
    {
        std::error_code ec;
        if (std::filesystem::is_directory(candidate, ec))
            return candidate;
    }
    return candidates.empty() ? std::filesystem::path() : candidates.front();
}

std::filesystem::path AppPathManager::tempDir()
{
    return temporaryDir();
}

std::filesystem::path AppPathManager::appExecutablePath()
{
    return executablePath();
}

std::filesystem::path AppPathManager::appRootDir()
{
    return executableDir();
}

std::filesystem::path AppPathManager::crashDumpsDir()
{
    return child(appLocalDataDir(), "crashes");
}

std::filesystem::path AppPathManager::logsDir()
{
    return child(appLocalDataDir(), "logs");
}

std::filesystem::path AppPathManager::dataDir()
{
    return child(appLocalDataDir(), "data");
}

// 业务数据（Engine/Persistence）与设置（UI/Common 的 SettingsService）共用同一个库文件，路径只在这里定义一处。
std::filesystem::path AppPathManager::databasePath()
{
    return child(dataDir(), "cad_database.sqlite");
}

std::filesystem::path AppPathManager::safetyConfigPath()
{
    return child(configDir(), "safety_users.conf");
}

std::filesystem::path AppPathManager::materialDatabasePath()
{
    return child(configDir(), "materials.json");
}

std::filesystem::path AppPathManager::cacheDir()
{
    return child(appLocalDataDir(), "cache");
}
