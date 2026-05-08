# Cheetah: A New Paradigm for Battery-Free Wearables

### About Project 

This project includes the hardware and software design of a battery-free wearable device with fast-charging capability, developed by Nokia Bell Labs.


### Rationale

Despite decades of research on battery-free systems, their adoption in everyday electronics remains limited. Interactive Internet of Things devices such as wearables, personal trackers, and health monitors are increasingly widespread, yet almost all depend on batteries that are environmentally harmful, slow to charge, and have limited lifespans. Existing battery-free devices have seen use only in niche applications with minimal user interaction, primarily due to slow energy harvesting, frequent power interruptions, and restricted sensing capabilities under tight energy constraints. To address these limitations, we present Cheetah, a battery-free architecture that charges rapidly and reliably from ubiquitous wireless chargers, reduces power consumption, and enhances usability.

![Demo image](images/cheetah_teaser.JPG)

### Features

- Fast charge battery-free devices using capacitors in seconds. 
- Switch between NFC and Qi seamlessly. 
- Low power sampling circuitry. 
- Improved power management for sensors. 

### Hardware 

#### Overview

![Labelled hardware](images/cheetah_labelled.png)

A - ST25DV NFC Tag, B - BQ51013C Qi power receiver, C - MAX40200
ideal diode, D - SIP32432DR3 power switch, E - AM1805 RTC, F - ISL9122A buck-boost converter, G - STM32U031 MCU, H - debug port, I -
MAXM86161 Photoplethysmography (PPG) sensor, J - LSM6DSOX IMU, (Back) K - pushbutton, L - primary capacitor connector, M - secondary
capacitor connector, N - display connector, O - Qi antenna connector, P - NFC antenna connector. 

#### Design files

The project was developed using Kicad v6, and the project files can be found [here](hardware/kicad/). The project can be opened using the free and open source software Kicad to view and edit the schematic and layout files. 

![Kicad screenshot](images/kicad.png)

The schematic file can also be found [here](hardware/schematic/output.pdf) in pdf file format. Key datasheets of the components used are located [here](hardware/datasheets/). The datasheets for other compoenents can be found by looking up the part number from the schematic. 

### Software 

The firmware can be found [here](software/) along with instructions on how to build and flash the code in the readme file [here](software/README.md).

### Citing this work

The results from this work are published in a research article in Sensys 2026. 

Vivian Dsouza, Przemysław Pawełczak, Alessandro Montanari, and Ashok
Samraj Thangarajan. 2026. Cheetah: A New Paradigm for Battery-free Wear-
able Devices. In ACM/IEEE International Conference on Embedded Artificial
Intelligence and Sensing Systems (SenSys ’26), May 11–14, 2026, Saint Malo,
France. ACM, New York, NY, USA, 13 pages. https://doi.org/10.1145/3774906.3802775

### Copyright

<img src="images/by-nc-nd.png" alt="Demo" width="20%">

This work is licensed under a Creative Commons Attribution-NonCommercial-
NoDerivatives 4.0 International License.

© 2026 Copyright held by the owner/author(s).

<img src="images/nokia-bell-labs.png" alt="Demo" width="30%">

<img src="images/tu-delft.png" alt="Demo" width="30%">

ACM ISBN 979-8-4007-2309-4/26/05
https://doi.org/10.1145/3774906.3802775






