#include "board.h"
#include "display.h"
#include <U8g2lib.h>
#include <initializer_list>

namespace {
SPI_HandleTypeDef bus{};
u8g2_t canvas{};
uint8_t bits[160*10];
uint16_t ink[80];
bool available=false;
void transfer(uint8_t *buffer,uint16_t length) {
    if (available && HAL_SPI_Transmit(&bus,buffer,length,10)!=HAL_OK) available=false;
}
void command(uint8_t cmd, std::initializer_list<uint8_t> data={}) {
    digitalWrite(Board::tftDC,LOW);
    transfer(&cmd,1);
    digitalWrite(Board::tftDC,HIGH);
    for(auto byte:data) transfer(&byte,1);
}
}
void displayBegin() {
    // WeAct V1.2 FET1 is a high-side P-channel switch.
    pinMode(Board::tftBL,OUTPUT); digitalWrite(Board::tftBL,HIGH);
    pinMode(Board::tftCS,OUTPUT); digitalWrite(Board::tftCS,HIGH);
    pinMode(Board::tftDC,OUTPUT);
    __HAL_RCC_SPI4_CLK_ENABLE();
    GPIO_InitTypeDef gpio{};
    gpio.Pin=GPIO_PIN_12|GPIO_PIN_14;
    gpio.Mode=GPIO_MODE_AF_PP; gpio.Alternate=GPIO_AF5_SPI4; gpio.Speed=GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOE,&gpio);
    bus.Instance=SPI4;
    bus.Init.Mode=SPI_MODE_MASTER; bus.Init.Direction=SPI_DIRECTION_2LINES_TXONLY;
    bus.Init.DataSize=SPI_DATASIZE_8BIT; bus.Init.NSS=SPI_NSS_SOFT;
    bus.Init.BaudRatePrescaler=SPI_BAUDRATEPRESCALER_8;
    bus.Init.FifoThreshold=SPI_FIFO_THRESHOLD_01DATA;
    // Use U8g2's 160x80 canvas geometry and fonts, no display driver I/O.
    u8g2_SetupDisplay(&canvas,u8x8_d_lc7981_160x80,u8x8_cad_100,u8x8_byte_empty,u8x8_dummy_cb);
    u8g2_SetupBuffer(&canvas,bits,10,u8g2_ll_hvline_vertical_top_lsb,U8G2_R0);
    available=HAL_SPI_Init(&bus)==HAL_OK;
    digitalWrite(Board::tftCS,LOW);
    command(0x01); delay(150); command(0x11); delay(125);
    command(0x3a,{5}); command(0x36,{0xa8}); // HannStar landscape, BGR
    command(0x21); command(0x13); command(0x29);
    digitalWrite(Board::tftCS,HIGH); digitalWrite(Board::tftBL,LOW);
}
void displayClear(){ memset(bits,0,sizeof bits); }
void row(int y,int size,const char *s,uint16_t color) {
    const int h=size==2?20:12;
    u8g2_SetDrawColor(&canvas,0); u8g2_DrawBox(&canvas,0,y,160,h);
    u8g2_SetDrawColor(&canvas,1);
    u8g2_SetFont(&canvas,size==2?u8g2_font_10x20_tf:u8g2_font_6x10_tf);
    u8g2_DrawStr(&canvas,2,y+h-4,s);
    for(int i=y;i<y+h && i<80;++i) ink[i]=color;
}
void displayFlush(bool beat) {
    if(!available) return;
    digitalWrite(Board::tftCS,LOW);
    command(0x2a,{0,1,0,160}); command(0x2b,{0,26,0,105}); command(0x2c);
    uint8_t line[320];
    for(int y=0;y<80 && available;++y) {
        for(int x=0;x<160;++x) {
            uint16_t c=(bits[(y/8)*160+x]&(1<<(y%8)))?ink[y]:0;
            if(beat && x>=138 && x<156 && y>=3 && y<21) c=ST77XX_YELLOW;
            line[x*2]=c>>8; line[x*2+1]=c;
        }
        transfer(line,sizeof line);
    }
    digitalWrite(Board::tftCS,HIGH);
}
