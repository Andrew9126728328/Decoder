#include "decoder.h"

/****************Defines******************/
#define RS_485_BAUDRATE		38400UL
#define RS_485_PORT			USART2
#define RS_485_BUFFER_SIZE	10
#define RS_485_BREAK_TIME	16
/****************Variables****************/
static char 			rx_buffer[RS_485_BUFFER_SIZE];
rs485_t 				rs485;
volatile timer rs485_timer;
/****************Funtions*****************/
char check_crc(char *,unsigned int);
void rs485_init(void)
{
	//GPIO_SetBits(GPIOD,GPIO_Pin_3);
	/* Init RS-485 USART */
	USART_InitTypeDef USART_InitStructure;
	GPIO_InitTypeDef GPIO_InitStructure;
	NVIC_InitTypeDef  NVIC_InitStructure;
	TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;

	/* Init Rx Buffer */
	rs485_timer.timer = 0;
	rs485.in = 0;
	rs485.buffer = rx_buffer;
	RESET_FLAG(RS485_GAP);

	USART_DeInit(RS_485_PORT);
	/* Enable RS-485 and GPIOA clock */
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);

	/* Configure the GPIOs */
	/* Configure USART2 TxEn (PA.01) as alternate function push-pull */
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	/* Transmit Disable */
	GPIO_ResetBits(GPIOA,GPIO_Pin_1);

	/* Configure USART2 Tx (PA.02) as alternate function push-pull */
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);

	/* Configure USART2 Rx (PA.03) as input floating */
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
	GPIO_Init(GPIOA, &GPIO_InitStructure);

	/* RS-485_PORT configured as follow:
	        - BaudRate = RS_485_BAUDRATE baud
	        - Word Length = 8 Bits
	        - One Stop Bit
	        - No parity
	        - Hardware flow control disabled (RTS and CTS signals)
	        - Receive and transmit enabled
	        - USART Clock disabled
	        - USART CPOL: Clock is active low
	        - USART CPHA: Data is captured on the middle
	        - USART LastBit: The clock pulse of the last data bit is not output to
	                         the SCLK pin
	*/
	USART_InitStructure.USART_BaudRate = RS_485_BAUDRATE;
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;
	USART_InitStructure.USART_StopBits = USART_StopBits_1;
	USART_InitStructure.USART_Parity = USART_Parity_No;
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;

	USART_Init(RS_485_PORT, &USART_InitStructure);

	/* Enable CON_PORT */
	USART_Cmd(RS_485_PORT, ENABLE);

	/* Timer 4 init to detect rs-485 break */
	TIM_DeInit(TIM4);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM4 , ENABLE);
	TIM_TimeBaseStructInit(&TIM_TimeBaseStructure);

    //25 us setup
    TIM_TimeBaseStructure.TIM_Prescaler= 71;					/* Timer #4 set 1 MHz Clock */
    TIM_TimeBaseStructure.TIM_ClockDivision=TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_CounterMode=TIM_CounterMode_Up;
    TIM_TimeBaseStructure.TIM_Period=25;						/* Every 25 us */

    TIM_TimeBaseInit(TIM4, &TIM_TimeBaseStructure);
    TIM_ClearFlag(TIM4, TIM_FLAG_Update);
    TIM_ITConfig(TIM4,TIM_IT_Update,ENABLE);
    TIM_Cmd(TIM4, DISABLE);


   // NVIC_PriorityGroupConfig(NVIC_PriorityGroup_0);
    NVIC_InitStructure.NVIC_IRQChannel = TIM4_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    TIM_ITConfig(TIM4,TIM_IT_Update,ENABLE);
//    GPIO_ResetBits(GPIOD,GPIO_Pin_3);
}
void rs485_process(void)
{
	if (USART_GetFlagStatus(RS_485_PORT, USART_FLAG_RXNE) != RESET)		/* UATR Received Next Byte */
	{
		//GPIOB->BRR = GPIO_Pin_14;
		USART_ClearITPendingBit(RS_485_PORT, USART_FLAG_RXNE);
		rs485.buffer[rs485.in++] = USART_ReceiveData(RS_485_PORT);
		rs485_timer.timer = 0;												/* Reset Break Timer */
		RESET_FLAG(RS485_GAP);
		TIM_Cmd(TIM4, ENABLE);
		//GPIOB->BSRR = GPIO_Pin_14;
	}
	if (USART_GetFlagStatus(RS_485_PORT, USART_FLAG_TXE) != RESET)		/* UATR Transmission Next Byte */
	{
		USART_ClearITPendingBit(RS_485_PORT, USART_FLAG_TXE);
	}
	if(TEST_FLAG(RS485_GAP))														/* UATR Received Full Telegram */
	{
		RESET_FLAG(RS485_GAP);
		if(rs485.in == RS_485_BUFFER_SIZE)
		{
			if(check_crc(rs485.buffer,rs485.in))
			{
				sig_send(RX485_RX_SIG);
				sig_send(RX485_RX_GOOD);
				RESET_FLAG(RS485_DATA_ERROR);
			}
		}
		rs485.in = 0;
	}
	else
	{

	}
}
//***************************************************************************
// Check CRC
//***************************************************************************
char check_crc(char *buffer,unsigned int number)
{
	unsigned int i=0;
	char crc=1;
	while(i<(number-1))
	{
		crc+=buffer[i++];
	}
	return (crc==buffer[i]);
}
//***************************************************************************
//Timer interrupt
//***************************************************************************
void TIM4_IRQHandler(void)
{
	TIM4->SR = (uint16_t)~TIM_IT_Update;

	if((rs485_timer.timer >= RS_485_BREAK_TIME) || (rs485.in >= RS_485_BUFFER_SIZE))
	{
		SET_FLAG(RS485_GAP);
		TIM_Cmd(TIM4, DISABLE);
	}
	else
	{
		++rs485_timer.timer;
	}
}
void rs485_data_save(void)
{
	data_save(rs485.buffer);
	sig_send(FILTER_START_SIG);
}
