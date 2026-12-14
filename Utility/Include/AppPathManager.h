#pragma once

#include <filesystem>
#include <vector>

#include "UtilityAPI.h"

/**
 * @file AppPathManager.h
 * @brief 应用程序路径管理器定义
 *
 * 定义了应用程序路径管理类，负责管理配置文件、资源文件、插件等路径。
 * 所有路径均使用标准文件系统类型，不依赖 Qt。
 */

class UTILITY_API AppPathManager
{
public:
    /// 获取应用程序本地数据根目录（唯一路径控制源）
    /// Windows: C:/Users/<user>/AppData/Local/April/
    /// macOS:   ~/Library/Application Support/April/
    /// Linux:   ~/.local/share/April/
    static std::filesystem::path appLocalDataDir();

    static std::filesystem::path configDir();

    /// 只读运行期数据根目录候选，按开发布局到标准安装布局排序。
    static std::vector<std::filesystem::path> runtimeDataDirs();

    /// 返回实际存在的 resources 目录；都不存在时返回开发布局默认值。
    static std::filesystem::path resourcesDir();

    /// 返回实际存在的插件目录；都不存在时返回开发布局默认值。
    static std::filesystem::path pluginsDir();

    static std::filesystem::path tempDir();

    static std::filesystem::path appExecutablePath();

    static std::filesystem::path appRootDir();

    static std::filesystem::path crashDumpsDir();

    static std::filesystem::path logsDir();

    static std::filesystem::path dataDir();

    /// 主数据库文件路径。唯一来源：AppInitializer（业务库）与 SettingsService（设置库）都从这里取路径。
    static std::filesystem::path databasePath();

    static std::filesystem::path safetyConfigPath();

    static std::filesystem::path materialDatabasePath();

    static std::filesystem::path cacheDir();
};
