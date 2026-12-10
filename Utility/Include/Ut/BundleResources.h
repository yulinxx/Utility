#pragma once

#include "AppPathManager.h"

#include <cstdlib>
#include <filesystem>
#include <string>
#include <system_error>

#ifdef _WIN32
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>
#endif

/// App Bundle 内部资源查找工具
/// 用于定位打包进 App 的 pdftocairo、gs 等外部工具及其依赖库。
/// 本头文件不依赖 Qt，可被非 Qt 模块直接使用。
namespace Ut
{
    namespace BundleResources
    {
        namespace Detail
        {
            inline bool exists(const std::filesystem::path& path)
            {
                std::error_code ec;
                return std::filesystem::exists(path, ec);
            }

            inline bool isDirectory(const std::filesystem::path& path)
            {
                std::error_code ec;
                return std::filesystem::is_directory(path, ec);
            }

            inline void setEnvironmentVariable(const char* name, const std::filesystem::path& value)
            {
#ifdef _WIN32
                const std::wstring wideName(name, name + std::char_traits<char>::length(name));
                _wputenv_s(wideName.c_str(), value.wstring().c_str());
#else
                ::setenv(name, value.c_str(), 1);
#endif
            }
        }  // namespace Detail

        /// 查找打包在 App Bundle 内的工具可执行文件
        /// 优先级：Resources/bin/ > 同级目录 > tools/ 子目录 > tools/<name>/bin > 传入的工具名
        inline std::filesystem::path findBundledTool(const std::filesystem::path& toolName)
        {
            const std::filesystem::path appDir = AppPathManager::appRootDir();
            if (appDir.empty())
            {
                return toolName;
            }

            const std::filesystem::path bundleBin = appDir / ".." / "Resources" / "bin" / toolName;
            if (Detail::exists(bundleBin))
            {
                return bundleBin;
            }

            const std::filesystem::path flatBin = appDir / toolName;
            if (Detail::exists(flatBin))
            {
                return flatBin;
            }

            const std::filesystem::path toolBin = appDir / "tools" / toolName;
            if (Detail::exists(toolBin))
            {
                return toolBin;
            }

            const std::filesystem::path structuredBin = appDir / "tools" / toolName / "bin" / toolName;
            if (Detail::exists(structuredBin))
            {
                return structuredBin;
            }

            return toolName;
        }

        /// 查找打包的库目录；未找到时返回空路径。
        inline std::filesystem::path findBundledLibDir()
        {
            const std::filesystem::path appDir = AppPathManager::appRootDir();
            if (appDir.empty())
            {
                return {};
            }

            const std::filesystem::path libDir = appDir / ".." / "Resources" / "lib";
            return Detail::isDirectory(libDir) ? libDir : std::filesystem::path();
        }

        /// 查找 Ghostscript 资源目录 (字体、初始化文件等)；未找到时返回空路径。
        inline std::filesystem::path findGhostscriptResourceDir()
        {
            const std::filesystem::path appDir = AppPathManager::appRootDir();
            if (appDir.empty())
            {
                return {};
            }

            const std::filesystem::path gsRes = appDir / ".." / "Resources" / "share" / "ghostscript";
            return Detail::isDirectory(gsRes) ? gsRes : std::filesystem::path();
        }

        /// 设置动态库搜索路径。
        inline void setupLibraryPath()
        {
            const std::filesystem::path libDir = findBundledLibDir();
            if (libDir.empty())
            {
                return;
            }

            const std::string libDirText = libDir.string();
            const char* current = std::getenv("DYLD_LIBRARY_PATH");
            const std::string currentText = current != nullptr ? current : "";
            if (currentText.find(libDirText) == std::string::npos)
            {
                const std::string joined = libDirText + ":" + currentText;
                Detail::setEnvironmentVariable("DYLD_LIBRARY_PATH", std::filesystem::path(joined));
            }
        }

        /// 设置 Ghostscript 资源路径。
        inline void setupGhostscriptPath()
        {
            const std::filesystem::path gsRes = findGhostscriptResourceDir();
            if (gsRes.empty())
            {
                return;
            }

            Detail::setEnvironmentVariable("GS_LIB", gsRes);
            Detail::setEnvironmentVariable("GS_FONTPATH", gsRes / "fonts");
        }

        /// 一次性初始化所有路径。
        inline void initialize()
        {
            setupLibraryPath();
            setupGhostscriptPath();
        }
    }  // namespace BundleResources
}  // namespace Ut
