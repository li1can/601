#include <cstring>
#include <iomanip>
#include <iostream>

#include "DataTypes.h"
#include "userCode.h"

void populateComplexInVar(InVar& in, int step) {
    in = InVar{};
    in.timestamp = static_cast<double>(step);
    if (step < 3) {
        in.ownUnitsCount = 6;
        in.ownUnits[0] = {"F1", "fighter", {1000, 2000, 5000}, {250, 0, 0}, 8, 800.0, "ready"};
        in.ownUnits[1] = {"F2", "fighter", {1200, 2200, 5100}, {250, 0, 0}, 8, 800.0, "ready"};
        in.ownUnits[2] = {"B1", "bomber", {2000, 3000, 4000}, {200, 0, 0}, 12, 900.0, "ready"};
        in.ownUnits[3] = {"B2", "bomber", {2200, 3200, 4100}, {200, 0, 0}, 12, 900.0, "ready"};
        in.ownUnits[4] = {"U1", "uav", {5000, 3000, 3000}, {150, 0, 0}, 2, 600.0, "ready"};
        in.ownUnits[5] = {"U2", "uav", {5200, 3200, 3100}, {150, 0, 0}, 2, 600.0, "ready"};
    } else {
        std::cout << "\n[Test Environment] >>> SIMULATING CRITICAL LOSS: F1 and F2 are OUT! <<<"
                  << std::endl;
        in.ownUnitsCount = 4;
        in.ownUnits[0] = {"B1", "bomber", {2000, 3000, 4000}, {200, 0, 0}, 12, 900.0, "ready"};
        in.ownUnits[1] = {"B2", "bomber", {2200, 3200, 4100}, {200, 0, 0}, 12, 900.0, "ready"};
        in.ownUnits[2] = {"U1", "uav", {5000, 3000, 3000}, {150, 0, 0}, 2, 600.0, "ready"};
        in.ownUnits[3] = {"U2", "uav", {5200, 3200, 3100}, {150, 0, 0}, 2, 600.0, "ready"};
    }

    in.enemyTargetsCount = 4;
    in.enemyTargets[0] = {"T1",    {8000, 5000, 2000}, {-50, 0, 0}, "Y", 0.90, 95.0, false, -1, 1.0,
                          "attack"};
    in.enemyTargets[1] = {"T2", {12000, 3000, 1500}, {-80, 50, 0}, "Z", 0.75, 85.0, false, -1,
                          1.0,  "webattack"};
    in.enemyTargets[2] = {
        "T3", {9000, 7000, 3000}, {-40, -10, 0}, "Y", 0.88, 90.0, false, -1, 1.0, "attack"};
    in.enemyTargets[3] = {
        "T4", {15000, 2000, 1000}, {-90, 20, 0}, "Z", 0.70, 80.0, false, -1, 1.0, "disturb"};

    in.tasksCount = 4;
    in.tasks[0] = {"TASK_T1", "attack", {8000, 5000, 2000}, 1.0, "T1", "", "pending", 150.0};
    in.tasks[1] = {"TASK_T2", "webattack", {12000, 3000, 1500}, 1.0, "T2", "", "pending", 120.0};
    in.tasks[2] = {"TASK_T3", "attack", {9000, 7000, 3000}, 1.0, "T3", "", "pending", 180.0};
    in.tasks[3] = {"TASK_T4", "disturb", {15000, 2000, 1000}, 1.0, "T4", "", "pending", 100.0};
    in.environment = {0.3, 0.85, 15.0, 90.0, 0.2};
}

void printOutVarResult(int step, const OutVar& out) {
    std::cout << "\n--- [Step " << step << "s] OutVar ---" << std::endl;

    std::cout << "-> Table 1: Target Priority (" << out.targetPriorityCount << " items): ";
    for (int i = 0; i < out.targetPriorityCount; ++i) {
        std::cout << "[" << out.targetPriority_Ids[i] << ":" << out.targetPriority_Levels[i]
                  << "] ";
    }
    std::cout << std::endl;

    std::cout << "-> Table 2: Formation Org   (" << out.formationCount << " items): ";
    for (int i = 0; i < out.formationCount; ++i) {
        std::cout << "[" << out.formation_GroupIds[i] << " L:" << out.formation_LeaderIds[i]
                  << "] ";
    }
    std::cout << std::endl;

    std::cout << "-> Table 3: Mission List    (" << out.missionCount << " items): ";
    for (int i = 0; i < out.missionCount; ++i) {
        std::cout << "[" << out.mission_UnitIds[i] << " (" << out.mission_EstimatedTimes[i]
                  << "s)] ";
    }
    std::cout << "\n------------------------------------------\n" << std::endl;
}

int main() {
    std::cout << "=======================================================" << std::endl;
    std::cout << "  Start  Testing  " << std::endl;
    std::cout << "=======================================================" << std::endl;

    InVar in;
    OutVar out;
    ParVar par = {1.0};
    SimVar sim = {true, 1.0, 0.0};
    for (int step = 1; step <= 4; ++step) {
        std::cout << "\n>>> Simulation Time Advanced to T = " << step << "s <<<" << std::endl;
        sim.simTime = static_cast<double>(step);
        populateComplexInVar(in, step);
        out = OutVar{};
        userDoStep(in, &out, par, sim);
        printOutVarResult(step, out);
    }

    std::cout << "=======================================================" << std::endl;
    std::cout << "        Test Completed                " << std::endl;
    std::cout << "=======================================================" << std::endl;

    return 0;
}