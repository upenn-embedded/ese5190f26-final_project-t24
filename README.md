{::comment}

# Final Project

**Team Number:**
T24
**Team Name:**
GripGuru

| Team Member Name  | Email Address                  |
| ----------------- | ------------------------------ |
| Joseph Busch      | jbusch31@engineering.upenn.edu |
| Jeshnu Ganesh Raj | jeshnusk@engineering.upenn.edu |
| Kelu Liu          | kliu8@engineering.upenn.edu    |

**GitHub Repository URL: [github.com/upenn-embedded/ese5190f26-final_project-t24](https://github.com/upenn-embedded/ese5190f26-final_project-t24)**

**GitHub Pages Website URL:** [upenn-embedded.github.io/ese5190f26-final_project-t24](https://upenn-embedded.github.io/ese5190f26-final_project-t24/)

## Final Project Proposal

### 1. Abstract

We aim to create a grip strength sensor that will use feedback to induce the user to grip the device with a predetermined force, and read the EMG data that their forearm muscles produce while working to hold that force. This device will provide physical therapists with an EMG to Force ratio that they can use to track the progression of their patients with wrist injuries.

### 2. Motivation

Grip strength is an important factor in the rehabilitation of injuries such as carpal tunnel syndrome, tennis elbow and arthritis. As patients progress they aim to strengthen their grip strength and track this progress with a hand dynamometer that records the force of a user's grip. With current technology, therapists can track the change in patient’s grip strength, but have no way of tracking if these changes are caused by an increase in muscle strength, or other factors such as pain or fatigue. Our project will include EMG muscle activity sensing of the muscles recruited by grip so that therapists can better understand their patient’s progress.

### 3. System Block Diagram

![1792962176050](image/README/1792962176050.png)

### 4. Design Sketches

![1792963216989](image/README/1792963216989.png)

### 5. Software Requirements Specification (SRS)

**5.1 Definitions, Abbreviations**

EMG: Electromyography

**5.2 Functionality**

| ID     | Description                                                                                                                                                                      |
| ------ | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| SRS-01 | The EMG sensor’s outputs will be measured every 1ms via the board’s ADC                                                                                                        |
| SRS-02 | The 14 bit I2C input from the force sensor is polled every 1ms to check if it is within range.                                                                                   |
| SRS-03 | Interrupt for push button to switch between different desired grip strength levels (3-5 levels) as required by user.                                                             |
| SRS-04 | Interface with LCD screen to provide data about level user is on and directions. This is in addition to the Force and EMG data to be displayed. Data provided updates every 50ms |
| SRS-05 | Interface with ESP32 WiFi module to send EMG and Force sensor data to external data logger for every 100ms.                                                                      |
| SRS-06 | Process EMG and force sensor readings using a filtering or averaging techniques to reduce noise and fluctuations.                                                                |

### 6. Hardware Requirements Specification (HRS)

**6.1 Definitions, Abbreviations**

EMG: Electromyography

**6.2 Functionality**

| ID     | Description                                                                                                                                                                                                        |
| ------ | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| HRS-01 | The grip-force sensor shall use a force sensor capable of measuring forces from 0 to at least 100 N.                                                                                                              |
| HRS-02 | The EMG sensing circuit shall provide a conditioned analog output within the microcontroller's 0-5 V ADC input range and produce a measurable signal change of at least 50 mV between muscle rest and contraction. |
| HRS-03 | The force-sensing circuit shall use an I2C interface, capable of providing at least 10 samples per second.                                                                                                         |
| HRS-04 | The device shall include an LED feedback array with at least three independently controllable LEDs to indicate different grip-force levels.                                                                        |
| HRS-05 | The device shall include an SPI-connected display with a resolution of at least 128 x 64 pixels to support visualization of EMG and grip-force data.                                                               |
| HRS-06 | The device shall be powered by a battery through a voltage regulator capable of maintaining a 5.0 V +/-5% output under a 50-200 mA load.                                                                          |
| HRS-07 | The grip assembly shall withstand at least 20 repeated applications of 100 N of grip force without structural damage or loss of electrical connections.                                                            |
| HRS-08 | The device shall provide a physical input interface for target-force selection, such as on-device buttons, a rotary encoder, or an electrically isolated external control connection.                              |

### 7. Bill of Materials (BOM)

[https://docs.google.com/spreadsheets/d/12RS9plEs6BKs7iPkTYtCwTbkQjxV0Q7cRTIJeO8bpvc/edit?usp=sharing](https://docs.google.com/spreadsheets/d/12RS9plEs6BKs7iPkTYtCwTbkQjxV0Q7cRTIJeO8bpvc/edit?usp=sharing)

### 8. Final Demo Goals

1. The live demo will demonstrate how users set a target grip force, receive real-time feedback, maintain the target force for five seconds, and receive an indication when the target is reached.
2. Live EMG and calibrated grip force will be shown on the device display. If an electrically isolated output path is available, a laptop can project a live plot; otherwise the team will present the device display or previously recorded data.

### 9. Sprint Planning

| Milestone  | Functionality Achieved                                                                   | Distribution of Work                                                                                               |
| ---------- | ---------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------ |
| Sprint #1  | Force sensing and feedback                                                               | Joseph: Force set functionality and screen display<br />Jeshnu: Force sensor calibration<br />Kelu: User feedback |
| Sprint #2  | EMG sensing and data output                                                              | Joseph: EMG output and Blynk data logging <br />Jeshnu: Power supply and other outputs<br />Kelu: EMG sensing    |
| MVP Demo   | Combine force and EMG sensing for basic device functinality with independent power setup | Work together to combine device functionalities                                                                    |
| Final Demo | Polish EMG data output and device package                                                | Work together to combine device functionalities                                                                    |

**This is the end of the Project Proposal section. The remaining sections will be filled out based on the milestone schedule.**

## Sprint Review #1

### Last week's progress

We've set up the LCD screen and force set functionality (SRS-03, SRS-04, HRS-05 and HRS-08). We are still working on getting the Force Sensor's I2C protocol setup at the time of checkoff, which once complete will give us necessary data to test HRS-01, HRS-03, HRS-04, and SRS-02.

### Current state of project

Once we get past the Force Sensor bottleneck, we will be on track with our planned progress.

### Next week's plan

Next week, we will focus on setting up our EMG sensor and wireless data output though the ESP-32, along with our power setup. Joey will focus on the wireless data output, Kelu will focus on setting up the EMG sensor and Jeshnu will focus on power.

## Sprint Review #2

### Last week's progress

This week, we finished the Blynk wireless setup, got the force and EMG sensors working and setup the feedback mechanism: HRS-01- Force Sensor, HRS-02- EMG sensor, HRS-03- I2C, HRS-04- feedback, SRS-01- EMG/ADC, SRS-02- I2C/Force, SRS-5- Blynk, SRS-06- filtering. We also changed HRS-06 from using a 9V battery to using any battery that achieves our power needs, since we are now using a LiPo, and changed SRS-05 from sending data from every 50ms to every 100ms since 100ms is the max data speed that blynk will support.

Code verification for SRS-01:

![1795200407442](image/README/1795200407442.png)

Code Verification for SRS-05:

![1795200425226](image/README/1795200425226.png)

Logic Verification for HRS-03 and SRS-02:

![alt text](image/README/Forcei2cdata.png)

Photo Verification for HRS-04 (LED color vs force value):

![1795201340152](image/README/1795201340152.jpg)![1795201360651](image/README/1795201360651.jpg)![1795201380650](image/README/1795201380650.jpg)

Photo Verification for HRS-01 (Sensor can handle >100 N):

![1795201429806](image/README/1795201429806.jpg)

Code snippet for SRS-06:

![1795201567327](image/README/1795201567327.png)

Photo Verification for HRS-02 (164 closed fist vs 28 open fist):

![1795201876924](image/README/1795201876924.jpg)
![1795201886077](image/README/1795201886077.jpg)

### Current state of project

We are in a good place regarding our requirements, and have hit most of them on the timeline. From our requirements we are only missing HRS-06 and HRS-07, which we are working on.

### Next week's plan

For our MVP demo, we will improve our force sensing values for better operation, finish our power setup, 3D print our prototype gripper and fix any bugs.

## MVP Demo

This week, we finished our final hardware requirements, HRS-06: battery power and HRS-07: the grip housing. Our grip housing is 3D printed with PLA and is proved robust enough to withhold repeated squeezes up to 100 N. We used a 3.7 V LiPo battery that is boosted up to 5V to power our system.

Photos of our Grip Housing (HRS-07):

![alt text](IMG_6840.png)

![1795623144717](image/README/1795623144717.png)

![1795623186272](image/README/1795623186272.png)

Battery Verification (HRS-06):
![1795623130544](image/README/1795623130544.png)

Our system block diagram is largely the same from our project proposal. The only differences are that we included a PWM controlled buzzer and that we did not include an On/Off LED, since the user will know if the device is on by checking if the screen is on.
![1795622746534](image/README/1795622746534.png)

At this point, we have achieved all of our hardware and software requirements.

To prepare for our final presentation, we will create a case for our hardware and improve our GUI and how we present data to the user.

The only risk that we have identified is that out power control circuitry gets hot when we charge the battery. We plan to mitigate this risk by adding a heat sink and adding proper ventilation to our hardware case.

{:/comment}

## Final Report

The goal of this project was to create a smarter grip dynamometer. Grip strength is an important metric for patients recovering from wrist and arm injuries such at tennis elbow and carpal tunnel. The GripGuru combines a grip force sensor with an EMG sensor that tracks muscle activity in the forearm as a patient squeezes. The idea is to track how hard a patient's muscles work to maintain the same grip force over the course of their recovery. This extra data will give an athletic trainer or physical therapist deeper insights into their patient's recovery process and allow them to better guide the patients rehabilitation. 

link to our site: [upenn-embedded.github.io/ese5190f26-final_project-t24](https://upenn-embedded.github.io/ese5190f26-final_project-t24/)

### 1. Video

Here is the link to our video: [drive.google.com/file/d/1MDawLlB5-4A26IgADEIBVLmtGKsQzHjB/view?usp=sharing](https://drive.google.com/file/d/1MDawLlB5-4A26IgADEIBVLmtGKsQzHjB/view?usp=sharing)

### 2. Images

![1796597554901](image/README/1796597554901.png)![1796597562925](image/README/1796597562925.png)![1796597570378](image/README/1796597570378.png)

![1796597523309](image/README/1796597523309.jpg)

![1796597545515](image/README/1796597545515.jpg)

### 3. Results

We evaluated our final GripGuru system against the SRS, HRS, and final demo goals from our project proposal, including the changes made during our sprint reviews. The results below include code, oscilloscope, logic analyzer, and photo verification.

#### 3.1 Software Requirements Specification (SRS) Results

| ID     | Description                                                                                                                       | Validation Outcome                                                                                                                                                                                                                                                                               |
| ------ | --------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| SRS-01 | The EMG sensor's output shall be measured every 1 ms via the board's ADC.                                                         | **Confirmed.** Timer1 generates a 1 kHz sampling frequency. The 1 ms sampling interval was verified using an oscilloscope.                                                                                                                                                                 |
| SRS-02 | The 14-bit I2C input from the force sensor shall be polled every 1 ms to check whether the measured force is within range.        | **Achieved with modification.** I2C communication was verified using a logic analyzer. The final force acquisition interval was changed to approximately 100 ms to accommodate the sensor's conversion time. The revised interval was verified using an oscilloscope.                      |
| SRS-03 | Push-button interrupts shall allow the user to select different desired grip-strength levels (3–5 levels).                       | **Functionality achieved.** Two push buttons use pin-change interrupts to increase or decrease the target force. The firmware supports ten nonzero target levels from 10 to 100 N in 10 N increments; 0 N disables target-based feedback and hold detection.                               |
| SRS-04 | The LCD shall display the selected force level, instructions, force measurements, and EMG measurements, with updates every 50 ms. | **Achieved with modification.** The LCD displays the selected target force, measured force, averaged EMG readings, grip-hold progress, and completion status. The firmware uses nominal display update intervals of 100 ms for force and 200 ms for EMG.                                   |
| SRS-05 | The system shall interface with an ESP32 Wi-Fi module to send EMG and force measurements to an external data logger every 100 ms. | **Achieved with modification.** The ATmega328PB is configured to send the latest averaged EMG and force measurement together approximately every 100 ms. The ESP32 firmware supports local logging and schedules Blynk updates every 500 ms to avoid exceeding cloud communication limits. |
| SRS-06 | EMG and force sensor readings shall be processed using filtering or averaging techniques to reduce noise and fluctuations.        | **EMG averaging implemented.** EMG readings are averaged over 50 consecutive ADC samples to reduce short-term fluctuations.                                                                                                                                                                |

##### SRS-01: EMG Sampling Rate

The MyoWare 2.0 EMG sensor provides a conditioned analog envelope signal to ADC0 of the ATmega328PB.

Timer1 was configured in Clear Timer on Compare Match (CTC) mode with the following parameters:

- CPU clock frequency: 16 MHz
- Prescaler: 64
- Output Compare Register (OCR1A): 249

The resulting sampling frequency is:

$$
f = \frac{16000000}{64\times(249+1)} = 1000\text{ Hz}
$$

The nominal sampling interval is 1 ms. The firmware implementation is available in [emg.c](emg.c).

Oscilloscope Verification for SRS-01:

![EMG sampling interval oscilloscope capture](IMG_8080.jpeg)

Code Verification for SRS-01:

![Timer1 and ADC configuration](image/README/1795200407442.png)

##### SRS-02: Force Sensor Communication and Sampling Rate

The FX29 force sensor communicates with the ATmega328PB through I2C at a nominal bus frequency of 100 kHz. The sensor provides a 14-bit force measurement along with two status bits.

The original requirement specified a 1 ms polling interval. However, the sensor requires additional time to complete a fresh measurement. The final implementation schedules a fresh force measurement approximately every 100 ms and allows 10 ms for the FX29 conversion before fetching the data.

This corresponds to a nominal force sampling frequency of:

$$
f = \frac{1}{0.100} = 10\text{ Hz}
$$

The corresponding firmware is available in [force_sensor.c](force_sensor.c) and [main.c](main.c).

Oscilloscope Verification for SRS-02:

![Force acquisition interval oscilloscope capture](IMG_8081.jpeg)

Logic Verification for SRS-02 and HRS-03 (I2C address 0x28):

![I2C force sensor communication](image/README/Forcei2cdata.png)

##### SRS-03: Target Force Selection

Two physical push buttons connected to PB4 and PD7 allow the user to increase or decrease the selected target force.

Both buttons use pin-change interrupts. The firmware stores target force in tenths of a newton (`MAX_FORCE_TENTHS_N = 1000U`, `FORCE_STEP_TENTHS_N = 100U`). The selectable nonzero targets are 10–100 N in 10 N increments, expanding the originally proposed three to five levels to ten. A target of 0 N indicates that no active target has been selected. The 100 N limit applies to target selection, not to the force sensor measurement range.

The button interrupt handlers and target-force selection logic are implemented in [main.c](main.c).

##### SRS-04: LCD Display

The SPI-connected LCD provides the following information:

- Selected target force
- Current measured grip force
- Averaged EMG activity
- Grip-hold progress
- Target completion status

The display update intervals were revised from the original 50 ms specification to approximately 100 ms for force and 200 ms for EMG in the final firmware.

The display update rate is intentionally lower than the EMG acquisition rate because the LCD does not need to display every individual ADC sample.

Photo verification: [HRS-02](#hrs-02-emg-sensor-response) and [HRS-04](#hrs-04-led-feedback).

##### SRS-05: Data Transmission and Logging

The ATmega328PB communicates with the ESP32 through UART at a nominal baud rate of 57,600.

Approximately every 100 ms, once an EMG report is available, the microcontroller sends a packet containing a sequence number, timestamp, latest available averaged EMG measurement, grip force, target force, force validity, on-target status, and hold completion status.

The ESP32 supports persistent LittleFS logging, USB serial output, and wireless transmission through Blynk. Local logging follows the nominal 100 ms packet schedule, while Blynk updates are scheduled at 500 ms when connected and new data is available to reduce cloud rate limiting.

The final implementation is available in [main.c](main.c), [telemetry.c](telemetry.c), and [ESP32 firmware](esp32_blynkReader/esp32_blynkReader.ino).

Code Verification for SRS-05 (Sprint Review #2):

![Initial telemetry timing implementation](image/README/1795200425226.png)

##### SRS-06: Signal Processing

EMG measurements are acquired continuously at 1 kHz. Every 50 consecutive ADC samples are averaged to reduce short-term fluctuations in the EMG signal.

The averaging window is:

$$
50\text{ samples}\times\frac{1\text{ ms}}{\mathrm{sample}} = 50\text{ ms}
$$

The resulting averaged EMG measurement is used for visualization and data transmission.

The implementation is available in [emg.c](emg.c).

Code Verification for SRS-06:

![EMG averaging implementation](image/README/1795201567327.png)

##### Five-Second Grip Hold (Final Demo Goal)

When successive valid force measurements remain within ±5 N of the selected target force for at least 5000 ms, the firmware displays a target completion message and triggers a second beep.

The hold timer resets when force leaves the target range, the target changes, the target is zero, or a force measurement is invalid. If successive valid readings are more than 500 ms apart, the timer restarts. These conditions are implemented in [hold_timer.c](hold_timer.c) and [hold_timer.h](hold_timer.h), with integration in [main.c](main.c).

#### 3.2 Hardware Requirements Specification (HRS) Results

| ID     | Description                                                                                                                                                                                                         | Validation Outcome                                                                                                                                                                                                                                                            |
| ------ | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| HRS-01 | The grip-force sensor shall measure forces from 0 to at least 100 N.                                                                                                                                                | **Range demonstrated.** Sprint Review #2 documents a force reading exceeding 100 N, demonstrating the required measurement capacity.                                                                                                                                    |
| HRS-02 | The EMG sensing circuit shall provide a conditioned analog output within the microcontroller's 0–5 V ADC input range and produce a measurable signal change of at least 50 mV between muscle rest and contraction. | **Signal response demonstrated.** EMG readings increased from 28 to 164 ADC counts between the open-fist and closed-fist conditions. Assuming unscaled 10-bit ADC readings and a 5 V reference, this corresponds to approximately 665 mV, exceeding the required 50 mV. |
| HRS-03 | The force-sensing circuit shall use an I2C interface capable of providing at least 10 samples per second.                                                                                                           | **Nominal requirement achieved.** I2C communication was verified using a logic analyzer. The revised 100 ms acquisition interval corresponds to approximately 10 samples per second.                                                                                    |
| HRS-04 | The device shall include at least three independently controllable LEDs to indicate different grip-force levels.                                                                                                    | **Confirmed.** Three LEDs indicate below-target, on-target, and above-target force conditions. All three feedback states were demonstrated and photographed.                                                                                                            |
| HRS-05 | The device shall include an SPI-connected display with a resolution of at least 128 × 64 pixels.                                                                                                                   | **Confirmed.** The system uses a 160 × 128 pixel ST7735 LCD connected through SPI to display grip-force and EMG measurements.                                                                                                                                          |
| HRS-06 | The device shall be powered by a battery through a voltage regulator capable of maintaining a 5.0 V ±5% output under a 50–200 mA load.                                                                            | **Battery-powered operation demonstrated.** A 3.7 V LiPo battery and voltage boost circuit provide a nominal 5 V supply. MVP testing demonstrated battery-powered operation; the specified load range is the regulator design requirement.                              |
| HRS-07 | The grip assembly shall withstand at least 20 repeated applications of 100 N without structural damage or loss of electrical connections.                                                                           | **Repeated-load testing demonstrated.** The MVP README reports repeated grip forces up to 100 N (cycle count unspecified).                                                                                                                                              |
| HRS-08 | The device shall provide a physical input interface for target-force selection.                                                                                                                                     | **Confirmed.** Two physical push buttons allow the user to increase and decrease the target grip force directly on the device.                                                                                                                                          |

##### HRS-01: Force Measurement Range

The final FX29 driver uses a nominal calibration of 1000 counts at 0 lbf and 15000 counts at 100 lbf (approximately 444.82 N). This calibration span is distinct from the maximum selectable target of 100 N.

Photo Verification for HRS-01 (force reading above 100 N):

![Force measurement exceeding 100 N](image/README/1795201429806.jpg)

##### HRS-02: EMG Sensor Response

We compared the MyoWare 2.0 EMG readings under two muscle activity conditions:

| Condition   | EMG Reading |
| ----------- | ----------: |
| Open fist   |          28 |
| Closed fist |         164 |
| Difference  |         136 |

Assuming a nominal 5 V reference and unscaled 10-bit ADC readings, the estimated voltage difference is:

$$
\Delta V = \frac{(164-28)\times 5}{1023}\approx 0.665\text{ V}
$$

This corresponds to approximately 665 mV, which is greater than the specified minimum change of 50 mV.

Photo Verification for HRS-02, SRS-04, and HRS-05:

![EMG sensor response test](image/README/1795201876924.jpg)

![EMG sensor response under a different muscle contraction condition](image/README/1795201886077.jpg)

##### HRS-03: I2C Force Sensor Interface

The FX29 uses SDA and SCL for I2C communication. The nominal 10 Hz acquisition rate satisfies the HRS-03 sampling requirement.

Logic and oscilloscope verification: [SRS-02](#srs-02-force-sensor-communication-and-sampling-rate).

##### HRS-04: LED Feedback

Three independently controlled LEDs are connected to PD2, PD3, and PD4 of the ATmega328PB.

The LEDs provide visual feedback according to the difference between the measured force and the selected target force.

| Force Condition                | Feedback         |
| ------------------------------ | ---------------- |
| More than 5 N below the target | Below-target LED |
| Within ±5 N of the target     | On-target LED    |
| More than 5 N above the target | Above-target LED |

The implementation is available in [feedback.c](feedback.c).

Photo Verification for HRS-04, SRS-04, and HRS-05:

![LED feedback test 1](image/README/1795201340152.jpg)

![LED feedback test 2](image/README/1795201360651.jpg)

![LED feedback test 3](image/README/1795201380650.jpg)

##### Audible Feedback (Proposed Functionality)

A passive buzzer connected to PD5 provides audible feedback when the user enters the target-force range and when the five-second hold is completed.

Timer2 is configured in CTC mode with a prescaler of 64 and an OCR2A value of 124.

The interrupt frequency is:

$$
f_{\mathrm{interrupt}} = \frac{16000000}{64\times(124+1)} = 2000\text{ Hz}
$$

The buzzer output pin is toggled during each interrupt, producing a nominal 1 kHz square wave.

Each beep lasts nominally 100 ms (200 interrupts at 2 kHz).

The implementation is available in [feedback.c](feedback.c).

##### HRS-05: SPI LCD

The system uses an ST7735 LCD with a resolution of 160 × 128 pixels, exceeding the minimum specified resolution of 128 × 64 pixels.

The display communicates with the microcontroller through SPI. Its displayed information and update intervals are described under [SRS-04](#srs-04-lcd-display).

Photo verification: [HRS-02](#hrs-02-emg-sensor-response) and [HRS-04](#hrs-04-led-feedback).

The display configuration is available in [ST7735.h](lib/ST7735.h).

##### HRS-06: Battery and Power Supply

The original Google Docs proposal specified a 9 V battery; Sprint Review #2 revised HRS-06 to permit any battery meeting the power requirements. The final system uses a 3.7 V LiPo battery and a voltage boost circuit to provide a nominal 5 V supply.

The acceptable voltage range specified by the original requirement is:

$$
4.75\text{ V}\leq V_{\mathrm{out}}\leq 5.25\text{ V}
$$

Battery Verification for HRS-06 (MVP Demo):

![Battery and voltage regulator verification](image/README/1795623130544.png)

##### HRS-07: Mechanical Grip Assembly

We 3D printed our grip housing using PLA. During the MVP demo, we reported that the housing withstood repeated squeezes up to 100 N.

Photo Verification for HRS-07:

![Grip assembly prototype](IMG_6840.png)

![Grip housing](image/README/1795623144717.png)

![Additional grip housing view](image/README/1795623186272.png)

##### HRS-08: Physical User Input

Two physical push buttons connected to PB4 and PD7 of the ATmega328PB allow the user to increase or decrease the target grip force without requiring an external computer or smartphone. Both buttons use pin-change interrupts to handle user input.

The button functionality was demonstrated during system integration and is implemented in [main.c](main.c).

#### 3.3 Additional Implemented Functionality

##### Offline Data Analysis
We implemented a data storage system on the ESP-32 using LittleFS that allows users to store more data for deeper analysis. 

### 4. Conclusion

In this project, we gained experience with the full engineering design process, turning an idea into a list of hardware and software specifications, and that list into a device. The front-end work that we put into planing our system and creating our specifications paid off, as we progressed through this project with relatively few issues. We were able to apply the embedded skills that we learned throughout the semester into one comprehensive project. We're most proud of the positive reactions that we recieved from classmates and members of the Philadelphia hardware community after they demoed our project themselves. Our goal was to create a relatively simple, yet useful tool to help patients recover more quickly, and our base device achieved that. Future work would include further verification and calibration of the EMG and force sensors, and an improved user interface and case. 

