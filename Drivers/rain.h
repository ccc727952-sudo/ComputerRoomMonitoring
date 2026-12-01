#ifndef _RAIN_H
#define _RAIN_H

#include "system.h"



#define RAIN_PORT 			GPIOF  
#define RAIN_PIN 			GPIO_Pin_11
#define RAIN_PORT_RCC		RCC_APB2Periph_GPIOF



#define RAIN_DATA 	PFin(11)




void rain_init(void);


#endif
