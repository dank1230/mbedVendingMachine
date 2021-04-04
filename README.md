# mbedVendingMachine

A vending machine controller that uses MBED.

## Features

* Basic vending machine functionality (accepting coins, dispensing products)
* Product dispensing via stepper motors
* Keypad for selecting purchase items
* Config menu available to machine owner via passcode for system setup
* Security system with limit switch to detect if the machine has been opened and tilt switch to detect if the machine has been tilted

## Hardware

[MBED LPC1768](https://os.mbed.com/platforms/mbed-LPC1768/)

[3x4 Keypad](https://www.adafruit.com/product/1824)

[Stepper Motors](https://www.amazon.ca/Kuman-Stepper-arduino-28BYJ-48-Breadboard/dp/B01IP2R0CU/ref=sr_1_5?dchild=1&keywords=arduino+stepper+motor&qid=1617491556&sr=8-5)

[2x16 LCD Display](https://www.amazon.ca/KEYESTUDIO-Display-Backlight-Arduino-Raspberry/dp/B0177XQE7K/ref=sr_1_4?dchild=1&keywords=2x16+LCD&qid=1617491579&sr=8-4)

![Breadboard](/img/breadboard.jpg)
![Schematic](/img/schematic.jpg)

## Instructions

**Money Control:** At this time, only quarters, loonies, and toonies are accepted. Customer credit is tracked and displayed via the LCD menu screen. Change is returned to the customer by issuing the fewest possible coins, largest to smallest. Total money in the machine is tracked and available to the machine owner via the config menu.

**Product Control:** Motors are activated upon single-digit dispenser index selected via keypad. A rotating coil should be attached to each motor to move product.

**Security System:** Security options can be enabled using the config menu. Alarm conditions are available to detect if the machine has been opened or tilted.

**Config Menu:** Enter the passcode 123 into the keypad while at the vend menu to enter the config menu. The main config menu will display “Conf Menu” and the navigation keys. Press the 0 (zero) key at any time while in config menu to return to the vend menu. Press # to scroll through options. The \* key is used to select an option. Press the # key at any time after an option has been selected to return to the main config menu.

**Keypad Input Summary**

|Key Symbol|Menu|Function|
|:---------|:---|:-------|
|0-9|Vend|Dispense Product 0-9|
|#|Vend|Change Return|
|#|Config|Scroll, Return to Main Config Menu|
|\*|Config|Enter (Select Menu Option)|
|0|Config|Exit Config Menu and Return to Vend Menu|

**Config Menu Summary**

[comment]: <> (Had to add nbsp characters to get the column with for the option column to look nice.)

|Option &nbsp; &nbsp; &nbsp; &nbsp; &nbsp; &nbsp; &nbsp; &nbsp; &nbsp; &nbsp; &nbsp; &nbsp; &nbsp; &nbsp; &nbsp; &nbsp; &nbsp; |Input|Example Input| Output| Example Output|
|:---|:---|:---|:---|:---|
|Get Total Money|N/A|N/A|Total money in machine|Money:<br>$5.00|
|Rst Total Money|N/A|N/A|$0.00 upon successful money reset|Money:<br>$0.00|
|Get Prod Price|2-digit (1-based) dispenser index|01 (dispenser 1)|Current product price for selected dispenser|Price:<br>$2.50|
|Set Prod Price|2-digit (1-based) dispenser index, 4 digit price in cents|010250 (dispenser 1, price $2.50)|New product price for selected dispenser|Price:<br>$2.50|
|Get Prod Count|2-digit (1-based) dispenser index|01 (dispenser 1)|Current product count for selected dispenser|Count:<br>5|
|Rst Prod Count|2-digit (1-based) dispenser index|01 (dispenser 1)|Max product count for select dispenser|Count:<br>10|
|Get SecSys State|N/A|N/A|Current security system state|State:<br>1|
|Set SecSys State|1-digit state|1 (ON) or 0 (OFF)|New security system state|State:<br>1|
|Get SecAlm State|N/A|N/A|Current security alarm state|State:<br>1|
|Set SecAlm State|1-digit state|1 (ON) or 0 (OFF)|New security alarm state|State:<br>1|
