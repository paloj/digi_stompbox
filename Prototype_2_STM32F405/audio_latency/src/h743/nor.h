#pragma once
#include "board.h"

// U8 uses software SPI so the Arduino default SPI2 never takes the DAC pins.
// U7 uses the QUADSPI controller in 1-1-1 mode, including memory mapped reads.
class Nor {
    bool quad;
    QSPI_HandleTypeDef q{};
    uint8_t shift(uint8_t v) {
        uint8_t out=0;
        for(int i=7;i>=0;--i) {
            digitalWrite(Board::flashDO,(v&(1<<i))?HIGH:LOW);
            digitalWrite(Board::flashCK,HIGH);
            out=(out<<1)|digitalRead(Board::flashDI);
            digitalWrite(Board::flashCK,LOW);
        }
        return out;
    }
    static QSPI_CommandTypeDef command(uint8_t op,uint32_t addr,uint32_t len) {
        QSPI_CommandTypeDef c{};
        c.InstructionMode=QSPI_INSTRUCTION_1_LINE;
        c.Instruction=op; c.AddressSize=QSPI_ADDRESS_24_BITS;
        c.AddressMode=addr==UINT32_MAX?QSPI_ADDRESS_NONE:QSPI_ADDRESS_1_LINE;
        c.Address=addr; c.DataMode=len?QSPI_DATA_1_LINE:QSPI_DATA_NONE;
        c.NbData=len;
        if(op==0x0b) c.DummyCycles=8;
        return c;
    }
    bool io(uint8_t op,uint32_t addr=UINT32_MAX,uint8_t *buf=nullptr,uint32_t len=0) {
        if(quad) {
            auto c=command(op,addr,len);
            if(HAL_QSPI_Command(&q,&c,100)!=HAL_OK) return false;
            if(!len) return true;
            return (op==2?HAL_QSPI_Transmit(&q,buf,100):HAL_QSPI_Receive(&q,buf,100))==HAL_OK;
        }
        digitalWrite(Board::flashCS,LOW);
        shift(op);
        if(addr!=UINT32_MAX){shift(addr>>16);shift(addr>>8);shift(addr);}
        for(uint32_t i=0;i<len;++i) {
            if(op==2) shift(buf[i]); else buf[i]=shift(0xff);
        }
        digitalWrite(Board::flashCS,HIGH);
        return true;
    }
    bool busyWait() {
        uint32_t t=millis();
        uint8_t status;
        do {
            if(!io(5,UINT32_MAX,&status,1)) return false;
            if(!(status&1)) return true;
        } while(millis()-t<750);
        return false;
    }
public:
    explicit Nor(bool useQuad):quad(useQuad){}
    uint32_t init() {
        if(quad) {
            __HAL_RCC_QSPI_CLK_ENABLE();
            __HAL_RCC_GPIOB_CLK_ENABLE(); __HAL_RCC_GPIOD_CLK_ENABLE(); __HAL_RCC_GPIOE_CLK_ENABLE();
            GPIO_InitTypeDef gpio{};
            gpio.Mode=GPIO_MODE_AF_PP; gpio.Speed=GPIO_SPEED_FREQ_VERY_HIGH;
            gpio.Alternate=GPIO_AF9_QUADSPI;
            gpio.Pin=GPIO_PIN_2; HAL_GPIO_Init(GPIOB,&gpio);
            // IO2/IO3 are WP# and HOLD# during single-line reads.
            gpio.Pull=GPIO_PULLUP;
            gpio.Pin=GPIO_PIN_2; HAL_GPIO_Init(GPIOE,&gpio);
            gpio.Pin=GPIO_PIN_11|GPIO_PIN_12|GPIO_PIN_13; HAL_GPIO_Init(GPIOD,&gpio);
            gpio.Alternate=GPIO_AF10_QUADSPI; gpio.Pin=GPIO_PIN_6; gpio.Pull=GPIO_PULLUP;
            HAL_GPIO_Init(GPIOB,&gpio);
            q.Instance=QUADSPI;
            q.Init.ClockPrescaler=1; q.Init.FifoThreshold=4; q.Init.FlashSize=22;
            q.Init.ChipSelectHighTime=QSPI_CS_HIGH_TIME_4_CYCLE;
            q.Init.FlashID=QSPI_FLASH_ID_1;
            if(HAL_QSPI_Init(&q)!=HAL_OK) return 0;
        } else {
            digitalWrite(Board::flashCS,HIGH); pinMode(Board::flashCS,OUTPUT);
            digitalWrite(Board::flashCS,HIGH);
            pinMode(Board::flashCK,OUTPUT); digitalWrite(Board::flashCK,LOW);
            pinMode(Board::flashDO,OUTPUT); pinMode(Board::flashDI,INPUT_PULLUP);
        }
        uint8_t id[3]={};
        if(!io(0x9f,UINT32_MAX,id,3)) return 0;
        return uint32_t(id[0])<<16|uint32_t(id[1])<<8|id[2];
    }
    static bool supported(uint32_t id){return id==0xef4017 || id==0xef7017;}
    bool read(uint32_t a,void *b,uint32_t size) {
        return size && a<0x800000 && size<=0x800000-a && io(3,a,(uint8_t*)b,size);
    }
    bool erase(uint32_t a) {
        return a<0x800000 && !(a%4096) && io(6) && io(0x20,a) && busyWait();
    }
    bool write(uint32_t a,const void *b,uint32_t size) {
        return a<0x800000 && size && size<=256-(a%256) && io(6) &&
               io(2,a,(uint8_t*)b,size) && busyWait();
    }
    uintptr_t mappedBase() const { return 0x90000000UL; }
    bool unmap() {
        if(HAL_QSPI_Abort(&q)!=HAL_OK) return false;
        if(SCB->CCR & SCB_CCR_DC_Msk)
            SCB_InvalidateDCache_by_Addr((uint32_t*)mappedBase(),0x800000);
        return true;
    }
    bool map() {
        auto cmd=command(0x0b,0,1);
        QSPI_MemoryMappedTypeDef m{};
        m.TimeOutActivation=QSPI_TIMEOUT_COUNTER_DISABLE;
        return quad && HAL_QSPI_MemoryMapped(&q,&cmd,&m)==HAL_OK;
    }
};
