/*
NOTES

Communication:
https://docs.mbed.com/docs/mbed-os-api-reference/en/5.1/APIs/interfaces/digital/SPISlave/
*/

#include "mbed.h"
#include "sMotor.h"

#define DBG_MODE

#define DEV_FREQ                    1000000         // 1MHz
#define DEV_BIT_COUNT               8   
#define DEV_FORMAT_PARAMS           3               // high steady state clock, second edge capture

#define SPI_PIN_MOSI                p11
#define SPI_PIN_MISO                p12
#define SPI_PIN_SCLK                p13
#define SPI_PIN_SSEL                p14

#define MOT_ROT                     512             // step count for 360 degrees
#define MOT_SPD                     1200            // slow speed
#define MOT_DIR                     0               // clockwise rotation

#define MOT_COUNT                   2

#define MOT_1_PIN_A0                p21
#define MOT_1_PIN_A1                p22
#define MOT_1_PIN_A2                p23
#define MOT_1_PIN_A3                p24

#define MOT_2_PIN_A0                p25         
#define MOT_2_PIN_A1                p26
#define MOT_2_PIN_A2                p27
#define MOT_2_PIN_A3                p28

// message signals
#define SPI_RX_REPLY_SUCCESS        1

Serial pc(
    USBTX, 
    USBRX);

sMotor mot0(
    MOT_1_PIN_A0, 
    MOT_1_PIN_A1, 
    MOT_1_PIN_A2, 
    MOT_1_PIN_A3);

sMotor mot1(
    MOT_2_PIN_A0, 
    MOT_2_PIN_A1, 
    MOT_2_PIN_A2, 
    MOT_2_PIN_A3);

SPISlave spiSlv(
    SPI_PIN_MOSI, 
    SPI_PIN_MISO, 
    SPI_PIN_SCLK, 
    SPI_PIN_SSEL);

int main()
{
#ifdef DBG_MODE
    pc.printf("initializing...\r\n");
#endif
    
    spiSlv.format(DEV_BIT_COUNT, DEV_FORMAT_PARAMS);
    spiSlv.frequency(DEV_FREQ);
    
    spiSlv.reply(SPI_RX_REPLY_SUCCESS);    // prime the first reply
    
#ifdef DBG_MODE
    pc.printf("ready...\r\n");
#endif
    
    while (true)
    {
        if (spiSlv.receive())
        {
            int motIdx = spiSlv.read();
            spiSlv.reply(SPI_RX_REPLY_SUCCESS);    // prime the next reply
            
#ifdef DBG_MODE
            pc.printf("received spi data:%d\r\n", motIdx);
#endif
            switch(motIdx)
            {
                case 0:
                    mot0.step(MOT_ROT, MOT_DIR, MOT_SPD);
                break;
                case 1:
                    mot1.step(MOT_ROT, MOT_DIR, MOT_SPD);
                break;
                default:
                    // index out of bounds
                break; 
            }        
        }
    }    
}