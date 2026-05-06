#include "DataTypes.h"

#include <nlohmann/json.hpp>

using json = nlohmann::json;

json OwnUnit::toJson() const {
    return {{"id", id},
            {"type", type},
            {"position", {{"x", position.x}, {"y", position.y}, {"z", position.z}}},
            {"velocity", {{"x", velocity.x}, {"y", velocity.y}, {"z", velocity.z}}},
            {"ammunition", ammunition},
            {"fuel", fuel},
            {"status", status}};
}

json EnemyTarget::toJson() const {
    return {{"id", id},
            {"position", {{"x", position.x}, {"y", position.y}, {"z", position.z}}},
            {"velocity", {{"x", velocity.x}, {"y", velocity.y}, {"z", velocity.z}}},
            {"type", type},
            {"threatLevel", threatLevel},
            {"strategicValue", strategicValue},
            {"isTracked", isTracked},
            {"trackId", trackId},
            {"priority", priority},
            {"recommended_task_type", recommendedTaskType}};
}

json Task::toJson() const {
    return {{"id", id},
            {"type", type},
            {"targetLocation",
             {{"x", targetLocation.x}, {"y", targetLocation.y}, {"z", targetLocation.z}}},
            {"priority", priority},
            {"targetId", targetId},
            {"assignedUnitId", assignedUnitId},
            {"status", status},
            {"estimatedDuration", estimatedDuration},
            {"totalRisk", totalRisk},
            {"totalEffectiveness", totalEffectiveness}};
}

json Environment::toJson() const {
    return {{"weatherSeverity", weatherSeverity},
            {"visibility", visibility},
            {"windSpeed", windSpeed},
            {"windDirection", windDirection},
            {"electronicJam", electronicJam}};
}

json PerceptionOutput::toJson() const {
    json ownUnitsJson = json::array();
    for (const auto& unit : ownUnits) {
        ownUnitsJson.push_back(unit.toJson());
    }

    json enemyTargetsJson = json::array();
    for (const auto& target : enemyTargets) {
        enemyTargetsJson.push_back(target.toJson());
    }

    json tasksJson = json::array();
    for (const auto& task : tasks) {
        tasksJson.push_back(task.toJson());
    }

    return {{"ownUnits", ownUnitsJson},
            {"enemyTargets", enemyTargetsJson},
            {"tasks", tasksJson},
            {"environment", environment.toJson()},
            {"timestamp", timestamp}};
}

json PlanningOutput::toJson() const {
    json tasksJson = json::array();
    for (const auto& task : allocatedTasks) {
        tasksJson.push_back(task.toJson());
    }

    return {{"allocatedTasks", tasksJson},
            {"totalEffectiveness", totalEffectiveness},
            {"totalRisk", totalRisk},
            {"completionTime", completionTime}};
}

// json ManagementCommand::toJson() const {
//     return {{"unitId", unitId},
//             {"taskId", taskId},
//             {"commandType", commandType},
//             {"destination", {{"x", destination.x}, {"y", destination.y}, {"z", destination.z}}}};
// }