/*************************************************************
 * Copyright(C), 北京世冠金洋科技发展有限公司
 * File: userCode.cpp
 *
 * TaskAssignment C-Code Module
 *
 * Coding:UTF-8
 *************************************************************/

#include "userCode.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/DataTypes.h"

#ifdef __cplusplus
extern "C" {
#endif
#ifdef __cplusplus
}
#endif

extern "C" char* GetResourcePath(void);
#define PATH_RES strcat(GetResourcePath(), "userfile.txt")

extern void executeSystemStep(double timestamp, const OwnUnit* ownUnits, int ownUnitsCount,
                              const EnemyTarget* enemyTargets, int enemyTargetsCount,
                              const Task* tasks, int tasksCount, const Environment& env,
                              OutVar* out);

static void rebuildFromFlat(const InVar& in,
                            OwnUnit* ownUnits, int& ownCount,
                            EnemyTarget* enemies, int& enemyCount,
                            Task* tasks, int& taskCount,
                            Environment& env) {
    ownCount = in.ownUnitsCount;
    for (int i = 0; i < ownCount && i < 50; ++i) {
        ownUnits[i].id = std::string(in.own_id[i]);
        ownUnits[i].type = std::string(in.own_type[i]);
        ownUnits[i].position = Position3D(in.own_pos_x[i], in.own_pos_y[i], in.own_pos_z[i]);
        ownUnits[i].velocity = Position3D(in.own_vel_x[i], in.own_vel_y[i], in.own_vel_z[i]);
        ownUnits[i].ammunition = in.own_ammunition[i];
        ownUnits[i].fuel = in.own_fuel[i];
        ownUnits[i].status = std::string(in.own_status[i]);
    }

    enemyCount = in.enemyTargetsCount;
    for (int i = 0; i < enemyCount && i < 50; ++i) {
        enemies[i].id = std::string(in.enemy_id[i]);
        enemies[i].position = Position3D(in.enemy_pos_x[i], in.enemy_pos_y[i], in.enemy_pos_z[i]);
        enemies[i].velocity = Position3D(in.enemy_vel_x[i], in.enemy_vel_y[i], in.enemy_vel_z[i]);
        enemies[i].type = std::string(in.enemy_type[i]);
        enemies[i].threatLevel = in.enemy_threatLevel[i];
        enemies[i].strategicValue = in.enemy_strategicValue[i];
        enemies[i].isTracked = (in.enemy_isTracked[i] != 0);
        enemies[i].trackId = in.enemy_trackId[i];
        enemies[i].priority = in.enemy_priority[i];
        enemies[i].recommendedTaskType = std::string(in.enemy_recommendedTaskType[i]);
    }

    taskCount = in.tasksCount;
    for (int i = 0; i < taskCount && i < 50; ++i) {
        tasks[i].id = std::string(in.task_id[i]);
        tasks[i].type = std::string(in.task_type[i]);
        tasks[i].targetLocation = Position3D(in.task_target_x[i], in.task_target_y[i], in.task_target_z[i]);
        tasks[i].priority = in.task_priority[i];
        tasks[i].targetId = std::string(in.task_targetId[i]);
        tasks[i].assignedUnitId = std::string(in.task_assignedUnitId[i]);
        tasks[i].status = std::string(in.task_status[i]);
        tasks[i].estimatedDuration = in.task_estimatedDuration[i];
        tasks[i].totalRisk = in.task_totalRisk[i];
        tasks[i].totalEffectiveness = in.task_totalEffectiveness[i];
    }

    env.weatherSeverity = in.env_weatherSeverity;
    env.visibility = in.env_visibility;
    env.windSpeed = in.env_windSpeed;
    env.windDirection = in.env_windDirection;
    env.electromagneticInterference = in.env_electromagneticInterference;
}

int userInit(const InVar in, OutVar* out, ParVar* globalVar, const SimVar simPar) {
    userDoStep(in, out, *globalVar, simPar);
    return 0;
}

#ifdef WIN32
#include <windows.h>
inline void utf8ToLocal(const char* src, char* dst) {
    int wcharSize = MultiByteToWideChar(CP_UTF8, 0, src, -1, NULL, 0);
    wchar_t* wcharString = (wchar_t*)malloc(wcharSize * sizeof(wchar_t));
    MultiByteToWideChar(CP_UTF8, 0, src, -1, wcharString, wcharSize);
    int gbkSize = WideCharToMultiByte(CP_ACP, 0, wcharString, -1, NULL, 0, NULL, NULL);
    WideCharToMultiByte(CP_ACP, 0, wcharString, -1, dst, gbkSize, NULL, NULL);
    free(wcharString);
    wcharString = nullptr;
}
#endif

int userDoStep(InVar in, OutVar* out, ParVar globalVar, const SimVar simPar) {
    OwnUnit ownUnits[50];
    EnemyTarget enemyTargets[50];
    Task tasks[50];
    Environment env;
    int ownCount, enemyCount, taskCount;

    rebuildFromFlat(in, ownUnits, ownCount, enemyTargets, enemyCount, tasks, taskCount, env);

    executeSystemStep(in.timestamp, ownUnits, ownCount, enemyTargets, enemyCount,
                      tasks, taskCount, env, out);

    return 0;
}
