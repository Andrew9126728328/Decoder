#ifndef _DECODER_H_
#define _DECODER_H_
#include "stm32f10x.h"
#include "system_stm32f10x.h"
#include "stm32f10x_conf.h"
/****************configure the program****************/
#define IF_RS485				0
#define IF_CAN					1
#define IF_DCON					2

//#define REF_INTERFACE			IF_RS485
#define REF_INTERFACE			IF_CAN

//#define IDS_INTERFACE			IF_DCON
#define IDS_INTERFACE			IF_CAN

//#define UNWIND					/* Обработка размотки */

/****************Mechanical data**********************/
#define PI_100000			(314159UL)
#define GEER_1_100			450
#define GEER_2_100			(100/5)//392
#define ENC_CNT_PER_REV		(STEPS_PER_TURN)
#define REEL_DIAMETER		(1630UL)							/* in mm */
#define REEL_CIRCLE			((REEL_DIAMETER*PI_100000)/100000)	/* in mm */
#define ENCODER_1_ROT_RVRS
#define ENCODER_2_ROT_RVRS

#define BORDER_CHANGE_STRETCH_OF_HOIST	1000		/* In sm */
#define BORDER_CHANGE_STRETCH_OF_CROWD	1000		/* In sm */
#define COEFFICIENT_OF_STRETCH_OF_HOIST	1010		/* In 0.1 percent */
#define COEFFICIENT_OF_STRETCH_OF_CROWD	990			/* In 0.1 percent */
/****************Defines******************/
#define TIME_1_S			250			/* 250 mS */
#define TIME_0_5_S			500			/* 0.5 S */
#define TIME_100_MS			100			/* 100 ms */
#define TIME_50MS			50			/* 50 mS */
#define TIME_25MS			25			/* 50 mS */
#define TIME_10_MS			10			/* 10 ms */
#define FILTER_TIME			TIME_100_MS	/* 100 ms */
#define PRINT_TIME			150			/* 150 ms */
#define ENCODERS_TIME		TIME_10_MS	/* 10 ms */
#define ZERO_DETECT_TIME	250			/* 250 ms */
#define KEY_GATE			2000		/* 2000 ms */
#define STRING_SIZE			128
#define CURSOR_HOME			"\033[6;1H"
#define CLEAR_FROM_CURSOR	"\033[J"
#define CURSOR_OFF			"\33[?25l"
#define NEW_PAGE			"\033[6;1H\033[J\33[?25l"
#define ZERO				"\tZERO"
#define WHITE_COLOR			"\33[37m]"
#define CON_BAUDRATE		115200UL
#define DCON_BAUDRATE		19200UL
#define DCON_ADDRESS		(char)31
#define CON_QUEUE_SIZE		128
#define DCON_BUFFER_SIZE	64

#define CAN_BAUDRATE		(125000UL)
#define CAN_RPDO_1			0x200
#define CAN_RPDO_2			0x300
#define CAN_RPDO_3			0x400
#define CAN_RPDO_4			0x500
#define CAN_TPDO_1			0x180
#define CAN_TPDO_2			0x280
#define CAN_TPDO_3			0x380
#define CAN_TPDO_4			0x480

#define CAN_SDO_CLNT		0x600
#define CAN_SDO_SERV		0x580

#define CAN_MY_ADDRESS		0x07E
#define CAN_PLC_ADDR		0x07F
#define CAN_IDS_ADDRESS		0x002

#define CAN_REF_MULT		300
#define CAN_REF_DIV			127

enum {HOIST_ZERO=0,SWING_ZERO,CROWD_ZERO,EXTRA_ZERO,HORN,ODK,BIT_6,SWITCH_PROG,RL0,RL1,RL2,RL3,RL4,RL5,RL6};

/* Variables to save in flash */
enum {	EMPTY_VAR=0,HOIST_ZERO_FLASH_L,HOIST_ZERO_FLASH_M,
		CROWD_ZERO_FLASH_L,CROWD_ZERO_FLASH_M,
		HOIST_STRETCH_FLASH_L,HOIST_STRETCH_FLASH_M,
		CROWD_STRETCH_FLASH_L,CROWD_STRETCH_FLASH_M,
		VIRT_NUMBER};

typedef enum {NOFAULT=0,EEPROM,RS485} fault_t;
typedef enum {DI1=0,DI2,DI3,DI4,DI_NUMB} dinput_num_t;
/****************Variables****************/
typedef struct
{
	signed short 	hoist;
	signed short 	crowd;
	signed short 	swing;
	signed short 	extra;
	unsigned short 	flags;
}data;
typedef struct
{
//	char			flag;
	unsigned int 	timer;
}timer;
typedef struct
{
	char hoist[STRING_SIZE];
	char crowd[STRING_SIZE];
	char swing[STRING_SIZE];
	char extra[STRING_SIZE];
	char flags[STRING_SIZE];
	char encoder1[STRING_SIZE];
	char encoder2[STRING_SIZE];
	char zone[STRING_SIZE];
	char message[STRING_SIZE];
}screen;
extern data 			data_filter_out;
extern volatile timer	rs485_timer,filter_timer,pwm_timer,print_timer,encoders_timer,zero_timer,timer_1s;
extern const char 		dcon_name[];
extern uint16_t			COM1_mode;
extern unsigned short 	old_flags;
/****************Functions*****************/
void data_save(char*);

#include "intercom.h"
#include "console.h"
#include "rs485.h"
#include "can.h"
#include "encoders.h"
#include "pwm.h"
#include "flash.h"
#endif /* _DECODER_H_ */
