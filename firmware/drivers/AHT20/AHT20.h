/*
 * AHT20.h
 *
 *  Created on: Oct 8, 2025
 *      Author: tgiah
 */

#ifndef SRC_AHT20_H_
#define SRC_AHT20_H_

/* ----------------* C++ detection *----------------- */

#ifdef __cplusplus
extern "C"{
#endif

/*  ----------------* Includes *-----------------  */

#include "main.h"
/*  ----------------* Function Prototypes *-----------------  */
void AHT20_Init(I2C_HandleTypeDef *hi2c);
int AHT20_Measure(float *Hump, float *Temp);


#endif /* SRC_AHT20_H_ */
