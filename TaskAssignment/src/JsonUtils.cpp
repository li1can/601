#include "JsonUtils.h"

#include <iostream>

nlohmann::json JsonUtils::loadJsonFromFile(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open file: " + filepath);
    }

    nlohmann::json json;
    file >> json;
    return json;
}

bool JsonUtils::saveJsonToFile(const std::string& filepath, const nlohmann::json& json) {
    try {
        std::ofstream file(filepath);
        file << json.dump(4);
        return true;
    } catch (...) {
        return false;
    }
}

nlohmann::json JsonUtils::serialize(const OwnUnit& unit) {
    return {{"id", unit.id},
            {"type", unit.type},
            {"position", {{"x", unit.position.x}, {"y", unit.position.y}, {"z", unit.position.z}}},
            {"velocity", {{"x", unit.velocity.x}, {"y", unit.velocity.y}, {"z", unit.velocity.z}}},
            {"ammunition", unit.ammunition},
            {"fuel", unit.fuel},
            {"status", unit.status}};
}

nlohmann::json JsonUtils::serialize(const EnemyTarget& target) {
    return {{"id", target.id},
            {"position",
             {{"x", target.position.x}, {"y", target.position.y}, {"z", target.position.z}}},
            {"velocity",
             {{"x", target.velocity.x}, {"y", target.velocity.y}, {"z", target.velocity.z}}},
            {"type", target.type},
            {"threatLevel", target.threatLevel},
            {"strategicValue", target.strategicValue},
            {"isTracked", target.isTracked},
            {"trackId", target.trackId}};
}

nlohmann::json JsonUtils::serialize(const Task& task) {
    return {{"id", task.id},
            {"type", task.type},
            {"targetLocation",
             {{"x", task.targetLocation.x},
              {"y", task.targetLocation.y},
              {"z", task.targetLocation.z}}},
            {"priority", task.priority},
            {"assignedUnitId", task.assignedUnitId},
            {"status", task.status},
            {"estimatedDuration", task.estimatedDuration}};
}

nlohmann::json JsonUtils::serialize(const Environment& env) {
    return {{"weatherSeverity", env.weatherSeverity},
            {"visibility", env.visibility},
            {"windSpeed", env.windSpeed},
            {"windDirection", env.windDirection},
            {"electronicJam", env.electronicJam}};
}

bool JsonUtils::deserialize(const nlohmann::json& json, OwnUnit& unit) {
    try {
        unit.id = json.value("id", "");
        unit.type = json.value("type", "fighter");
        unit.position.x = json["position"].value("x", 0.0);
        unit.position.y = json["position"].value("y", 0.0);
        unit.position.z = json["position"].value("z", 0.0);
        unit.velocity.x = json["velocity"].value("x", 0.0);
        unit.velocity.y = json["velocity"].value("y", 0.0);
        unit.velocity.z = json["velocity"].value("z", 0.0);
        unit.ammunition = json.value("ammunition", 100);
        unit.fuel = json.value("fuel", 100.0);
        unit.status = json.value("status", "ready");
        return true;
    } catch (...) {
        return false;
    }
}

bool JsonUtils::deserialize(const nlohmann::json& json, EnemyTarget& target) {
    try {
        target.id = json.value("id", "");
        target.position.x = json["position"].value("x", 0.0);
        target.position.y = json["position"].value("y", 0.0);
        target.position.z = json["position"].value("z", 0.0);
        target.velocity.x = json["velocity"].value("x", 0.0);
        target.velocity.y = json["velocity"].value("y", 0.0);
        target.velocity.z = json["velocity"].value("z", 0.0);
        target.type = json.value("type", "aircraft");
        target.threatLevel = json.value("threatLevel", 0.5);
        target.strategicValue = json.value("strategicValue", 50.0);
        target.isTracked = json.value("isTracked", false);
        target.trackId = json.value("trackId", -1);  // 添加这一行
        return true;
    } catch (...) {
        return false;
    }
}

bool JsonUtils::deserialize(const nlohmann::json& json, Task& task) {
    try {
        task.id = json.value("id", "");
        task.type = json.value("type", "attack");
        task.targetLocation.x = json["targetLocation"].value("x", 0.0);
        task.targetLocation.y = json["targetLocation"].value("y", 0.0);
        task.targetLocation.z = json["targetLocation"].value("z", 0.0);
        task.priority = json.value("priority", 5.0);
        task.assignedUnitId = json.value("assignedUnitId", "");
        task.status = json.value("status", "pending");
        task.estimatedDuration = json.value("estimatedDuration", 60.0);
        return true;
    } catch (...) {
        return false;
    }
}

bool JsonUtils::deserialize(const nlohmann::json& json, Environment& env) {
    try {
        env.weatherSeverity = json.value("weatherSeverity", 0.0);
        env.visibility = json.value("visibility", 1.0);
        env.windSpeed = json.value("windSpeed", 0.0);
        env.windDirection = json.value("windDirection", 0.0);
        env.electronicJam = json.value("electronicJam", 0.0);
        return true;
    } catch (...) {
        return false;
    }
}