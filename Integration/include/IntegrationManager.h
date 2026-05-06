#ifndef INTEGRATION_MANAGER_H
#define INTEGRATION_MANAGER_H

#include "../../TaskAssignment/include/PerceptionLayer.h"
#include "../../TaskAssignment/include/PlanningLayer.h"
#include "../../TaskAssignment/include/ManagementLayer.h"
#include "Integration_userCode.h"

#include "../../RoutePlanning/sourceCode/include/RRTPlanner.h"
#include "../../RoutePlanning/sourceCode/include/MapManager.h"


#define InVar FDInVar
#define OutVar FDOutVar
#define ParVar FDParVar
#define SimVar FDSimVar
#define userInit FDuserInit
#define userDoStep FDuserDoStep
#include "../../FirepowerDecision/userCode.h"
#undef InVar
#undef OutVar
#undef ParVar
#undef SimVar
#undef userInit
#undef userDoStep


#define InVar RPInVar
#define OutVar RPOutVar
#define ParVar RPParVar
#define SimVar RPSimVar
#define userInit RPuserInit
#define userDoStep RPuserDoStep
#include "../../RoutePlanning/userCode.h"
#undef InVar
#undef OutVar
#undef ParVar
#undef SimVar
#undef userInit
#undef userDoStep


namespace FD {
    using InVar = ::FDInVar;
    using OutVar = ::FDOutVar;
    using ParVar = ::FDParVar;
    using SimVar = ::FDSimVar;
    inline int userInit(const FDInVar in, FDOutVar* out, FDParVar* globalVar, const FDSimVar simPar) {
        return ::FDuserInit(in, out, globalVar, simPar);
    }
    inline int userDoStep(FDInVar in, FDOutVar* out, FDParVar globalVar, const FDSimVar simPar) {
        return ::FDuserDoStep(in, out, globalVar, simPar);
    }
}
namespace RP {
    using InVar = ::RPInVar;
    using OutVar = ::RPOutVar;
    using ParVar = ::RPParVar;
    using SimVar = ::RPSimVar;
    inline int userInit(const RPInVar in, RPOutVar* out, RPParVar* globalVar, const RPSimVar simPar) {
        return ::RPuserInit(in, out, globalVar, simPar);
    }
    inline int userDoStep(RPInVar in, RPOutVar* out, RPParVar globalVar, const RPSimVar simPar) {
        return ::RPuserDoStep(in, out, globalVar, simPar);
    }
}

#include <vector>

enum class BattleState {
    Patrol,
    ElectronicWarfare,
    Enveloping,
    Engage,
    DefendAndCounter
};

class IntegrationManager {
public:
    IntegrationManager();
    ~IntegrationManager();

    void initialize();
    void update(double currentTime);
    int getBattleStateCode() const {
        return static_cast<int>(currentState);
    }
    
    // -- 与外部仿真平台（GCKontrol 等）直连的数据桥接接口 --
    void syncExternalData(const InVar& inData, const ParVar& parData);
    void extractOutputData(struct OutVar& outData);

private:
    void evaluateState(double currentTime);
    void executeMacroPlanning();
    void executeMicroEngagement();

private:
    BattleState currentState;
    
    
    PerceptionLayer perception;
    PlanningLayer planning;
    ManagementLayer management;

    MapManager mapMgr;
    RRTPlanner rrtPlanner;

    double T0;
    bool hasInitialized;

    // 全局环境与性能参数缓存
    ParVar cachedPar;

    // 输出数据缓存区
    int cachedAssignment[30];
    double cachedInterceptPoint[30][3];
    int cachedEnemiesLeft = 0;
    
    double cachedPsoRadarOn[30];
    int cachedPsoMissileCount[30];
    double cachedPsoLaunchTime[30];
    double cachedPsoBreakawayTime[30];
    double cachedTotalEffectiveness = 0;
};

#endif
