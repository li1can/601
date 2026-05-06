#include "../include/IntegrationManager.h"
#include "../include/Integration_userCode.h"
#include <iostream>
#include <cmath>
#include <algorithm>

IntegrationManager::IntegrationManager() 
    : currentState(BattleState::Patrol), T0(0), hasInitialized(false) {
}

IntegrationManager::~IntegrationManager() {}

void IntegrationManager::initialize() {
    std::cout << "[Integration] Initializing system submodules...\n";

    FD::InVar fd_in = {0};
    FD::OutVar fd_out = {0};
    FD::SimVar fd_sim = {0, 0.1, 0.0};
    FD::ParVar fd_par = {0};
    FD::userInit(fd_in, &fd_out, &fd_par, fd_sim);

    RP::InVar rp_in = {0};
    RP::OutVar rp_out = {0};
    RP::SimVar rp_sim = {0, 0.1, 0.0};
    RP::ParVar rp_par = {0};
    RP::userInit(rp_in, &rp_out, &rp_par, rp_sim);
    
    perception.initialize("scenario.json");
    mapMgr.initDefaultObstacles();

    hasInitialized = true;
    std::cout << "[Integration] All submodules successfully initialized.\n";
}

void IntegrationManager::syncExternalData(const InVar& inData, const ParVar& parData) {
    cachedPar = parData;

    perception.syncEnvironment(parData.weatherSeverity, parData.visibility,
                               parData.windSpeed, parData.windDirection,
                               parData.electronicJam);

    // 调用感知层的强同步接口，将甲方的三维坐标直接灌入项目内部感知体系
    perception.syncFromExternal(inData.friendCount, inData.enemyCount,
                                inData.friendPos, inData.enemyPos,
                                inData.friendVel, inData.enemyVel,
                                inData.friendTypes, inData.enemyTypes,
                                inData.targetValues, inData.threatLevels);
    
    cachedEnemiesLeft = inData.enemyCount;
}

void IntegrationManager::extractOutputData(struct OutVar& outData) {
    for (int i = 0; i < 30; i++) {
        outData.assignment[i] = cachedAssignment[i];
        outData.interceptPoint[i][0] = cachedInterceptPoint[i][0];
        outData.interceptPoint[i][1] = cachedInterceptPoint[i][1];
        outData.interceptPoint[i][2] = cachedInterceptPoint[i][2];
        outData.psoRadarOn[i] = cachedPsoRadarOn[i];
        outData.psoMissileCount[i] = cachedPsoMissileCount[i];
        outData.psoLaunchTime[i] = cachedPsoLaunchTime[i];
        outData.psoBreakawayTime[i] = cachedPsoBreakawayTime[i];
    }
    outData.totalEffectiveness = cachedTotalEffectiveness;
    outData.enemiesLeft = cachedEnemiesLeft;
    outData.currentBattleState = static_cast<int32_t>(currentState);
}

void IntegrationManager::update(double currentTime) {
    if (!hasInitialized) return;
    
    perception.updatePerceptionData(5.0);
    
    evaluateState(currentTime);
    
    executeMacroPlanning();
    executeMicroEngagement();
}

void IntegrationManager::evaluateState(double currentTime) {
    if (currentTime > 18.4 * 60) {
        if (currentState != BattleState::DefendAndCounter) {
            currentState = BattleState::DefendAndCounter;
            std::cout << "[Time=" << currentTime << "s] Transition to DefendAndCounter Phase (T0+18.4m).\n";
        }
    } else if (currentTime > 11.0 * 60) {
        if (currentState != BattleState::Engage) {
            currentState = BattleState::Engage;
            std::cout << "[Time=" << currentTime << "s] Transition to Engage Phase - Full WTA & Route Planning (T0+11.0m).\n";
        }
    } else if (currentTime > 6.1 * 60) {
        if (currentState != BattleState::Enveloping) {
            currentState = BattleState::Enveloping;
            std::cout << "[Time=" << currentTime << "s] Transition to Enveloping Phase - Patrol Outflanking (T0+6.1m).\n";
        }
    } else if (currentTime >= 0 && currentState == BattleState::Patrol) {
        currentState = BattleState::ElectronicWarfare;
        std::cout << "[Time=" << currentTime << "s] Transition to ElectronicWarfare Phase - Start Jamming (T0).\n";
    }
}

void IntegrationManager::executeMacroPlanning() {
    if (currentState == BattleState::Enveloping || currentState == BattleState::Engage) {
        FD::InVar fd_in = {0}; 
        FD::OutVar fd_out = {0};
        FD::SimVar fd_sim = {0, 0.1, 0.0};
        FD::ParVar fd_par = {0};
        
        PerceptionOutput perceptData = perception.getPerceptionOutput();
        fd_in.trigger_calc = 1;
        
        int friendCount = std::min((int)perceptData.ownUnits.size(), 30);
        for (int i = 0; i < friendCount; i++) {
            fd_in.our_x[i] = perceptData.ownUnits[i].position.x;
            fd_in.our_y[i] = perceptData.ownUnits[i].position.y;
            fd_in.our_z[i] = perceptData.ownUnits[i].position.z;
            fd_in.our_types[i] = 1;
        }
        
        int enemyCount = std::min((int)perceptData.enemyTargets.size(), 15);
        for (int j = 0; j < enemyCount; j++) {
            fd_in.enemy_x[j] = perceptData.enemyTargets[j].position.x;
            fd_in.enemy_y[j] = perceptData.enemyTargets[j].position.y;
            fd_in.enemy_z[j] = perceptData.enemyTargets[j].position.z;
            if (perceptData.enemyTargets[j].type == "Y") fd_in.enemy_types[j] = 0;
            else if (perceptData.enemyTargets[j].type == "Z") fd_in.enemy_types[j] = 1;
            else if (perceptData.enemyTargets[j].type == "W") fd_in.enemy_types[j] = 2;
            else fd_in.enemy_types[j] = 1;
            fd_in.target_values[j] = perceptData.enemyTargets[j].strategicValue;
            
            for (int i = 0; i < friendCount; i++) {
                double dx = fd_in.our_x[i] - fd_in.enemy_x[j];
                double dy = fd_in.our_y[i] - fd_in.enemy_y[j];
                double dz = fd_in.our_z[i] - fd_in.enemy_z[j];
                double distance = std::sqrt(dx*dx + dy*dy + dz*dz);
                
                double eff = 1.0 - (distance / 100000.0);
                eff = std::max(0.1, std::min(0.95, eff));
                eff += ((i * 17 + j * 7) % 10) / 100.0;
                eff = std::max(0.1, std::min(0.99, eff));

                fd_in.eff_matrix[i * 15 + j] = eff;
            }
        }
        
        FD::userDoStep(fd_in, &fd_out, fd_par, fd_sim);
        std::cout << "  -> [WTA Action] Firepower Total Effectiveness: " << fd_out.total_effectiveness << "\n";
        
        cachedTotalEffectiveness = fd_out.total_effectiveness;
        for(int i = 0; i < 30; i++){
            cachedPsoRadarOn[i] = fd_out.pso_radar_on[i];
            cachedPsoMissileCount[i] = fd_out.pso_missile_count[i];
            cachedPsoLaunchTime[i] = fd_out.pso_launch_time[i];
            cachedPsoBreakawayTime[i] = fd_out.pso_breakaway_time[i];
        }

        std::vector<PlanningOutput> paretoFront = planning.planTasks(perceptData);
        PlanningOutput bestPlan = management.selectExecutionPlan(paretoFront);
        
        auto inflMap = mapMgr.createInflatedMap(1);
        
        auto mapToGrid = [](double rx, double ry, double rz) {
            return RRTNode::create((rx + 60000.0) / 300.0, (ry + 60000.0) / 300.0, rz / 300.0);
        };
        auto gridToReal = [](const RRTNode& n) {
            return RRTNode::create(n.x * 300.0 - 60000.0, n.y * 300.0 - 60000.0, n.z * 300.0);
        };

        for (int i = 0; i < friendCount; i++) {
            RRTNode startGrid = mapToGrid(fd_in.our_x[i], fd_in.our_y[i], fd_in.our_z[i]);
            
            int assignedTarget = fd_out.out_assignment[i];
            cachedAssignment[i] = assignedTarget;
            
            if (assignedTarget != -1 && assignedTarget < enemyCount) {
                RRTNode goalGrid = mapToGrid(fd_in.enemy_x[assignedTarget], fd_in.enemy_y[assignedTarget], fd_in.enemy_z[assignedTarget]);
                
                PlaneProfile profile;
                profile.maxSpeed = cachedPar.maxSpeed > 0 ? cachedPar.maxSpeed : 25.0;
                profile.maxTurnAngle = cachedPar.maxTurnAngle > 0 ? cachedPar.maxTurnAngle : 30.0;
                auto pathGrid = rrtPlanner.plan(startGrid, goalGrid, profile, inflMap, 50.0);
                
                if (pathGrid.size() > 1) {
                    // 提取 RRT* 规划的下一个节点作为近端拦截点
                    RRTNode nextNode = gridToReal(pathGrid[1]);
                    cachedInterceptPoint[i][0] = nextNode.x;
                    cachedInterceptPoint[i][1] = nextNode.y;
                    cachedInterceptPoint[i][2] = nextNode.z;
                } else {
                    // 兜底直接飞向目标
                    cachedInterceptPoint[i][0] = fd_in.enemy_x[assignedTarget];
                    cachedInterceptPoint[i][1] = fd_in.enemy_y[assignedTarget];
                    cachedInterceptPoint[i][2] = fd_in.enemy_z[assignedTarget];
                }
                
                if (!bestPlan.allocatedTasks.empty() && i < (int)bestPlan.allocatedTasks.size()) {
                    std::vector<RRTNode> pathReal;
                    for (const auto& pn : pathGrid) {
                        pathReal.push_back(gridToReal(pn));
                    }
                }
            } else {
                // 原地待命
                cachedInterceptPoint[i][0] = fd_in.our_x[i];
                cachedInterceptPoint[i][1] = fd_in.our_y[i];
                cachedInterceptPoint[i][2] = fd_in.our_z[i];
            }
        }
        
        management.processPlan(bestPlan);
    }
}

void IntegrationManager::executeMicroEngagement() {
    if (currentState == BattleState::Engage || currentState == BattleState::DefendAndCounter) {
        FD::InVar fd_in = {0};
        FD::OutVar fd_out = {0};
        FD::SimVar fd_sim = {0, 0.1, 0.0};
        FD::ParVar fd_par = {0};
        
        fd_in.trigger_calc = 1;
        fd_in.our_x[0] = 30000.0; fd_in.our_types[0] = 1;
        fd_in.enemy_x[0] = 35000.0; fd_in.enemy_types[0] = 1;
        fd_in.target_values[0] = 90.0;
        fd_in.eff_matrix[0] = 0.75;
    }
}
