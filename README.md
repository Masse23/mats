# mats
midi controller for Axe-fx fm3
The controller is based on esp32 module as it does have an extra hardware UART that can be used for midi communication without conflicting with serial1 for programming and debugging. 8 extra buttons in two rows where first row switches between scene 1 to 4. Second row controlling 4 effects within the preset. Buttons are routed to a shift register, 74hc165.
One 2.1" i2c oled for each button communicating through 8 channel i2c multiplexer.
FM3 midi interface is 5v, while rest is 3.3v. 12v power is taken from the fas link connection on the fm3 and regulated to 5v which also supplies the midi out circuit. 
midi circuit is a standard build with optocoupler, 6n138, on input and dual transistor buffer on output.
Software listens to midi in upon program change from the fm3, updates the scene and effects displays with names and indicate which is active with max brightness and underlined text on corresponding display. 
Code has a priority list for effects in the code so favourite effects are always displayed if in the preset.
