/*************************************************************
 * Copyright(C), 北京世冠金洋科技发展有限公司
 * File: userCode.h
 *
 * TaskAssignment C-Code Module (Integration internal version)
 *
 * Coding:UTF-8
 *************************************************************/
#ifndef USERCODE_H_
#define USERCODE_H_
#include <math.h>
#include <stdint.h>
#include <string.h>

#include "DataTypes.h"
#ifdef __cplusplus
#include <map>
#include <string>
#endif

#define CCODE_VERSION "1.0.0"

typedef struct InVar {
    double timestamp;
    OwnUnit ownUnits[50];
    int ownUnitsCount;
    EnemyTarget enemyTargets[50];
    int enemyTargetsCount;
    Task tasks[50];
    int tasksCount;
    Environment environment;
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
    bool bUpdateContinuousState;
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
