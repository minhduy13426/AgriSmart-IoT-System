/*
 * SMS20.c
 *
 *  Created on: Oct 5, 2025
 *      Author: tgiah
 */

/*  ----------------* Includes *-----------------  */
#include "SMS20.h"


/*  ----------------* Variables *-----------------  */
uint32_t ADC_value=0;
uint8_t Data=0;
ADC_HandleTypeDef *_SMS20_hadc;

/*  ----------------* Functions *-----------------  */
void SMS20_Init(ADC_HandleTypeDef *hadc){
	_SMS20_hadc =hadc;
}

int SMS20_GetValue(){
	if (HAL_ADC_PollForConversion(_SMS20_hadc, 100) == HAL_OK)
	  {
		  ADC_value = HAL_ADC_GetValue(_SMS20_hadc);
		  Data = (ADC_value*100)/4096;
	  }
	return Data;
}



