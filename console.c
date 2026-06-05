#include "decoder.h"
/****************Defines******************/

/****************Variables****************/
typedef struct
{
	unsigned int in;
	unsigned int out;
	char *oueue[CON_QUEUE_SIZE];
} _con;
static _con con;
screen				data_screen;
uint16_t			COM1_mode;
dcon_buffer_t dcon;
static const char clrscreen[]	="\33[37m]\033[2J\033[;H";
static const char welcome[] 	= "****************\n\r* RB Decoder\n\r* JSC Robitex\n\r* Welcome!\n\r* ";
static const char *dinputs_str[DI_NUMB] = {"\n\rDI 1:","\n\rDI 2:","\n\rDI 3:","\n\rDI 4:"};

#if ((REF_INTERFACE == IF_CAN) || (IDS_INTERFACE == IF_CAN))
	const char proj_version[]	=	"ver.3.1.1 CAN";
#else
	const char proj_version[]	=	"ver.3.1.0 RS-485";
#endif
const char proj_date[]		= 	__DATE__;
const char proj_time[]		=	__TIME__;
const char dcon_name[]		=	"I7051";
//static char *test;
/****************Funtions*****************/
void print_screen_ref(void);
void print_screen_discr(void);
void print_screen_to_console(void);
void console_queue_clear(void);
void str_copy(char *,char *);
void str_cat(char *,char *);
void control2string(char *,signed short);
void uint2stringHEX(char *,uint32_t);
void uint2stringDEC4(char *,uint32_t);
//void sint2stringDEC4(char *,signed int);

void console_queue_clear(void)
{
	/* Init Queue */
	con.in = con.out = 0;
}
void console_init(void)
{
	COM1_mode = COM1_CON_MODE;
	/* Init Console USART */
	USART_InitTypeDef USART_InitStructure;
	GPIO_InitTypeDef GPIO_InitStructure;

	USART_DeInit(COM1);
	/* Enable CON_PORT and GPIOA clock */
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1 | RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOB, ENABLE);

	/* Configure BOOT 1 as input floating */
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
	GPIO_Init(GPIOB, &GPIO_InitStructure);

	/* Configure the GPIOs */
	/* Configure USART1 Tx (PA.09) as alternate function push-pull */
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);

	/* Configure CON_PORT Rx (PA.10) as input floating */
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_Init(GPIOA, &GPIO_InitStructure);

	/* CON_PORT configured as follow:
	        - BaudRate = CON_BAUDRATE baud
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
	USART_InitStructure.USART_BaudRate = CON_BAUDRATE;
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;
	USART_InitStructure.USART_StopBits = USART_StopBits_1;
	USART_InitStructure.USART_Parity = USART_Parity_No;
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;

	USART_Init(COM1, &USART_InitStructure);

	/* Enable CON_PORT */
	USART_Cmd(COM1, ENABLE);

	/* Init Queue */
	console_queue_clear();
	console_print((char*)clrscreen);
	console_print((char*)welcome);
	console_print((char*)proj_version);console_print((char*)"\t");
	console_print((char*)proj_date);console_print((char*)"\t");console_print((char*)proj_time);
    print_timer.timer = 0;
    RESET_FLAG(PRINT_GAP); //print_timer.flag = 0;
}
void dcon_init(void)
{
	COM1_mode = COM1_DCON_MODE;
	SET_FLAG(DCON_RX);
	USART_InitTypeDef USART_InitStructure;
	GPIO_InitTypeDef GPIO_InitStructure;
	/* Disable CON_PORT */
	USART_Cmd(COM1, DISABLE);
	USART_DeInit(COM1);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);
	/*Enable or disable APB2 peripheral clock */
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB|RCC_APB2Periph_AFIO, ENABLE);

	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
	GPIO_Init(GPIOB, &GPIO_InitStructure);
	GPIO_ResetBits(GPIOB, GPIO_Pin_8);

	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
	GPIO_Init(GPIOB, &GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_7;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
	GPIO_Init(GPIOB, &GPIO_InitStructure);

	/*Configure peripheral I/O remapping */
	GPIO_PinRemapConfig(GPIO_Remap_USART1, ENABLE);

	USART_InitStructure.USART_BaudRate = DCON_BAUDRATE;
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;
	USART_InitStructure.USART_StopBits = USART_StopBits_1;
	USART_InitStructure.USART_Parity = USART_Parity_No;
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;

	USART_Init(COM1, &USART_InitStructure);
	/* Enable CON_PORT */
	USART_Cmd(COM1, ENABLE);
	uint16_t ii;
	dcon.ndx = 0;
	for(ii = 0;ii<DCON_BUFFER_SIZE;++ii)
	{
		dcon.buffer[ii] = 0;
	}
}
void com1_process(void)
{
	_con *ptr_con;
	ptr_con = &con;

	if (USART_GetFlagStatus(COM1, USART_FLAG_TC) != RESET)		/* UATR Transmission Next Byte */
	{
		//USART_ClearFlag(COM1, USART_FLAG_TXE);
		switch(COM1_mode)
		{
		case COM1_CON_MODE:
			if(ptr_con->in != ptr_con->out)									/* Console Queue Not Empty */
			{
				if(*ptr_con->oueue[ptr_con->out] != '\0')						/* String Not Transmitted */
				{
					USART_SendData(COM1, *ptr_con->oueue[ptr_con->out]++);/* Send Next Byte */
				}
				else
				{
					++ptr_con->out;
					ptr_con->out = (ptr_con->out < CON_QUEUE_SIZE)? ptr_con->out:0;
				}
			}
			else
			{
#if (IDS_INTERFACE == IF_DCON)
				if(!(GPIOB->IDR & GPIO_Pin_2))
					dcon_init();
#endif
			}
			break;
		case COM1_DCON_MODE:
			if(TEST_FLAG(DCON_RX))
				break;
			if(dcon.buffer[dcon.ndx] == '\r')
			{
				dcon.ndx = 0;
				SET_FLAG(DCON_RX);
				/*  Close Tx,  */
				GPIO_ResetBits(GPIOB, GPIO_Pin_8);
			}
			else
			{
				/* Send next byte */
				USART_SendData(COM1, (uint16_t)dcon.buffer[++dcon.ndx]);
			}
			break;
		}
	}
	if (USART_GetFlagStatus(COM1, USART_FLAG_RXNE) != RESET)		/* UATR Received Next Byte */
	{
		USART_ClearFlag(COM1, USART_FLAG_RXNE);
		switch(COM1_mode)
		{
		case COM1_CON_MODE:
			sig_send(CONSOLE_RX_SIG);
			break;
		case COM1_DCON_MODE:
			if(TEST_FLAG(DCON_RX))
			{
				if(dcon.ndx >= DCON_BUFFER_SIZE)
					dcon.ndx = 0;
				dcon.buffer[dcon.ndx] = (char)(USART_ReceiveData(COM1) & 0x00ff);
				if(dcon.buffer[dcon.ndx++] == '\r')
				{
					dcon.ndx = 0;
					sig_send(DCON_RX_SIG);
				}
			}
			break;
		}
	}
}
void console_print(char *string)
{
	_con *ptr_con;
	ptr_con = &con;

	ptr_con->oueue[ptr_con->in] = string;
	++ptr_con->in;
	ptr_con->in = (ptr_con->in < CON_QUEUE_SIZE)? ptr_con->in:0;
}
void print_screen_job(void)
{
	console_print(NEW_PAGE);
	console_print("**  JOB **");
/* Задание */
	print_screen_ref();
/* Дискреты */
	print_screen_discr();
/* Энкодеры */
	console_print("\n\rENCODER 1 Abs : ");
	*data_screen.encoder1 ='\0';
	sint2stringDEC4(data_screen.encoder1,encoder[ENCODER1].absolute);
	str_cat(data_screen.encoder1," Rel :");
	sint2stringDEC4(data_screen.encoder1,encoder[ENCODER1].relative);
	str_cat(data_screen.encoder1," Length :");
	sint32_2_stringDEC4(data_screen.encoder1,encoder[ENCODER1].length);
	str_cat(data_screen.encoder1," Str : ");
	sint2stringDEC4(data_screen.encoder1,borders.stretch[3]);//encoder[ENCODER1].stretch);
	console_print(data_screen.encoder1);
	if(TEST_FLAG(ENCODER_1_ERROR))
		console_print(" ERROR");

	console_print("\n\rENCODER 2 Abs : ");
	*data_screen.encoder2 ='\0';
	sint2stringDEC4(data_screen.encoder2,encoder[ENCODER2].absolute);
	str_cat(data_screen.encoder2," Rel :");
	sint2stringDEC4(data_screen.encoder2,encoder[ENCODER2].relative);
	str_cat(data_screen.encoder2," Length :");
	sint32_2_stringDEC4(data_screen.encoder2,encoder[ENCODER2].length);
	str_cat(data_screen.encoder2," Str : ");
	sint2stringDEC4(data_screen.encoder2,encoder[ENCODER2].stretch);
	console_print(data_screen.encoder2);
	if(TEST_FLAG(ENCODER_2_ERROR))
		console_print(" ERROR");
	int i;
	for(i=0;i<DI_NUMB;++i)
	{
		console_print((char*)dinputs_str[i]);
		console_print((TEST_FLAG(DI_1_ON+i))? "ON":"OFF");
	}
	console_print(data_screen.message);
}
extern uint32_t addr_func;
void print_screen_ajust(void)
{
	console_print(NEW_PAGE);
	console_print("**  AJUSTMENT **");
	/* Задание */
	print_screen_ref();
	/* Дискреты */
	print_screen_discr();
	/* Энкодеры */
	str_copy(data_screen.encoder1,"\n\rENCODER 1 a:");
	str_copy(data_screen.encoder2,"\n\rENCODER 2 a:");

	sint2stringDEC4(data_screen.encoder1,encoder[ENCODER1].absolute);
	str_cat(data_screen.encoder1," r:");
	sint2stringDEC4(data_screen.encoder1,encoder[ENCODER1].relative);
	str_cat(data_screen.encoder1," z:");
	if(TEST_FLAG(HOIST_ZERO_SET))
		sint2stringDEC4(data_screen.encoder1,encoder[ENCODER1].zero_point);
	else
		str_cat(data_screen.encoder1,"ZERO NOT");

	sint2stringDEC4(data_screen.encoder2,encoder[ENCODER2].absolute);
	str_cat(data_screen.encoder2," r:");
	sint2stringDEC4(data_screen.encoder2,encoder[ENCODER2].relative);
	str_cat(data_screen.encoder2," z:");
	if(TEST_FLAG(CROWD_ZERO_SET))
		sint2stringDEC4(data_screen.encoder2,encoder[ENCODER2].zero_point);
	else
		str_cat(data_screen.encoder2,"ZERO NOT");

	str_cat(data_screen.encoder1," s:");
	str_cat(data_screen.encoder2," s:");
	if(TEST_FLAG(BORDERS_SET))
	{
		sint2stringDEC4(data_screen.encoder1,encoder[ENCODER1].stretch);
		sint2stringDEC4(data_screen.encoder2,encoder[ENCODER2].stretch);
	}
	else
	{
		str_cat(data_screen.encoder1,"BORDER NOT");
		str_cat(data_screen.encoder2,"BORDER NOT");
	}
	/* Печатаем */
	print_screen_to_console();
}
void print_screen_ref(void)
{
	volatile data *out;
	out = &data_filter_out;

	console_print("\n\rHOIST: ");
	*data_screen.hoist = '\0';
	control2string(data_screen.hoist,out->hoist);
	if(out->flags & (1<<HOIST_ZERO))
		str_cat(data_screen.hoist,ZERO);
	console_print(data_screen.hoist);

	console_print("\n\rCROWD: ");
	*data_screen.crowd = '\0';
	control2string(data_screen.crowd,out->crowd);
	if(out->flags & (1<<CROWD_ZERO))
		str_cat(data_screen.crowd,ZERO);
	console_print(data_screen.crowd);

	console_print("\n\rSWING: ");
	*data_screen.swing = '\0';
	control2string(data_screen.swing,out->swing);
	if(out->flags & (1<<SWING_ZERO))
		str_cat(data_screen.swing,ZERO);
	console_print(data_screen.swing);

	console_print("\n\rEXTRA: ");
	*data_screen.extra = '\0';
	control2string(data_screen.extra,out->extra);
	if(out->flags & (1<<EXTRA_ZERO))
		str_cat(data_screen.extra,ZERO);
	console_print(data_screen.extra);
}
void print_screen_discr(void)
{
	volatile data *out;
	out = &data_filter_out;
	/* Дискреты */
	console_print("\n\rHORN:  ");
	if(out->flags & (1<<HORN))
		console_print("ON");
	else
		console_print("OFF");

	console_print("\tODK: ");
	if(out->flags & (1<<ODK))
		console_print("ON");
	else
		console_print("OFF");
}
void print_screen_to_console(void)
{
	/* Печатаем */
	console_print(data_screen.encoder1);
	console_print(data_screen.encoder2);
}
void str_copy(char *to,char *from)
{
	while(*from)
		*to++ = *from++;
	*to = '\0';
}
void str_cat(char *to,char *from)
{
	while(*to)			/* Position on '\0' */
		++to;
	str_copy(to,from);
}
void control2string(char *to,signed short control)
{
	while(*to)			/* Position on '\0' */
		++to;
	if(control <0)
	{
		*to++ = '-';
		control ^= 0xffff;		/* Take a Module */
		++control;
	}
	else
		*to++ = '+';
	/* Make a String */
	*to++ =  control/100 +'0'; control %=100;
	*to++ =  control/10 +'0';
	*to++ =  control%10 +'0';
	*to = '\0';
}
const char ascii[] = {'0','1','2','3','4','5','6','7','8','9','A','B','C','D','E','F'};
void uint2stringHEX(char *to,uint32_t value)
{
	union{ char chr[4];uint32_t uint32; } ptr;
	ptr.uint32 = value;
	int i;

	while(*to)			/* Position on '\0' */
		++to;
	for(i=3;i>=0;--i)
	{
		*to++ = ascii[(ptr.chr[i]&0xF0)>>4];
		*to++ = ascii[(ptr.chr[i]&0x0F)];
	}
	*to = '\0';
}
void uint2stringDEC4(char *to,uint32_t value)
{
	value &= 0x1ffffff;
	while(*to)			/* Position on '\0' */
		++to;

	*to++ =  value/10000000 +'0'; 		value %=10000000;
	*to++ =  value/1000000 +'0'; 		value %=1000000;
	*to++ =  value/100000 +'0'; 		value %=100000;
	*to++ =  value/10000 +'0'; 			value %=10000;
	*to++ =  value/1000 +'0'; 			value %=1000;
	*to++ =  value/100 +'0'; 			value %=100;
	*to++ =  value/10 +'0';
	*to++ =  value%10 +'0';
	*to = '\0';
}
void sint2stringDEC4(char *to,signed int value)
{
	value &= 0x1ffffff;
	while(*to)			/* Position on '\0' */
		++to;
	if(value & (1<<24))
	{
		*to++ = '-';
		value ^= 0x1ffffff;		/* Take a Module */
		++value;
	}
	else
		*to++ = '+';

	*to++ =  value/10000000 +'0'; 		value %=10000000;
	*to++ =  value/1000000 +'0'; 		value %=1000000;
	*to++ =  value/100000 +'0'; 		value %=100000;
	*to++ =  value/10000 +'0'; 			value %=10000;
	*to++ =  value/1000 +'0'; 			value %=1000;
	*to++ =  value/100 +'0'; 			value %=100;
	*to++ =  value/10 +'0';
	*to++ =  value%10 +'0';
	*to = '\0';
}
void sint32_2_stringDEC4(char *to,signed int value)
{
	while(*to)			/* Position on '\0' */
		++to;
	if(value & (1<<31))
	{
		*to++ = '-';
		value ^= 0xffffffff;		/* Take a Module */
		++value;
	}
	else
		*to++ = '+';
/*	*to++ =  value/1000000000 +'0'; 	value %=1000000000;
	*to++ =  value/100000000 +'0'; 		value %=100000000;
	*to++ =  value/10000000 +'0'; 		value %=10000000;
	*to++ =  value/1000000 +'0'; 		value %=1000000;
	*to++ =  value/100000 +'0'; 		value %=100000;
*/	*to++ =  value/10000 +'0'; 			value %=10000;
	*to++ =  value/1000 +'0'; 			value %=1000;
	*to++ =  value/100 +'0'; 			value %=100;
	*to++ =  value/10 +'0';
	*to++ =  value%10 +'0';
	*to = '\0';
}
