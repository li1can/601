#pragma once
#include <nlohmann/json.hpp>
#include "DataTypes.h"
#include <string>
#include <fstream>

namespace JsonUtils {
    // 从文件加载JSON
    nlohmann::json loadJsonFromFile(const std::string& filepath);
    
    // 保存JSON到文件
    bool saveJsonToFile(const std::string& filepath, const nlohmann::json& json);
    
    // 数据类型序列化
    nlohmann::json serialize(const OwnUnit& unit);
    nlohmann::json serialize(const EnemyTarget& target);
    nlohmann::json serialize(const Task& task);
    nlohmann::json serialize(const Environment& env);
    nlohmann::json serialize(const PerceptionOutput& output);
    nlohmann::json serialize(const PlanningOutput& output);
    nlohmann::json serialize(const ManagementCommand& cmd);
    
    // 数据类型反序列化
    bool deserialize(const nlohmann::json& json, OwnUnit& unit);
    bool deserialize(const nlohmann::json& json, EnemyTarget& target);
    bool deserialize(const nlohmann::json& json, Task& task);
    bool deserialize(const nlohmann::json& json, Environment& env);
}
