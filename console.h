#ifndef _CONSOLE_H_
#define _CONSOLE_H_

#define COM1			USART1
enum {COM1_CON_MODE=0,COM1_DCON_MODE};
typedef struct
{
	uint16_t ndx;
	char buffer[DCON_BUFFER_SIZE];
}dcon_buffer_t;
extern dcon_buffer_t dcon;
extern screen data_screen;
void console_init(void);
void console_queue_clear(void);
void com1_process(void);
void print_screen_job(void);
void print_screen_ajust(void);
void console_print(char*);
void sint2stringDEC4(char *,signed int);
void sint32_2_stringDEC4(char *to,signed int value);
#endif /* _CONSOLE_H_ */
