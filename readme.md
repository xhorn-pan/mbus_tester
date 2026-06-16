# Modbus RTU Tester

This Qt project is a Modbus RTU Tester application designed for testing and debugging Modbus RTU (Remote Terminal Unit) communication over serial connections.

## Features

1. **Serial Communication**: Uses Qt's SerialBus module to communicate over serial ports using Modbus RTU protocol, commonly used in industrial automation and SCADA systems.

2. **Connection Management**:
   - Scan and list available serial ports
   - Connect to a selected serial port at a specified baud rate
   - Handle connection/disconnection events

3. **Modbus Protocol Handling**: Interprets Modbus RTU requests and can:
   - Match incoming requests against predefined response rules
   - Automatically generate and send appropriate responses based on these rules
   - Support wildcard matching for slave addresses, function codes, and register addresses

4. **Rule-Based Testing**: Users can define "response rules" that specify:
   - What types of requests to match (address, function code, register, quantity)
   - How to respond (reply with specific data or ignore the request)
   - A description for each rule

5. **Logging and Monitoring**:
   - Displays incoming and outgoing Modbus frames in a log
   - Shows connection status and statistics (RX/TX counts)
   - Supports saving logs to files

6. **Multi-language Support**: The UI supports both Chinese and English languages.

7. **GUI Interface**: Features a graphical user interface with:
   - Serial port selection and connection controls
   - Frame log display
   - Rule table for defining response rules
   - Language switch button

This tool is particularly useful for developers and engineers working with Modbus devices, allowing them to simulate responses, test communication, and debug issues with Modbus RTU protocols. It's designed to be used with physical Modbus devices connected via serial ports, where it can act as a Modbus slave that responds to requests according to user-defined rules.