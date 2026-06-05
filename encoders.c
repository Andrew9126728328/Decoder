#include "decoder.h"
#define SSI_BITS	32//25
#define SSI_PORT		GPIOB
#define SSI_CLK_PIN		GPIO_Pin_3
#define SSI_DATA_1_PIN	GPIO_Pin_4
#define SSI_DATA_2_PIN	GPIO_Pin_5

ssi_t ssi;
encoder_t encoder[ENCODERS];

volatile timer	encoders_timer;
uint32_t enc_err_count;
border_t borders;
const signed short stop_zone_ref[] = 			{-45,0,45,75};			/* Параметры задания зоны остановки */
const unsigned short stop_zone_cable_hoist[] = 	{0,50,100,250};			/* Зона остановки подъема в нуле (сантимерты) */
const unsigned short stop_zone_cable_crowd[] = 	{0,50,100,250};			/* Зона остановки тяги в нуле (сантимерты) */
const unsigned short stop_zone_stretch[] = 		{10000,10050,10100,10300};	/* Зона остановки в растяжке (сотые доли процента общей длины канатов) */
const unsigned short stop_zone_max[] = 			{12329,12192,12055,11918};	/* Зона остановки в забросе (сотые доли процента общей длины канатов) */

void uint2stringHEX(char *,uint32_t);
void set_borders(void);
void encoders_init(void)
{
	GPIO_InitTypeDef 			GPIO_InitStructure;
	TIM_TimeBaseInitTypeDef  	TIM_TimeBaseStructure;

	/* Pemap JTAG */
	RCC->APB2ENR |= RCC_APB2ENR_AFIOEN;
	AFIO->MAPR |= AFIO_MAPR_SWJ_CFG_JTAGDISABLE;
	/* GPIO Encoder init */
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
	GPIO_InitStructure.GPIO_Pin = SSI_CLK_PIN;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOB, &GPIO_InitStructure);
	GPIO_SetBits(GPIOB,GPIO_Pin_3);

	GPIO_InitStructure.GPIO_Pin = SSI_DATA_1_PIN|SSI_DATA_2_PIN;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_Init(GPIOB, &GPIO_InitStructure);
	/* Init timer */
	/* Timer 2 init to encoder clock */
	TIM_DeInit(TIM2);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2 , ENABLE);
	TIM_TimeBaseStructInit(&TIM_TimeBaseStructure);

	TIM_TimeBaseStructure.TIM_Prescaler= (SystemCoreClock/1000000) - 1;			/* Timer #2 set 1 MHz Clock */
	TIM_TimeBaseStructure.TIM_ClockDivision=TIM_CKD_DIV1;
	TIM_TimeBaseStructure.TIM_CounterMode=TIM_CounterMode_Up;
	TIM_TimeBaseStructure.TIM_Period=(1000000/(SSI_BAUDRATE*2));				/* Set Baudrate */

	TIM_TimeBaseInit(TIM2, &TIM_TimeBaseStructure);
	TIM_ClearFlag(TIM2, TIM_FLAG_Update);
	TIM_ITConfig(TIM2,TIM_IT_Update,ENABLE);
	TIM_Cmd(TIM2, DISABLE);
	NVIC_EnableIRQ(TIM2_IRQn);

	encoder_t *ptr_encoder;

	ptr_encoder = &encoder[ENCODER1];
	ptr_encoder->absolute = ptr_encoder->relative = ptr_encoder->zero_point = 0;

	ptr_encoder = &encoder[ENCODER1];
	ptr_encoder->absolute = ptr_encoder->relative = ptr_encoder->zero_point = 0;

	encoders_timer.timer = 0;
	enc_err_count = 0;
}
uint16_t EE_ReadVariable_32(uint16_t VirtAddress_L,uint16_t VirtAddress_M,uint32_t *Data)
{
	uint16_t low,most,ret;
	__disable_irq (); // Запретить прерывания IRQ.
	if((!EE_ReadVariable(VirtAddress_L,&low)) && (!EE_ReadVariable(VirtAddress_M,&most)))
	{
		*Data = low | (most<<16);
		ret = 0;
	}
	else
	{
		ret = -1;
	}
	__enable_irq ();  // Разрешить прерывания IRQ.
	return ret;
}
uint16_t EE_WriteVariable_32(uint16_t VirtAddress_L,uint16_t VirtAddress_M,uint32_t Data)
{
	uint16_t Status_L = 0;
	uint16_t Status_M = 0;


	Status_L = EE_WriteVariable(VirtAddress_L,(uint16_t)Data);
	Status_M = EE_WriteVariable(VirtAddress_M,(uint16_t)(Data>>16));

	if((Status_L == FLASH_COMPLETE) && (Status_M == FLASH_COMPLETE))
	{
		return Status_L;
	}
	else
	{
		return !FLASH_COMPLETE;
	}
}
void read_border_from_flash(void)
{
	/* Read Zero Hoist from Flash */
	if(!EE_ReadVariable_32(HOIST_ZERO_FLASH_L,HOIST_ZERO_FLASH_M,(uint32_t*)&encoder[ENCODER1].zero_point))
		SET_FLAG(HOIST_ZERO_SET);										/* Data present */
	else
		RESET_FLAG(HOIST_ZERO_SET);										/* No data for zero point */

	/* Read Zero CROWD from Flash */
	if(!EE_ReadVariable_32(CROWD_ZERO_FLASH_L,CROWD_ZERO_FLASH_M,(uint32_t*)&encoder[ENCODER2].zero_point))
		SET_FLAG(CROWD_ZERO_SET);										/* Data present */
	else
		RESET_FLAG(CROWD_ZERO_SET);										/* No data for zero point */

	/* Read Boards from Flash */
	RESET_FLAG(BORDERS_SET);											/* No data for borders */
	if(!EE_ReadVariable_32(HOIST_STRETCH_FLASH_L,HOIST_STRETCH_FLASH_M,(uint32_t*)&encoder[ENCODER1].stretch))
	{																	/* Hoist data stretch present */
		if(!EE_ReadVariable_32(CROWD_STRETCH_FLASH_L,CROWD_STRETCH_FLASH_M,(uint32_t*)&encoder[ENCODER2].stretch))
																		/* Crowd data stretch present */
			SET_FLAG(BORDERS_SET);										/* Borders complete */
	}
}
void set_borders(void)
{
	border_t *ptrborders;
	int length;
	int i;

	read_border_from_flash();
	length = 0;
	if(TEST_FLAG(BORDERS_SET)) //return;
		length = encoder[ENCODER1].stretch + encoder[ENCODER2].stretch;
	ptrborders = &borders;
	ptrborders->ref = stop_zone_ref;
	for(i=0;i<POINTS;++i)
	{
		ptrborders->drive[ENCODER1][i] 	= stop_zone_cable_hoist[i];
		ptrborders->drive[ENCODER2][i] 	= stop_zone_cable_crowd[i];
		if(TEST_FLAG(BORDERS_SET)) ptrborders->stretch[i]	= length * stop_zone_stretch[i] / DIVIDER;
		if(TEST_FLAG(BORDERS_SET)) ptrborders->max[i] 		= length * stop_zone_max[i] / DIVIDER;
	}
}
void encoders_read(void)
{
	ssi.buffer[ENCODER1] = 0;
	ssi.buffer[ENCODER2] = 0;
	ssi.bit_count = 0;
	GPIOB->BSRR = SSI_CLK_PIN;		/* Set Clock Up */
//	RESET_FLAG(ENCODER_1_ERROR);
//	RESET_FLAG(ENCODER_2_ERROR);
	TIM_Cmd(TIM2, ENABLE);
}
void encoders_process(void)
{
	encoder_t *ptr_encoder;

	if(TEST_FLAG(NO_BOARD))
	{
		sig_send(NO_BOARD_SIG);
		return;
	}
	if(!TEST_FLAG(ENCODER_1_ERROR))
	{
		ptr_encoder = &encoder[ENCODER1];
		ptr_encoder->absolute = (ssi.buffer[ENCODER1]>>(SSI_BITS-ENC_BITS_TOT));
		ptr_encoder->absolute |= (ptr_encoder->absolute & (1<<(ENC_BITS_TOT-1)))? 0xfe000000 : 0;
#ifdef ENCODER_1_ROT_RVRS
		ptr_encoder->relative = ptr_encoder->zero_point - ptr_encoder->absolute;
#else
		ptr_encoder->relative = ptr_encoder->absolute - ptr_encoder->zero_point;
#endif
		ptr_encoder->length = encoder2length(ptr_encoder->relative);
	}
	if(!TEST_FLAG(ENCODER_2_ERROR))
	{
		ptr_encoder = &encoder[ENCODER2];
		ptr_encoder->absolute = (ssi.buffer[ENCODER2]>>(SSI_BITS-ENC_BITS_TOT));
		ptr_encoder->absolute |= (ptr_encoder->absolute & (1<<(ENC_BITS_TOT-1)))? 0xfe000000 : 0;
#ifdef ENCODER_2_ROT_RVRS
		ptr_encoder->relative = ptr_encoder->zero_point - ptr_encoder->absolute;
#else
		ptr_encoder->relative = ptr_encoder->absolute - ptr_encoder->zero_point;
#endif
		ptr_encoder->length = encoder2length(ptr_encoder->relative);
	}
	if(TEST_FLAG(ENCODER_1_ERROR) || TEST_FLAG(ENCODER_2_ERROR))
	{
		++enc_err_count;
		sig_send(ENCODERS_BAD);
	}
	else
		sig_send(ENCODERS_GOOD);

}
//***************************************************************************
//Timer interrupt
//***************************************************************************
void TIM2_IRQHandler(void)
{
	register ssi_t *ptr_ssi;
	ptr_ssi = &ssi;

	if ((TIM2->SR & TIM_IT_Update) && (TIM2->DIER & TIM_IT_Update))
	{
		TIM2->SR = (uint16_t)~TIM_IT_Update;
		if(ptr_ssi->bit_count >(SSI_BITS))
		{
			if(ptr_ssi->bit_count >(SSI_BITS+1))
			{
				TIM2->CR1 &= (uint16_t)(~((uint16_t)TIM_CR1_CEN));						/* Timer stop */
				/* Check for board */
				if((SSI_PORT->IDR & SSI_DATA_1_PIN) && (SSI_PORT->IDR & SSI_DATA_2_PIN))
				{
					GPIO_InitTypeDef 			GPIO_InitStructure;
					GPIO_InitStructure.GPIO_Pin = SSI_DATA_1_PIN|SSI_DATA_2_PIN;
					GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPD;
					GPIO_Init(GPIOB, &GPIO_InitStructure);
					char _delay = 5;
					while(--_delay);
					if(!(SSI_PORT->IDR & SSI_DATA_1_PIN) && !(SSI_PORT->IDR & SSI_DATA_2_PIN))
						SET_FLAG(NO_BOARD);
					else
						RESET_FLAG(NO_BOARD);

					GPIO_InitStructure.GPIO_Pin = SSI_DATA_1_PIN|SSI_DATA_2_PIN;
					GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
					GPIO_Init(GPIOB, &GPIO_InitStructure);
				}
				if((SSI_PORT->IDR & SSI_DATA_1_PIN))
					{
						SET_FLAG(ENCODER_1_ERROR);
					}
				else
					RESET_FLAG(ENCODER_1_ERROR);
				if((SSI_PORT->IDR & SSI_DATA_2_PIN))
					{
						SET_FLAG(ENCODER_2_ERROR);
					}
				else
					RESET_FLAG(ENCODER_2_ERROR);
				sig_send(ENCODERS_DATA_READY_SIG);
			}
			else
			{
				/* Data received */
				SSI_PORT->BSRR = SSI_CLK_PIN;											/* rising edge on clock port */
				++ptr_ssi->bit_count;
			}
		}
		else
		{
			if(SSI_PORT->IDR & SSI_CLK_PIN)
			{
				ptr_ssi->buffer[ENCODER1] <<= 1;
				ptr_ssi->buffer[ENCODER2] <<= 1;
				if(!(SSI_PORT->IDR & SSI_DATA_1_PIN))
					ptr_ssi->buffer[ENCODER1] |= 1;
				if(!(SSI_PORT->IDR & SSI_DATA_2_PIN))
					ptr_ssi->buffer[ENCODER2] |= 1;
				SSI_PORT->BRR = SSI_CLK_PIN;						/* falling edge on clock port */
			}
			else
			{
				SSI_PORT->BSRR = SSI_CLK_PIN;					/* rising edge on clock port */
				++ptr_ssi->bit_count;
			}
		}
	}
}
signed int encoder2length(signed int encoder_val)
{
	int64_t length = (int64_t)encoder_val;
	length *= (REEL_DIAMETER * PI_100000);
	length /= (GEER_2_100*ENC_CNT_PER_REV);
	length /= (10*100000/100);
//	length *= (REEL_CIRCLE*10);
//	length /= (GEER_2_100*ENC_CNT_PER_REV);
	return (signed int)length;
}
