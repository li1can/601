/*************************************************************
 * Copyright(C), 北京世冠金洋科技发展有限公司
 * File: userCode.h
 *
 * RoutePlanning C-Code Module
 *
 * Coding:UTF-8
 *************************************************************/
#ifndef RP_USERCODE_H_
#define RP_USERCODE_H_

#include <string.h>
#include <math.h>
#include <stdint.h>
#include <stddef.h>

#define CCODE_VERSION "1.0.0"
#define USERPREVSTEP

typedef struct InVar
{
    int32_t friendCount;
    int32_t enemyCount;
    double friendPos[30][3];
    double enemyPos[15][3];
    double friendVel[30][3];
    double enemyVel[15][3];
    int32_t friendTypes[30];
    int32_t enemyTypes[15];
    double targetValues[15];
    double threatLevels[15];
} InVar;

typedef struct OutVar
{
    int32_t assignment[30];
    double interceptPoint[30][3];
    double psoRadarOn[30];
    int32_t psoMissileCount[30];
    double psoLaunchTime[30];
    double psoBreakawayTime[30];
    double totalEffectiveness;
    int32_t enemiesLeft;
    int32_t currentBattleState;
} OutVar;

typedef struct ParVar
{
    double weatherSeverity;
    double visibility;
    double windSpeed;
    double windDirection;
    double electronicJam;
    double maxSpeed;
    int32_t bodySize;
    double maxTurnAngle;
    double maxRollAngle;
    double maxPitchAngle;
} ParVar;

typedef struct SimVar
{
    int bUpdateContinuousState;
    double stepTime;
    double simTime;
} SimVar;

#ifdef __cplusplus
extern "C" {
#endif
int userInit(const InVar in, OutVar* out, ParVar* globalVar, const SimVar simPar);
int userDoStep(InVar in, OutVar* out, ParVar globalVar, const SimVar simPar);
#ifdef __cplusplus
}
#endif
#endif
