CXX = g++
CXXFLAGS = -Wall -Wextra -std=c++17 -Iinc -Iinclude

TARGET = smart_home.exe

OBJS = AirConditionerAdapter.o \
       Clock.o \
       CommandInvoker.o \
       Controller.o \
       CoolingMode.o \
       DeviceBuilder.o \
       DeviceFactory.o \
       DeviceGroup.o \
       DoorLock.o \
       HalogenLight.o \
       HeaterAdapter.o \
       HeatingMode.o \
       IDGenerator.o \
       LEDLight.o \
       Light.o \
       main.o \
       MotionSensor.o \
       NoCommand.o \
       OffMode.o \
       OrdinaryAirConditioner.o \
       OrdinaryHeater.o \
       SecurityCamera.o \
       SmartDevice.o \
       SmartThermostatA.o \
       SmartThermostatB.o \
       Thermostat.o \
       TurnOffBedroomLightCommand.o \
       TurnOnBedroomLightCommand.o \
       UI.o \
       WiredSecurityCamera.o \
       WirelessSecurityCamera.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(OBJS) -o $(TARGET)

AirConditionerAdapter.o: src/AirConditionerAdapter.cpp
	$(CXX) $(CXXFLAGS) -c src/AirConditionerAdapter.cpp -o AirConditionerAdapter.o

Clock.o: src/Clock.cpp
	$(CXX) $(CXXFLAGS) -c src/Clock.cpp -o Clock.o

CommandInvoker.o: src/CommandInvoker.cpp
	$(CXX) $(CXXFLAGS) -c src/CommandInvoker.cpp -o CommandInvoker.o

Controller.o: src/Controller.cpp
	$(CXX) $(CXXFLAGS) -c src/Controller.cpp -o Controller.o

CoolingMode.o: src/CoolingMode.cpp
	$(CXX) $(CXXFLAGS) -c src/CoolingMode.cpp -o CoolingMode.o

DeviceBuilder.o: src/DeviceBuilder.cpp
	$(CXX) $(CXXFLAGS) -c src/DeviceBuilder.cpp -o DeviceBuilder.o

DeviceFactory.o: src/DeviceFactory.cpp
	$(CXX) $(CXXFLAGS) -c src/DeviceFactory.cpp -o DeviceFactory.o

DeviceGroup.o: src/DeviceGroup.cpp
	$(CXX) $(CXXFLAGS) -c src/DeviceGroup.cpp -o DeviceGroup.o

DoorLock.o: src/DoorLock.cpp
	$(CXX) $(CXXFLAGS) -c src/DoorLock.cpp -o DoorLock.o

HalogenLight.o: src/HalogenLight.cpp
	$(CXX) $(CXXFLAGS) -c src/HalogenLight.cpp -o HalogenLight.o

HeaterAdapter.o: src/HeaterAdapter.cpp
	$(CXX) $(CXXFLAGS) -c src/HeaterAdapter.cpp -o HeaterAdapter.o

HeatingMode.o: src/HeatingMode.cpp
	$(CXX) $(CXXFLAGS) -c src/HeatingMode.cpp -o HeatingMode.o

IDGenerator.o: src/IDGenerator.cpp
	$(CXX) $(CXXFLAGS) -c src/IDGenerator.cpp -o IDGenerator.o

LEDLight.o: src/LEDLight.cpp
	$(CXX) $(CXXFLAGS) -c src/LEDLight.cpp -o LEDLight.o

Light.o: src/Light.cpp
	$(CXX) $(CXXFLAGS) -c src/Light.cpp -o Light.o

main.o: src/main.cpp
	$(CXX) $(CXXFLAGS) -c src/main.cpp -o main.o

MotionSensor.o: src/MotionSensor.cpp
	$(CXX) $(CXXFLAGS) -c src/MotionSensor.cpp -o MotionSensor.o

NoCommand.o: src/NoCommand.cpp
	$(CXX) $(CXXFLAGS) -c src/NoCommand.cpp -o NoCommand.o

OffMode.o: src/OffMode.cpp
	$(CXX) $(CXXFLAGS) -c src/OffMode.cpp -o OffMode.o

OrdinaryAirConditioner.o: src/OrdinaryAirConditioner.cpp
	$(CXX) $(CXXFLAGS) -c src/OrdinaryAirConditioner.cpp -o OrdinaryAirConditioner.o

OrdinaryHeater.o: src/OrdinaryHeater.cpp
	$(CXX) $(CXXFLAGS) -c src/OrdinaryHeater.cpp -o OrdinaryHeater.o

SecurityCamera.o: src/SecurityCamera.cpp
	$(CXX) $(CXXFLAGS) -c src/SecurityCamera.cpp -o SecurityCamera.o

SmartDevice.o: src/SmartDevice.cpp
	$(CXX) $(CXXFLAGS) -c src/SmartDevice.cpp -o SmartDevice.o

SmartThermostatA.o: src/SmartThermostatA.cpp
	$(CXX) $(CXXFLAGS) -c src/SmartThermostatA.cpp -o SmartThermostatA.o

SmartThermostatB.o: src/SmartThermostatB.cpp
	$(CXX) $(CXXFLAGS) -c src/SmartThermostatB.cpp -o SmartThermostatB.o

Thermostat.o: src/Thermostat.cpp
	$(CXX) $(CXXFLAGS) -c src/Thermostat.cpp -o Thermostat.o

TurnOffBedroomLightCommand.o: src/TurnOffBedroomLightCommand.cpp
	$(CXX) $(CXXFLAGS) -c src/TurnOffBedroomLightCommand.cpp -o TurnOffBedroomLightCommand.o

TurnOnBedroomLightCommand.o: src/TurnOnBedroomLightCommand.cpp
	$(CXX) $(CXXFLAGS) -c src/TurnOnBedroomLightCommand.cpp -o TurnOnBedroomLightCommand.o

UI.o: src/UI.cpp
	$(CXX) $(CXXFLAGS) -c src/UI.cpp -o UI.o

WiredSecurityCamera.o: src/WiredSecurityCamera.cpp
	$(CXX) $(CXXFLAGS) -c src/WiredSecurityCamera.cpp -o WiredSecurityCamera.o

WirelessSecurityCamera.o: src/WirelessSecurityCamera.cpp
	$(CXX) $(CXXFLAGS) -c src/WirelessSecurityCamera.cpp -o WirelessSecurityCamera.o

clean:
	del /q /f *.o $(TARGET) 2>nul || exit 0

run: $(TARGET)
	./$(TARGET)

.PHONY: all clean run