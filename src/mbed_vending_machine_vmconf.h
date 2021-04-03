/*
NOTES

Libraries:
https://os.mbed.com/users/yoonghm/code/keypad/
https://os.mbed.com/users/ms523/code/Terminal/
https://os.mbed.com/users/tlunzer/code/TextLCD/

Time Config:
https://os.mbed.com/docs/latest/reference/time.html
https://os.mbed.com/blog/entry/103/

Communication:
https://docs.mbed.com/docs/mbed-os-api-reference/en/5.1/APIs/interfaces/digital/SPI/

Debug:
If a debug mode is enabled, PRINT_VM_TERM should be disabled. Debug messages are printed out terminal
*/

// Menu ******************************************************************************************************
#define PRINT_VM_TERM
#define PRINT_VM_LCD

// Debug *****************************************************************************************************
//#define DBG_KEYPAD
//#define DBG_SPI