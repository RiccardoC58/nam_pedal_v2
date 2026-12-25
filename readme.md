# NAM_pedal_v2: A Full NAM A2 pedal running on esp32S3DevKit, with html GUI and MIDI interfaces derived from "COYOPEDAL" project 
## Short Story of the development
This project starts from the development of COYOPEDAL, an excellent solution developed by Armagan Amcalar.
Nevetheless, I found this solution, based on GEASTACK and running in a rather complex environment, out of my complete control, so I decided to abandon the GEASTACK and use the ESP-IDF environment under VS-CODE. Moreover, I was interested to use the cheap Esp32S3-devkit and in a next future the Esp32P4-pico Wifi, that embeds an es8311 codec interfaced thru I2S.
For this reason, I configured the original Coypedal code as a VS-CODE project without GEASTACK and did some further development as:

a) Inclusion of a wired Midi interface to control amplifier and dsp effects, including a separate bypass for amp and effects

b) Develpment of an html User interface connected thru USB, since the WiFi was generating stack overflow and required resources not compatible with the real time processing of NAM and DSP effects.

c) Integration of a Behringer UMC22 audio board

The User interface allows a near complete control of the board and import of .namb profiles. Generation of these profiles is done by a companion code.
With respect to the Coyopedal solution, the mainteinance mode is no more needed.

Project Address: <https://github.com/RiccardoC58/nam_pedal_v2>

The source code, even if working, still contains dead code that will be eliminated in the next release.

## Using the pedal
The use is simple: 

a) connect the audio board to USB

b) power up the pedal (thru the com port or directly providing a 5V source), and wait for about 15 seconds (the time needed to start and load a factory profile, default at startup)

c) Start the html interface using the "index.html" avaliable on https://github.com/RiccardoC58/NAM_A2_for_Esp32S3 on the pc or on a mobile phone connected to the com port and connect the usb.
(the mobile phone may need an usb-otg cable)

Notes

1) most of audio boards have low input impedance, not compatible with the guitar pickup impedance. A pratical solution is the use of a wireless audio dongle connecting the guitar to the board.

2) Imported models, once tuned, are loaded in about 500 mS whereas factory models are actually not cached: require tuning and need about 10 seconds to load. Tuning of imported model is done once and the whole cycle (tranfer, load, tune) may require some minutes

#  About the GUI
The user interface is written in HTML and bootstrap javascript. I am not a js guru, so the interface is basic and probably not optimised. The main page is shown here. the USB cable must be connected between an android platform or PC and the "com" port of the esp32S3 devkit.
![GUI Interface](pictures/GUI.png). To use the GUI. the file "index.html" must be copied on the PC or accessed at https://github.com/RiccardoC58/NAM_A2_for_Esp32S3. The interface works for sure with Chrome and Microsoft Edge.
Note that the funztionality relevent to Cabinet IR is present in the interface but still under test, so not working in the solution

# Loading the code on Esp32S3-Devkit
The project is available as source code as well as bin code. Once compiled  he bin code can be loaded directly from VS-CODE esp-idf environment or using the Espressif FlashDownloadToool  code (binaries folder), with the following bin codes: bootloader, pedal_code, partition (see picture)
![binaries loader](pictures/bin_loader.png). In the initial page set esp32s3 and set the files and adresses as shown, then connect and select the com port, erase the chip and the press start.

## About the hardware
Midi interface requires some components and wirings: the high level schematic diagram is in the following picture

![Schematic diagram](pictures/ESP32_schematics.png)
Note that the usb-otg bypass (red short line) is needed if the usb board is not self powered.

The picture below shows the proposed solution monted ona PCB, integrating an optocupler to allow midi control. To debug the code, when pin 21 is shorted to ground and debug messages are sent to com port whereas the user interface uses UART and an uart to USB on pin 18 (TX) and 8 (TX) 
![The board](pictures/20261204_193534.jpg)


## NAM to NAMB conversion
To speedup loading of amplifier profiles, NAM A2 files are converted to namb. The gui page "pedal management" can be used for profiles upload and management of presets. A converter running under windows is included in the project foder (namb files), togheter with NAMB files, downloaded from of some reference amplifiers (Fender Clean, Fender deluxe reverb, vox-ac30, Marshall jcm800). 
The converter syntax is: "nam_converter --slim 1 <input nam file> out namb file>

## Double boot option
Actually I am using the padal with a double boot, in order to be able to select between a code able to add a MIDI interface to Tonex One and the NAM A2 pedal functionality. Since this may not be of interest undefine the "double boot" parameter in the source code before compiling the solution

