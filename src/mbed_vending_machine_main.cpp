/********************************************************************************************************************
Vend Smart Controller
*********************************************************************************************************************/

// Includes ==========================================================================================================
#include "mbed.h"
#include "vmtypes.h"
#include "vmconf.h"
#include "Keypad.h"
#include "Terminal.h"
#include "TextLCD.h"

// Constants =========================================================================================================

// Enums =============================================================================================================

// Typedefs ==========================================================================================================

// Structures ========================================================================================================

// Globals ===========================================================================================================
// mbed **************************************************************************************************************

// keypad ************************************************************************************************************
Keypad g_keypad(
    KP_PIN_ROW_1,
    KP_PIN_ROW_2,
    KP_PIN_ROW_3,
    KP_PIN_ROW_4, 
    KP_PIN_COL_1, 
    KP_PIN_COL_2, 
    KP_PIN_COL_3, 
    KP_PIN_COL_4, 
    KP_DEBOUNCE_MS);
    
const char g_keyTbl[] = {
    KP_CHAR_IDX_0,
    KP_CHAR_IDX_1,
    KP_CHAR_IDX_2,
    KP_CHAR_IDX_3,
    KP_CHAR_IDX_4,
    KP_CHAR_IDX_5,
    KP_CHAR_IDX_6,
    KP_CHAR_IDX_7,
    KP_CHAR_IDX_8,
    KP_CHAR_IDX_9,
    KP_CHAR_IDX_10,
    KP_CHAR_IDX_11,
    KP_CHAR_IDX_12,
    KP_CHAR_IDX_13,
    KP_CHAR_IDX_14};

// lcd **************************************************************************************************************
char g_msgBuff[LCD_COL_COUNT + 1];  // +1 for null

// money control ****************************************************************************************************
InterruptIn g_quarSnr(OPTS_PIN_COIN_QUAR);
InterruptIn g_loonSnr(OPTS_PIN_COIN_LOON);
InterruptIn g_toonSnr(OPTS_PIN_COIN_TOON);

coins_t g_coins;

cents_t g_credit;

// product control **************************************************************************************************
dispenser_t g_disp[DISP_COUNT];

SPI g_spi(
    SPI_PIN_MOSI,
    SPI_PIN_MISO,
    SPI_PIN_SCLK);
    
DigitalOut g_spiSlaveSel(SPI_PIN_SSEL);

// security control *************************************************************************************************
bool g_secSysEn = false;

DigitalOut g_secAlmBzr(SA_PIN_BUZZER);

InterruptIn g_tiltSwMachFwd(TS_PIN_MACH_FWD);
InterruptIn g_limitSwMachOpen(LS_PIN_MACH_OPEN);

// menu *************************************************************************************************************
Terminal g_term(
    USBTX, 
    USBRX);
    
TextLCD g_lcd(
    LCD_PIN_RS, 
    LCD_PIN_E, 
    LCD_PIN_D4, 
    LCD_PIN_D5, 
    LCD_PIN_D6, 
    LCD_PIN_D7, 
    LCD_TYPE);

uint8_t g_vmMode = 0;

// passcode
uint8_t g_cmpcBuffIdx = 0;

char g_cmpcBuff[CM_PC_BUFF_SIZE];

const char g_cmpcTbl[CM_PC_BUFF_SIZE] = {
    CM_PC_CHAR_IDX_0,
    CM_PC_CHAR_IDX_1,
    CM_PC_CHAR_IDX_2};

// Functions ========================================================================================================

// Display **********************************************************************************************************

/********************************************************************************************************************
CREATED
Name:  DK
Date:  Feb. 24, 2018
Notes:
*********************************************************************************************************************/
void ClearDispAll(void)
{
#ifdef PRINT_VM_TERM
    g_term.cls();
    g_term.locate(0,0);
#endif

#ifdef PRINT_VM_LCD
    g_lcd.cls();
    g_lcd.locate(0,0);
#endif
}

/********************************************************************************************************************
CREATED
Name:  DK
Date:  Feb. 24, 2018
Notes:
*********************************************************************************************************************/
void ClearDispLine(uint8_t lineNum)
{
    // build a string of spaces to clear the line
    char colClr[LCD_COL_COUNT + 1];
    uint8_t colIdx;
    for(colIdx = 0; colIdx < LCD_COL_COUNT; colIdx++)
    {
        colClr[colIdx] = ' ';
    }
    colClr[colIdx] = NULL;
    
    // convert to 0-based line index
    lineNum--;
    
    // clear the line and home cursor
#ifdef PRINT_VM_TERM
    g_term.locate(0, lineNum);
    g_term.printf("%s", colClr);
    g_term.locate(0, lineNum);
#endif

#ifdef PRINT_VM_LCD
    g_lcd.locate(0, lineNum);
    g_lcd.printf("%s", colClr);
    g_lcd.locate(0, lineNum);
#endif
}

/********************************************************************************************************************
CREATED
Name:  DK
Date:  Feb. 24, 2018
Notes:
*********************************************************************************************************************/
void PrintDispMsg(uint8_t lineNum, const char *msg)
{
    // overwrite the line
    
    ClearDispLine(lineNum);
    
#ifdef PRINT_VM_TERM
    g_term.printf("%s", msg);
#endif

#ifdef PRINT_VM_LCD
    g_lcd.printf("%s", msg);
#endif
}

// money control ****************************************************************************************************

/********************************************************************************************************************
CREATED
Name:  DK
Date:  Feb. 25, 2018
Notes: 
*********************************************************************************************************************/
void FormatMoney(char *buff, cents_t cents)
{
    sprintf(buff, "$%0.2f", (cents / 100.0));
}

/********************************************************************************************************************
CREATED
Name:  DK
Date:  Mar. 09, 2018
Notes:
*********************************************************************************************************************/
void PrintCredit(void)
{
    char cred[CREDIT_STR_LEN_MAX];
    
    FormatMoney(cred, g_credit);
    sprintf(g_msgBuff, "credit:%s", cred);
    PrintDispMsg(2, g_msgBuff);
}

/********************************************************************************************************************
CREATED
Name:  DK
Date:  Mar. 09, 2018
Notes:
*********************************************************************************************************************/
void ReturnCredit(void)
{
    while((g_credit >= COIN_TOON_CENTS) && (g_coins.toonCtr > 0))
    {
        g_coins.toonCtr--;
        g_credit -= COIN_TOON_CENTS;
    }
    
    while((g_credit >= COIN_LOON_CENTS) && (g_coins.loonCtr > 0))
    {
        g_coins.loonCtr--;
        g_credit -= COIN_LOON_CENTS;
    }
    
    while((g_credit >= COIN_QUAR_CENTS) && (g_coins.quarCtr > 0))
    {
        g_coins.quarCtr--;
        g_credit -= COIN_QUAR_CENTS;
    }
    
    PrintCredit();
}

/********************************************************************************************************************
CREATED
Name:  DK
Date:  Feb. 25, 2018
Notes: 
*********************************************************************************************************************/
cents_t GetTotVmMoney(void)
{
    return(
        (g_coins.quarCtr * COIN_QUAR_CENTS) +
        (g_coins.loonCtr * COIN_LOON_CENTS) +
        (g_coins.toonCtr * COIN_TOON_CENTS));
}

/********************************************************************************************************************
CREATED
Name:  DK
Date:  Feb. 25, 2018
Notes: 
*********************************************************************************************************************/
void ResetVmMoney(void)
{
    g_coins.quarCtr = 0;
    g_coins.loonCtr = 0;
    g_coins.toonCtr = 0;
    
    g_credit = 0;
}

/********************************************************************************************************************
CREATED
Name:  DK
Date:  Mar. 09, 2018
Notes:
*********************************************************************************************************************/
void IsrQuarterInput(void)
{
    static time_t g_tQuarDet = 0;
    
    if((g_vmMode == VM_MODE_VEND) && 
       (g_coins.quarCtr < COIN_QUAR_COUNT_MAX) && 
      ((g_credit + COIN_QUAR_CENTS) <= CREDIT_CENTS_MAX) &&
      (difftime(time(NULL), g_tQuarDet) >= COIN_SENSE_WAIT_S_MIN))
    {
        g_tQuarDet = time(NULL);
        g_coins.quarCtr++;
        g_credit += COIN_QUAR_CENTS;
        PrintCredit();
    }   
}

/********************************************************************************************************************
CREATED
Name:  DK
Date:  Mar. 09, 2018
Notes:
*********************************************************************************************************************/
void IsrLoonieInput(void)
{
    static time_t g_tLoonDet = 0;

    if((g_vmMode == VM_MODE_VEND) && 
       (g_coins.loonCtr < COIN_LOON_COUNT_MAX) && 
      ((g_credit + COIN_LOON_CENTS) <= CREDIT_CENTS_MAX) &&
      (difftime(time(NULL), g_tLoonDet) >= COIN_SENSE_WAIT_S_MIN))
    {
        g_tLoonDet = time(NULL);
        g_coins.loonCtr++;
        g_credit += COIN_LOON_CENTS;
        PrintCredit();
    }   
}

/********************************************************************************************************************
CREATED
Name:  DK
Date:  Mar. 09, 2018
Notes:
*********************************************************************************************************************/
void IsrToonieInput(void)
{
    static time_t g_tToonDet = 0;
    
    if((g_vmMode == VM_MODE_VEND) && 
       (g_coins.toonCtr < COIN_TOON_COUNT_MAX) && 
      ((g_credit + COIN_TOON_CENTS) <= CREDIT_CENTS_MAX) &&
      (difftime(time(NULL), g_tToonDet) >= COIN_SENSE_WAIT_S_MIN))
    {
        g_tToonDet = time(NULL);
        g_coins.toonCtr++;
        g_credit += COIN_TOON_CENTS;
        PrintCredit();
    }   
}

/********************************************************************************************************************
CREATED
Name:  DK
Date:  Mar. 09, 2018
Notes:
*********************************************************************************************************************/
void InitCoinSensors(void)
{
    g_quarSnr.rise(&IsrQuarterInput);
    g_loonSnr.rise(&IsrLoonieInput);
    g_toonSnr.rise(&IsrToonieInput);    
}

// product control **************************************************************************************************

/********************************************************************************************************************
CREATED
Name:  DK
Date:  Mar. 09, 2018
Notes:
*********************************************************************************************************************/
void ResetDispensers(void)
{
    for(int dispIdx = 0; dispIdx < DISP_COUNT; dispIdx++)
    {
        g_disp[dispIdx].prodCtr = PROD_COUNT_DEF;
        g_disp[dispIdx].prod.price = PROD_PRICE_DEF;
    }
}

/********************************************************************************************************************
CREATED
Name:  DK
Date:  Mar. 09, 2018
Notes:
*********************************************************************************************************************/
bool CheckDispenserIndex(int dispIdx)
{
    return ((dispIdx >= 0) && (dispIdx < DISP_COUNT));
}

/********************************************************************************************************************
CREATED
Name:  DK
Date:  Feb. 27, 2018
Notes: Requires 2 digit (1-based) dispenser index formatted as string.

MODIFIED
Name:  DK
Date:  Mar. 09, 2018
Notes: Added error checking for params.
*********************************************************************************************************************/
cents_t ParseGetProdPrice(const char *dispParams)
{
    int dispIdx = atoi(dispParams) - 1;
    
    if(CheckDispenserIndex(dispIdx))
    {
        return g_disp[dispIdx].prod.price;
    }
    
    return 0;
}

/********************************************************************************************************************
CREATED
Name:  DK
Date:  Feb. 27, 2018
Notes: Requires 2 digit (1-based) dispenser index followed by 4 digit product price in cents formatted as string.
       E.g. 010250: dispenser 1, price $2.50
       
MODIFIED
Name:  DK
Date:  Mar. 09, 2018
Notes: Added error checking for params.
*********************************************************************************************************************/
cents_t ParseSetProdPrice(const char *dispParams)
{
    char dispParam1[3], dispParam2[5];  // 2 digit dispenser index + null, 4 digit price in cents + null
    
    memcpy(dispParam1, (dispParams + 0), 2);
    dispParam1[2] = NULL;
    
    memcpy(dispParam2, (dispParams + 2), 4);
    dispParam2[4] = NULL;
    
    int dispIdx = atoi(dispParam1) - 1;
    cents_t prodPrice = atoi(dispParam2);
    
    if(CheckDispenserIndex(dispIdx) && (prodPrice <= PROD_PRICE_MAX))
    {
        return (g_disp[dispIdx].prod.price = prodPrice);
    }
    
    return 0;
}

/********************************************************************************************************************
CREATED
Name:  DK
Date:  Feb. 27, 2018
Notes: Requires 2 digit (1-based) dispenser index formatted as string.

MODIFIED
Name:  DK
Date:  Mar. 09, 2018
Notes: Added error checking for params.
*********************************************************************************************************************/
productCount_t ParseGetProdCount(const char *dispParams)
{
    int dispIdx = atoi(dispParams) - 1;
    
    if(CheckDispenserIndex(dispIdx))
    {
        return g_disp[dispIdx].prodCtr;
    }
    
    return 0;
}

/********************************************************************************************************************
CREATED
Name:  DK
Date:  Feb. 27, 2018
Notes: Requires 2 digit (1-based) dispenser index formatted as string.

MODIFIED
Name:  DK
Date:  Mar. 09, 2018
Notes: Added error checking for params.
*********************************************************************************************************************/
productCount_t ParseResetProdCount(const char *dispParams)
{
    int dispIdx = atoi(dispParams) - 1;
    
    if(CheckDispenserIndex(dispIdx))
    {
        return (g_disp[dispIdx].prodCtr = PROD_COUNT_DEF);
    }
    
    return 0;
}

/********************************************************************************************************************
CREATED
Name:  DK
Date:  Mar. 31, 2018
Notes: See link below for spi example.
       https://docs.mbed.com/docs/mbed-os-api-reference/en/5.1/APIs/interfaces/digital/SPI/
*********************************************************************************************************************/
void InitSpi()
{
    g_spi.format(SPI_BIT_COUNT, SPI_FORMAT_PARAMS);
    g_spi.frequency(SPI_FREQ);
    
    g_spiSlaveSel.write(HIGH);  // deselect the device - see link in notes
}

/********************************************************************************************************************
CREATED
Name:  DK
Date:  Mar. 31, 2018
Notes: 
*********************************************************************************************************************/
void TxSpiDispenserContMsg(int dispIdx)
{
    int spiResp = 0, spiTxTries = SPI_TX_TRIES_MAX;
    
    if(CheckDispenserIndex(dispIdx))
    {
        while((spiResp != SPI_TX_RESP_SUCCESS) && (spiTxTries-- > 0))
        {
 #ifdef DBG_SPI
            g_term.printf("sending spi data: message:%d, attempt:%d\r\n", dispIdx, (SPI_TX_TRIES_MAX - spiTxTries));
#endif
            g_spiSlaveSel.write(LOW);           // select the device
            spiResp = g_spi.write(dispIdx);
            g_spiSlaveSel.write(HIGH);          // deselect the device
#ifdef DBG_SPI
            g_term.printf("spi response received:%d\r\n", spiResp);
#endif   
        }
    }
}

// security control *************************************************************************************************

/********************************************************************************************************************
CREATED
Name:  DK
Date:  Mar. 27, 2018
Notes:
*********************************************************************************************************************/
void IsrMachTilt(void)
{
    if(g_secSysEn)
    {
        g_secAlmBzr.write(ON);
    }
}

/********************************************************************************************************************
CREATED
Name:  DK
Date:  Mar. 27, 2018
Notes:
*********************************************************************************************************************/
void IsrMachOpen(void)
{
    if(g_secSysEn)
    {
        g_secAlmBzr.write(ON);
    }
}

/********************************************************************************************************************
CREATED
Name:  DK
Date:  Mar. 27, 2018
Notes:
*********************************************************************************************************************/
void InitSecSys(void)
{
    g_secSysEn = true;
    
    g_secAlmBzr.write(OFF);
    
    g_tiltSwMachFwd.fall(&IsrMachTilt);
    g_limitSwMachOpen.fall(&IsrMachOpen);
}

/********************************************************************************************************************
CREATED
Name:  DK
Date:  Mar. 27, 2018
Notes: Requires 1 digit state (0/1) formatted as string.
       If invalid params, returns current state.
       
MODIFIED
Name:  DK
Date:  Mar. 30, 2018
Notes: Cleaned up code.
*********************************************************************************************************************/
int ParseSetSecSysState(const char *secSysParams)
{
    int secSysState = atoi(secSysParams);
    
    if(secSysState == ENABLED)
    {
        g_secSysEn = true;
    }
    else if(secSysState == DISABLED)
    {
       g_secSysEn = false;
    }
    else
    {
        // invalid params
    }

    return g_secSysEn ? ENABLED : DISABLED;
}

/********************************************************************************************************************
CREATED
Name:  DK
Date:  Mar. 27, 2018
Notes: Requires 1 digit state (0/1) formatted as string.
       If invalid params, returns current state.
       
MODIFIED
Name:  DK
Date:  Mar. 30, 2018
Notes: Cleaned up code.
*********************************************************************************************************************/
int ParseSetSecAlmState(const char *secAlmParams)
{
    int secAlmState = atoi(secAlmParams);
    
    if(secAlmState == ON)
    {
        g_secAlmBzr.write(ON);
    }
    else if(secAlmState == OFF)
    {
       g_secAlmBzr.write(OFF);
    }
    else
    {
        // invalid params
    }
        
    return g_secAlmBzr.read();
}

// menu *************************************************************************************************************

/********************************************************************************************************************
CREATED
Name:  DK
Date:  Feb. 23, 2018
Notes: Returns true if the passcode has been entered. Else, returns false.
*********************************************************************************************************************/
bool UpdateCmpcBuff(uint32_t keyIdx)
{   
    // update the buffer
    g_cmpcBuff[g_cmpcBuffIdx++] = keyIdx;
    if(g_cmpcBuffIdx >= CM_PC_BUFF_SIZE)
    {
        g_cmpcBuffIdx = 0;
    }
    
    // check for passcode
    int8_t charCtr = CM_PC_BUFF_SIZE;
    uint8_t charIdx = g_cmpcBuffIdx;
    while(charCtr-- > 0)
    {
        if(charIdx <= 0)
        {
            charIdx = CM_PC_BUFF_SIZE - 1;
        }
        else
        {
            charIdx--;
        }
        
        if(g_keyTbl[g_cmpcBuff[charIdx]] != g_cmpcTbl[charCtr])
        {
            return false;    
        }
    }

    return true;
}

/********************************************************************************************************************
CREATED
Name:  DK
Date:  Feb. 24, 2018
Notes:
*********************************************************************************************************************/
void PrintVendMenuHeader(void)
{
    PrintDispMsg(1, "Vend Menu");
}

/********************************************************************************************************************
CREATED
Name:  DK
Date:  Feb. 24, 2018
Notes:
*********************************************************************************************************************/
void PrintVendMenuWelcome(void)
{
    PrintVendMenuHeader();
    PrintCredit();
}

/********************************************************************************************************************
CREATED
Name:  DK
Date:  Feb. 24, 2018
Notes:
*********************************************************************************************************************/
void PrintConfMenuHeader(void)
{
    PrintDispMsg(1, "Conf Menu");
}

/********************************************************************************************************************
CREATED
Name:  DK
Date:  Feb. 24, 2018
Notes:
*********************************************************************************************************************/
void PrintConfMenuWelcome(void)
{
     PrintConfMenuHeader();
     sprintf(
        g_msgBuff, 
        "%c=+,%c=x,%c=sl/rn",
        CM_NAV_CHAR_ENTER,
        CM_NAV_CHAR_EXIT,
        CM_NAV_CHAR_SCROLL_RET_MAIN);
     PrintDispMsg(2, g_msgBuff);
}

/********************************************************************************************************************
CREATED
Name:  DK
Date:  Feb. 24, 2018
Notes: Returns true if exit has been selected. Else, returns false.
*********************************************************************************************************************/
bool UpdateConfMenu(uint32_t keyIdx)
{
    // menu tracking
    static int8_t sclIdx = -1;          // scroll index: -1 = conf welcome, 0 to CM_OPT_COUNT = options
    static bool optSel = false;         // true if a conf option has been selected
    
    // option param tracking
    static bool paramsReqd = false;     // true if conf option params need to be collected
    static uint8_t optParamIdx = 0;
    static char optParams[7];           // max size is 2 digit index + 4 digit price + null
    
    if(g_keyTbl[keyIdx] == CM_NAV_CHAR_SCROLL_RET_MAIN)
    {
        if(optSel)
        {
            // return to main
            sclIdx = -1;
            optSel = false;
            paramsReqd = false;
            optParamIdx = 0;
            PrintConfMenuWelcome();
        }
        else
        {
            // scroll
            sclIdx++;
            if(sclIdx >= CM_OPT_COUNT)
            {
                sclIdx = 0;
            }
            switch(sclIdx)
            {
                case CM_OPT_IDX_MONEY_TOT_GET:
                    PrintDispMsg(2, "Get Total Money");
                break;
                case CM_OPT_IDX_MONEY_TOT_RST:
                    PrintDispMsg(2, "Rst Total Money");
                break;
                case CM_OPT_IDX_PROD_PRICE_GET:
                    PrintDispMsg(2, "Get Prod Price");
                break;
                case CM_OPT_IDX_PROD_PRICE_SET:
                    PrintDispMsg(2, "Set Prod Price");
                break;
                case CM_OPT_IDX_PROD_COUNT_GET:
                    PrintDispMsg(2, "Get Prod Count");
                break;
                case CM_OPT_IDX_PROD_COUNT_RST:
                    PrintDispMsg(2, "Rst Prod Count");
                break;
                case CM_OPT_IDX_SEC_SYS_STATE_GET:
                    PrintDispMsg(2, "Get SecSys State");
                break;
                case CM_OPT_IDX_SEC_SYS_STATE_SET:
                    PrintDispMsg(2, "Set SecSys State");
                break;
                case CM_OPT_IDX_SEC_ALM_STATE_GET:
                    PrintDispMsg(2, "Get SecAlm State");
                break;
                case CM_OPT_IDX_SEC_ALM_STATE_SET:
                    PrintDispMsg(2, "Set SecAlm State");
                break;
                default:
                    // todo: error handling
                break;
            }
        }
    }
    else if((g_keyTbl[keyIdx] == CM_NAV_CHAR_ENTER) && (sclIdx != -1))
    {   
        // enter has been pressed and the scroll index points at an option (not at main conf menu)
        optSel = true;
        ClearDispAll();        
        switch(sclIdx)
        {
            case CM_OPT_IDX_MONEY_TOT_GET:
                paramsReqd = false;
                PrintDispMsg(1, "Money:");
                FormatMoney(g_msgBuff, GetTotVmMoney());
                PrintDispMsg(2, g_msgBuff);
            break;
            case CM_OPT_IDX_MONEY_TOT_RST:
                paramsReqd = false;
                PrintDispMsg(1, "Money:");
                ResetVmMoney();
                FormatMoney(g_msgBuff, 0);
                PrintDispMsg(2, g_msgBuff);
            break;
            case CM_OPT_IDX_PROD_PRICE_GET:
                paramsReqd = true;
                PrintDispMsg(1, "Enter Index");
            break;
            case CM_OPT_IDX_PROD_PRICE_SET:
                paramsReqd = true;
                PrintDispMsg(1, "Enter IndexPrice");
            break;
            case CM_OPT_IDX_PROD_COUNT_GET:
                paramsReqd = true;
                PrintDispMsg(1, "Enter Index");
            break;
            case CM_OPT_IDX_PROD_COUNT_RST:
                paramsReqd = true;
                PrintDispMsg(1, "Enter Index");
            break;
            case CM_OPT_IDX_SEC_SYS_STATE_GET:
                paramsReqd = false;
                PrintDispMsg(1, "State:");
                sprintf(g_msgBuff, "%i", g_secSysEn ? ENABLED : DISABLED);
                PrintDispMsg(2, g_msgBuff);
            break;
            case CM_OPT_IDX_SEC_SYS_STATE_SET:
                paramsReqd = true;
                PrintDispMsg(1, "Enter State");
            break;
            case CM_OPT_IDX_SEC_ALM_STATE_GET:
                paramsReqd = false;
                PrintDispMsg(1, "State:");
                sprintf(g_msgBuff, "%i", g_secAlmBzr.read());
                PrintDispMsg(2, g_msgBuff);
            break;
            case CM_OPT_IDX_SEC_ALM_STATE_SET:
                paramsReqd = true;
                PrintDispMsg(1, "Enter State");
            break;
            default:
                // todo: error handling
            break;
        }   
    }
    else if(optSel && paramsReqd)
    {
        optParams[optParamIdx++] = g_keyTbl[keyIdx];
        optParams[optParamIdx] = NULL;
        PrintDispMsg(2, optParams);
        switch(sclIdx)
        {
            case CM_OPT_IDX_PROD_PRICE_GET:
                if(optParamIdx == 2)
                {
                    // 2 digit index has been entered
                    paramsReqd = false;
                    wait(1);
                    PrintDispMsg(1, "Price:");
                    FormatMoney(g_msgBuff, ParseGetProdPrice(optParams));
                    PrintDispMsg(2, g_msgBuff);
                }
            break;
            case CM_OPT_IDX_PROD_PRICE_SET:
                if(optParamIdx == 6)
                {
                    // 2 digit index + 4 digit price has been entered
                    paramsReqd = false;
                    wait(1);
                    PrintDispMsg(1, "Price:");
                    FormatMoney(g_msgBuff, ParseSetProdPrice(optParams));
                    PrintDispMsg(2, g_msgBuff);
                }
            break;
            case CM_OPT_IDX_PROD_COUNT_GET:
                if(optParamIdx == 2)
                {
                    // 2 digit index has been entered
                    paramsReqd = false;
                    wait(1);
                    PrintDispMsg(1, "Count:");
                    sprintf(g_msgBuff, "%i", ParseGetProdCount(optParams));
                    PrintDispMsg(2, g_msgBuff);
                }
            break;
            case CM_OPT_IDX_PROD_COUNT_RST:
                if(optParamIdx == 2)
                {
                    // 2 digit index has been entered
                    paramsReqd = false;
                    wait(1);
                    PrintDispMsg(1, "Count:");
                    sprintf(g_msgBuff, "%i", ParseResetProdCount(optParams));
                    PrintDispMsg(2, g_msgBuff);
                }
            break;
            case CM_OPT_IDX_SEC_SYS_STATE_SET:
                if(optParamIdx == 1)
                {
                    // 1 digit state has been entered
                    paramsReqd = false;
                    wait(1);
                    PrintDispMsg(1, "State:");
                    sprintf(g_msgBuff, "%i", ParseSetSecSysState(optParams));
                    PrintDispMsg(2, g_msgBuff);
                }
            break;
            case CM_OPT_IDX_SEC_ALM_STATE_SET:
                if(optParamIdx == 1)
                {
                    // 1 digit state has been entered
                    paramsReqd = false;
                    wait(1);
                    PrintDispMsg(1, "State:");
                    sprintf(g_msgBuff, "%i", ParseSetSecAlmState(optParams));
                    PrintDispMsg(2, g_msgBuff);
                }
            break;
            default:
                // todo: error handling
            break;
        }
    }
    else if(g_keyTbl[keyIdx] == CM_NAV_CHAR_EXIT)
    {
        // reset variables to main conf menu
        sclIdx = -1;
        optSel = false;
        paramsReqd = false;
        optParamIdx = 0;
        
        return true;
    }
    
    return false;
}

/********************************************************************************************************************
CREATED
Name:  DK
Date:  Mar. 09, 2018
Notes:
*********************************************************************************************************************/
void ProcessCustRequest(uint32_t keyIdx)
{
    if(g_keyTbl[keyIdx] == VM_CHAR_RET_CHANGE)
    {
        ReturnCredit();
    }
    else if((g_keyTbl[keyIdx] >= '0') && (g_keyTbl[keyIdx] <= '9'))
    {
        // numeric keypad character

        int dispIdx = g_keyTbl[keyIdx] - '0';   // get the numeric value of the character
        dispIdx--;                              // convert from 1-based to 0-based dispenser index
        if(CheckDispenserIndex(dispIdx))
        {
            if((g_credit >= g_disp[dispIdx].prod.price) && (g_disp[dispIdx].prodCtr > 0))
            {
                g_credit -= g_disp[dispIdx].prod.price;
                PrintCredit();
                
                g_disp[dispIdx].prodCtr--;
                TxSpiDispenserContMsg(dispIdx);
            }
        }
    }
}

// keypad ***********************************************************************************************************

/********************************************************************************************************************
CREATED
Name:  DK
Date:  Feb. 23, 2018
Notes:
*********************************************************************************************************************/
uint32_t CbKeyPress(uint32_t keyIdx) 
{
    static time_t tKeyPress = 0;
    
    if(difftime(time(NULL), tKeyPress) >= KP_PRESS_WAIT_S_MIN)
    {
        tKeyPress = time(NULL);
#ifdef DBG_KEYPAD
        g_term.printf("idx:%d, key:%c\r\n", keyIdx, g_keyTbl[keyIdx]);
#endif
        if(g_vmMode == VM_MODE_CONF)
        {
            if(UpdateConfMenu(keyIdx))
            {
                // the user has chosen to exit conf
                g_vmMode = VM_MODE_VEND;
                ClearDispAll();
                PrintVendMenuWelcome();
            }
        }
        else // (g_vmMode == VM_MODE_VEND)
        {
            if(UpdateCmpcBuff(keyIdx))
            {
                // the passcode has been entered
                g_vmMode = VM_MODE_CONF;
                ClearDispAll();
                PrintConfMenuWelcome();
            }
            else
            {
                ProcessCustRequest(keyIdx);
            }
        }
    }

    return 0;
}

// initialization ***************************************************************************************************

/********************************************************************************************************************
CREATED
Name:  DK
Date:  Feb. 23, 2018
Notes:
*********************************************************************************************************************/
void InitSys(void)
{
    set_time(MBED_RTC_TIME_DEF);
    
    ClearDispAll();
    
    ResetVmMoney();
    
    InitCoinSensors();
    
    ResetDispensers();
    
    InitSpi();
    
    InitSecSys();
    
    // initialize config menu passcode
    for(int i = 0; i < CM_PC_BUFF_SIZE; i++)
    {
        g_cmpcBuff[i] = KP_IDX_CHAR_0;
    }
    
    g_vmMode = VM_MODE_VEND;
    PrintVendMenuWelcome();
    
    g_keypad.attach(&CbKeyPress);
    g_keypad.start();
}

// main *************************************************************************************************************

/********************************************************************************************************************
CREATED
Name:  DK
Date:  Feb. 23, 2018
Notes:
*********************************************************************************************************************/
int main() 
{
    InitSys();
    
    while (true)
    {
        __wfi();    // wait for interrupt (key press)
    }
}