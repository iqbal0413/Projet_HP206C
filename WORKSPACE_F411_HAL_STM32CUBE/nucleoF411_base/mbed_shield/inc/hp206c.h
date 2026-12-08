/***************************************************
FICHER D'ENTETE POUR LE CAPTEUR HP206C
****************************************************/
#include"lib/i2c.h"
#include "lib/io.h"
#include "lib/uart.h"
#include<stdio.h>
#ifndef _HP206C_H_
#define _HP206C_H_

#define HP206C_I2C_ADDRESS                              (0x76) 

//extern I2C_t *i2c;


/***************************************************
         HP206C COMMANDS
****************************************************/
#define HP206C_SOFT_RESET_CMD                           (0x06)
#define HP206C_READ_PRESSURE_AND_TEMP_CMD               (0x10) 
#define HP206C_READ_TEMP_CMD                            (0x32) 
#define HP206C_REA2D_TEMP_AND_ALTITUDE_CMD               (0x11) 
#define HP206C_READ_PRESSURE_CMD                        (0x30) 
#define HP206C_READ_ALTITUDE_CMD                        (0x31) 
#define ANA_CAL_CMD                                     (0x28)
#define HP206C_CHNL_PRESSURE_TEMP                       (0x00) 
#define HP206C_CHNL_ONLY_TEMP                           (0x10) 
#define HP206C_OSR_4096                                 (0x000) 
#define HP206C_OSR_2048                                 (0x001)
#define HP206C_OSR_1024                                 (0x010)  
#define HP206C_OSR_512                                  (0x011) 
#define HP206C_OSR_256                                  (0x100) 
#define HP206C_OSR_128                                  (0x101) 
/***************************************************
          HP206C CONTROL REGISTERS
****************************************************/
#define HP206C_ALT_OFF_LSB_REG                          (0x00) 
#define HP206C_ALT_OFF_MSB_REG                          (0x01)
#define HP206C_ON_OFF_REG                               (0x0E)
#define HP206C_PA_H_TH_LSB                              (0x02) 
#define HP206C_PA_H_TH_MSB                              (0x03)
#define HP206C_PA_M_TH_LSB                              (0x04) 
#define HP206C_PA_M_TH_MSB                              (0x05)
#define HP206C_PA_L_TH_LSB                              (0x06) 
#define HP206C_PA_L_TH_MSB                              (0x07)
#define HP206C_T_H_TH                                   (0x08) 
#define HP206C_T_M_TH                                   (0x09)
#define HP206C_T_L_TH                                   (0x0A) 
#define HP206C_INT_EN                                   (0x0B)
#define HP206C_INT_CFG                                  (0x0C)
#define HP206C_INT_SRC                                  (0x0D)
#define HP206C_INT_DIR                                  (0x0E)
#define HP206C_PARA                                     (0x0F)
/****************************************************
         HP206C MASK OF SIGN BIT
*****************************************************/
#define HP206C_SIGN_BIT_MASK                            (1<<20)


/***************************************************
          HP206C FUNCTIONS
****************************************************/

int hp206c_init(I2C_t *i2c);

//int hp206c_turnOn_(void);
int hp206c_ANALOG_CALIBRATE(I2C_t *i2c);
//int hp206c_set_adc_cvt (uint8_t chnl, uint8_t osr);
int hp206c_turnOn_compensation(I2C_t *i2c);
int hp206c_turnOFF_compensation(I2C_t *i2c);
//int hp206c_turnOff(void);
int hp206c_reset(I2C_t *i2c);
int hp206c_set_adc_cvt (uint8_t chnl, uint8_t osr);
int hp206c_readTemp(float* temp);
int hp206c_readPressure(float* press);
int hp206c_readAltitude(float* alt);
uint32_t hp206c_pressure_temperature_done(I2C_t *i2c);


#endif   /* _HP206C_H_ */
