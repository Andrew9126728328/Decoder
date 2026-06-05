#ifndef _ENCODERS_H_
#define _ENCODERS_H_
/********************Defines*******************/
#define ENC_BITS_TOT	25
#define STEPS_PER_TURN	1024UL
#define NUMBER_OF_TURNS	32768UL
#define SSI_BAUDRATE	115200UL
enum {ENCODER1=0,ENCODER2,ENCODERS};
enum {POINT0=0,POINT1,POINT2,POINT3,POINTS};
#define DIVIDER			10000
/********************Variables*****************/
typedef struct
{
	signed short bit_count;
	unsigned int buffer[2];
}ssi_t;
typedef struct
{
	signed int 		absolute;
	signed int		relative;
	signed int 		zero_point;
	signed int 		stretch;
	signed int 		length;
}encoder_t;
typedef struct
{
	const signed short 	*ref;
	unsigned short 			drive[ENCODERS][POINTS];
	unsigned short 			stretch[POINTS];
	unsigned short 			max[POINTS];
}border_t;
extern encoder_t encoder[ENCODERS];
extern uint32_t enc_err_count;
extern border_t borders;
extern ssi_t ssi;
/********************Functions*****************/
void encoders_init(void);
void encoders_read(void);
void encoders_process(void);
void read_border_from_flash(void);
uint16_t EE_ReadVariable_32(uint16_t,uint16_t,uint32_t *);
uint16_t EE_WriteVariable_32(uint16_t,uint16_t,uint32_t);
signed int encoder2length(signed int encoder_val);
#endif /* _ENCODERS_H_ */
