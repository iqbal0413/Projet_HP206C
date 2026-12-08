

#include "hp206c.h"
//
int hp206c_reset(I2C_t *i2c){
    uint8_t buf[1];
    
    //buf[0]= 0x06;
buf[0]=HP206C_SOFT_RESET_CMD;

    //int status=i2c_write(_I2C1, 0x77 , buf,1);
    int status=i2c_write(i2c, HP206C_I2C_ADDRESS , buf,1);
    uart_printf(_USART2,"\r\nEntrez une commandereset : ");
    if(status!=I2C_OK){
            return status; 
    }
    return status;
}


int hp206c_set_adc_cvt (uint8_t chnl, uint8_t osr){
    uint8_t buf[1];
  uint8_t  ADC_CVT_CMD=0b01000000 | ((osr & 0x07) << 2) | (chnl & 0x03);
    buf[0]=ADC_CVT_CMD;
    int status=i2c_write(_I2C1, HP206C_I2C_ADDRESS ,  buf,1);
    uart_printf(_USART2,"\r\nEntrez une commandead : ");
    if(status!=I2C_OK){
        return status;  
    }
    return status;
}

int hp206c_ANALOG_CALIBRATE(I2C_t *i2c){

    uint8_t buf=ANA_CAL_CMD;
    int status=i2c_write(i2c, HP206C_I2C_ADDRESS , &buf,1);
    uart_printf(_USART2,"\r\nEntrez une commandec : ");
    if(status!=I2C_OK){
        return status;   
}
    return status;
2
}

 int hp206c_init(I2C_t *i2c)
{

   int status=hp206c_reset(i2c);

    if(status != I2C_OK){
        uart_printf(_USART2,"\r\nEntrez une commande 4: ");
        return status;

    }


    status=hp206c_ANALOG_CALIBRATE(i2c);

    if(status != I2C_OK){
        uart_printf(_USART2,"\r\nEntrez une commande 5: ");
        return status;

    }


   status=hp206c_set_adc_cvt (HP206C_CHNL_PRESSURE_TEMP,  HP206C_OSR_1024);
   uart_printf(_USART2,"\r\nEntrez une commande 6: ");
    return status;

}


int hp206c_turnOn_compensation(I2C_t *i2c)
{   
    uint8_t val_reg_cmd;
   
    val_reg_cmd =(0x80 + HP206C_ON_OFF_REG);
  
    int status = i2c_write_read(i2c, HP206C_I2C_ADDRESS , &val_reg_cmd,1,1);
    uart_printf(_USART2,"\r\nEntrez une commandet1 : ");
   if(status!=I2C_OK){
       
       
        return status;  
    }

        val_reg_cmd =   val_reg_cmd | (1<<7); 
        
         status = i2c_write(_I2C1, HP206C_I2C_ADDRESS , &val_reg_cmd,1);
         uart_printf(_USART2,"\r\nEntrez une commandet2 : ");
        if(status!=I2C_OK){
            uart_printf(_USART2,"\r\nEntrez une commande3 : ");
            return status; 
     
    }
    
    return status;
}

int hp206c_turnOFF_compensation(I2C_t *i2c)
{
    uint8_t val_reg_cmd;
   
    val_reg_cmd =(0x80 + HP206C_ON_OFF_REG);
  
    int status = i2c_write_read(i2c, HP206C_I2C_ADDRESS , &val_reg_cmd,1,1);
    uart_printf(_USART2,"\r\nEntrez une commandet : ");
   if(status!=I2C_OK){
       
        
        return status;  
}

        val_reg_cmd =   val_reg_cmd &~ (1<<7); 
        
            status = i2c_write (i2c, HP206C_I2C_ADDRESS , &val_reg_cmd,1);
        
        if(status!=I2C_OK){

            return status; 
     
    }
    
    return status;
}

int hp206c_readTemp(float* temp)
{
    uint32_t rawDataTemp; 
    uint8_t buffer[3];
    buffer[0] = HP206C_READ_TEMP_CMD;
    int status = i2c_write_read(_I2C1, HP206C_I2C_ADDRESS, buffer, 1, 3);

    if (status == I2C_OK){

        //while(!(hp206c_pressure_temperature_done(_I2C1)&(1<<4)));
        rawDataTemp = ( buffer[0] << 16) | ( buffer[1] << 8) | buffer[2];
        rawDataTemp &= 0x000FFFFF;
        if (rawDataTemp & HP206C_SIGN_BIT_MASK)  // TESTE SI LE BIT DE SIGNE EST 1
        {
            rawDataTemp -= 0x100000;      // 2^20 = 0x100000
        }
        *temp = (float)rawDataTemp/100;
    }

    return status;
}

int hp206c_readPressure(float* press)
{
     uint32_t rawDataPress; 
    uint8_t buffer[3];
    buffer[0] = HP206C_READ_PRESSURE_CMD;
    int status = i2c_write_read(_I2C1, HP206C_I2C_ADDRESS, buffer, 1, 3);

    if (status == I2C_OK){
       // while(!(hp206c_pressure_temperature_done(_I2C1)&(1<<5)));   //
        rawDataPress = ( buffer[0] << 16) | ( buffer[1] << 8) | buffer[2];

        rawDataPress &= 0x000FFFFF;

         if (rawDataPress & HP206C_SIGN_BIT_MASK)  // TESTE SI LE BIT DE SIGNE EST 1
        {
            rawDataPress -= 0x100000;      // 2^20 = 0x100000
        }
        *press = (float)rawDataPress/100;
    }

    return status;
}


int hp206c_readAltitude(float* alt)
{
     uint32_t rawDataAlt; 
    uint8_t buffer[3];
    buffer[0] = HP206C_READ_ALTITUDE_CMD  ;
    int status = i2c_write_read(_I2C1, HP206C_I2C_ADDRESS, buffer, 1, 3);

    if (status == I2C_OK){

        rawDataAlt = ( buffer[0] << 16) | ( buffer[1] << 8) | buffer[2];

        rawDataAlt &= 0x000FFFFF;

        if (rawDataAlt & HP206C_SIGN_BIT_MASK)  // TESTE SI LE BIT DE SIGNE EST 1
        {
            rawDataAlt -= 0x100000;      // 2^20 = 0x100000
        }
        *alt = (float)rawDataAlt/100;
    }

    return status;
}

uint32_t hp206c_pressure_temperature_done(I2C_t *i2c){

   uint8_t val_reg_INT_SRC_cmd =(0x80 + HP206C_INT_SRC );

   int status = i2c_write_read(i2c, HP206C_I2C_ADDRESS , &val_reg_INT_SRC_cmd ,1,1);

  
    if(status!=I2C_OK){
        
        uart_printf(_USART2,"\r\nErreur de lecture : ");
        return status; 
    }
    return val_reg_INT_SRC_cmd;
}


