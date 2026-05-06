/*************************************************************
* Copyright(C), 北京世冠金洋科技发展有限公司
* File: userCode.h
*
* Code generated for GCKontrol model 'C-Code'.
*
* Coding:UTF-8
*************************************************************/
#ifndef FD_USERCODE_H_
#define FD_USERCODE_H_

#include <string.h>
#include <math.h>
#include <stdint.h>

#define CCODE_VERSION "1.0.0"
#define USERPREVSTEP

typedef struct InVar
{
	double our_x[30];
	double our_y[30];
	double our_z[30];
	int our_types[30];

	double enemy_x[15];
	double enemy_y[15];
	double enemy_z[15];
	int enemy_types[15];
	double target_values[15];

	double eff_matrix[450];

	int trigger_calc;
}InVar;

typedef struct OutVar
{
	int out_assignment[30];

	double pso_radar_on[30];
	int pso_missile_count[30];
	double pso_launch_time[30];
	double pso_breakaway_time[30];

	double total_effectiveness;
}OutVar;

typedef struct ParVar
{
	double paramer_1; //[default]1.0
}ParVar;

typedef struct SimVar
{
	int bUpdateContinuousState;
	double stepTime;
	double simTime;
}SimVar;

#ifdef __cplusplus
extern "C" {
#endif
int userInit(const InVar in, OutVar* out,ParVar* globalVar,const SimVar simPar);
int userDoStep(InVar in1, OutVar* out1,ParVar globalVar,const SimVar simPar);
#ifdef __cplusplus
}
#endif
#endif
