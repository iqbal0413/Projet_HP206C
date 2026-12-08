#include "stm32f4xx_hal_msp.h"
#include "stm32f4xx_hal_gpio.h"
#include "stm32f4xx_hal_tim.h"
#include "stm32f4xx_hal_i2c.h"
#include "stm32f4xx_hal_uart.h"
#include "stm32f4xx_hal.h"
#include <string.h>

I2C_HandleTypeDef  hi2c1;
UART_HandleTypeDef huart2;
TIM_HandleTypeDef  htim5;

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *h){ (void)h; }
void HAL_GPIO_EXTI_Callback(uint16_t p){ (void)p; }
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *h){ (void)h; }

/* ── UART direct ──────────────────────────────── */
void UART2_Init(void) {
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->APB1ENR |= RCC_APB1ENR_USART2EN;
    GPIOA->MODER  &= ~(3U<<4); GPIOA->MODER  |= (2U<<4);
    GPIOA->AFR[0] &= ~(0xFU<<8); GPIOA->AFR[0] |= (7U<<8);
    GPIOA->OSPEEDR|= (3U<<4);
    USART2->CR1 = 0; USART2->BRR = 364;
    USART2->CR1 = USART_CR1_UE|USART_CR1_TE;
}
void uc(char c){ while(!(USART2->SR&USART_SR_TXE)); USART2->DR=(uint8_t)c; }
void us(const char*s){ while(*s)uc(*s++); }
void ui(int v){ if(v<0){uc('-');v=-v;} if(v>=10)ui(v/10); uc('0'+v%10); }
void uh(uint8_t v){ const char*h="0123456789ABCDEF"; uc('0');uc('x');uc(h[v>>4]);uc(h[v&0xF]); }

/* ── I2C direct dans les registres ───────────── */
void I2C1_DirectInit(void) {
    /* Horloges */
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
    RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;

    /* PB8=SCL, PB9=SDA en AF4 Open-Drain */
    GPIOB->MODER  &= ~(0xFU<<16); GPIOB->MODER  |= (0xAU<<16);
    GPIOB->OTYPER |=  (3U<<8);
    GPIOB->OSPEEDR|=  (0xFU<<16);
    GPIOB->PUPDR  &= ~(0xFU<<16); GPIOB->PUPDR  |= (0x5U<<16);
    GPIOB->AFR[1] &= ~(0xFFU<<0); GPIOB->AFR[1] |= (0x44U<<0);

    /* Reset I2C1 */
    I2C1->CR1 = I2C_CR1_SWRST; I2C1->CR1 = 0;

    /* Config : APB1=42MHz, 100kHz standard */
    I2C1->CR2   = 42;
    I2C1->CCR   = 210;
    I2C1->TRISE = 43;
    I2C1->CR1   = I2C_CR1_PE;
}

int I2C1_Write(uint8_t addr7, uint8_t *data, int len) {
    uint32_t t;
    /* START */
    I2C1->CR1 |= I2C_CR1_START;
    t=1000000; while(!(I2C1->SR1&I2C_SR1_SB)&&--t);
    if(!t) return -1;
    /* Adresse ecriture */
    I2C1->DR = (addr7<<1);
    t=1000000; while(!(I2C1->SR1&I2C_SR1_ADDR)&&--t);
    if(!t){ I2C1->CR1|=I2C_CR1_STOP; return -2; }
    (void)I2C1->SR2;
    /* Donnees */
    for(int i=0;i<len;i++){
        I2C1->DR=data[i];
        t=1000000; while(!(I2C1->SR1&I2C_SR1_TXE)&&--t);
        if(!t){ I2C1->CR1|=I2C_CR1_STOP; return -3; }
    }
    t=1000000; while(!(I2C1->SR1&I2C_SR1_BTF)&&--t);
    /* STOP */
    I2C1->CR1 |= I2C_CR1_STOP;
    return 0;
}

int I2C1_Read(uint8_t addr7, uint8_t *buf, int len) {
    uint32_t t;
    I2C1->CR1 |= I2C_CR1_ACK;
    /* START */
    I2C1->CR1 |= I2C_CR1_START;
    t=1000000; while(!(I2C1->SR1&I2C_SR1_SB)&&--t); if(!t) return -1;
    /* Adresse lecture */
    I2C1->DR = (addr7<<1)|1;
    t=1000000; while(!(I2C1->SR1&I2C_SR1_ADDR)&&--t);
    if(!t){ I2C1->CR1|=I2C_CR1_STOP; return -2; }
    if(len==1) I2C1->CR1 &= ~I2C_CR1_ACK;
    (void)I2C1->SR2;
    for(int i=0;i<len;i++){
        if(i==len-1) I2C1->CR1 &= ~I2C_CR1_ACK;
        t=1000000; while(!(I2C1->SR1&I2C_SR1_RXNE)&&--t); if(!t) return -3;
        buf[i]=I2C1->DR;
    }
    I2C1->CR1 |= I2C_CR1_STOP;
    return 0;
}

/* ── HP206C ───────────────────────────────────── */
#define HP206C 0x76
#define SIGN   (1UL<<20)

void hp_cmd(uint8_t c){ I2C1_Write(HP206C,&c,1); }

float hp_read(uint8_t cmd){
    uint8_t buf[3]={0};
    hp_cmd(cmd);
    HAL_Delay(5);
    I2C1_Read(HP206C,buf,3);
    uint32_t r=((uint32_t)buf[0]<<16)|((uint32_t)buf[1]<<8)|buf[2];
    r&=0x000FFFFF;
    if(r&SIGN) r-=0x100000;
    return (float)r/100.0f;
}

void uf(float f){
    if(f<0){uc('-');f=-f;}
    int e=(int)f, d=(int)((f-e)*100);
    ui(e); uc('.'); if(d<10)uc('0'); ui(d);
}

/* ── MAIN ─────────────────────────────────────── */
int main(void){
    HAL_Init();
    HAL_MspInit();
    UART2_Init();
    HAL_Delay(300);

    us("\r\n==============================\r\n");
    us("  Projet EMB - HP206C\r\n");
    us("  Wilfred et Marwa - ENIB 2026\r\n");
    us("==============================\r\n");

    I2C1_DirectInit();
    us("I2C init OK\r\n");

    /* Scan adresses  est ce que on trouve l adress a partir de l adresse pour voir la connexion*/
    us("Scan I2C...\r\n");
    for(uint8_t a=1;a<127;a++){
        uint8_t d=0;
        if(I2C1_Write(a,&d,0)==0){
            us("  Trouve: "); uh(a); us("\r\n");
        }
        HAL_Delay(2);
    }

    /* Init HP206C */
    us("Init HP206C...\r\n");
    hp_cmd(0x06); HAL_Delay(150);  /* Reset */
    hp_cmd(0x28); HAL_Delay(150);  /* Cal   */
    hp_cmd(0x48); HAL_Delay(50);   /* CVT   */
    us("HP206C OK\r\n\r\n");

    while(1){
        hp_cmd(0x48); HAL_Delay(50);

        float p=hp_read(0x30);
        float t=hp_read(0x32);
        float a=hp_read(0x31);

       /*Format trame pour la lecture par Python*/
        us("P:"); uf(p); us(",T:"); uf(t); us(",A:"); uf(a); us("\n");

      /*  us("Pression    : "); uf(p); us(" hPa\r\n");
        us("Temperature : "); uf(t); us(" degC\r\n");
        us("Altitude    : "); uf(a); us(" m\r\n");
        us("----------------------------\r\n");*/

        HAL_Delay(2000);
    }
}
