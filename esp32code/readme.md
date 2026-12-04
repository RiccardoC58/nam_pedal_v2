# NAM_pedal_v2: A Full NAM A2 pedal running on esp32S3DevKit, with html GUI and MIDI, derived from "COYOPEDAL" project 
## Short Story of the development
This project starts from the development COYOPEDAL, an excellent solution developed by Arm...
Nevetheless, I found this solution, based on GEASTACK and running in a rather complex environment, out of my complete control, so I decided to abandon the GEASTACK and use the ESP-IDF environment under VS-CODE. Moreover, I was interested to use the cheap Esp32S3-devkit and in a next future the Esp32P4-pico Wifi, that embeds an es8311 codec interfaced thru I2S.
For this reaso, I configured the Coypedal code as a VS-CODE project and did some further development as:

a) Inclusion of a wired Midi interface to control amplifier and dsp bypassa and enabling of effects

b) Develpment of an html User interface connected thru USB, since the WiFi was generating stack overflow and required resources not compatible with the real time processing of NAM and DSP effects.

c) Integration of a Behringer UMC22 audio board

The User interface allows a near complete control of the board and import of .namb profiles. Generation of these profiles is done by a companion code.
With respect to the Coyopedal solution, the mainteinance mode is no more needed.

## Using the pedal
The use is simple: 

a) connect the audio board to USB

b) power up the pedal (thru the com port or directly providing a 5V source), and wait for about 15 seconds (the time needed to start and load a factory profile, default at startup)

c) Start the html interface using the "index.html" avaliable on https://github.com/RiccardoC58/NAM_A2_for_Esp32S3 on the pc or on a mobile phone connected to the com port and connect the usb.
(the mobile phone may need an usb-otg cable)

Notes

1) most of audio boards have low input impedance, not compatible with the guitar pickup impedance. A pratical solution is the use of a wireless audio dongle connecting the guitar to the board.

2) Imported models, once tuned, are loaded in about 500 mS whereas factory models are not cached: require tuning and need about 10 seconds. Tuning of imported model is done once and the whole cycle (tranfer, load, tune) may require some minutes

# Loading the code
The project is available as source code as bin code. The bin code can be loaded directly from VS-CODE esp-idf environment or using the Espressif FlashDownloadToool  code, with the following bin codes: bootloader, pedal_code, partition and OTA (see picture)

## About the hardware
Midi interface requires some components and wirings: the high level schematic diagram is in the following picture

![Schematic diagram](pictures/ESP32_schematics.png)
Note that the usb-otg bypass (red short line) is needed if the usb board is not self powered.