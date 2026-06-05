#ifndef _RS485_H_
#define _RS485_H_

typedef struct
{
	unsigned int in;
	char *buffer;
} rs485_t;

void rs485_init(void);
void rs485_process(void);
void rs485_data_save(void);
#endif /* _RS485_H_ */
