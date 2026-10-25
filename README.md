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

**GitHub Repository URL:** 

**GitHub Pages Website URL:** [for final submission]*

## Final Project Proposal

### 1. Abstract

We aim to create a grip strength sensor that will use feedback to induce the user to grip the device with a predetermined force, and read the EMG data that their forearm muscles produce while working to hold that force. This device will provide physical therapists with an EMG to Force ratio that they can use to track the progression of their patients with wrist injuries.

### 2. Motivation

Grip strength is an important factor in the rehabilitation of injuries such as carpal tunnel syndrome, tennis elbow and arthritis. As patients progress they aim to strengthen their grip strength and track this progress with a hand dynamometer that records the force of a user's grip. With current technology, therapists can track the change in patient’s grip strength, but have no way of tracking if these changes are caused by an increase in muscle strength, or other factors such as pain or fatigue. Our project will include EMG muscle activity sensing of the muscles recruited by grip so that therapists can better understand their patient’s progress.

### 3. System Block Diagram

### 4. Design Sketches

### 5. Software Requirements Specification (SRS)

**5.1 Definitions, Abbreviations**


**5.2 Functionality**

| ID     | Description                                                                                                                                                                                                              |
| ------ | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| SRS-01 | The IMU 3-axis acceleration will be measured with 16-bit depth every 100 milliseconds +/-10 milliseconds                                                                                                                 |
| SRS-02 | The distance sensor shall operate and report values at least every .5 seconds.                                                                                                                                           |
| SRS-03 | Upon non-nominal distance detected (i.e., the trap mechanism has changed at least 10 cm from the nominal range), the system shall be able to detect the change and alert the user in a timely manner (within 5 seconds). |
| SRS-04 | Upon a request from the user, the system shall get an image from the internal camera and upload the image to the user system within 10s.                                                                                 |

### 6. Hardware Requirements Specification (HRS)

**6.1 Definitions, Abbreviations**

Here, you will define any special terms, acronyms, or abbreviations you plan to use for hardware

**6.2 Functionality**

| ID     | Description                                                                                                                        |
| ------ | ---------------------------------------------------------------------------------------------------------------------------------- |
| HRS-01 | A distance sensor shall be used for obstacle detection. The sensor shall detect obstacles at a maximum distance of at least 10 cm. |
| HRS-02 | A noisemaker shall be inside the trap with a strength of at least 55 dB.                                                           |
| HRS-03 | An electronic motor shall be used to reset the trap remotely and have a torque of 40 Nm in order to reset the trap mechanism.      |
| HRS-04 | A camera sensor shall be used to capture images of the trap interior. The resolution shall be at least 480p.                       |

### 7. Bill of Materials (BOM)

[https://docs.google.com/spreadsheets/d/12RS9plEs6BKs7iPkTYtCwTbkQjxV0Q7cRTIJeO8bpvc/edit?usp=sharing](https://docs.google.com/spreadsheets/d/12RS9plEs6BKs7iPkTYtCwTbkQjxV0Q7cRTIJeO8bpvc/edit?usp=sharing)

### 8. Final Demo Goals

### 9. Sprint Planning

| Milestone  | Functionality Achieved                                      | Distribution of Work |
| ---------- | ----------------------------------------------------------- | -------------------- |
| Sprint #1  | Force sensing and feedback                                  |                      |
| Sprint #2  | EMG sensing and data output                                 |                      |
| MVP Demo   | Combine force and EMG sensing for basic device functinality |                      |
| Final Demo | Polish EMG data output and device package                   |                      |

**This is the end of the Project Proposal section. The remaining sections will be filled out based on the milestone schedule.**

## Sprint Review #1

### Last week's progress

### Current state of project

### Next week's plan

## Sprint Review #2

### Last week's progress

### Current state of project

### Next week's plan

## MVP Demo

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
