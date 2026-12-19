/*
 * SMS20.h
 *
 *  Created on: Oct 5, 2025
 *      Author: tgiah
 */

#ifndef SRC_SMS20_H_
#define SRC_SMS20_H_




/* ----------------* C++ detection *----------------- */

#ifdef __cplusplus
extern "C"{
#endif /* SRC_SMS20_H_ */

/*  ----------------* Includes *-----------------  */

#include "main.h"

/*  ----------------* Function Prototypes *-----------------  */
void SMS20_Init(ADC_HandleTypeDef *hadc);
int SMS20_GetValue();

#endif
