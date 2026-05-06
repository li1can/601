#include "userCode.h"
#include <math.h>
#include <string.h>

static double dist3(const double a[3], const double b[3]) {
    double dx = a[0] - b[0];
    double dy = a[1] - b[1];
    double dz = a[2] - b[2];
    return sqrt(dx * dx + dy * dy + dz * dz);
}

int userInit(const InVar in, OutVar* out, ParVar* globalVar, const SimVar simPar) {
    if (!out) return -1;
    for (int i = 0; i < 30; ++i) {
        out->assignment[i] = -1;
        out->interceptPoint[i][0] = 0.0;
        out->interceptPoint[i][1] = 0.0;
        out->interceptPoint[i][2] = 0.0;
        out->psoRadarOn[i] = 0.0;
        out->psoMissileCount[i] = 0;
        out->psoLaunchTime[i] = 0.0;
        out->psoBreakawayTime[i] = 0.0;
    }
    out->totalEffectiveness = 0.0;
    out->enemiesLeft = (in.enemyCount > 0) ? in.enemyCount : 0;
    out->currentBattleState = 0;
    (void)globalVar;
    (void)simPar;
    (void)(&userDoStep);
    return 0;
}

int userDoStep(InVar in, OutVar* out, ParVar globalVar, const SimVar simPar) {
    if (!out) return -1;
    int fc = in.friendCount;
    int ec = in.enemyCount;
    if (fc < 0) fc = 0; if (fc > 30) fc = 30;
    if (ec < 0) ec = 0; if (ec > 15) ec = 15;

    int taken[15] = {0};
    for (int i = 0; i < 30; ++i) out->assignment[i] = -1;

    for (int fi = 0; fi < fc; ++fi) {
        double fpos[3] = { in.friendPos[fi][0], in.friendPos[fi][1], in.friendPos[fi][2] };
        double bestD = 1e12;
        int bestEj = -1;
        for (int ej = 0; ej < ec; ++ej) {
            if (taken[ej]) continue;
            double epos[3] = { in.enemyPos[ej][0], in.enemyPos[ej][1], in.enemyPos[ej][2] };
            double d = dist3(fpos, epos);
            if (d < bestD) { bestD = d; bestEj = ej; }
        }
        if (bestEj != -1) {
            out->assignment[fi] = bestEj;
            taken[bestEj] = 1;
            
            double fpos2[3] = { in.friendPos[fi][0], in.friendPos[fi][1], in.friendPos[fi][2] };
            double epos2[3] = { in.enemyPos[bestEj][0], in.enemyPos[bestEj][1], in.enemyPos[bestEj][2] };
            double distToEnemy = dist3(fpos2, epos2);
            
            double predictionTime;
            if (distToEnemy < 20.0) {
                predictionTime = 0.5;
            } else if (distToEnemy < 50.0) {
                predictionTime = 1.0;
            } else {
                predictionTime = 2.0;
            }
            
            double espeed[3] = { in.enemyVel[bestEj][0], in.enemyVel[bestEj][1], in.enemyVel[bestEj][2] };
            double espeedMag = sqrt(espeed[0] * espeed[0] + espeed[1] * espeed[1] + espeed[2] * espeed[2]);
            
            out->interceptPoint[fi][0] = in.enemyPos[bestEj][0] + espeed[0] * predictionTime;
            out->interceptPoint[fi][1] = in.enemyPos[bestEj][1] + espeed[1] * predictionTime;
            out->interceptPoint[fi][2] = in.enemyPos[bestEj][2] + espeed[2] * predictionTime;
        } else {
            out->interceptPoint[fi][0] = in.friendPos[fi][0];
            out->interceptPoint[fi][1] = in.friendPos[fi][1];
            out->interceptPoint[fi][2] = in.friendPos[fi][2];
        }
    }

    for (int fi = fc; fi < 30; ++fi) {
        out->interceptPoint[fi][0] = 0.0;
        out->interceptPoint[fi][1] = 0.0;
        out->interceptPoint[fi][2] = 0.0;
        out->assignment[fi] = -1;
    }

    out->enemiesLeft = ec;

    (void)globalVar;
    (void)simPar;
    return 0;
}


