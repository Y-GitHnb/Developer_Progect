#ifndef __MAX7219_PIC_H
#define __MAX7219_PIC_H

#include "main.h"

#define ACC_THRESHOLD 2000

extern const uint8_t disp2[][8];
extern const uint8_t disp3[][8];
extern const uint8_t disp4[][8];
extern const uint8_t dispCode[][8];

extern uint8_t show_one_arr[8][8];
extern uint8_t show_tow_arr[8][8];

void dispCode_Save_Arr(uint8_t M_data[8][8], uint8_t index);
void allCoed_Save_Arr(const uint8_t (*array)[8], uint8_t M_data[8][8], uint8_t index);
void MAX7219_ShowDot(uint8_t M1_data[8][8], uint8_t M2_data[8][8]);

uint8_t MAX7219_Is_Full(uint8_t M_data[8][8]);
uint8_t MAX7219_Is_Empty(uint8_t M_data[8][8]);
uint8_t MAX7219_Many_Num(uint8_t M_data[8][8]);
void MAX7219_Get_Rotation(void);
void Change_Coordinate(uint8_t before_x, uint8_t before_y, uint8_t *now_x, uint8_t *now_y);

void MAX7219_OpenEyes(void);
void MAX7219_CloseEyes(void);
void MAX7219_Blink(void);

uint8_t MAX7219_Update_Salo(void);
uint8_t Drop_Particle(void);

#endif
