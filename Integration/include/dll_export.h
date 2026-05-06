#ifndef DLL_EXPORT_H
#define DLL_EXPORT_H

#ifdef _WIN32
    #ifdef BUILDING_WAR_SIMULATION_DLL
        #define WAR_SIM_API __declspec(dllexport)
    #else
        #define WAR_SIM_API __declspec(dllimport)
    #endif
#else
    #define WAR_SIM_API
#endif

#endif // DLL_EXPORT_H
