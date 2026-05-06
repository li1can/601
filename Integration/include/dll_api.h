/*************************************************************
 * WarSimulation DLL Public API
 *
 * 纯 C 接口，供甲方通过 LoadLibrary / GetProcAddress 调用
 *************************************************************/
#ifndef DLL_API_H
#define DLL_API_H

#include "dll_export.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * 创建仿真引擎实例
 * @return 不透明句柄指针，后续所有调用需传入此句柄
 */
WAR_SIM_API void* WarSim_Create(void);

/**
 * 初始化仿真引擎（加载场景数据、初始化各子模块）
 * @param handle  WarSim_Create 返回的句柄
 * @return 0=成功, 非0=失败
 */
WAR_SIM_API int WarSim_Initialize(void* handle);

/**
 * 执行一个仿真步进
 * @param handle      句柄
 * @param currentTime 当前仿真时间（秒）
 * @return 0=成功, 非0=失败
 */
WAR_SIM_API int WarSim_Update(void* handle, double currentTime);

/**
 * 获取当前战斗状态
 * @param handle 句柄
 * @return 状态码: 0=Patrol, 1=ElectronicWarfare, 2=Enveloping, 3=Engage, 4=DefendAndCounter
 */
WAR_SIM_API int WarSim_GetBattleState(void* handle);

/**
 * 运行完整仿真循环（便捷接口）
 * @param handle   句柄
 * @param timeStep 每步时间间隔（秒），建议30.0
 * @param maxTime  最大仿真时间（秒），建议1200.0（20分钟）
 * @return 0=成功, 非0=失败
 */
WAR_SIM_API int WarSim_RunFullSimulation(void* handle, double timeStep, double maxTime);

/**
 * 销毁仿真引擎实例，释放资源
 * @param handle 句柄
 */
WAR_SIM_API void WarSim_Destroy(void* handle);

/**
 * 获取 DLL 版本信息
 * @return 版本号字符串（如 "1.0.0"）
 */
WAR_SIM_API const char* WarSim_GetVersion(void);

#ifdef __cplusplus
}
#endif

#endif // DLL_API_H
