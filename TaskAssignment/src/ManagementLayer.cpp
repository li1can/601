#include "ManagementLayer.h"
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <unordered_set>
#include "nlohmann/json.hpp"
ManagementLayer::ManagementLayer() {
    std::cout << "[Management] Initializing management layer..." << std::endl;
    createDefaultTacticalRules();
    std::cout << "[Management] Loaded " << tacticalRules.size() << " tactical rules" << std::endl;
}
const std::vector<PlanningOutput>& ManagementLayer::getLastParetoFront() const {
    return lastParetoFront;
}
void ManagementLayer::reportUnitStatusChange(const std::string& unitId, bool isLost) {
    if (isLost) {
        if (std::find(recentlyLostUnits.begin(), recentlyLostUnits.end(), unitId) ==
            recentlyLostUnits.end()) {
            recentlyLostUnits.push_back(unitId);
        }
    }
}
std::vector<std::string> ManagementLayer::getRecentlyLostUnits() const { return recentlyLostUnits; }
void ManagementLayer::clearRecentlyLostUnits() { recentlyLostUnits.clear(); }
PlanningOutput ManagementLayer::selectExecutionPlan(const std::vector<PlanningOutput>& paretoFront,
                                                    const std::string& preference) {
    this->lastParetoFront = paretoFront;
    if (paretoFront.empty()) {
        std::cerr << "Warning: Received empty Pareto front from Planning Layer." << std::endl;
        return PlanningOutput();
    }
    PlanningOutput bestPlan = paretoFront.front();
    double bestScore = -std::numeric_limits<double>::infinity();
    for (const auto& plan : paretoFront) {
        double score = calculateSolutionScore(plan, preference);
        if (score > bestScore) {
            bestScore = score;
            bestPlan = plan;
        }
    }
    parsePlanToStructures(bestPlan);
    return bestPlan;
}
double ManagementLayer::calculateSolutionScore(const PlanningOutput& solution,
                                               const std::string& preference) const {
    double score = 0.0;
    double weightEffectiveness = 100.0;
    double weightRisk = 20.0;
    double weightTime = 10.0;
    if (preference == "minimize_risk") {
        weightRisk = 80.0;
        weightTime = 5.0;
    } else if (preference == "minimize_time") {
        weightRisk = 10.0;
        weightTime = 80.0;
    } else if (preference == "maximize_effectiveness") {
        weightEffectiveness = 150.0;
    }
    score = (solution.totalEffectiveness * weightEffectiveness) -
            (solution.totalRisk * weightRisk) - (solution.completionTime * weightTime);
    return score;
}
std::vector<ManagementCommand> ManagementLayer::processPlan(const PlanningOutput& plan) {
    std::cout << "[Management] Processing plan with " << plan.allocatedTasks.size() << " tasks..."
              << std::endl;
    pendingCommands.clear();
    parsePlanToStructures(plan);
    for (const auto& entry : missionTable) {
        const auto& unitSequence = entry.second;
        auto commands = generateCommandSequence(unitSequence);
        pendingCommands.insert(pendingCommands.end(), commands.begin(), commands.end());
    }
    applyTacticalRules(pendingCommands);
    std::cout << "[Management] Generated " << pendingCommands.size() << " commands" << std::endl;
    for (const auto& task : plan.allocatedTasks) {
        updateTaskStatus(task.id, "structured");
        taskTable[task.id] = task;
    }
    return pendingCommands;
}
void ManagementLayer::parsePlanToStructures(const PlanningOutput& plan) {
    targetPriorityTable.clear();
    for (const auto& task : plan.allocatedTasks) {
        targetPriorityTable[task.targetId] = task.priority;
    }
    formationTable.clear();
    generateFormationTableFromPlanning(plan);
    missionTable.clear();
    std::map<std::string, std::vector<Task>> unitTasks;
    for (const auto& task : plan.allocatedTasks) {
        unitTasks[task.assignedUnitId].push_back(task);
    }
    for (const auto& entry : unitTasks) {
        const std::string& unitId = entry.first;
        const auto& tasks = entry.second;
        UnitTaskSequence sequence;
        sequence.unitId = unitId;
        sequence.tasks = tasks;
        if (!tasks.empty()) {
            sequence.route =
                generateRoute(Position3D(), tasks[0].targetLocation, tasks[0], OwnUnit());
        }
        for (const auto& task : tasks) {
            auto weapons = selectWeapons(task, OwnUnit());
            sequence.weapons.insert(sequence.weapons.end(), weapons.begin(), weapons.end());
        }
        sequence.startTime = 0.0;
        sequence.estimatedEndTime = plan.completionTime;
        missionTable[unitId] = sequence;
    }
}
void ManagementLayer::printManagementTables() const {
    std::cout << "\n====================================================================="
              << std::endl;
    std::cout << "  [Management] CURRENT TACTICAL TABLES" << std::endl;
    std::cout << "====================================================================="
              << std::endl;
    std::cout << "\n>>> TABLE 1: TARGET PRIORITY TABLE <<<" << std::endl;
    if (targetPriorityTable.empty()) std::cout << "  (Empty)" << std::endl;
    for (const auto& pair : targetPriorityTable) {
        std::cout << "  Target ID: " << std::setw(10) << std::left << pair.first
                  << " | Priority Level: " << pair.second << std::endl;
    }
    std::cout << "\n>>> TABLE 2: FORMATION ORGANIZATION TABLE <<<" << std::endl;
    if (formationTable.empty()) std::cout << "  (Empty)" << std::endl;
    for (const auto& pair : formationTable) {
        const auto& form = pair.second;
        std::cout << "  Group ID: " << std::setw(15) << std::left << form.groupId
                  << " | Leader: " << std::setw(5) << form.leaderUnitId
                  << " | Protocol: " << std::setw(20) << form.communicationProtocol
                  << " | Members: ";
        for (const auto& m : form.memberUnitIds) std::cout << m << " ";
        std::cout << std::endl;
    }
    std::cout << "\n>>> TABLE 3: MISSION EXECUTION LIST <<<" << std::endl;
    if (missionTable.empty()) std::cout << "  (Empty)" << std::endl;
    for (const auto& pair : missionTable) {
        const auto& seq = pair.second;
        std::cout << "  Unit ID: " << std::setw(5) << std::left << seq.unitId
                  << " | Estimated Time: " << seq.estimatedEndTime << "s" << std::endl;
        std::cout << "    -> Assigned Tasks : ";
        for (const auto& t : seq.tasks) std::cout << t.id << " ";
        if (seq.tasks.empty()) std::cout << "None";
        std::cout << "\n    -> Equipped Weapons: ";
        for (const auto& w : seq.weapons)
            std::cout << w.weaponType << "(qty:" << w.quantity << ") ";
        if (seq.weapons.empty()) std::cout << "None";
        std::cout << std::endl << std::endl;
    }
    std::cout << "=====================================================================\n"
              << std::endl;
}
std::vector<ManagementCommand> ManagementLayer::generateCommandSequence(
    const UnitTaskSequence& unitSequence) {
    std::vector<ManagementCommand> commands;
    int order = 0;
    for (const auto& task : unitSequence.tasks) {
        ManagementCommand prepCmd;
        prepCmd.unitId = unitSequence.unitId;
        prepCmd.taskId = task.id;
        prepCmd.commandType = "task_prepare";
        prepCmd.executionTime = 0.0;
        prepCmd.sequenceOrder = order++;
        commands.push_back(prepCmd);
        if (task.type == "attack") {
            ManagementCommand weaponCmd;
            weaponCmd.unitId = unitSequence.unitId;
            weaponCmd.taskId = task.id;
            weaponCmd.commandType = "weapon_arming";
            weaponCmd.destination = task.targetLocation;
            weaponCmd.executionTime = 10.0;  
            weaponCmd.sequenceOrder = order++;
            weaponCmd.dependency = prepCmd.taskId;
            commands.push_back(weaponCmd);
            ManagementCommand attackCmd;
            attackCmd.unitId = unitSequence.unitId;
            attackCmd.taskId = task.id;
            attackCmd.commandType = "execute_attack";
            attackCmd.destination = task.targetLocation;
            attackCmd.executionTime = task.estimatedDuration;
            attackCmd.sequenceOrder = order++;
            attackCmd.dependency = weaponCmd.taskId;
            commands.push_back(attackCmd);
            ManagementCommand assessCmd;
            assessCmd.unitId = unitSequence.unitId;
            assessCmd.taskId = task.id;
            assessCmd.commandType = "battle_damage_assessment";
            assessCmd.destination = task.targetLocation;
            assessCmd.executionTime = 5.0;
            assessCmd.sequenceOrder = order++;
            assessCmd.dependency = attackCmd.taskId;
            commands.push_back(assessCmd);
        } else if (task.type == "recon") {
            ManagementCommand sensorCmd;
            sensorCmd.unitId = unitSequence.unitId;
            sensorCmd.taskId = task.id;
            sensorCmd.commandType = "sensor_activation";
            sensorCmd.destination = task.targetLocation;
            sensorCmd.executionTime = 5.0;
            sensorCmd.sequenceOrder = order++;
            sensorCmd.dependency = prepCmd.taskId;
            commands.push_back(sensorCmd);
            ManagementCommand reconCmd;
            reconCmd.unitId = unitSequence.unitId;
            reconCmd.taskId = task.id;
            reconCmd.commandType = "execute_recon";
            reconCmd.destination = task.targetLocation;
            reconCmd.executionTime = task.estimatedDuration;
            reconCmd.sequenceOrder = order++;
            reconCmd.dependency = sensorCmd.taskId;
            commands.push_back(reconCmd);
            ManagementCommand dataCmd;
            dataCmd.unitId = unitSequence.unitId;
            dataCmd.taskId = task.id;
            dataCmd.commandType = "data_transfer";
            dataCmd.executionTime = 3.0;
            dataCmd.sequenceOrder = order++;
            dataCmd.dependency = reconCmd.taskId;
            commands.push_back(dataCmd);
        }
        ManagementCommand completeCmd;
        completeCmd.unitId = unitSequence.unitId;
        completeCmd.taskId = task.id;
        completeCmd.commandType = "task_complete";
        completeCmd.executionTime = 2.0;
        completeCmd.sequenceOrder = order++;
        commands.push_back(completeCmd);
    }
    return commands;
}
void ManagementLayer::applyTacticalRules(std::vector<ManagementCommand>& commands) {
    std::cout << "[Management] Applying tactical rules to " << commands.size() << " commands"
              << std::endl;
    std::sort(tacticalRules.begin(), tacticalRules.end(),
              [](const TacticalRule& a, const TacticalRule& b) { return a.priority > b.priority; });
    std::vector<ManagementCommand> modifiedCommands;
    for (auto& cmd : commands) {
        bool ruleApplied = false;
        for (const auto& rule : tacticalRules) {
            if (rule.condition.find(cmd.commandType) != std::string::npos) {
                std::cout << "[Management] Applying rule: " << rule.ruleId
                          << " to command: " << cmd.commandType << std::endl;
                if (rule.action == "add_safety_check") {
                    ManagementCommand safetyCmd;
                    safetyCmd.unitId = cmd.unitId;
                    safetyCmd.taskId = cmd.taskId;
                    safetyCmd.commandType = "safety_check";
                    safetyCmd.sequenceOrder = cmd.sequenceOrder - 0.5;  
                    modifiedCommands.push_back(safetyCmd);
                } else if (rule.action == "add_confirmation") {
                    ManagementCommand confirmCmd;
                    confirmCmd.unitId = cmd.unitId;
                    confirmCmd.taskId = cmd.taskId;
                    confirmCmd.commandType = "confirmation_required";
                    confirmCmd.sequenceOrder = cmd.sequenceOrder;
                    modifiedCommands.push_back(confirmCmd);
                }
                ruleApplied = true;
                break;
            }
        }
        if (ruleApplied) {
            cmd.executionTime *= 1.1;  
        }
        modifiedCommands.push_back(cmd);
    }
    commands = modifiedCommands;
    std::sort(commands.begin(), commands.end(),
              [](const ManagementCommand& a, const ManagementCommand& b) {
                  return a.sequenceOrder < b.sequenceOrder;
              });
}
void ManagementLayer::createDefaultTacticalRules() {
    tacticalRules = {
        {"R001", "weapon_arming", "add_safety_check", 10, "武器准备前必须进行安全检查"},
        {"R002", "execute_attack", "add_confirmation", 9, "攻击执行前需要指挥员确认"},
        {"R003", "task_prepare", "verify_resources", 8, "任务准备阶段验证资源状态"},
        {"R004", "data_transfer", "encrypt_data", 7, "数据传输必须加密"},
        {"R005", "sensor_activation", "check_environment", 6, "传感器启动前检查电磁环境"}};
}
void ManagementLayer::initializeDefaultFormation(const std::vector<OwnUnit>& units) {
    FormationGroup fighterGroup;
    fighterGroup.groupId = "FIGHTER_GROUP";
    fighterGroup.communicationProtocol = "LINK16";
    fighterGroup.commandChain = "CENTRALIZED";
    FormationGroup reconGroup;
    reconGroup.groupId = "RECON_GROUP";
    reconGroup.communicationProtocol = "SATCOM";
    reconGroup.commandChain = "DISTRIBUTED";
    for (const auto& unit : units) {
        if (unit.type == "fighter" || unit.type == "bomber") {
            fighterGroup.memberUnitIds.push_back(unit.id);
            if (fighterGroup.leaderUnitId.empty()) {
                fighterGroup.leaderUnitId = unit.id;
            }
        } else if (unit.type == "uav" || unit.type == "recon_aircraft") {
            reconGroup.memberUnitIds.push_back(unit.id);
            if (reconGroup.leaderUnitId.empty()) {
                reconGroup.leaderUnitId = unit.id;
            }
        }
    }
}
std::vector<Waypoint> ManagementLayer::generateRoute(const Position3D& start, const Position3D& end,
                                                     const Task& task, const OwnUnit& unit) {
    std::vector<Waypoint> route;
    Waypoint startWp;
    startWp.location = start;
    startWp.altitude = 5000;
    startWp.speed = 200;
    startWp.action = "takeoff";
    route.push_back(startWp);
    Waypoint intermediateWp;
    intermediateWp.location.x = (start.x + end.x) / 2;
    intermediateWp.location.y = (start.y + end.y) / 2;
    intermediateWp.location.z = 6000;
    intermediateWp.altitude = 6000;
    intermediateWp.speed = 250;
    intermediateWp.action = "cruise";
    route.push_back(intermediateWp);
    Waypoint targetWp;
    targetWp.location = end;
    targetWp.altitude = task.type == "attack" ? 3000 : 5000;
    targetWp.speed = task.type == "attack" ? 300 : 180;
    targetWp.action = task.type == "attack" ? "attack" : "disturb";
    targetWp.timeWindow = task.estimatedDuration;
    route.push_back(targetWp);
    return route;
}
std::vector<WeaponConfig> ManagementLayer::selectWeapons(const Task& task, const OwnUnit& unit) {
    std::vector<WeaponConfig> weapons;
    if (task.type == "attack") {
        WeaponConfig weapon1;
        weapon1.weaponType = "weapon1";
        weapon1.quantity = 2;
        weapon1.targetType = "aircraft";
        weapon1.engagementRange = 50000;
        weapons.push_back(weapon1);
        if (unit.type == "webattack") {
            WeaponConfig weapon2;
            weapon2.weaponType = "weapon2";
            weapon2.quantity = 4;
            weapon2.targetType = "ground";
            weapon2.engagementRange = 24000;
            weapons.push_back(weapon2);
        }
    } else if (task.type == "disturb") {
        WeaponConfig sensor;
        sensor.weaponType = "weapon3";
        sensor.quantity = 1;
        sensor.targetType = "all";
        sensor.engagementRange = 20000;
        weapons.push_back(sensor);
    }
    return weapons;
}
std::vector<ManagementCommand> ManagementLayer::getCommands() const { return pendingCommands; }
void ManagementLayer::clearExecutedCommands() {
    pendingCommands.clear();
    std::cout << "[Management] Cleared executed commands" << std::endl;
}
void ManagementLayer::updateTaskStatus(const std::string& taskId, const std::string& newStatus) {
    auto it = taskTable.find(taskId);
    if (it != taskTable.end()) {
        it->second.status = newStatus;
        std::cout << "[Management] Task " << taskId << " status updated to " << newStatus
                  << std::endl;
    }
}
std::string ManagementLayer::getUnitStatus(const std::string& unitId) const {
    for (const auto& entry : missionTable) {
        if (entry.first == unitId) {
            return "assigned";
        }
    }
    return "idle";
}
double ManagementLayer::getTaskProgress(const std::string& taskId) const {
    auto it = taskTable.find(taskId);
    if (it != taskTable.end()) {
        if (it->second.status == "completed") return 1.0;
        if (it->second.status == "executing") return 0.5;
        if (it->second.status == "assigned") return 0.2;
        if (it->second.status == "pending") return 0.0;
    }
    return 0.0;
}
bool ManagementLayer::loadTacticalRules(const std::string& rulesPath) {
    std::cout << "[Management] Loading tactical rules from: " << rulesPath << std::endl;
    try {
        std::ifstream file(rulesPath);
        if (!file.is_open()) {
            std::cerr << "[Management] Failed to open rules file" << std::endl;
            return false;
        }
        nlohmann::json rulesJson;
        file >> rulesJson;
        tacticalRules.clear();
        for (const auto& ruleJson : rulesJson) {
            TacticalRule rule;
            rule.ruleId = ruleJson["rule_id"];
            rule.condition = ruleJson["condition"];
            rule.action = ruleJson["action"];
            rule.priority = ruleJson["priority"];
            rule.description = ruleJson["description"];
            tacticalRules.push_back(rule);
        }
        std::cout << "[Management] Loaded " << tacticalRules.size() << " rules from file"
                  << std::endl;
        return true;
    } catch (const std::exception& e) {
        std::cerr << "[Management] Error loading rules: " << e.what() << std::endl;
        return false;
    }
}
void ManagementLayer::generateFormationTableFromPlanning(const PlanningOutput& planning) {
    formationTable.clear();
    PlanningOutput currentPlanning = planning;
    std::unordered_map<std::string, std::vector<std::string>> typeGroups;
    for (const auto& task : planning.allocatedTasks) {
        if (!task.assignedUnitId.empty()) {
            typeGroups[task.type].push_back(task.assignedUnitId);
        }
    }
    int groupCounter = 1;
    for (const auto& [taskType, unitIds] : typeGroups) {
        std::unordered_set<std::string> uniqueUnits(unitIds.begin(), unitIds.end());
        std::vector<std::string> uniqueUnitList(uniqueUnits.begin(), uniqueUnits.end());
        FormationGroup group;
        if (uniqueUnitList.size() > 1) {
            group.groupId = "Formation_" + std::to_string(groupCounter++);
            group.commandChain = "hierarchical";  
        } else {
            group.groupId = "Solo_" + uniqueUnitList[0];
            group.commandChain = "independent";  
        }
        group.leaderUnitId = uniqueUnitList[0];
        group.memberUnitIds = uniqueUnitList;
        if (taskType == "attack")
            group.communicationProtocol = "comm_link_1";
        else if (taskType == "webattack")
            group.communicationProtocol = "comm_link_2";
        else if (taskType == "disturb")
            group.communicationProtocol = "comm_link_3";
        else
            group.communicationProtocol = "comm_link_std";
        formationTable[group.groupId] = group;
    }
    if (formationTable.empty()) {
        for (const auto& task : planning.allocatedTasks) {
            if (!task.assignedUnitId.empty()) {
                FormationGroup singleGroup;
                singleGroup.groupId = "Solo_" + task.assignedUnitId;
                singleGroup.leaderUnitId = task.assignedUnitId;
                singleGroup.memberUnitIds = {task.assignedUnitId};
                singleGroup.communicationProtocol = "direct_link";
                singleGroup.commandChain = "independent";
                formationTable[singleGroup.groupId] = singleGroup;
            }
        }
    }
}
