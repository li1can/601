/*************************************************************
 * Copyright(C), 北京世冠金洋科技发展有限公司
 * File: userCode.h
 *
 * TaskAssignment C-Code Module
 *
 * Coding:UTF-8
 *************************************************************/
#ifndef USERCODE_H_
#define USERCODE_H_
#include <math.h>
#include <stdint.h>
#include <string.h>

#define CCODE_VERSION "1.0.0"
#define USERPREVSTEP

typedef struct InVar {
    double timestamp;

    int ownUnitsCount;
    char own_id[50][32];
    char own_type[50][32];
    double own_pos_x[50];
    double own_pos_y[50];
    double own_pos_z[50];
    double own_vel_x[50];
    double own_vel_y[50];
    double own_vel_z[50];
    int own_ammunition[50];
    double own_fuel[50];
    char own_status[50][32];

    int enemyTargetsCount;
    char enemy_id[50][32];
    double enemy_pos_x[50];
    double enemy_pos_y[50];
    double enemy_pos_z[50];
    double enemy_vel_x[50];
    double enemy_vel_y[50];
    double enemy_vel_z[50];
    char enemy_type[50][32];
    double enemy_threatLevel[50];
    double enemy_strategicValue[50];
    int enemy_isTracked[50];
    int enemy_trackId[50];
    double enemy_priority[50];
    char enemy_recommendedTaskType[50][32];

    int tasksCount;
    char task_id[50][32];
    char task_type[50][32];
    double task_target_x[50];
    double task_target_y[50];
    double task_target_z[50];
    double task_priority[50];
    char task_targetId[50][32];
    char task_assignedUnitId[50][32];
    char task_status[50][32];
    double task_estimatedDuration[50];
    double task_totalRisk[50];
    double task_totalEffectiveness[50];

    double env_weatherSeverity;
    double env_visibility;
    double env_windSpeed;
    double env_windDirection;
    double env_electromagneticInterference;
} InVar;

typedef struct OutVar {
    char targetPriority_Ids[50][32];
    int targetPriority_Levels[50];
    int targetPriorityCount;

    char formation_GroupIds[50][32];
    char formation_LeaderIds[50][32];
    int formationCount;

    char mission_UnitIds[50][32];
    double mission_EstimatedTimes[50];
    int missionCount;
} OutVar;

typedef struct ParVar {
    double paramer_1;  //[default]1.0
} ParVar;

typedef struct SimVar {
    int bUpdateContinuousState;
    double stepTime;
    double simTime;
} SimVar;

#ifdef __cplusplus
extern "C" {
#endif
int userInit(const InVar in, OutVar* out, ParVar* globalVar, const SimVar simPar);
int userDoStep(InVar in1, OutVar* out1, ParVar globalVar, const SimVar simPar);
#ifdef __cplusplus
}
#endif
#endif
