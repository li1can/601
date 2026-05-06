#include "../include/IntegrationManager.h"
#include <iostream>
#include <fstream>
#include <iomanip>

void testScenario(int groupIndex, const InVar& in, const ParVar& par, std::ofstream& outfile) {
    std::cout << "\n=== Running Group " << groupIndex << " Simulation ===\n";
    IntegrationManager manager;
    manager.initialize();
    
    double simTime = 0.0;
    double timeStep = 30.0; 
    const double maxSimTime = 12.0 * 60; // 12 mins to reach Engage phase
    
    while (simTime <= maxSimTime) {
        manager.syncExternalData(in, par);
        manager.update(simTime);
        simTime += timeStep;
    }
    
    OutVar out;
    manager.extractOutputData(out);
    
    outfile << "## Group " << groupIndex << " Results\n";
    outfile << "- **Battle State**: " << out.currentBattleState << "\n";
    outfile << "- **Enemies Left**: " << out.enemiesLeft << "\n";
    outfile << "- **Total Effectiveness**: " << out.totalEffectiveness << "\n";
    
    outfile << "### Assignments and Intercept Points\n";
    for(int i = 0; i < in.friendCount; i++) {
        outfile << "- Friend " << i << " -> Assigned Target " << out.assignment[i];
        if (out.assignment[i] != -1) {
            outfile << " | Intercept Point: [" 
                    << out.interceptPoint[i][0] << ", "
                    << out.interceptPoint[i][1] << ", "
                    << out.interceptPoint[i][2] << "]";
        }
        outfile << "\n";
    }
    outfile << "\n---\n\n";
}

int main() {
    std::ofstream outfile("execution_results.md");
    outfile << "# Simulation Execution Results\n\n";

    // 组 1
    {
        InVar in = {0}; ParVar par = {0};
        in.friendCount = 2; in.enemyCount = 1;
        in.friendPos[0][0] = 0; in.friendPos[0][1] = 0; in.friendPos[0][2] = 8000;
        in.friendPos[1][0] = 0; in.friendPos[1][1] = 2000; in.friendPos[1][2] = 8000;
        in.enemyPos[0][0] = 40000; in.enemyPos[0][1] = 1000; in.enemyPos[0][2] = 7500;
        in.friendVel[0][0] = 250; in.friendVel[1][0] = 250;
        in.enemyVel[0][0] = -200; in.enemyVel[0][1] = -10;
        in.friendTypes[0] = 1; in.friendTypes[1] = 1;
        in.enemyTypes[0] = 1;
        in.targetValues[0] = 50.0;
        par.weatherSeverity = 0.1; par.electronicJam = 0.05;
        par.maxSpeed = 340.0; par.maxTurnAngle = 30.0;
        testScenario(1, in, par, outfile);
    }

    // 组 2
    {
        InVar in = {0}; ParVar par = {0};
        in.friendCount = 4; in.enemyCount = 2;
        for(int i=0; i<4; i++) {
            in.friendPos[i][0] = 10000; in.friendPos[i][1] = i * 1000; in.friendPos[i][2] = 9000;
            in.friendVel[i][0] = 450;
            in.friendTypes[i] = 1;
        }
        in.enemyPos[0][0] = 60000; in.enemyPos[0][1] = 0; in.enemyPos[0][2] = 11000;
        in.enemyPos[1][0] = 61000; in.enemyPos[1][1] = 2000; in.enemyPos[1][2] = 11000;
        for(int j=0; j<2; j++) {
            in.enemyVel[j][0] = -550; in.enemyVel[j][2] = -20;
            in.enemyTypes[j] = 0;
            in.threatLevels[j] = 0.9;
            in.targetValues[j] = 80.0;
        }
        testScenario(2, in, par, outfile);
    }

    // 组 3
    {
        InVar in = {0}; ParVar par = {0};
        in.friendCount = 30; in.enemyCount = 15;
        for(int i=0; i<30; i++) {
            in.friendPos[i][0] = 0; in.friendPos[i][1] = i * 500; in.friendPos[i][2] = 8000;
            in.friendVel[i][0] = 320;
            in.friendTypes[i] = i % 3;
        }
        for(int j=0; j<15; j++) {
            in.enemyPos[j][0] = 80000; in.enemyPos[j][1] = j * 1000; in.enemyPos[j][2] = 8500;
            in.enemyVel[j][0] = -280;
            in.enemyTypes[j] = j % 3;
            in.targetValues[j] = 60 + j * 2;
        }
        testScenario(3, in, par, outfile);
    }

    // 组 4
    {
        InVar in = {0}; ParVar par = {0};
        in.friendCount = 3; in.enemyCount = 2;
        par.windSpeed = 25.0; par.windDirection = 45.0;
        par.electronicJam = 0.85; par.visibility = 0.2;
        
        in.friendPos[0][0] = 20000; in.friendPos[0][1] = 20000; in.friendPos[0][2] = 4000;
        in.friendPos[1][0] = 19500; in.friendPos[1][1] = 19500; in.friendPos[1][2] = 4000;
        in.friendPos[2][0] = 19500; in.friendPos[2][1] = 20500; in.friendPos[2][2] = 4000;
        
        in.enemyPos[0][0] = 25000; in.enemyPos[0][1] = 21000; in.enemyPos[0][2] = 4200;
        in.enemyPos[1][0] = 25500; in.enemyPos[1][1] = 21500; in.enemyPos[1][2] = 4200;
        
        for(int i=0; i<3; i++) {
            in.friendVel[i][0] = 220; in.friendVel[i][1] = 10; in.friendVel[i][2] = 5;
        }
        for(int j=0; j<2; j++) {
            in.enemyVel[j][0] = -200; in.enemyVel[j][1] = 50; in.enemyVel[j][2] = -10;
        }
        testScenario(4, in, par, outfile);
    }

    // 组 5
    {
        InVar in = {0}; ParVar par = {0};
        in.friendCount = 20; in.enemyCount = 2;
        for(int i=0; i<20; i++) {
            in.friendTypes[i] = 2;
            in.friendPos[i][0] = i * 200; in.friendPos[i][1] = i * 100; in.friendPos[i][2] = 3000;
        }
        in.enemyPos[0][0] = 15000; in.enemyPos[0][1] = 500; in.enemyPos[0][2] = 0;
        in.enemyPos[1][0] = 15500; in.enemyPos[1][1] = 500; in.enemyPos[1][2] = 0;
        in.enemyTypes[0] = 1; in.enemyTypes[1] = 1;
        in.targetValues[0] = 100; in.targetValues[1] = 100;
        
        par.bodySize = 2; par.maxTurnAngle = 60.0; par.maxSpeed = 150.0;
        testScenario(5, in, par, outfile);
    }

    outfile.close();
    std::cout << "\nAll test scenarios executed. Results saved to execution_results.md\n";
    return 0;
}
