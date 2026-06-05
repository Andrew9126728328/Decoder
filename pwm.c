#include "decoder.h"

#define PWM_SCALE		3000
#define PWM_FREQ		8000
#define PWM_OFFSET		(-30)

volatile timer		pwm_timer,print_timer;
//screen				data_screen;
volatile data pwm_data;

void limiter(signed short*,unsigned short);

void pwm_init(void)
{
	TIM_DeInit(TIM3);
	// Подаем тактовую частоту на таймер и порты A и B
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA|RCC_APB2Periph_GPIOB, ENABLE);

	// Конфигурация порта A
	GPIO_InitTypeDef GPIO_Config;
	// Пины 6, 7
	GPIO_Config.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_7;
	// Альтернативная функция (в нашем случае - выход таймера), Push-Pull
	GPIO_Config.GPIO_Mode = GPIO_Mode_AF_PP;
	// Частота - 50 MHz
	GPIO_Config.GPIO_Speed = GPIO_Speed_50MHz;

	// Инициализируем порт A этой конфигурацией
	GPIO_Init(GPIOA, &GPIO_Config);

	// Конфигурация порта B
	// Пин 0
	GPIO_Config.GPIO_Pin = GPIO_Pin_0;
	// Альтернативная функция (в нашем случае - выход таймера), Push-Pull
	GPIO_Config.GPIO_Mode = GPIO_Mode_AF_PP;
	// Частота - 50 MHz
	GPIO_Config.GPIO_Speed = GPIO_Speed_50MHz;

	// Инициализируем порт B этой конфигурацией
	GPIO_Init(GPIOB, &GPIO_Config);

	// Конфигурация таймера
	TIM_TimeBaseInitTypeDef TIM_BaseConfig;
	// Конфигурация выхода таймера
	TIM_OCInitTypeDef TIM_OCConfig;

    // Запускаем таймер на тактовой частоте в 22500000 kHz
    TIM_BaseConfig.TIM_Prescaler = (uint16_t) (SystemCoreClock / (PWM_FREQ*PWM_SCALE)) - 1;
    // Период - 3000 тактов => 22500000/3000 = 7.5 kHz
    TIM_BaseConfig.TIM_Period = PWM_SCALE-1;
    TIM_BaseConfig.TIM_ClockDivision = 0;
    // Отсчет от нуля до TIM_Period
    TIM_BaseConfig.TIM_CounterMode = TIM_CounterMode_Up;

    // Инициализируем таймер №3
    TIM_TimeBaseInit(TIM3, &TIM_BaseConfig);

    // Конфигурируем выход 1 таймера №3, режим - PWM1
    TIM_OCConfig.TIM_OCMode = TIM_OCMode_PWM1;
    // Собственно - выход включен
    TIM_OCConfig.TIM_OutputState = TIM_OutputState_Enable;
    // Пульс длинной 1500 тактов => 1500/3000 = 50%
    TIM_OCConfig.TIM_Pulse = 1499;
    // Полярность => пульс - это ноль (0 V)
    TIM_OCConfig.TIM_OCPolarity = TIM_OCPolarity_Low;

    // Инициализируем первый выход таймера №3
    TIM_OC1Init(TIM3, &TIM_OCConfig);

    // Конфигурируем выход 2 таймера №3, режим - PWM1
    TIM_OCConfig.TIM_OCMode = TIM_OCMode_PWM1;
    // Собственно - выход включен
    TIM_OCConfig.TIM_OutputState = TIM_OutputState_Enable;
    // Пульс длинной 1500 тактов => 1500/3000 = 50%
    TIM_OCConfig.TIM_Pulse = 1499;
    // Полярность => пульс - это ноль (0 V)
    TIM_OCConfig.TIM_OCPolarity = TIM_OCPolarity_Low;

    // Инициализируем второй выход таймера №3
    TIM_OC2Init(TIM3, &TIM_OCConfig);

    // Конфигурируем выход 3 таймера №3, режим - PWM1
    TIM_OCConfig.TIM_OCMode = TIM_OCMode_PWM1;
    // Собственно - выход включен
    TIM_OCConfig.TIM_OutputState = TIM_OutputState_Enable;
    // Пульс длинной 1500 тактов => 1500/3000 = 50%
    TIM_OCConfig.TIM_Pulse = 1499;
    // Полярность => пульс - это ноль (0 V)
    TIM_OCConfig.TIM_OCPolarity = TIM_OCPolarity_Low;

    // Инициализируем третий выход таймера №3
    TIM_OC3Init(TIM3, &TIM_OCConfig);

    // Включаем таймер
    TIM_OC1PreloadConfig(TIM3, TIM_OCPreload_Enable);
    TIM_OC2PreloadConfig(TIM3, TIM_OCPreload_Enable);

    TIM_ITConfig(TIM3, TIM_IT_Update, ENABLE);
    TIM_Cmd(TIM3, ENABLE);
    NVIC_EnableIRQ(TIM3_IRQn);

    pwm_timer.timer = 0;
//    RESET_FLAG(PWM_PROCESS); //pwm_timer.flag = 0;

//    pwm_data.ready = 0;
    RESET_FLAG(PWM_DATA_READY);
}
void pwm_process(data *out)
{
//	if(TEST_FLAG(PWM_PROCESS))//)
//	{
		/* Prepare date for PWM */
		limiter(&out->hoist,PWM_SCALE/2);
		limiter(&out->swing,PWM_SCALE/2);
		limiter(&out->crowd,PWM_SCALE/2);
		__disable_irq (); // Запретить прерывания IRQ.
		pwm_data.hoist = (0-out->hoist) + PWM_SCALE/2 + PWM_OFFSET;
		pwm_data.crowd = (0-out->crowd) + PWM_SCALE/2 + PWM_OFFSET;
		pwm_data.swing = (0-out->swing) + PWM_SCALE/2 + PWM_OFFSET;
//		pwm_data.extra = out->extra + PWM_SCALE/2 + PWM_OFFSET;
//		pwm_data.flags = out->flags;
//		pwm_data.ready = 1;
//		RESET_FLAG(PWM_PROCESS); //pwm_timer.flag = 0;
		SET_FLAG(PWM_DATA_READY);
		 __enable_irq ();  // Разрешить прерывания IRQ.
//	}
}
/* Limiter */
void limiter(signed short *value,unsigned short limit)
{
	if(*value<0)
	{
		signed short neg_limit;
		neg_limit = (signed short)((limit-1)^0xFFFF);
		if(*value < neg_limit)
			*value = neg_limit;
	}
	else
	{
		if(*value > limit)
			*value = limit;
	}
}
void TIM3_IRQHandler()
{
	TIM3->SR = (uint16_t)~TIM_IT_Update;
    if (TEST_FLAG(PWM_DATA_READY))//pwm_data.ready)
    {
    	TIM3->CCR1 = pwm_data.hoist;
    	TIM3->CCR2 = pwm_data.swing;
    	TIM3->CCR3 = pwm_data.crowd;
    	RESET_FLAG(PWM_DATA_READY);

    }
}
