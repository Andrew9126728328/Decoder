#include "decoder.h"

/****************Defines******************/
#define CAN_PORT			CAN1
#define CAN_PIN_PORT		GPIOB
#define CAN_PIN_TX			GPIO_Pin_9
#define CAN_PIN_RX			GPIO_Pin_8
#define FREQ_PLK1			(36000000UL)
#define CAN_TQ_SUM			16

/* Mailboxes definition */
#define CAN_TXMAILBOX_0                   ((uint8_t)0x00)
#define CAN_TXMAILBOX_1                   ((uint8_t)0x01)
#define CAN_TXMAILBOX_2                   ((uint8_t)0x02)

/* Status register */
enum {ERR=0,ERR_ENC_1,ERR_ENC_2,ERR_BOARD,ERR_EEPROM,ERR_RS485};
enum {PROTECTION=0,HST_ZERO_SET,CRWD_ZERO_SET,BRDR_SET,DI_1,DI_2,DI_3,DI_4};
enum {LIM_HST=0,LIM_CRWD,LIM_STRTCH,LIM_MAX,OVER_HST,OVER_CRWD,OVER_STRTCH};
/****************Variables****************/

/****************Functions*****************/
void data_can_ref_save(int8_t*);
void data_can_ids_cmd_save(uint8_t *in);
void can_init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	CAN_InitTypeDef CAN_InitStructure;
	CAN_FilterInitTypeDef CAN_FilterInitStructure;

	/* Disable CAN_PORT */
	CAN_DeInit(CAN_PORT);
	/* Enable CAN and GPIOB clock */
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB|RCC_APB2Periph_AFIO, ENABLE);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_CAN1, ENABLE);

	GPIO_InitStructure.GPIO_Pin = CAN_PIN_TX;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
	GPIO_Init(GPIOB, &GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Pin = CAN_PIN_RX;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
	GPIO_Init(CAN_PIN_PORT, &GPIO_InitStructure);

	/*Configure peripheral I/O remapping */
	GPIO_PinRemapConfig(GPIO_Remap1_CAN1, ENABLE);

	/*Configure CAN interface */
	/* Baud rate 125 kBod -> PLK1=36 MHz / Prescaler /( CAN_SJW_1TQ + CAN_BS1_4TQ + CAN_BS2_3TQ ) */
	CAN_InitStructure.CAN_Prescaler = FREQ_PLK1/CAN_BAUDRATE/CAN_TQ_SUM;
	CAN_InitStructure.CAN_BS1 = CAN_BS1_13tq;
	CAN_InitStructure.CAN_BS2 = CAN_BS2_2tq;
	CAN_InitStructure.CAN_SJW = CAN_SJW_1tq;
	CAN_InitStructure.CAN_Mode = CAN_Mode_Normal;
	CAN_InitStructure.CAN_TTCM = DISABLE;
	CAN_InitStructure.CAN_ABOM = ENABLE;
	CAN_InitStructure.CAN_AWUM = ENABLE;
	CAN_InitStructure.CAN_NART = DISABLE;
	CAN_InitStructure.CAN_RFLM = DISABLE;
	CAN_InitStructure.CAN_TXFP = DISABLE;
	CAN_Init(CAN_PORT, &CAN_InitStructure);

	CAN_FilterInitStructure.CAN_FilterNumber = 0;
	CAN_FilterInitStructure.CAN_FilterMode = CAN_FilterMode_IdMask;
	CAN_FilterInitStructure.CAN_FilterScale = CAN_FilterScale_32bit;
	CAN_FilterInitStructure.CAN_FilterIdHigh = 0x0000;
	CAN_FilterInitStructure.CAN_FilterIdLow = 0x0000;
	CAN_FilterInitStructure.CAN_FilterMaskIdHigh = 0x0000;
	CAN_FilterInitStructure.CAN_FilterMaskIdLow = 0x0000;
	CAN_FilterInitStructure.CAN_FilterFIFOAssignment = CAN_Filter_FIFO0;
	CAN_FilterInitStructure.CAN_FilterActivation = ENABLE;
	CAN_FilterInit(&CAN_FilterInitStructure);
}
void can_receive_process(void)
{
	static CanRxMsg RxMessage;
	while(CAN_MessagePending(CAN_PORT, CAN_Filter_FIFO0))	/* While FIFO not empty */
	{
		CAN_Receive(CAN_PORT, CAN_FIFO0, &RxMessage);		/* Read CAN message */
		if(RxMessage.IDE == CAN_Id_Extended) continue;		/* If not standard IDE - skip */
		switch(RxMessage.StdId)								/* Parse received CAN message */
		{
		case (CAN_RPDO_1 + CAN_MY_ADDRESS):					/* References from PLC */
			if(RxMessage.RTR == CAN_RTR_Remote) continue;
			if(RxMessage.DLC < 5) continue;
			data_can_ref_save((int8_t*)&RxMessage.Data[0]);
			sig_send(RX485_RX_GOOD);
			break;
		case (CAN_TPDO_1 + CAN_IDS_ADDRESS):				/* Command from IDS */
			if(RxMessage.DLC != 8) continue;
			data_can_ids_cmd_save(&RxMessage.Data[0]);
			break;
		default:
			break;
		}
	}
}
void can_transmit_process(uint8_t _mode,uint8_t _fault)
{
	CanTxMsg TxMessage;
//	int16_t rope_length;
	uint8_t _register;
	uint8_t dlc = 0;
	if(!TEST_FLAG(CAN_TX)) return;
	RESET_FLAG(CAN_TX);
	/* Prepare CAN TPDO 1 message to send */
	TxMessage.IDE = CAN_Id_Standard;
	TxMessage.StdId = (CAN_TPDO_1 + CAN_MY_ADDRESS);
	TxMessage.RTR = CAN_RTR_Data;

	/* Calculate length of hoist rope */
	TxMessage.Data[dlc++] = (uint8_t)encoder[ENCODER1].length;					/* length of hoist rope 2 bytes*/
	TxMessage.Data[dlc++] = (uint8_t)(encoder[ENCODER1].length>>8);
	/* Calculate length of drag rope */
	TxMessage.Data[dlc++] = (uint8_t)encoder[ENCODER2].length;					/* length of drag rope 2 bytes*/
	TxMessage.Data[dlc++] = (uint8_t)(encoder[ENCODER2].length>>8);
	/* Prepare error register */
	_register = 0;
	if(TEST_FLAG(NO_BOARD)) 		_register |= (1<<ERR_BOARD);
	if(TEST_FLAG(ENCODER_1_ERROR)) 	_register |= (1<<ERR_ENC_1);
	if(TEST_FLAG(ENCODER_2_ERROR)) 	_register |= (1<<ERR_ENC_2);
	if(_fault & (1<<EEPROM))		_register |= (1<<ERR_EEPROM);
	if(_register) 					_register |= (1<<ERR);
	TxMessage.Data[dlc++] = _register;						/* error register */
	/* Prepare status register */
	_register = 0;
	if(TEST_FLAG(PROTECTION_ON)) 	_register |= (1<<PROTECTION);
	if(TEST_FLAG(HOIST_ZERO_SET))	_register |= (1<<HST_ZERO_SET);
	if(TEST_FLAG(CROWD_ZERO_SET)) 	_register |= (1<<CRWD_ZERO_SET);
	if(TEST_FLAG(BORDERS_SET)) 		_register |= (1<<BRDR_SET);
	if(TEST_FLAG(DI_1_ON)) 			_register |= (1<<DI_1);
	if(TEST_FLAG(DI_2_ON))			_register |= (1<<DI_2);
	if(TEST_FLAG(DI_3_ON)) 			_register |= (1<<DI_3);
	if(TEST_FLAG(DI_4_ON)) 			_register |= (1<<DI_4);
	TxMessage.Data[dlc++] = _register;						/* status register */
	/* Prepare events register */
	_register = 0;
	if(TEST_FLAG(LIMIT_HOIST)) 		_register |= (1<<LIM_HST);
	if(TEST_FLAG(LIMIT_CROWD))		_register |= (1<<LIM_CRWD);
	if(TEST_FLAG(LIMIT_STRETCH)) 	_register |= (1<<LIM_STRTCH);
	if(TEST_FLAG(LIMIT_MAX)) 		_register |= (1<<LIM_MAX);
	if(TEST_FLAG(OVER_LIMIT_HOIST)) _register |= (1<<OVER_HST);
	if(TEST_FLAG(OVER_LIMIT_CROWD))	_register |= (1<<OVER_CRWD);
	if(TEST_FLAG(OVER_LIMIT_STRETCH)) 	_register |= (1<<OVER_STRTCH);
	TxMessage.Data[dlc++] = _register;						/* events register */

	TxMessage.Data[dlc++] = _mode;							/* mode register */

	if(dlc > 8) return;
	TxMessage.DLC = dlc;
	if(CAN_Transmit(CAN_PORT, &TxMessage) == CAN_TxStatus_NoMailBox)		/* Transmit CAN message */
	{
		CAN_CancelTransmit(CAN_PORT, CAN_TXMAILBOX_0);						/* If all mailboxes busy - reset all mailboxes */
		CAN_CancelTransmit(CAN_PORT, CAN_TXMAILBOX_1);
		CAN_CancelTransmit(CAN_PORT, CAN_TXMAILBOX_2);
	}
}
void can_transmit_encoders(void)
{
	CanTxMsg TxMessage;
	uint8_t dlc = 0;
	/* Prepare CAN TPDO 2 message to send */
	TxMessage.IDE = CAN_Id_Standard;
	TxMessage.StdId = (CAN_TPDO_2 + CAN_MY_ADDRESS);
	TxMessage.RTR = CAN_RTR_Data;

	/* Absolute encoder value of hoist rope */
	dlc = 0;
	TxMessage.Data[dlc++] = (uint8_t)ssi.buffer[ENCODER1];
	TxMessage.Data[dlc++] = (uint8_t)(ssi.buffer[ENCODER1]>>8);
	TxMessage.Data[dlc++] = (uint8_t)(ssi.buffer[ENCODER1]>>16);
	TxMessage.Data[dlc++] = (uint8_t)(ssi.buffer[ENCODER1]>>24);
	/* Absolute encoder value of drag rope */
	TxMessage.Data[dlc++] = (uint8_t)ssi.buffer[ENCODER2];
	TxMessage.Data[dlc++] = (uint8_t)(ssi.buffer[ENCODER2]>>8);
	TxMessage.Data[dlc++] = (uint8_t)(ssi.buffer[ENCODER2]>>16);
	TxMessage.Data[dlc++] = (uint8_t)(ssi.buffer[ENCODER2]>>24);
	if(dlc > 8) return;
	TxMessage.DLC = dlc;
	if(CAN_Transmit(CAN_PORT, &TxMessage) == CAN_TxStatus_NoMailBox)		/* Transmit CAN message */
	{
		CAN_CancelTransmit(CAN_PORT, CAN_TXMAILBOX_0);						/* If all mailboxes busy - reset all mailboxes */
		CAN_CancelTransmit(CAN_PORT, CAN_TXMAILBOX_1);
		CAN_CancelTransmit(CAN_PORT, CAN_TXMAILBOX_2);
	}
}
void data_can_ref_save(int8_t *in)
{
//	uint8_t tmp,tmp_buf[8];
	data_filter_out.hoist = CAN_REF_MULT*(*in++)/CAN_REF_DIV;
	data_filter_out.swing = CAN_REF_MULT*(*in++)/CAN_REF_DIV;
	data_filter_out.crowd = CAN_REF_MULT*(*in++)/CAN_REF_DIV;
	data_filter_out.extra = CAN_REF_MULT*(*in++)/CAN_REF_DIV;
	data_filter_out.flags = (*in++);
	data_filter_out.flags |= (*in<<8);
	pwm_timer.timer = 0;
	filter_timer.timer = 0;
/*
tmp = old_flags ^ data_filter_out.flags;
if(tmp & (1<<HORN))
{
	tmp_buf[5] = 1;
	data_can_ids_cmd_save(tmp_buf);
}
if(tmp & (1<<ODK))
{
	tmp_buf[5] = 2;
	data_can_ids_cmd_save(tmp_buf);
}
*/
	if(old_flags != data_filter_out.flags)
	{
		sig_send(DICR_CHANGED);
	}
	sig_send(FILTER_COMPLETE_SIG);
}
void data_can_ids_cmd_save(uint8_t *in)
{
	switch(in[5])
	{
	case 1:		/* Set zero hoist */
		sig_send(KEY_PROG_ON);			/* Go to ajustment mode */
		sig_send(HORN_0_5_S_SIG);		/* Set hoist zero */
		sig_send(KEY_PROG_OFF);			/* Go to job mode */
		break;
	case 2:		/* Set zero crowd */
		sig_send(KEY_PROG_ON);			/* Go to ajustment mode */
		sig_send(ODK_0_5_S_SIG);		/* Set crowd zero */
		sig_send(KEY_PROG_OFF);			/* Go to job mode */
		break;
	case 3:		/* Reset errors */
		sig_send(RESET_SIG);			/* Reset system */
		break;
	case 4:		/* Protection Off */
		RESET_FLAG(PROTECTION_ON);
		break;
	case 5:		/* Protection on */
		SET_FLAG(PROTECTION_ON);
		break;
	case 6:		/* Set stretch */
		sig_send(KEY_PROG_ON);			/* Go to ajustment mode */
		sig_send(HORN_PLUS_ODK_SIG);	/* Set stretch */
		sig_send(KEY_PROG_OFF);			/* Go to job mode */
		break;
	case 7:		/* Reset all zero & stretch */
		sig_send(KEY_PROG_ON);			/* Go to ajustment mode */
		sig_send(HORN_5_UP_SIG);		/* Erase borders */
		sig_send(KEY_PROG_OFF);			/* Go to job mode */
		break;
	default:
		break;
	}
}
