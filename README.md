# Project 1: On-Board Diagnostic II (OBD-II) Code Reader with Data Logging

An embedded automotive diagnostic tool developed on STM32, designed to communicate with a vehicle ECU via OBD-II (CAN) and perform real-time monitoring and data logging.

This project demonstrates low-level firmware development, CAN protocol implementation, file system integration, and modular embedded system design.

This project aims to create a low-cost, standalone device that overcomes these limitations. It is designed to provide essential diagnostic functions, offer repair guidance, and log data for predictive maintenance, all at a more accessible price point. 

## Key Features

The device implements two main categories of functions:

### Basic Functions
* **ECU Communication:** Connects and communicates with the vehicle's ECU via the OBD-II port.
* **Live Data Reading:** Reads real-time engine sensor data (e.g., RPM, coolant temperature, vehicle speed, airflow).
* **DTC Management:** Reads, decodes, and clears Diagnostic Trouble Codes (DTCs), turning off the "Check Engine" light.
* **Vehicle Info:** Retrieves vehicle information such as VIN and Fuel System Status.

### Enhanced Functions
* **Repair Suggestions:** Provides potential troubleshooting steps based on the detected fault code and its severity.
* **Data Logging:** Logs all read data in real-time to an SD card, which can be used for future analysis or predictive maintenance.
* **Standalone Operation:** Features an integrated display and navigation buttons, allowing it to function without any phone or PC.

## 🛠️ Tech Stack & Specifications

* **Microcontroller:** STM32F103xx
* **OBD-II Interface:** CAN controller + CAN transceiver
* **Supported Protocol:** CAN (ISO 15765-4)
* **User Interface:** ST7735 1.44" LCD and push-buttons 
* **Storage:** SD Card
* **Power:** Powered directly from the vehicle's OBD-II port

## 🔌 Design and Implementation

### **1. Block Diagram**
![Block Diagram](./Picture/Block_Diagram.png)
### **2. Schematics:**
![Schematics](./Schematic_module/Schematics_all.jpg) 

### **3. Device:**
**Board-side**
![Board](./Picture/Board(1).jpg)

### **5. Operation:** 

**Main menu after start the device and connect to the OBD-II target**
![Main Menu](./fig/Mainmenu.jpg)

**Live Data feature**
![Live data](./Picture/Live_Data_1.jpg)
![Live data](./Picture/Live_Data_2.jpg)
![Live data](./Picture/Live_Data_3.jpg)
![Live data](./Picture/Live_Data_4.jpg)

**DTC checking feature**
![DTC check](./Picture/VIN_Code.jpg)

**VIN checking feature**
![VIN check](./Picture/VIN_Code.jpg)

* **Lê Huỳnh Đức and Nguyễn Văn Xuân Thành**
@HCMUTE - 2025
