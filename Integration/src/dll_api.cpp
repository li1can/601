/*************************************************************
 * WarSimulation DLL API Implementation (GCKontrol Standard)
 *
 * 将 C++ IntegrationManager 封装为标准的 C-Code 接口
 * 供 GCKontrol 或其他第三方仿真平台直接加载
 *************************************************************/

#include "../include/Integration_userCode.h"
#include "../include/IntegrationManager.h"
#include <iostream>
#include <new>

// 全局静态的实体，用于在 userInit 和 userDoStep 间维持状态
static IntegrationManager* g_manager = nullptr;

extern "C" {

DLL_API int userInit(const InVar in, OutVar* out, ParVar* globalVar, const SimVar simPar) {
    std::cout << "[Integration DLL] userInit called at T = " << simPar.simTime << "s" << std::endl;
    try {
        if (!g_manager) {
            g_manager = new IntegrationManager();
            g_manager->initialize();
        }
        
        // 按照用户提供的范例进行安全的输出初始化
        if (out) {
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
        }
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "[WarSim DLL] Initialize failed: " << e.what() << std::endl;
        return -1;
    }
}

DLL_API int userDoStep(InVar in, OutVar* out, ParVar globalVar, const SimVar simPar) {
    try {
        if (g_manager) {
            // 1. 将真实的外部模拟器雷达坐标数据及全局环境数据全套推入系统感知层
            g_manager->syncExternalData(in, globalVar);
            
            // 2. 调用我们原有的仿真核心逻辑（KF滤波 -> 威胁评估 -> 火力计算 -> 航路规划 -> 输出抽取）
            g_manager->update(simPar.simTime);
            
            // 3. 将真实产生的任务目标分配和航路下一点提取给外部平台
            if (out) {
                g_manager->extractOutputData(*out);
            }
        }
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "[WarSim DLL] Update step failed: " << e.what() << std::endl;
        return -1;
    }
}

} // extern "C"
