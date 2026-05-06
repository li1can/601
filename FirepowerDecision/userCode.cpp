/*************************************************************
* Copyright(C), 北京世冠金洋科技发展有限公司
* File: userCode.cpp
*
* Code generated for GCKontrol model 'C-Code'.
*
* Coding:UTF-8
*************************************************************/

#include "userCode.h"
#include <stdio.h>
#include <stdlib.h>
#include "GeneticAlgorithmWTA.h"
#include "ParticleSwarmOptimization.h"
#include <vector>

static GeneticAlgorithmWTA ga_engine(150, 500, 0.85, 0.15);

int userInit(const InVar in, OutVar* out,ParVar* globalVar,const SimVar simPar) 
{
	for(int i=0; i<30; i++) {
        out->out_assignment[i] = -1;
        out->pso_radar_on[i] = 0.0;
        out->pso_missile_count[i] = 0;
        out->pso_launch_time[i] = 0.0;
        out->pso_breakaway_time[i] = 0.0;
    }
	out->total_effectiveness = 0;
	return 0;
}

int userDoStep(InVar in, OutVar* out,ParVar globalVar,const SimVar simPar)
{
    if (in.trigger_calc)
    {
        std::vector<Position3D> our_platforms;
        std::vector<GeneticAlgorithmWTA::PlatformType> p_types;
        for(int i=0; i<30; i++) {
            our_platforms.push_back(Position3D(in.our_x[i], in.our_y[i], in.our_z[i]));
            p_types.push_back(static_cast<GeneticAlgorithmWTA::PlatformType>(in.our_types[i]));
        }

        std::vector<Position3D> enemy_targets;
        std::vector<GeneticAlgorithmWTA::TargetType> t_types;
        std::vector<double> t_values;
        for(int i=0; i<15; i++) {
            enemy_targets.push_back(Position3D(in.enemy_x[i], in.enemy_y[i], in.enemy_z[i]));
            t_types.push_back(static_cast<GeneticAlgorithmWTA::TargetType>(in.enemy_types[i]));
            t_values.push_back(in.target_values[i]);
        }

        std::vector<std::vector<double>> eff_vec(30, std::vector<double>(15));
        for(int i=0; i<30; i++) {
            for(int j=0; j<15; j++) {
                eff_vec[i][j] = in.eff_matrix[i * 15 + j];
            }
        }

        ga_engine.setInputData(our_platforms, enemy_targets, t_values, p_types, t_types, eff_vec);
        std::vector<int> result = ga_engine.run();

        double computed_eff = 0.0;
        for(int i=0; i<30; i++) {
            out->out_assignment[i] = result[i];
            if (result[i] != -1 && result[i] < 15) {
                computed_eff += t_values[result[i]] * eff_vec[i][result[i]];
            }
        }
        out->total_effectiveness = computed_eff;

        for(int i=0; i<30; i++) {
            if(result[i] != -1 && p_types[i] == GeneticAlgorithmWTA::ZDJ) {
                int target_id = result[i];
                ParticleSwarmOptimization pso(100, 200, 0.7, 1.5, 1.5);
                Velocity3D t_vel(0, 0, 0);
                pso.setInputData(our_platforms[i], enemy_targets[target_id], t_vel, eff_vec[i][target_id]);
                ParticleSwarmOptimization::DecisionVariables pso_res = pso.run();
                out->pso_radar_on[i] = pso_res.radar_on_time;
                out->pso_missile_count[i] = pso_res.missile_count;
                out->pso_launch_time[i] = pso_res.launch_time;
                out->pso_breakaway_time[i] = pso_res.breakaway_time;
            } else {
                out->pso_radar_on[i] = 0.0;
                out->pso_missile_count[i] = 0;
                out->pso_launch_time[i] = 0.0;
                out->pso_breakaway_time[i] = 0.0;
            }
        }
    }

    return 0;
}
