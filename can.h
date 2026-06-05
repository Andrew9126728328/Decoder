#ifndef _CAN_H_
#define _CAN_H_

void can_init(void);
void can_receive_process(void);
void can_transmit_process(uint8_t,uint8_t);
void can_transmit_encoders(void);
#endif /* _RS485_H_ */
