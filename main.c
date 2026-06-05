#include "decoder.h"
/****************Defines******************/
#define DATA_BUFFER_SIZE	5

#define LED_PORT_RS485		GPIOA
#define LED_PORT_ENCODER	GPIOB
#define LED_PORT_CAN		GPIOB
#define LED_RS485_GREEN		(GPIO_Pin_12)
#define LED_RS485_RED		(GPIO_Pin_11)
#define LED_ENCODER_GREEN	(GPIO_Pin_13)
#define LED_ENCODER_RED		(GPIO_Pin_12)
#define LED_CAN_GREEN		(GPIO_Pin_15)
#define LED_CAN_RED			(GPIO_Pin_14)
typedef enum {LED_ON=0,LED_OFF,LED_FLASH,LED_BLINK} led_mode_t;
typedef enum {RELE_ON=0,RELE_OFF} rele_mode_t;
enum {HORN_KEY=0,ODK_KEY,KEYS};
enum {KEY_OFF=0,KEY_ON=!KEY_OFF};
enum {DI1_SET=0,DI2_SET,DI3_SET,DI4_SET,JOB_AJUST,PULT_ERR,ENC_1_ERR,ENC_2_ERR,STOP_HOIST,STOP_CROWD,STOP_STRETCH,STOP_MAX,HOIST_SET,CROWD_SET,BORDER_SET};
#define RS485_LED_PRSC		10
#define ENCODER_LED_PRSC	6

typedef enum {K1=0,K2,K3,K4,K5} rele_num_t;

#define K1_PORT				GPIOA
#define K1_PIN				(GPIO_Pin_4)
#define K2_PORT				GPIOA
#define K2_PIN				(GPIO_Pin_5)
#define K3_PORT				GPIOB
#define K3_PIN				(GPIO_Pin_1)
#define K4_PORT				GPIOB
#define K4_PIN				(GPIO_Pin_10)
#define K5_PORT				GPIOB
#define K5_PIN				(GPIO_Pin_11)

typedef enum {DI_OFF=0,DI_ON=!DI_OFF} di_state_t;
#define DI_1_PORT			GPIOC
#define DI_1_PIN			(GPIO_Pin_13)
#define DI_2_PORT			GPIOC
#define DI_2_PIN			(GPIO_Pin_14)
#define DI_3_PORT			GPIOC
#define DI_3_PIN			(GPIO_Pin_15)
#define DI_4_PORT			GPIOA
#define DI_4_PIN			(GPIO_Pin_15)

#define ZERO_NO				(0)
#define ZERO_YES			!ZERO_NO

#define IWDG_TIME			1999	/* 250 ms */
/****************Variables****************/
typedef struct
{
	unsigned int 	in;
	data			storage[DATA_BUFFER_SIZE];
}data_in;
data_in 	data_filter_in;
data 		data_filter_out;
typedef struct
{
	char old;
	char new;
}zero_t;
zero_t zero[4];
typedef struct
{
	uint16_t 		timer;
	uint16_t		time;
	led_mode_t		mode;
}led_t;
volatile led_t led[6];
typedef struct
{
	GPIO_TypeDef 	*port;
	uint16_t 		pin;
}led_port_t;
const led_port_t led_port[] = { {LED_PORT_RS485,LED_RS485_GREEN},{LED_PORT_RS485,LED_RS485_RED},
								{LED_PORT_ENCODER,LED_ENCODER_GREEN},{LED_PORT_ENCODER,LED_ENCODER_RED},
								{LED_PORT_CAN,LED_CAN_GREEN},{LED_PORT_CAN,LED_CAN_RED}};
typedef struct
{
	uint16_t 		timer;
	uint16_t		time;
	rele_mode_t		mode;
}rele_t;
volatile rele_t rele[5];
typedef struct
{
	uint16_t		state;
	uint16_t 		timer;
	uint16_t		time;
	uint16_t		counter;
	uint16_t		reference;
}key_t;
volatile key_t keys[2];
typedef struct
{
	di_state_t buffer[2];
	di_state_t state;
}dinput_t;
dinput_t dinput[DI_NUMB];
const led_port_t rele_port[] = 		{
									{K1_PORT,K1_PIN},
									{K2_PORT,K2_PIN},
									{K3_PORT,K3_PIN},
									{K4_PORT,K4_PIN},
									{K5_PORT,K5_PIN}
									};
const led_port_t dinput_port[] = 	{
									{DI_1_PORT,DI_1_PIN},
									{DI_2_PORT,DI_2_PIN},
									{DI_3_PORT,DI_3_PIN},
									{DI_4_PORT,DI_4_PIN}
									};
volatile timer		filter_timer,zero_timer,timer_1s,border_reread_timer,dinputs_timer,can_timer,can_tx_timer;
mode_t 	mode;
fault_t fault;
unsigned short old_flags;
extern uint16_t VirtAddVarTab[];
extern uint16_t setting[];
extern uint16_t default_setting[];
/****************Funtions*****************/
void SetSysClockTo72(void);
void led_init(void);
void rele_init(void);
void dinput_init(void);
void flash_init(void);
void data_init(void);
void IWDG_Set(uint8_t,uint16_t);
void rele_process(data*);
void filter_process(data_in*,data*);
void fault_process(fault_t fault);
void sheduler(void);
void null_function(void){};              // Empty Function
void system_init(void);
void console_rx_prepare(void);
void dcon_rx_prepare(void);
void filter_start(void);
void ajust_limiter(void);
void pwm_load(void);
void led_on(GPIO_TypeDef *port,uint16_t pin);
void led_off(GPIO_TypeDef *port,uint16_t pin);
void led_toggle(GPIO_TypeDef *port,uint16_t pin)	{__disable_irq ();port->ODR ^= pin;__enable_irq ();};
void led_flash(GPIO_TypeDef *port,uint16_t pin,uint16_t time);
void led_blink(GPIO_TypeDef *port,uint16_t pin,uint16_t time);
void GPIO_ToggleBits(GPIO_TypeDef*, uint16_t);
void leds_enc_off(void);
void led_rs485_green_blink(void);
void led_rs485_red_blink(void);
void led_enc_green_blink_can_tx(void);
void led_enc_red_blink(void);
void led_can_green_blink(void);
void led_can_red_blink(void);
void rele_on(rele_num_t rele_num,uint16_t time);
void rele_off(rele_num_t rele_num,uint16_t time);
void discr_prepare(void);
void horn_on(void);
void horn_off(void);
void odk_on(void);
void odk_off(void);
void zero_prepare(void);
void borders_apply(void);
void go_to_ajustment(void);
void horn_on_ajust(void);
void horn_off_ajust(void);
void odk_on_ajust(void);
void odk_off_ajust(void);
void go_to_job(void);
void set_zero_hoist(void);
void set_zero_crowd(void);
void set_stretch(void);
void set_borders(void);
void erase_borders(void);
void dinputs_prepare(void);
/******************************************************************************/
void HardFault_Handler(void)
{
  /* Go to infinite loop when Hard Fault exception occurs */
  while (1);
}
int main(void)
{
/* Заготовка задержки */
	volatile uint32_t i = 1000000;
	while(--i);

	SetSysClockTo72();			/* Заводим систему тактирования */

    /* Check if the system has resumed from IWDG reset -------------------------*/
    if (RCC_GetFlagStatus(RCC_FLAG_IWDGRST) != RESET)
    { /* IWDGRST flag set */
        /* Clear reset flags */
        RCC_ClearFlag();
    }
    else
    { /* IWDGRST flag is not set */

    }

	/* Конфигурируем таймер SysTick на срабатывание 1000 раз в секунду */
	SysTick_Config(SystemCoreClock / 1000);

/*	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD, ENABLE);
	GPIO_InitStructure.GPIO_Pin = 0xffff;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOD, &GPIO_InitStructure);
*/
	CLEAR_FLAGS;
	SET_FLAG(PROTECTION_ON);
	sig_init();
	sig_send(RESET_SIG);
    while(1)
    {
        /* Reload IWDG counter */
        IWDG_ReloadCounter();
    	sheduler();
    	/* receiving data from the Joystick */
#if REF_INTERFACE == IF_RS485
    	rs485_process();
#endif
#if ((REF_INTERFACE == IF_CAN) || (IDS_INTERFACE == IF_CAN))
    	can_receive_process();
#endif
#if IDS_INTERFACE == IF_CAN
    	can_transmit_process(mode,fault);
#endif
    	com1_process();										/* messages displayed on the console */
    }
}
const mode_table_t mode_table[]=
{
		{	ANY_MODE,	RESET_SIG,					system_init,			JOB,	},
		{	ANY_MODE,	CONSOLE_RX_SIG,				console_rx_prepare,		NO_NEW_MODE	},
		{	ANY_MODE,	DCON_RX_SIG,				dcon_rx_prepare,		NO_NEW_MODE	},
		{	ANY_MODE,	RX485_RX_SIG,				rs485_data_save,		NO_NEW_MODE	},
		{	ANY_MODE,	FILTER_START_SIG,			filter_start,			NO_NEW_MODE	},
		{	ANY_MODE,	ENCODERS_READ_SIG,			encoders_read,			NO_NEW_MODE	},
		{	ANY_MODE,	ENCODERS_DATA_READY_SIG,	encoders_process,		NO_NEW_MODE	},
		{	ANY_MODE,	NO_BOARD_SIG,				leds_enc_off,			NO_NEW_MODE	},
		{	ANY_MODE,	RX485_RX_GOOD,				led_rs485_green_blink,	NO_NEW_MODE	},
		{	ANY_MODE,	RX485_RX__BAD,				led_rs485_red_blink,	NO_NEW_MODE	},
		{	ANY_MODE,	ENCODERS_GOOD,				led_enc_green_blink_can_tx,	NO_NEW_MODE	},
		{	ANY_MODE,	ENCODERS_BAD,				led_enc_red_blink,		NO_NEW_MODE	},
		{	ANY_MODE,	DICR_CHANGED,				discr_prepare,			NO_NEW_MODE	},
		{	ANY_MODE,	ZERO_CHNG_SIG,				zero_prepare,			NO_NEW_MODE	},
		{	ANY_MODE,	TIMER_1S_SIG,				horn_off,				NO_NEW_MODE	},
		{	ANY_MODE,	TIMER_10MS_SIG,				dinputs_prepare,		NO_NEW_MODE	},

//		{	JOB,		READ_BORDERS_FROM_FLASH_SIG,set_borders,			NO_NEW_MODE	},
		{	JOB,		FILTER_COMPLETE_SIG,		borders_apply,			NO_NEW_MODE	},
		{	JOB,		BORDERS_COMPLETE_SIG,		pwm_load,				NO_NEW_MODE	},
		{	JOB,		HORN_UP_SIG,				horn_on,				NO_NEW_MODE	},
		{	JOB,		HORN_DWN_SIG,				horn_off,				NO_NEW_MODE	},
		{	JOB,		ODK_UP_SIG,					odk_on,					NO_NEW_MODE	},
		{	JOB,		ODK_DWN_SIG,				odk_off,				NO_NEW_MODE	},
		{	JOB,		PRINT_SCREEN_SIG,			print_screen_job,		NO_NEW_MODE	},
//		{	JOB,		TIMER_10MS_SIG,				dinputs_prepare,		NO_NEW_MODE	},
//		{	JOB,		ODK_5_UP_SIG,				go_to_ajustment,		ADJUST	},
		{	JOB,		KEY_PROG_ON,				go_to_ajustment,		ADJUST	},

		{	ADJUST,		FILTER_COMPLETE_SIG,		ajust_limiter,			NO_NEW_MODE	},
		{	ADJUST,		PRINT_SCREEN_SIG,			print_screen_ajust,		NO_NEW_MODE	},
		{	ADJUST,		HORN_UP_SIG,				horn_on_ajust,			NO_NEW_MODE	},
		{	ADJUST,		HORN_DWN_SIG,				horn_off_ajust,			NO_NEW_MODE	},
		{	ADJUST,		ODK_UP_SIG,					odk_on_ajust,			NO_NEW_MODE	},
		{	ADJUST,		ODK_DWN_SIG,				odk_off_ajust,			NO_NEW_MODE	},
		{	ADJUST,		HORN_0_5_S_SIG,				set_zero_hoist,			NO_NEW_MODE	},
		{	ADJUST,		ODK_0_5_S_SIG,				set_zero_crowd,			NO_NEW_MODE	},
		{	ADJUST,		HORN_PLUS_ODK_SIG,			set_stretch,			NO_NEW_MODE	},
		{	ADJUST,		HORN_5_UP_SIG,				erase_borders,			NO_NEW_MODE	},
//		{	ADJUST,		ODK_5_UP_SIG,				go_to_job,				JOB	},
		{	ADJUST,		KEY_PROG_OFF,				go_to_job,				JOB	},
};
#define  mode_table_size		(sizeof(mode_table)/sizeof(mode_table_t))
void sheduler(void)
{
	register int i;
	register const mode_table_t *thisTable = mode_table;
	sig_t rec_sig = sig_get();
	if(rec_sig == NO_SIG) return;
	for(i=0;i<mode_table_size;++i,++thisTable)
	{
		if((rec_sig==thisTable->received_sig) && ((mode==thisTable->current_mode) || (thisTable->current_mode==ANY_MODE)))
		{
			(*thisTable->execute_function)();
			if ( thisTable->next_mode != NO_NEW_MODE )
				mode = thisTable->next_mode;
			break;
		}

	}
}
/* primary initialization */
void system_init(void)
{
	CLEAR_FLAGS;
	SET_FLAG(PROTECTION_ON);
	sig_init();

	console_init();				/* Поднимаем консоль на USART1 */
	/* Поднимаем нтерфейс связи с командоконтроллерами */
#if (REF_INTERFACE == IF_RS485)
	rs485_init();
#endif
#if ((REF_INTERFACE == IF_CAN) || (IDS_INTERFACE == IF_CAN))
	can_init();
#endif
	encoders_init();			/* Поднимаем интерфейс с энкодерами */
	pwm_init();					/* Поднимаем ШИМ */
	led_init();					/* Настоить выводы светодиодов и прогнать тест */
	rele_init();				/* Настроить выводы реле */
	dinput_init();				/* Настроить дискретные входы */
	flash_init();				/* Flash init like EEPROM */
	data_init();				/* Data Init */
	set_borders();
	border_reread_timer.timer=0;
	IWDG_Set(IWDG_Prescaler_4,IWDG_TIME); /* Set watchdog timer */

}
void IWDG_Set(uint8_t IWDG_Prescaler,uint16_t Reload)
{
    /* IWDG timeout equal to 250ms (the timeout may varies due to LSI frequency
     dispersion) -------------------------------------------------------------*/
    /* Enable write access to IWDG_PR and IWDG_RLR registers */
    IWDG_WriteAccessCmd(IWDG_WriteAccess_Enable);

    /* IWDG counter clock: 32KHz(LSI) / IWDG_Prescaler */
    IWDG_SetPrescaler(IWDG_Prescaler);

    /* Set counter reload value  */
    IWDG_SetReload(Reload);

    /* Reload IWDG counter */
    IWDG_ReloadCounter();

    /* Enable IWDG (the LSI oscillator will be enabled by hardware) */
    IWDG_Enable();
}
/* Обработчик прерывания по переполнению таймера SysTick */
void SysTick_Handler()
{
	if(dinputs_timer.timer > TIME_10_MS)
	{
		dinputs_timer.timer = 0;
		sig_send(TIMER_10MS_SIG);
	}
	else
		++dinputs_timer.timer;
	if(border_reread_timer.timer > TIME_100_MS)
	{
		border_reread_timer.timer = 0;
		sig_send(READ_BORDERS_FROM_FLASH_SIG);
	}
	else
		++border_reread_timer.timer;
	if(filter_timer.timer > FILTER_TIME)
	{
		SET_FLAG(RS485_DATA_ERROR);
		filter_timer.timer = 0;
		sig_send(FILTER_START_SIG);
		sig_send(RX485_RX__BAD);
	}
	else
		++filter_timer.timer;
#if IDS_INTERFACE == IF_CAN
	if(can_tx_timer.timer >= TIME_50MS)
	{
		SET_FLAG(CAN_TX);
		can_tx_timer.timer = 0;
	}
	else {
		++can_tx_timer.timer;
	}
#endif
	if(encoders_timer.timer > ENCODERS_TIME)
	{
		encoders_timer.timer = 0;
		sig_send(ENCODERS_READ_SIG);
	}
	else
		++encoders_timer.timer;
	if(can_timer.timer > TIME_0_5_S)
	{
		can_timer.timer = 0;
//		led_can_red_blink();
	}
	else
		++can_timer.timer;
	if(print_timer.timer > PRINT_TIME)
	{
		print_timer.timer = 0;
		if(COM1_mode == COM1_CON_MODE) sig_send(PRINT_SCREEN_SIG);
//		SET_FLAG(PRINT_GAP);
	}
	else
		++print_timer.timer;
	if(zero_timer.timer > ZERO_DETECT_TIME)
	{
		SET_FLAG(ZERO_DETECT_GAP);
		zero_timer.timer = 0;
	}
	else
		++zero_timer.timer;
	/* Interval Timer 1 S */
	if(timer_1s.timer >= TIME_1_S)
	{
		if(timer_1s.timer == TIME_1_S)
		{
			sig_send(TIMER_1S_SIG);
			++timer_1s.timer;
		}
	}
	else
		++timer_1s.timer;
	/* LED process */
	int i;
	for(i=0;i<(sizeof(led)/sizeof(led_t));++i)
	{
		switch(led[i].mode)
		{
		case LED_FLASH:
			if(led[i].timer >=led[i].time)
			{
				led[i].timer = led[i].time = 0;
				led[i].mode = LED_OFF;
				led_off(led_port[i].port,led_port[i].pin);
			}
			else
				++led[i].timer;
			break;
		case LED_BLINK:
			if(led[i].timer >=led[i].time)
			{
				led[i].timer = 0;
				led_toggle(led_port[i].port,led_port[i].pin);
			}
			else
				++led[i].timer;
			break;
		default:
			break;
		}
	}
	/* Rele Process */
	for(i=0;i<(sizeof(rele)/sizeof(rele_t));++i)
	{
		if(rele[i].timer >= rele[i].time)
		{
			if(rele[i].mode == RELE_ON)
				rele_port[i].port->BSRR = rele_port[i].pin;
			else
				rele_port[i].port->BRR = rele_port[i].pin;
		}
		else
			++rele[i].timer;
	}
	/* Keys Process */
	volatile key_t *ptr_key;
	for(i=0;i<(sizeof(keys)/sizeof(key_t));++i)
	{
		ptr_key = &keys[i];
		if((ptr_key->timer > TIME_0_5_S) && (ptr_key->counter == 1) && (ptr_key->state == KEY_ON))
		{
			int j=(i == 0)? 1:-1;
			if(((ptr_key+j)->counter == 1)  && ((ptr_key+j)->state == KEY_ON))
			{
				if((ptr_key+j)->timer > TIME_0_5_S)
				{
					ptr_key->timer = ptr_key->time = ptr_key->counter = ptr_key->reference = 0;  					/* Reset key */
					(ptr_key+j)->timer = (ptr_key+j)->time = (ptr_key+j)->counter = (ptr_key+j)->reference = 0;  	/* Reset key */
					sig_send(HORN_PLUS_ODK_SIG);
				}
			}
			else
			{
				ptr_key->timer = ptr_key->time = ptr_key->counter = ptr_key->reference = 0;  /* Reset key */
				sig_send(HORN_0_5_S_SIG+i);
			}
		}
		if(ptr_key->timer > ptr_key->time)
		{
			/* Timer overflow */
			if(ptr_key->counter == ptr_key->reference)
				sig_send(HORN_5_UP_SIG+i);
			ptr_key->timer = ptr_key->time = ptr_key->counter = ptr_key->reference = 0;  /* Reset key */
		}
		else
		{
			if(ptr_key->counter)
				++ptr_key->timer;
		}
	}
}
void fault_process(fault_t flt)
{
	switch(flt)
	{
	case NOFAULT:
		/* Mistake, go to INIT */
		break;
	case EEPROM:
		break;
	case RS485:
		break;
	default:
		break;
	}
}
/***************************************************************************//**
 * @brief  Sets System clock frequency to 72MHz and configure HCLK, PCLK2 and PCLK1 prescalers.
 ******************************************************************************/
void SetSysClockTo72(void)
{
    /* SYSCLK, HCLK, PCLK2 and PCLK1 configuration -----------------------------*/
	ErrorStatus HSEStartUpStatus;
    /* RCC system reset(for debug purpose) */
    RCC_DeInit();

    /* Enable HSE */
    RCC_HSEConfig( RCC_HSE_ON);

    /* Wait till HSE is ready */
    HSEStartUpStatus = RCC_WaitForHSEStartUp();

    if (HSEStartUpStatus == SUCCESS)
    {
        /* Enable Prefetch Buffer */
        FLASH_PrefetchBufferCmd( FLASH_PrefetchBuffer_Enable);

        /* Flash 2 wait state */
        FLASH_SetLatency( FLASH_Latency_2);

        /* HCLK = SYSCLK */
        RCC_HCLKConfig( RCC_SYSCLK_Div1);

        /* PCLK2 = HCLK */
        RCC_PCLK2Config( RCC_HCLK_Div1);

        /* PCLK1 = HCLK/2 */
        RCC_PCLK1Config( RCC_HCLK_Div2);

        /* PLLCLK = 8MHz * 9 = 72 MHz */
        RCC_PLLConfig(RCC_PLLSource_HSE_Div1, RCC_PLLMul_9);

        /* Enable PLL */
        RCC_PLLCmd( ENABLE);

        /* Wait till PLL is ready */
        while (RCC_GetFlagStatus(RCC_FLAG_PLLRDY) == RESET);

        /* Select PLL as system clock source */
        RCC_SYSCLKConfig( RCC_SYSCLKSource_PLLCLK);

        /* Wait till PLL is used as system clock source */
        while (RCC_GetSYSCLKSource() != 0x08);
    }
    else
    { /* If HSE fails to start-up, the application will have wrong clock configuration.
     User can add here some code to deal with this error */

        /* Go to infinite loop */
        while (1)
        {
        }
    }
}
void led_init(void)
{
	int i;
	GPIO_InitTypeDef GPIO_InitStructure;

	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA|RCC_APB2Periph_GPIOB, ENABLE);

	GPIO_InitStructure.GPIO_Pin = LED_RS485_GREEN|LED_RS485_RED;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(LED_PORT_RS485, &GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Pin = LED_ENCODER_GREEN|LED_ENCODER_RED;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(LED_PORT_ENCODER, &GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Pin = LED_CAN_GREEN|LED_CAN_RED;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(LED_PORT_CAN, &GPIO_InitStructure);

	for(i=0;i<(sizeof(led)/sizeof(led_t));++i)
	{
		led[i].mode = LED_OFF;
		led[i].timer = 0;
		led[i].time = 0;
		led_port[i].port->BSRR = led_port[i].pin;
	}
}
void led_flash(GPIO_TypeDef *port,uint16_t pin,uint16_t time)
{
	int i;
	for(i=0;i<(sizeof(led)/sizeof(led_t));++i)
	{
		if((led_port[i].port == port) && (led_port[i].pin == pin))
		{
			port->BRR = pin;
			led[i].time = time;
			led[i].timer = 0;
			led[i].mode = LED_FLASH;
		}
	}
}
void led_blink(GPIO_TypeDef *port,uint16_t pin,uint16_t time)
{
	int i;
	for(i=0;i<(sizeof(led)/sizeof(led_t));++i)
	{
		if((led_port[i].port == port) && (led_port[i].pin == pin))
		{
			if((led[i].time == time) && (led[i].mode == LED_BLINK)) break;
			led[i].time = time;
			led[i].timer = 0;
			led[i].mode = LED_BLINK;
		}
	}
}
void led_on(GPIO_TypeDef *port,uint16_t pin)
{
	int i;

	for(i=0;i<(sizeof(led)/sizeof(led_t));++i)
	{
		if((led_port[i].port == port) && (led_port[i].pin == pin))
		{
			if(led[i].mode == LED_ON) break;
			led[i].time = led[i].timer = 0;
			led[i].mode = LED_ON;
		}
	}
	port->BRR = pin;
}
void led_off(GPIO_TypeDef *port,uint16_t pin)
{
	int i;

	for(i=0;i<(sizeof(led)/sizeof(led_t));++i)
	{
		if((led_port[i].port == port) && (led_port[i].pin == pin))
		{
			if(led[i].mode == LED_OFF) break;
			led[i].time = led[i].timer = 0;
			led[i].mode = LED_OFF;
		}
	}
	port->BSRR = pin;
}
void leds_enc_off(void)
{
	led_off(LED_PORT_ENCODER,LED_ENCODER_RED);
	led_off(LED_PORT_ENCODER,LED_ENCODER_GREEN);
}
void led_rs485_green_blink(void)
{
	led_off(LED_PORT_RS485,LED_RS485_RED);
	led_blink(LED_PORT_RS485,LED_RS485_GREEN,50);
}
void led_rs485_red_blink(void)
{
	led_off(LED_PORT_RS485,LED_RS485_GREEN);
	led_blink(LED_PORT_RS485,LED_RS485_RED,150);
	rs485_init();				/* Переподнимаем нтерфейс связи с командоконтроллерами */
}
void led_enc_green_blink_can_tx(void)
{
	led_off(LED_PORT_ENCODER,LED_ENCODER_RED);
	led_blink(LED_PORT_ENCODER,LED_ENCODER_GREEN,50);
	can_transmit_encoders();
}
void led_enc_red_blink(void)
{
	led_off(LED_PORT_ENCODER,LED_ENCODER_GREEN);
	led_blink(LED_PORT_ENCODER,LED_ENCODER_RED,150);
	encoders_init();			/* Переподнимаем интерфейс с энкодерами */
}
void led_can_green_blink(void)
{
	led_off(LED_PORT_CAN,LED_CAN_RED);
	led_blink(LED_PORT_CAN,LED_CAN_GREEN,50);
}
void led_can_red_blink(void)
{
	led_off(LED_PORT_CAN,LED_CAN_GREEN);
	led_blink(LED_PORT_CAN,LED_CAN_RED,150);
}
void rele_init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;

	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA|RCC_APB2Periph_GPIOB, ENABLE);

	GPIO_InitStructure.GPIO_Pin = K1_PIN;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(K1_PORT, &GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Pin = K2_PIN;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(K2_PORT, &GPIO_InitStructure);


	GPIO_InitStructure.GPIO_Pin = K3_PIN;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(K3_PORT, &GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Pin = K4_PIN;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(K4_PORT, &GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Pin = K5_PIN;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(K5_PORT, &GPIO_InitStructure);

	int i;
	for(i=0;i<4;++i)
		zero[i].old = zero[i].new = ZERO_NO;
	RESET_FLAG(ZERO_DETECT_GAP);

	for(i=0;i<(sizeof(rele)/sizeof(rele_t));++i)
	{
		rele[i].mode = RELE_OFF;
		rele[i].timer = 0;
		rele[i].time = 0;
	}
	for(i=0;i<(sizeof(keys)/sizeof(key_t));++i)
	{
		keys[i].counter = keys[i].reference = keys[i].timer = keys[i].time = 0;
	}
}
void rele_on(rele_num_t rele_num,uint16_t time)
{
	rele[rele_num].mode = RELE_ON;
	rele[rele_num].time = time;
	rele[rele_num].timer = 0;
}
void rele_off(rele_num_t rele_num,uint16_t time)
{
	rele[rele_num].mode = RELE_OFF;
	rele[rele_num].time = time;
	rele[rele_num].timer = 0;
}
void discr_prepare(void)
{
	unsigned short change_flags;
	unsigned short flags;
	flags = data_filter_out.flags;
	change_flags = old_flags ^ flags;

	if(change_flags & ((1<<HOIST_ZERO)|(1<<SWING_ZERO)|(1<<CROWD_ZERO)))			/* Zero changed */
	{
		sig_send(ZERO_CHNG_SIG);
	}

	if(change_flags & (1<<HORN))				/* Horn changed */
	{
		if(flags & (1<<HORN))					/* Up */
		{
			sig_send(HORN_UP_SIG);
			keys[HORN_KEY].state = KEY_ON;
		}
		else									/* Down */
		{
			sig_send(HORN_DWN_SIG);
			keys[HORN_KEY].state = KEY_OFF;
		}
	}
	if(change_flags & (1<<ODK))					/* ODK changed */
	{
		if(flags & (1<<ODK))					/* Up */
		{
			sig_send(ODK_UP_SIG);
			keys[ODK_KEY].state = KEY_ON;
		}
		else									/* Down */
		{
			sig_send(ODK_DWN_SIG);
			keys[ODK_KEY].state = KEY_OFF;
		}
	}
	if(change_flags & (1<<SWITCH_PROG))			/* Switch prog changed */
	{
		switch(mode)
		{
			case JOB:
				if(flags & (1<<SWITCH_PROG))		/* If switch prog on */
					sig_send(KEY_PROG_ON);
				break;
			case ADJUST:
				if(!(flags & (1<<SWITCH_PROG)))		/* If switch prog off */
					sig_send(KEY_PROG_OFF);
				break;
			default:
				break;
		}
	}
	if(change_flags & ((1<<RL0)|(1<<RL1)|(1<<RL2)|(1<<RL3)|(1<<RL4)))			/* Relay K1-K5 changed */
	{
		(flags & (1<<RL0))? rele_on(K1,0):rele_off(K1,0);
		(flags & (1<<RL1))? rele_on(K2,0):rele_off(K2,0);
		(flags & (1<<RL2))? rele_on(K3,0):rele_off(K3,0);
		(flags & (1<<RL3))? rele_on(K4,0):rele_off(K4,0);
		(flags & (1<<RL4))? rele_on(K5,0):rele_off(K5,0);
	}
	old_flags = data_filter_out.flags;
}
void key_count(int i)
{
	if(keys[i].counter++ == 0)
	{
		keys[i].time = KEY_GATE;
		keys[i].timer = 0;
		keys[i].reference = 5;
		//LED_PORT_CAN->BSRR = LED_CAN_GREEN;
	}
	__enable_irq();
}
void horn_on(void)
{
	rele_on(K4,0);
	key_count(HORN_KEY);
}
void horn_off(void)
{
	rele_off(K4,0);
}
void odk_on(void)
{
	rele_on(K5,0);
	key_count(ODK_KEY);
}
void odk_off(void)
{
	rele_off(K5,0);
}
void horn_on_ajust(void)
{
	key_count(HORN_KEY);
	/* Start pressed timer */
}
void horn_off_ajust(void)
{
	/* Check pressed timer */
}
void odk_on_ajust(void)
{
	/* Start pressed timer */
	key_count(ODK_KEY);
}
void odk_off_ajust(void)
{
	/* Check pressed timer */
}
void zero_prepare(void)
{
	if((old_flags & ((1<<HOIST_ZERO)|(1<<SWING_ZERO)|(1<<CROWD_ZERO))) != ((1<<HOIST_ZERO)|(1<<SWING_ZERO)|(1<<CROWD_ZERO)))			/* at least one is at zero */
	{
		rele_off(K2,0);
	}
	else																		/* All in Zero */
	{
		rele_on(K2,500);
	}
}
void dinput_init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;

	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA|RCC_APB2Periph_GPIOC, ENABLE);

	GPIO_InitStructure.GPIO_Pin = DI_1_PIN;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPD;
	GPIO_Init(DI_1_PORT, &GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Pin = DI_2_PIN;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPD;
	GPIO_Init(DI_2_PORT, &GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Pin = DI_3_PIN;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPD;
	GPIO_Init(DI_3_PORT, &GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Pin = DI_4_PIN;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPD;
	GPIO_Init(DI_4_PORT, &GPIO_InitStructure);

}
void dinputs_prepare(void)
{
	int i;
	uint32_t DI_4_old_flag = TEST_FLAG(DI_4_ON);
	for(i=0;i<DI_NUMB;++i)
	{
		dinput_t *ptr_dinput = &dinput[i];
		ptr_dinput->buffer[1] = ptr_dinput->buffer[0];
		ptr_dinput->buffer[0] = (dinput_port[i].port->IDR & dinput_port[i].pin)? DI_OFF:DI_ON;
		if((ptr_dinput->buffer[1] == DI_ON) && (ptr_dinput->buffer[0] == DI_ON))
			SET_FLAG(DI_1_ON+i);
		if((ptr_dinput->buffer[1] == DI_OFF) && (ptr_dinput->buffer[0] == DI_OFF))
			RESET_FLAG(DI_1_ON+i);
	}
	switch(mode){
		case JOB:
			if (TEST_FLAG(DI_4_ON) && (DI_4_old_flag != TEST_FLAG(DI_4_ON)))
				sig_send(KEY_PROG_ON);
			break;
		case ADJUST:
			if(!TEST_FLAG(DI_4_ON) && (DI_4_old_flag != TEST_FLAG(DI_4_ON)))
				sig_send(KEY_PROG_OFF);
			break;
		default:
			break;

	}
}
char str[64];
void flash_init(void)
{
	FLASH_Unlock();										/* Unlock the Flash Program Erase controller */
	if(EE_Init() != FLASH_COMPLETE)						/* EEPROM Init */
	{/* Flash is Bad */
		fault |= (1<<EEPROM);
//		mode = FAULT;
		return;
	}
	return;
}
/* Init data to filter process */
void data_init(void)
{
	int i;
	for(i=0;i<DATA_BUFFER_SIZE;++i)
	{
		data_filter_in.storage[i].hoist=data_filter_in.storage[i].crowd=data_filter_in.storage[i].swing=data_filter_in.storage[i].extra=0;
		data_filter_in.storage[i].flags=0;
	}
	data_filter_in.in=0;
	old_flags = 0;
	RESET_FLAG(RS485_DATA_READY);
	RESET_FLAG(RS485_DATA_ERROR);
}
/* Save data from RS-485 to filter buffer */
void data_save(char *buffer)
{
	data_filter_in.storage[data_filter_in.in].hoist		=	((*buffer++)<<8);
	data_filter_in.storage[data_filter_in.in].hoist		+=	*buffer++;
	data_filter_in.storage[data_filter_in.in].swing		=	((*buffer++)<<8);
	data_filter_in.storage[data_filter_in.in].swing		+=	*buffer++;
	data_filter_in.storage[data_filter_in.in].crowd		=	((*buffer++)<<8);
	data_filter_in.storage[data_filter_in.in].crowd		+=	*buffer++;
	data_filter_in.storage[data_filter_in.in].extra		=	((*buffer++)<<8);
	data_filter_in.storage[data_filter_in.in].extra		+=	*buffer++;
	data_filter_in.storage[data_filter_in.in].flags		=	*buffer;
	++data_filter_in.in;
	data_filter_in.in = (data_filter_in.in<DATA_BUFFER_SIZE)? data_filter_in.in:0;
	filter_timer.timer = 0;
	SET_FLAG(RS485_DATA_READY);
}
void filter_process(data_in *in,data *out)
{
	struct
	{
		signed int 		hoist;
		signed int 		crowd;
		signed int 		swing;
		signed int 		extra;
		unsigned char 	flags;
	}value;
	data min,max;
	int i;

	if(TEST_FLAG(RS485_DATA_READY))
	{
		RESET_FLAG(RS485_DATA_READY);
		/* initial values */
		min.hoist = max.hoist = value.hoist = in->storage[0].hoist;
		min.crowd = max.crowd = value.crowd = in->storage[0].crowd;
		min.swing = max.swing = value.swing = in->storage[0].swing;
		min.extra = max.extra = value.extra = in->storage[0].extra;
		value.flags = in->storage[0].flags;

		for(i=1;i<DATA_BUFFER_SIZE;++i)
		{
			min.hoist = (min.hoist > in->storage[i].hoist)? in->storage[i].hoist:min.hoist;
			max.hoist = (max.hoist < in->storage[i].hoist)? in->storage[i].hoist:max.hoist;
			value.hoist += in->storage[i].hoist;
			min.crowd = (min.crowd > in->storage[i].crowd)? in->storage[i].crowd:min.crowd;
			max.crowd = (max.crowd < in->storage[i].crowd)? in->storage[i].crowd:max.crowd;
			value.crowd += in->storage[i].crowd;
			min.swing = (min.swing > in->storage[i].swing)? in->storage[i].swing:min.swing;
			max.swing = (max.swing < in->storage[i].swing)? in->storage[i].swing:max.swing;
			value.swing += in->storage[i].swing;
			min.extra = (min.extra > in->storage[i].extra)? in->storage[i].extra:min.extra;
			max.extra = (max.extra < in->storage[i].extra)? in->storage[i].extra:max.extra;
			value.extra += in->storage[i].extra;
			if(value.flags == in->storage[i].flags)
			{

			}
			else
			{

			}
		}
		out->hoist = (signed short)((value.hoist-min.hoist-max.hoist)/(DATA_BUFFER_SIZE-2));
		out->crowd = (signed short)((value.crowd-min.crowd-max.crowd)/(DATA_BUFFER_SIZE-2));
		out->swing = (signed short)((value.swing-min.swing-max.swing)/(DATA_BUFFER_SIZE-2));
		out->extra = (signed short)((value.extra-min.extra-max.extra)/(DATA_BUFFER_SIZE-2));
		out->flags = value.flags;

		pwm_timer.timer = 0;
//		SET_FLAG(PWM_PROCESS);
	}
	if(TEST_FLAG(RS485_DATA_ERROR))
	{
//		RESET_FLAG(RS485_DATA_ERROR);
		out->hoist = (signed short)(0);
		out->crowd = (signed short)(0);
		out->swing = (signed short)(0);
		out->extra = (signed short)(0);
		out->flags = 0x0F;

		pwm_timer.timer = 0;
//		SET_FLAG(PWM_PROCESS);
	}
	if(old_flags != out->flags)
		sig_send(DICR_CHANGED);
	sig_send(FILTER_COMPLETE_SIG);
}
/* Применить ограничения */
void borders_apply(void)
{
	data *ptrdata;
	encoder_t *ptrencoder[ENCODERS];
	border_t *ptrborders;
	int i;
	unsigned short coefficient_of_stretch;

	RESET_FLAG(LIMIT_HOIST);
	RESET_FLAG(LIMIT_CROWD);
	RESET_FLAG(LIMIT_STRETCH);
	RESET_FLAG(LIMIT_MAX);
	str_copy(data_screen.message,"\n\rMessage :");
	if(TEST_FLAG(DI_3_ON))					/* Если в режиме ход */
	{
		sig_send(BORDERS_COMPLETE_SIG);
		str_cat(data_screen.message," HOD");
		return;
	}
	if(!TEST_FLAG(PROTECTION_ON))			/* Если защиты отключены */
	{
		sig_send(BORDERS_COMPLETE_SIG);
		str_cat(data_screen.message," Protection off");
		return;
	}
	ptrdata = &data_filter_out;
	if(TEST_FLAG(ENCODER_1_ERROR) || TEST_FLAG(ENCODER_2_ERROR))
	{
		/* Контроль размотки */
//		ptrdata->hoist = ((!TEST_FLAG(DI_1_ON)) && (ptrdata->hoist > 0))? 0:ptrdata->hoist;
//		ptrdata->crowd = ((!TEST_FLAG(DI_2_ON)) && (ptrdata->crowd > 0))? 0:ptrdata->crowd;
		sig_send(BORDERS_COMPLETE_SIG);
		return;
	}
//	set_borders();
//	ptrdata = &data_filter_out;
	ptrencoder[ENCODER1] = &encoder[ENCODER1];
	ptrencoder[ENCODER2] = &encoder[ENCODER2];
	ptrborders = &borders;
	/* Set limits flags */
	if(TEST_FLAG(HOIST_ZERO_SET))
//		if(ptrencoder[ENCODER1]->relative <= 0)
		if(ptrencoder[ENCODER1]->length <= ptrborders->drive[ENCODER1][POINT3])
			SET_FLAG(LIMIT_HOIST);
	if(TEST_FLAG(CROWD_ZERO_SET))
//		if(ptrencoder[ENCODER2]->relative <= 0)
		if(ptrencoder[ENCODER2]->length <= ptrborders->drive[ENCODER2][POINT3])
			SET_FLAG(LIMIT_CROWD);
	if(TEST_FLAG(BORDERS_SET))
	{
		coefficient_of_stretch = 100;
		/* Изменение растяжки при приближении к блокам подъема */
		if(ptrencoder[ENCODER1]->length < BORDER_CHANGE_STRETCH_OF_HOIST) coefficient_of_stretch = COEFFICIENT_OF_STRETCH_OF_HOIST;
		/* Изменение растяжки при приближении к блокам тяги */
		if(ptrencoder[ENCODER2]->length < BORDER_CHANGE_STRETCH_OF_CROWD) coefficient_of_stretch = COEFFICIENT_OF_STRETCH_OF_CROWD;
		if((ptrencoder[ENCODER1]->length + ptrencoder[ENCODER2]->length) <= (signed short)((uint32_t)ptrborders->stretch[POINT3] * coefficient_of_stretch / 1000))
			SET_FLAG(LIMIT_STRETCH);
	}
	/* Hoist zone control */
	if(ptrdata->hoist < 0)
	{
		/* Ограничение ноля */
		if(TEST_FLAG(HOIST_ZERO_SET)) 					/* Если ноль установлен */
		{
/*			if(ptrencoder[ENCODER1]->relative <= 0)
			{
				ptrdata->hoist = 0;
			}*/
			for(i=POINTS;i>0;)
			{
				--i;
				if(ptrencoder[ENCODER1]->length > ptrborders->drive[ENCODER1][i]) /* Если не в зоне останова */
					break;															/* Ничего не меняем, выходим */
				else
				{
					ptrdata->hoist = (ptrdata->hoist < (signed short)(0-ptrborders->ref[i]))? (signed short)(0-ptrborders->ref[i]):ptrdata->hoist;	/* Иначе применяем ограничение задания */
					str_cat(data_screen.message," Hoist Zero :");
					sint2stringDEC4(data_screen.message,(signed int)i);
//					SET_FLAG(LIMIT_HOIST);
				}
			}
		}
		if(TEST_FLAG(BORDERS_SET)) 						/* Если границы установлены */
		{
			/* Ограничение растяжки */
 			for(i=POINTS;i>0;)
			{
				--i;
				if((ptrencoder[ENCODER1]->length + ptrencoder[ENCODER2]->length) > (signed short)((uint32_t)ptrborders->stretch[i] * coefficient_of_stretch / 1000))
					break;														/* Если не в зоне растяжки, ничего не меняем, выходим */
				else
 				{
					ptrdata->hoist = (ptrdata->hoist < (signed short)(0-ptrborders->ref[i]))? (signed short)(0-ptrborders->ref[i]):ptrdata->hoist;
					str_cat(data_screen.message," Hoist Stretch :");
					sint2stringDEC4(data_screen.message,i);
//					SET_FLAG(LIMIT_STRETCH);
				}
			}
		}
	}
	else
	{
#ifdef UNWIND
		/* Контроль размотки */
		ptrdata->hoist = (!TEST_FLAG(DI_1_ON))? 0:ptrdata->hoist;
		/* Ограничение максимальной длины канатов */
		if(TEST_FLAG(BORDERS_SET)) 						/* Если границы установлены */
		{
			for(i=POINTS;i>0;)
			{
				--i;
				if(1)//ptrencoder[ENCODER1]->relative < ptrborders->max[i])
					break;														/* Если не в зоне растяжки, ничего не меняем, выходим */
				else
				{
					ptrdata->hoist = (ptrdata->hoist > ptrborders->ref[i])? ptrborders->ref[i]:ptrdata->hoist;
					SET_FLAG(LIMIT_MAX);
				}
			}
		}
#else
	#warning "Размотка подъема выключена"
#endif /* UNWIND Размотка */
	}
	/* Crowd zone control */
	if(ptrdata->crowd < 0)
	{
		/* Ограничение ноля */
		if(TEST_FLAG(CROWD_ZERO_SET)) 					/* Если ноль установлен */
		{
/*			if(ptrencoder[ENCODER2]->relative <= 0)
			{
				ptrdata->crowd = 0;
			}*/
			for(i=POINTS;i>0;)
			{
				--i;
				if(ptrencoder[ENCODER2]->length > ptrborders->drive[ENCODER1][i]) /* Если не в зоне останова */
					break;															/* Ничего не меняем, выходим */
				else
				{
					ptrdata->crowd = (ptrdata->crowd < (signed short)(0-ptrborders->ref[i]))? (signed short)(0-ptrborders->ref[i]):ptrdata->crowd;	/* Иначе применяем ограничение задания */
					str_cat(data_screen.message," Crowd Zero :");
					sint2stringDEC4(data_screen.message,i);
					SET_FLAG(LIMIT_CROWD);
				}
			}
		}
		if(TEST_FLAG(BORDERS_SET)) 						/* Если границы установлены */
		{
			/* Ограничение растяжки */
			for(i=POINTS;i>=0;)
			{
				--i;
				if((ptrencoder[ENCODER1]->length + ptrencoder[ENCODER2]->length) > (signed short)((uint32_t)ptrborders->stretch[i] * coefficient_of_stretch / 1000))
					break;														/* Если не в зоне растяжки, ничего не меняем, выходим */
				else
				{
					ptrdata->crowd = (ptrdata->crowd < (signed short)(0-ptrborders->ref[i]))? (signed short)(0-ptrborders->ref[i]):ptrdata->crowd;
					str_cat(data_screen.message," Crowd Stretch :");
					sint2stringDEC4(data_screen.message,i);
					SET_FLAG(LIMIT_STRETCH);
				}
			}
		}
	}
	else
	{
#ifdef UNWIND
		/* Контроль размотки */
//		ptrdata->crowd = (!TEST_FLAG(DI_2_ON))? 0:ptrdata->crowd;
		/* Ограничение максимальной длины канатов */
		if(TEST_FLAG(BORDERS_SET)) 						/* Если границы установлены */
		{
			for(i=POINTS;i>=0;)
			{
				--i;
				if(1)//ptrencoder[ENCODER2]->relative < ptrborders->max[i])
					break;														/* Если не в зоне растяжки, ничего не меняем, выходим */
				else
				{
					ptrdata->crowd = (ptrdata->crowd > ptrborders->ref[i])? ptrborders->ref[i]:ptrdata->crowd;
					SET_FLAG(LIMIT_MAX);
				}
			}
		}
#else
	#warning "Размотка напора выключена"
#endif /* UNWIND Размотка */
	}
	sig_send(BORDERS_COMPLETE_SIG);
}
void filter_start(void)
{
	filter_process(&data_filter_in,&data_filter_out);		/* filter receiving dada */
}
void ajust_limiter(void)
{
	data *ptrdata;

	ptrdata = &data_filter_out;
	ptrdata->hoist = ptrdata->hoist/2;
	ptrdata->crowd = ptrdata->crowd/2;
	pwm_load();
}
void pwm_load(void)
{
	pwm_process(&data_filter_out);							/* Set PWM */
}
void GPIO_ToggleBits(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin)
{
	__disable_irq ();
	GPIOx->ODR ^= GPIO_Pin;
	__enable_irq ();
}
void set_zero_hoist(void)
{
	encoder[ENCODER1].zero_point = encoder[ENCODER1].absolute;
	if(EE_WriteVariable_32(HOIST_ZERO_FLASH_L,HOIST_ZERO_FLASH_M,(uint32_t)encoder[ENCODER1].zero_point) == FLASH_COMPLETE)
	{
		SET_FLAG(HOIST_ZERO_SET);
		rele_on(K4,0);
		timer_1s.timer = 0;
	}
}
void set_zero_crowd(void)
{
	encoder[ENCODER2].zero_point = encoder[ENCODER2].absolute;
	if(EE_WriteVariable_32(CROWD_ZERO_FLASH_L,CROWD_ZERO_FLASH_M,(uint32_t)encoder[ENCODER2].zero_point) == FLASH_COMPLETE)
	{
		SET_FLAG(CROWD_ZERO_SET);
		rele_on(K4,0);
		timer_1s.timer = 0;
	}
}
void set_stretch(void)
{
	if(TEST_FLAG(HOIST_ZERO_SET) && TEST_FLAG(CROWD_ZERO_SET))
	{
//		encoder[ENCODER1].stretch = encoder[ENCODER1].relative;
//		encoder[ENCODER2].stretch = encoder[ENCODER2].relative;
		encoder[ENCODER1].stretch = encoder[ENCODER1].length;
		encoder[ENCODER2].stretch = encoder[ENCODER2].length;
		if(EE_WriteVariable_32(HOIST_STRETCH_FLASH_L,HOIST_STRETCH_FLASH_M,(uint32_t)encoder[ENCODER1].stretch) == FLASH_COMPLETE)
			if(EE_WriteVariable_32(CROWD_STRETCH_FLASH_L,CROWD_STRETCH_FLASH_M,(uint32_t)encoder[ENCODER2].stretch) == FLASH_COMPLETE)
			{
				SET_FLAG(BORDERS_SET);
				rele_on(K4,0);
				timer_1s.timer = 0;
				set_borders();
			}
	}
//	GPIO_ResetBits(GPIOD,GPIO_Pin_8);
}
void console_rx_prepare(void)
{
	uint16_t rx_byte;
	rx_byte = USART_ReceiveData(COM1);
	switch(mode)
	{
	case  JOB:
		if(rx_byte == 'R')
			sig_send(RESET_SIG);
		if(rx_byte == 'A')
			//sig_send(ODK_5_UP_SIG);
			sig_send(KEY_PROG_ON);
		break;
	case ADJUST:
		if(rx_byte == 'R')
			//sig_send(ODK_5_UP_SIG);
			sig_send(KEY_PROG_OFF);
		if(rx_byte == '1')
			set_zero_hoist();
		if(rx_byte == '2')
			set_zero_crowd();
		if(rx_byte == 'S')
			set_stretch();
		if(rx_byte == 'E')
			sig_send(HORN_5_UP_SIG);
		break;
	case TEST:
		break;
	default:
		break;
	}

}
char asc_2_hex(char asc)
{
	char hex = 0;
	if((asc>='0') && (asc<='9'))
		hex = asc-'0';
	else if((asc>='A') && (asc<='F'))
		hex = asc-'7';
	else if((asc>='a') && (asc<='f'))
		hex = asc-'W';
	return hex;
}
const char hex2asc_table[] = {'0','1','2','3','4','5','6','7','8','9','A','B','C','D','E','F'};
char hex2asc(char hex)
{
	return hex2asc_table[hex&0x0F];
}
char dcon_address(char *str)
{
	char addr;
	addr = (asc_2_hex(*str) << 4 );
	addr |= asc_2_hex(*(str+1));
	return addr;
}
void dcon_rx_prepare(void)
{
	can_timer.timer = 0;
	switch(dcon.buffer[dcon.ndx++])
	{
	case '$':
		if(dcon_address(&dcon.buffer[dcon.ndx]) == DCON_ADDRESS)
		{
			dcon.ndx += 2;
			if((dcon.buffer[dcon.ndx++] == 'M') && (dcon.buffer[dcon.ndx] == '\r'))
			{
				char *from = (char*)dcon_name;
				char *to = &dcon.buffer[0];
				*to++ = '!'; 						/* Delimiter */
				to += 2;						/* Save address */
				while(*from)
					*to++ = *from++;			/* Copy name */
				*to = '\r';						/* End symbol */
				dcon.ndx = 0;
				RESET_FLAG(DCON_RX);
				/* Transmitter on */
				GPIO_SetBits(GPIOB, GPIO_Pin_8);
				/* Send first byte */
				USART_SendData(COM1, (uint16_t)dcon.buffer[dcon.ndx]);
				led_can_green_blink();
				can_timer.timer = 0;
			}
		}
		else
		{
			dcon.ndx = 0;
		}
		break;
	case '@':
		if(dcon_address(&dcon.buffer[dcon.ndx]) == DCON_ADDRESS)
		{
			dcon.ndx += 2;
			if(dcon.buffer[dcon.ndx] == '\r')
			{
				uint16_t reg = 0;
				/* Write DI 1-4 */
				reg |= (TEST_FLAG(DI_1_ON))? (1<<DI1_SET):0;
				reg |= (TEST_FLAG(DI_2_ON))? (1<<DI2_SET):0;
				reg |= (TEST_FLAG(DI_3_ON))? (1<<DI3_SET):0;
				reg |= (TEST_FLAG(DI_4_ON))? (1<<DI4_SET):0;
				/* Write JOB/AJUST */
				reg |= (mode == JOB)? (1<<JOB_AJUST):0;
				/* Write RS-485 Error */
				reg |= (TEST_FLAG(RS485_DATA_ERROR))? 	(1<<PULT_ERR):0;
				/* Write Encoders errors */
				reg |= (TEST_FLAG(ENCODER_1_ERROR))? 	(1<<ENC_1_ERR):0;
				reg |= (TEST_FLAG(ENCODER_2_ERROR))? 	(1<<ENC_2_ERR):0;
				/* Write limiters accept */
				reg |= (TEST_FLAG(LIMIT_HOIST))? 		(1<<STOP_HOIST):0;
				reg |= (TEST_FLAG(LIMIT_CROWD))? 		(1<<STOP_CROWD):0;
				reg |= (TEST_FLAG(LIMIT_STRETCH))? 		(1<<STOP_STRETCH):0;
				reg |= (TEST_FLAG(LIMIT_MAX))? 			(1<<STOP_MAX):0;
				/* Write borders set */
				reg |= (TEST_FLAG(HOIST_ZERO_SET))? 	(1<<HOIST_SET):0;
				reg |= (TEST_FLAG(CROWD_ZERO_SET))? 	(1<<CROWD_SET):0;
				reg |= (TEST_FLAG(BORDERS_SET))? 		(1<<BORDER_SET):0;
				char *to = &dcon.buffer[0];
				*to++ = '>'; 						/* Delimiter */
				*to++ = hex2asc(reg>>12);
				*to++ = hex2asc(reg>>8);
				*to++ = hex2asc(reg>>4);
				*to++ = hex2asc(reg);
				*to = '\r';							/* End symbol */
				dcon.ndx = 0;
				RESET_FLAG(DCON_RX);
				/* Transmitter on */
				GPIO_SetBits(GPIOB, GPIO_Pin_8);
				/* Send first byte */
				USART_SendData(COM1, (uint16_t)dcon.buffer[dcon.ndx]);
				led_can_green_blink();
				can_timer.timer = 0;
			}
		}
		else
		{
			dcon.ndx = 0;
		}
		break;
	case '~':
		if(dcon_address(&dcon.buffer[dcon.ndx]) == DCON_ADDRESS)
		{
			dcon.ndx += 2;
			if((dcon.buffer[dcon.ndx++] == '0') && (dcon.buffer[dcon.ndx] == '\r'))
			{
				char *to = &dcon.buffer[0];
				*to++ = '!'; 						/* Delimiter */
				to += 2;						/* Save address */
				*to++ = '0';*to++ = '0';
				*to = '\r';							/* End symbol */
				dcon.ndx = 0;
				RESET_FLAG(DCON_RX);
				/* Transmitter on */
				GPIO_SetBits(GPIOB, GPIO_Pin_8);
				/* Send first byte */
				USART_SendData(COM1, (uint16_t)dcon.buffer[dcon.ndx]);
				led_can_green_blink();
				can_timer.timer = 0;
			}
		}
		else
		{
			dcon.ndx = 0;
		}
		break;
	default:
		dcon.ndx = 0;
		break;
	}
}
void go_to_ajustment(void)
{
	if(TEST_FLAG(ENCODER_1_ERROR) || TEST_FLAG(ENCODER_2_ERROR))
	{
		sig_send(ODK_5_UP_SIG);
		sig_send(KEY_PROG_OFF);
		return;
	}
	rele_on(K4,0);
	timer_1s.timer = 0;
}
void go_to_job(void)
{
	if(TEST_FLAG(ENCODER_1_ERROR) || TEST_FLAG(ENCODER_2_ERROR))
	{
		return;
	}
	read_border_from_flash();			/*  Попробовать включить */
	rele_on(K4,0);
	timer_1s.timer = 0;
}
void erase_borders(void)
{
	EE_Format();
	flash_init();				/* Flash init like EEPROM */
	set_borders();

	encoder_t *ptr_encoder;

	ptr_encoder = &encoder[ENCODER1];
	ptr_encoder->absolute = ptr_encoder->relative = ptr_encoder->zero_point = 0;

	ptr_encoder = &encoder[ENCODER2];
	ptr_encoder->absolute = ptr_encoder->relative = ptr_encoder->zero_point = 0;

	encoders_timer.timer = 0;
	enc_err_count = 0;

	rele_on(K4,0);
	timer_1s.timer = 0;
}
