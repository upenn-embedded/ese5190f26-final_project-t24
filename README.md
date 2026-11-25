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

**GitHub Pages Website URL:** [for final submission]*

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

## Final Report

Don't forget to make the GitHub pages public website!
If you’ve never made a GitHub pages website before, you can follow this webpage (though, substitute your final project repository for the GitHub username one in the quickstart guide):  [https://docs.github.com/en/pages/quickstart](https://docs.github.com/en/pages/quickstart)

### 1. Video

### 2. Images

### 3. Results

#### 3.1 Software Requirements Specification (SRS) Results

| ID     | Description                                                                                               | Validation Outcome                                                                          |
| ------ | --------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------- |
| SRS-01 | The IMU 3-axis acceleration will be measured with 16-bit depth every 100 milliseconds +/-10 milliseconds. | Confirmed, logged output from the MCU is saved to "validation" folder in GitHub repository. |

#### 3.2 Hardware Requirements Specification (HRS) Results

| ID     | Description                                                                                                                        | Validation Outcome                                                                                                      |
| ------ | ---------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------- |
| HRS-01 | A distance sensor shall be used for obstacle detection. The sensor shall detect obstacles at a maximum distance of at least 10 cm. | Confirmed, sensed obstacles up to 15cm. Video in "validation" folder, shows tape measure and logged output to terminal. |
|        |                                                                                                                                    |                                                                                                                         |

### 4. Conclusion

## References
