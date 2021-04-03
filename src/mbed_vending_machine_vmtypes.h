// mbed *******************************************************************************************************
#define MBED_RTC_TIME_DEF           1256729737      // unix time - arbitrary value (Wed, 28 Oct 2009 11:35:37)

// keypad *****************************************************************************************************
#define KP_PIN_ROW_1                p24
#define KP_PIN_ROW_2                p25
#define KP_PIN_ROW_3                p26
#define KP_PIN_ROW_4                p27
#define KP_PIN_COL_1                p21
#define KP_PIN_COL_2                p22
#define KP_PIN_COL_3                p23
#define KP_PIN_COL_4                p28             // unused

#define KP_DEBOUNCE_MS              20             
#define KP_PRESS_WAIT_S_MIN         1              

#define KP_CHAR_IDX_0               '1'
#define KP_CHAR_IDX_1               '2'
#define KP_CHAR_IDX_2               '3'
#define KP_CHAR_IDX_3               'A'             // unused
#define KP_CHAR_IDX_4               '4'
#define KP_CHAR_IDX_5               '5'
#define KP_CHAR_IDX_6               '6'
#define KP_CHAR_IDX_7               'B'             // unused
#define KP_CHAR_IDX_8               '7'
#define KP_CHAR_IDX_9               '8'
#define KP_CHAR_IDX_10              '9'
#define KP_CHAR_IDX_11              'C'             // unused
#define KP_CHAR_IDX_12              '*'
#define KP_CHAR_IDX_13              '0'
#define KP_CHAR_IDX_14              '#'
#define KP_CHAR_IDX_15              'D'             // unused

#define KP_IDX_CHAR_0               13
#define KP_IDX_CHAR_1               0
#define KP_IDX_CHAR_2               1
#define KP_IDX_CHAR_3               2             
#define KP_IDX_CHAR_4               4
#define KP_IDX_CHAR_5               5
#define KP_IDX_CHAR_6               6
#define KP_IDX_CHAR_7               8             
#define KP_IDX_CHAR_8               9
#define KP_IDX_CHAR_9               10
#define KP_IDX_CHAR_A               3               // unused
#define KP_IDX_CHAR_B               7               // unused
#define KP_IDX_CHAR_C               11              // unused
#define KP_IDX_CHAR_D               15              // unused
#define KP_IDX_CHAR_AST             12
#define KP_IDX_CHAR_PND             14             

// display *****************************************************************************************************
#define LCD_PIN_RS                  p15
#define LCD_PIN_E                   p16
#define LCD_PIN_D4                  p17
#define LCD_PIN_D5                  p18
#define LCD_PIN_D6                  p19
#define LCD_PIN_D7                  p20
#define LCD_TYPE                    TextLCD::LCD16x2

#define LCD_COL_COUNT               16
#define LCD_ROW_COUNT               2

// money control ***********************************************************************************************

// optical sensors
#define OPTS_PIN_COIN_QUAR          p28
#define OPTS_PIN_COIN_LOON          p29
#define OPTS_PIN_COIN_TOON          p30

#define COIN_SENSE_WAIT_S_MIN       1

#define COIN_COUNT_MAX              100

#define COIN_QUAR_COUNT_MAX         COIN_COUNT_MAX
#define COIN_LOON_COUNT_MAX         COIN_COUNT_MAX
#define COIN_TOON_COUNT_MAX         COIN_COUNT_MAX

typedef uint8_t coinCount_t;

struct coins
{
    coinCount_t quarCtr;
    coinCount_t loonCtr;
    coinCount_t toonCtr;
};
typedef struct coins coins_t;

#define COIN_QUAR_CENTS             25
#define COIN_LOON_CENTS             100
#define COIN_TOON_CENTS             200

#define CREDIT_CENTS_MAX            9999

#define CREDIT_STR_LEN_MAX          7      // $XX.XX + NULL

/*
(COIN_QUAR_CENTS * COIN_QUAR_COUNT_MAX) +
(COIN_LOON_CENTS * COIN_LOON_COUNT_MAX) +
(COIN_TOON_CENTS * COIN_TOON_COUNT_MAX)
*/
typedef uint16_t cents_t;

// product control *********************************************************************************************

#define PROD_PRICE_MAX              9999
#define PROD_PRICE_DEF              200

struct product
{
    cents_t price;
};
typedef struct product product_t;

#define DISP_COUNT                  2

#define PROD_COUNT_MAX              10
#define PROD_COUNT_DEF              PROD_COUNT_MAX

typedef uint8_t productCount_t;

struct dispenser
{
    productCount_t prodCtr;
    product_t prod;
};
typedef struct dispenser dispenser_t;

// communications
#define LOW                         0
#define HIGH                        1

#define SPI_PIN_MOSI                p11
#define SPI_PIN_MISO                p12
#define SPI_PIN_SCLK                p13
#define SPI_PIN_SSEL                p14

#define SPI_FREQ                    1000000     // 1MHz
#define SPI_BIT_COUNT               8           // 8 bit
#define SPI_FORMAT_PARAMS           3           // high steady state clock, second edge capture

#define SPI_TX_TRIES_MAX            5

#define SPI_TX_RESP_SUCCESS         1

// security control *********************************************************************************************

#define OFF                                     0
#define ON                                      1

#define DISABLED                                0
#define ENABLED                                 1

// security alarm
#define SA_PIN_BUZZER                           LED1

// tilt switch
#define TS_PIN_MACH_FWD                         p5

// limit switch
#define LS_PIN_MACH_OPEN                        p6

// menu *********************************************************************************************************
enum vendingMachineMode
{
    VM_MODE_VEND,
    VM_MODE_CONF
};

// vend menu
#define VM_CHAR_RET_CHANGE              KP_CHAR_IDX_14

// config menu
enum configMenu
{
    CM_OPT_IDX_MONEY_TOT_GET,
    CM_OPT_IDX_MONEY_TOT_RST,
    CM_OPT_IDX_PROD_PRICE_GET,
    CM_OPT_IDX_PROD_PRICE_SET,
    CM_OPT_IDX_PROD_COUNT_GET,
    CM_OPT_IDX_PROD_COUNT_RST,
    CM_OPT_IDX_SEC_SYS_STATE_GET,
    CM_OPT_IDX_SEC_SYS_STATE_SET,
    CM_OPT_IDX_SEC_ALM_STATE_GET,
    CM_OPT_IDX_SEC_ALM_STATE_SET,
    CM_OPT_COUNT
};

// passcode
#define CM_PC_BUFF_SIZE                 3
#define CM_PC_CHAR_IDX_0                KP_CHAR_IDX_0
#define CM_PC_CHAR_IDX_1                KP_CHAR_IDX_1
#define CM_PC_CHAR_IDX_2                KP_CHAR_IDX_2

// navigation
#define CM_NAV_CHAR_ENTER               KP_CHAR_IDX_12
#define CM_NAV_CHAR_EXIT                KP_CHAR_IDX_13
#define CM_NAV_CHAR_SCROLL_RET_MAIN     KP_CHAR_IDX_14