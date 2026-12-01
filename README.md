# 🏠 SmartHouse – Smart Home Automation System

A console-based Smart Home Automation System developed using **C++17**, applying Object-Oriented Programming principles and software design patterns to simulate the management, control, and automation of a modern smart home.

The system provides centralized control over smart devices, supports hierarchical device grouping, and enables automatic interactions between devices through event-driven communication.

---

## 📌 Project Overview

SmartHouse simulates a complete home automation environment where users can create, configure, organize, and control different smart devices through an interactive console interface.

The system is designed around a modular architecture that separates device implementations, automation logic, climate control, command execution, and user interaction.

Its main objective is to demonstrate how OOP principles and design patterns can be combined to build a flexible, maintainable, and extensible software system.

## ✨ Features

### 1. Smart Device Management

Create, configure, display, and remove smart devices with unique identifiers and manufacturer information.

The system supports the following device types:

| Category | Supported Devices |
| --- | --- |
| Lighting | LED Light, Halogen Light |
| Climate Control | Smart Thermostat A, Smart Thermostat B |
| Security | Wired Camera, Wireless Camera, Door Lock |
| Sensors | Motion Sensor |
| Climate Equipment | Ordinary Heater, Ordinary Air Conditioner |

Each device maintains its own properties and implements the operations appropriate to its functionality.

### 2. Hierarchical Device Grouping

Organize devices into logical groups representing rooms, floors, or specific functionalities.

**Supported group types:**

- Rooms: Bedroom, Living Room, Dining Room, Kitchen, Bathroom.
- Floors: First Floor, Second Floor, Third Floor.
- Functional Groups: Lighting, Security, Climate.

**Group management operations:**

- Create and delete groups.
- Add individual devices to groups.
- Add groups to other groups.
- Remove members from groups.
- Activate or deactivate an entire group.
- Display the hierarchical structure of the home.

The system prevents circular group relationships and allows devices and groups to be controlled through a common interface.

### 3. Smart Lighting Control

Manage lighting devices through individual or group-based operations.

- Turn lights ON and OFF.
- Adjust brightness levels (0–100%).
- Monitor the current lighting state.
- Automatically activate lights based on motion detection during nighttime hours (20:00–06:00).

### 4. Climate Control System

Manage home temperature through smart thermostats connected to ordinary heating and cooling equipment.

**Thermostat operating modes:**

- Heating Mode.
- Cooling Mode.
- Off Mode.

**Climate management capabilities:**

- Connect a thermostat to a heater and an air conditioner.
- Set the target temperature.
- Simulate current temperature readings.
- Automatically reevaluate the selected climate mode when temperature settings or readings change.
- Monitor the operating state of connected equipment.

**Supported thermostat models:**

- **SmartThermostatA:** Includes Eco Mode, which constrains the target temperature to the range of 18–23°C.
- **SmartThermostatB:** Supports current and target humidity management in addition to temperature control.

### 5. Security System

Manage home security through cameras and smart door locks.

**Security Camera Operations:**

- Start and stop recording.
- Enable and disable night vision.
- Arm and disarm the security system.
- Monitor camera status.

**Camera Types:**

- Wired Security Camera: Supports cable type configuration.
- Wireless Security Camera: Supports battery level and Wi-Fi SSID configuration.

**Door Lock Operations:**

- Lock and unlock doors.
- Monitor the current locking state.
- Notify subscribed security cameras when a door is unlocked.

An armed camera can automatically start recording and send an alert when its subscribed door lock is unlocked.

### 6. Event-Driven Automation

Implement automatic communication between devices using the Observer design pattern.

The system supports two automation scenarios:

**Motion Sensor → Light**

- A motion sensor detects movement.
- Registered lights receive notifications.
- Lights automatically turn ON when motion is detected during nighttime hours.

**Door Lock → Security Camera**

- A door lock detects an unlocking event.
- Registered cameras receive notifications.
- Armed cameras automatically start recording and generate an alert.

Users can create automation links and display all registered links through the application interface.

### 7. Command Management

Control lighting operations through encapsulated commands.

Supported operations include:

- Execute commands immediately.
- Queue commands for later execution.
- Execute all pending commands.
- Maintain command execution history.
- Undo the last executed command.
- Display pending commands and execution history.

Commands can target individual lights or groups containing multiple lights.

---

## 🏗️ Software Architecture & Design Patterns

The project applies several design patterns to solve specific architectural problems and improve code organization.

| Design Pattern | Implementation | Purpose |
| --- | --- | --- |
| Singleton | `Controller` | Maintains a single centralized controller instance. |
| Facade | `Controller` | Provides a unified interface between the UI and system components. |
| Composite | `DeviceComponent`, `SmartDevice`, `DeviceGroup` | Treats individual devices and groups uniformly. |
| Factory | `DeviceFactory` | Creates the appropriate device based on its type. |
| Builder | `DeviceBuilder` | Configures devices step by step before construction. |
| Observer | `MotionObserver`, `DoorLockObserver` | Enables event-driven communication between devices. |
| Strategy | `Mode`, `HeatingMode`, `CoolingMode`, `OffMode` | Encapsulates interchangeable climate control behaviors. |
| Adapter | `HeaterAdapter`, `AirConditionerAdapter` | Makes ordinary heating and cooling equipment compatible with the climate control interface. |
| Command | `Command`, `CommandInvoker` | Encapsulates operations and supports execution, queuing, and undo. |
| Null Object | `NoCommand` | Provides an implementation of the command interface with no operation. |

### Object-Oriented Programming Concepts

The implementation demonstrates:

- **Encapsulation:** Device attributes and internal states are managed through class interfaces.
- **Abstraction:** Abstract classes and interfaces define common contracts for devices, commands, observers, and climate modes.
- **Inheritance:** Specialized devices extend their corresponding base classes.
- **Polymorphism:** Common interfaces allow different device implementations to be used interchangeably.
- **Composition:** Complex system components manage other objects through smart pointers.

### Memory Management

The project uses modern C++ memory management techniques, particularly:

- `std::shared_ptr` for shared object ownership.
- `std::vector` for collections of devices and group members.
- `std::unordered_map` for device and group registries.
- `std::stack` for command history.
- `std::queue` for pending commands.

---

## 📊 UML Class Diagram

The following diagram illustrates the main class relationships, inheritance hierarchies, and architectural structure of the SmartHouse system.

![SmartHouse UML Class Diagram](docs/uml.png)

---

## 📁 Project Structure

```text
SmartHouse/
│
├── inc/                            # Header files
│   ├── DeviceComponent.h
│   ├── SmartDevice.h
│   ├── DeviceGroup.h
│   ├── DeviceBuilder.h
│   ├── DeviceFactory.h
│   ├── Controller.h
│   ├── UI.h
│   ├── Command.h
│   ├── CommandInvoker.h
│   ├── Mode.h
│   ├── ClimateActuator.h
│   ├── MotionObserver.h
│   ├── DoorLockObserver.h
│   └── ...                         # Other device and pattern headers
│
├── src/                            # Source implementations
│   ├── main.cpp
│   ├── UI.cpp
│   ├── Controller.cpp
│   ├── SmartDevice.cpp
│   ├── DeviceGroup.cpp
│   ├── DeviceBuilder.cpp
│   ├── DeviceFactory.cpp
│   ├── CommandInvoker.cpp
│   ├── MotionSensor.cpp
│   ├── DoorLock.cpp
│   └── ...                         # Other implementations
│
├── docs/
│   └── uml.png                     # UML class diagram
│
├── .vscode/                        # VS Code configuration
├── .gitignore
├── Makefile                        # Build configuration
└── README.md
```

---

## 🛠️ Technologies & Tools

| Technology | Usage |
| --- | --- |
| C++17 | Main programming language |
| STL | Containers and data structures |
| Smart Pointers | Dynamic memory management |
| Object-Oriented Programming | System architecture |
| Design Patterns | Software design and extensibility |
| GNU Compiler (g++) | Compilation |
| GNU Make | Build automation |
| Visual Studio Code | Development environment |

---

## ⚙️ Requirements

Before building the project, ensure that the following tools are installed:

- A C++ compiler supporting C++17 (GCC recommended).
- GNU Make.
- A terminal or development environment.

## 🚀 Installation & Execution

### 1. Clone the Repository

```bash
git clone <repository-url>
```

### 2. Navigate to the Project Directory

```bash
cd SmartHouse
```

### 3. Build the Project

Run the following command from the project root:

```bash
make
```

This compiles the source files and generates the executable:

```text
smart_home.exe
```

### 4. Run the Application

```bash
make run
```

Alternatively, execute the generated program directly:

```bash
./smart_home.exe
```

### 5. Clean Build Files

To remove generated object files and the executable:

```bash
make clean
```

---

## 🖥️ Application Usage

When the application starts, an interactive main menu provides access to the system's functionality.

### Main Menu

| Option | Description |
| --- | --- |
| Devices | Add, display, and remove devices. |
| Groups | Create and manage device groups. |
| Control Devices | Control lights, thermostats, cameras, door locks, and motion sensors. |
| Automation Links | Configure and inspect automation relationships. |
| Commands | Execute, queue, and undo lighting commands. |
| Home Overview | Display the complete home structure. |
| Load Demo Home | Populate the system with a predefined home configuration. |
| Exit | Close the application. |

### Demo Home

The application includes a predefined demonstration environment that can be loaded directly from the main menu.

<details>
<summary><strong>Demo configuration</strong></summary>

The predefined home contains:

- **16 Smart Devices**
- **7 Device Groups**
- **4 Automation Links**

The configuration includes:

**Living Room**

- Two lights.
- One smart thermostat.
- One wired security camera.
- One heater and one air conditioner.

**Bedroom**

- Two lights.
- One smart thermostat.
- One motion sensor.
- One heater and one air conditioner.

**Hallway**

- One light.
- One motion sensor.
- One wireless security camera.

**Security**

- One front door lock.
- Camera subscriptions to the front door lock.

**Groups**

- LivingRoomGroup
- BedroomGroup
- FirstFloorGroup
- SecondFloorGroup
- LightingGroup
- SecurityGroup
- ClimateGroup

**Automation Links**

- HallwayMotionSensor → HallwayLight
- BedroomMotionSensor → BedroomLight1
- FrontDoorLock → HallwayCamera
- FrontDoorLock → LivingRoomCamera

</details>

### Suggested Demonstrations

After loading the demo home, try the following scenarios:

1. **Group Control:** Turn OFF all lights in `BedroomGroup`, then undo the command.
2. **Security Automation:** Activate `SecurityGroup`, then unlock `FrontDoorLock` to trigger the armed cameras.
3. **Climate Control:** Set `LivingRoomThermostat` to Heating Mode and simulate a temperature below its target.
4. **Motion Automation:** Simulate movement in `HallwayMotionSensor` during nighttime hours to activate `HallwayLight`.

**Navigation:** Use the numbered menu options to navigate. Select `0` to go back or cancel. Use `Ctrl+D` (Linux/macOS) or `Ctrl+Z` (Windows) to exit cleanly when input is requested.

---

## 🎯 Project Goals

The SmartHouse project aims to:

- Apply OOP principles to a practical software application.
- Implement and integrate multiple software design patterns.
- Develop a modular architecture that supports different device types.
- Demonstrate event-driven communication and automated behavior.
- Practice modern C++ programming and memory management.
- Build a maintainable system that can be extended with additional devices and automation features.

---

## 🔮 Future Improvements

Potential extensions include:

- Graphical user interface.
- Persistent device configurations and home state.
- Real IoT hardware integration.
- Network-based remote device management.
- User authentication and access control.
- Additional automation rules and scheduling.

---

**SmartHouse – Bringing Intelligence and Automation to Every Room.** 🏠
