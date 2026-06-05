#ifndef _PWM_H_
#define _PWM_H_
#include "decoder.h"

typedef struct
{
	unsigned short 	hoist;
	unsigned short 	crowd;
	unsigned short 	swing;
//	char			ready;
} pwm_data_t;
extern volatile data pwm_data;

void pwm_init(void);
void pwm_process(data*);
void str_copy(char *,char *);
void str_cat(char *,char *);
void control2string(char *,signed short);

#endif /* _PWM_H_ */
