#include "../inc/UI.h"

#include <cctype>
#include <cmath>
#include <iostream>
#include <stdexcept>

#include "../inc/Clock.h"
#include "../inc/DeviceBuilder.h"
#include "../inc/IDGenerator.h"
#include "../inc/ClimateMode.h"

namespace
{
    // device families used to filter the pick lists
    const std::vector<DeviceTypes> LIGHTS = {DeviceTypes::LEDLight, DeviceTypes::HalogenLight};
    const std::vector<DeviceTypes> THERMOSTATS = {DeviceTypes::SmartThermostatA, DeviceTypes::SmartThermostatB};
    const std::vector<DeviceTypes> THERMOSTAT_A = {DeviceTypes::SmartThermostatA};
    const std::vector<DeviceTypes> THERMOSTAT_B = {DeviceTypes::SmartThermostatB};
    const std::vector<DeviceTypes> CAMERAS = {DeviceTypes::WiredSecurityCamera, DeviceTypes::WirelessSecurityCamera};
    const std::vector<DeviceTypes> DOOR_LOCKS = {DeviceTypes::DoorLock};
    const std::vector<DeviceTypes> MOTION_SENSORS = {DeviceTypes::MotionSensor};
    const std::vector<DeviceTypes> HEATERS = {DeviceTypes::OrdinaryHeater};
    const std::vector<DeviceTypes> AIR_CONDITIONERS = {DeviceTypes::OrdinaryAirConditioner};

    std::string trim(const std::string &text)
    {
        const std::string spaces = " \t\r\n";
        const std::size_t first = text.find_first_not_of(spaces);
        if (first == std::string::npos)
            return "";
        const std::size_t last = text.find_last_not_of(spaces);
        return text.substr(first, last - first + 1);
    }
}

UI::UI() : controller(Controller::getInstance())
{
}

// ===========================================================================
// input helpers
// ===========================================================================

std::string UI::askLine(const std::string &prompt)
{
    std::cout << prompt << " > " << std::flush;
    std::string line;
    if (!std::getline(std::cin, line))
        throw InputClosed{};
    return trim(line);
}

std::string UI::askText(const std::string &prompt)
{
    for (;;)
    {
        std::string text = askLine(prompt);
        if (!text.empty())
            return text;
        std::cout << "  This cannot be empty.\n";
    }
}

std::string UI::askTextOr(const std::string &prompt, const std::string &fallback)
{
    std::string text = askLine(prompt);
    return text.empty() ? fallback : text;
}

int UI::askInt(const std::string &prompt, int low, int high)
{
    const std::string full = prompt + " (" + std::to_string(low) + "-" + std::to_string(high) + ")";
    for (;;)
    {
        const std::string text = askLine(full);
        try
        {
            std::size_t used = 0;
            const int value = std::stoi(text, &used);
            if (used == text.size() && value >= low && value <= high)
                return value;
        }
        catch (const std::exception &)
        {
            // not a number: fall through to the message
        }
        std::cout << "  Please type a whole number from " << low << " to " << high << ".\n";
    }
}

double UI::askDouble(const std::string &prompt, double low, double high)
{
    const std::string full = prompt + " (" + std::to_string(static_cast<int>(low)) + " to " +
                             std::to_string(static_cast<int>(high)) + ")";
    for (;;)
    {
        const std::string text = askLine(full);
        try
        {
            std::size_t used = 0;
            const double value = std::stod(text, &used);
            if (used == text.size() && value >= low && value <= high)
                return value;
        }
        catch (const std::exception &)
        {
        }
        std::cout << "  Please type a number from " << low << " to " << high << ".\n";
    }
}

bool UI::askYesNo(const std::string &prompt)
{
    for (;;)
    {
        std::string text = askLine(prompt + " (y/n)");
        for (auto &ch : text)
            ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        if (text == "y" || text == "yes")
            return true;
        if (text == "n" || text == "no")
            return false;
        std::cout << "  Please answer y or n.\n";
    }
}

std::string UI::askNewName(const std::string &prompt)
{
    for (;;)
    {
        std::string name = askText(prompt);
        if (!controller->isNameUsed(name))
            return name;
        std::cout << "  The name '" << name << "' is already used. Choose another one.\n";
    }
}

int UI::pickIndex(const std::string &title, const std::vector<std::string> &display, const std::string &cancelLabel)
{
    if (display.empty())
    {
        std::cout << "  (nothing to choose from yet)\n";
        return -1;
    }
    std::cout << "\n"
              << title << ":\n";
    for (std::size_t i = 0; i < display.size(); ++i)
        std::cout << "  " << (i + 1) << ") " << display[i] << "\n";
    std::cout << "  0) " << cancelLabel << "\n";
    const int choice = askInt("Choose", 0, static_cast<int>(display.size()));
    return choice - 1; // 0 (cancel) becomes -1
}

std::string UI::pick(const std::string &title, const std::vector<std::string> &names, const std::string &cancelLabel)
{
    const int index = pickIndex(title, names, cancelLabel);
    return index < 0 ? std::string() : names[static_cast<std::size_t>(index)];
}

std::string UI::pickDevice(const std::string &title, const std::vector<DeviceTypes> &filter)
{
    const std::vector<std::string> names = controller->getDeviceNames(filter);
    std::vector<std::string> display;
    for (const auto &name : names)
        display.push_back(name + "  (" + Controller::typeName(controller->getDeviceByName(name)->getType()) + ")");

    const int index = pickIndex(title, display);
    return index < 0 ? std::string() : names[static_cast<std::size_t>(index)];
}

std::string UI::pickGroup(const std::string &title)
{
    const std::vector<std::string> names = controller->getGroupNames();
    std::vector<std::string> display;
    for (const auto &name : names)
        display.push_back(name + "  [" + Controller::typeName(controller->getGroupType(name)) + "]");

    const int index = pickIndex(title, display);
    return index < 0 ? std::string() : names[static_cast<std::size_t>(index)];
}

std::string UI::pickDeviceOrGroup(const std::string &title)
{
    std::vector<std::string> names;
    std::vector<std::string> display;
    for (const auto &name : controller->getGroupNames())
    {
        names.push_back(name);
        display.push_back(name + "  [group: " + Controller::typeName(controller->getGroupType(name)) + "]");
    }
    for (const auto &name : controller->getDeviceNames())
    {
        names.push_back(name);
        display.push_back(name + "  (" + Controller::typeName(controller->getDeviceByName(name)->getType()) + ")");
    }

    const int index = pickIndex(title, display);
    return index < 0 ? std::string() : names[static_cast<std::size_t>(index)];
}

// ===========================================================================
// output helpers
// ===========================================================================

void UI::printBanner() const
{
    std::cout << "\n"
              << "==========================================\n"
              << "        SMART HOME AUTOMATION SYSTEM\n"
              << "==========================================\n"
              << "Tip: choose 'Load demo home' to start with a ready-made house.\n";
}

void UI::printDevice(const std::string &name) const
{
    std::cout << "  " << controller->describeDevice(name);
}

void UI::runMenu(const std::string &title, const std::vector<MenuItem> &items, const std::string &backLabel)
{
    for (;;)
    {
        std::cout << "\n=== " << title << " ===\n";
        for (std::size_t i = 0; i < items.size(); ++i)
            std::cout << "  " << (i + 1) << ") " << items[i].label << "\n";
        std::cout << "  0) " << backLabel << "\n";

        const int choice = askInt("Choose", 0, static_cast<int>(items.size()));
        if (choice == 0)
            return;

        try
        {
            items[static_cast<std::size_t>(choice - 1)].action();
        }
        catch (const std::exception &error) // InputClosed is not a std::exception, so it passes through
        {
            std::cout << "  ! " << error.what() << "\n";
        }
    }
}

void UI::onDevice(const std::string &title, const std::vector<DeviceTypes> &filter,
                  const std::function<void(const std::string &)> &action)
{
    const std::string name = pickDevice(title, filter);
    if (name.empty())
        return;
    action(name);
    printDevice(name);
}

// ===========================================================================
// menus
// ===========================================================================

void UI::run()
{
    printBanner();
    try
    {
        menuMain();
    }
    catch (const InputClosed &)
    {
        std::cout << "\n(input closed)\n";
    }
    std::cout << "Goodbye.\n";
}

void UI::menuMain()
{
    runMenu("MAIN MENU",
            {
                {"Devices (add, show, remove)", [this]
                 { menuDevices(); }},
                {"Groups (rooms, floors, functions)", [this]
                 { menuGroups(); }},
                {"Control devices", [this]
                 { menuControl(); }},
                {"Automation links (motion -> light, door -> camera)", [this]
                 { menuAutomation(); }},
                {"Commands (run now, queue, undo)", [this]
                 { menuCommands(); }},
                {"Home overview", [this]
                 { std::cout << "\n"
                             << controller->describeHome(); }},
                {"Load demo home", [this]
                 { loadDemoHome(); }},
            },
            "Exit");
}

void UI::menuDevices()
{
    runMenu("DEVICES",
            {
                {"Add a device", [this]
                 { addDevice(); }},
                {"Show all devices", [this]
                 { showAllDevices(); }},
                {"Show one device", [this]
                 {
                     const std::string name = pickDevice("Which device?");
                     if (!name.empty())
                         printDevice(name);
                 }},
                {"Remove a device", [this]
                 { removeDevice(); }},
            });
}

void UI::menuGroups()
{
    runMenu("GROUPS",
            {
                {"Create a group", [this]
                 { createGroup(); }},
                {"Add devices / groups to a group", [this]
                 { addGroupMembers(); }},
                {"Remove a member from a group", [this]
                 { removeGroupMember(); }},
                {"Delete a group", [this]
                 { removeGroup(); }},
                {"Show one group", [this]
                 {
                     const std::string name = pickGroup("Which group?");
                     if (!name.empty())
                         std::cout << "\n"
                                   << controller->describeGroup(name);
                 }},
            });
}

void UI::menuControl()
{
    runMenu("CONTROL DEVICES",
            {
                {"Lights", [this]
                 { menuLights(); }},
                {"Thermostats", [this]
                 { menuThermostats(); }},
                {"Security cameras", [this]
                 { menuCameras(); }},
                {"Door locks", [this]
                 { menuDoorLocks(); }},
                {"Motion sensors", [this]
                 { menuMotionSensors(); }},
                {"Activate a device or a whole group", [this]
                 { activateOrDeactivate(true); }},
                {"Deactivate a device or a whole group", [this]
                 { activateOrDeactivate(false); }},
            });
}

void UI::menuLights()
{
    runMenu("LIGHTS",
            {
                {"Turn ON", [this]
                 { onDevice("Which light?", LIGHTS, [this](const std::string &name)
                            { controller->setLightPower(name, true); }); }},
                {"Turn OFF", [this]
                 { onDevice("Which light?", LIGHTS, [this](const std::string &name)
                            { controller->setLightPower(name, false); }); }},
                {"Dim to a brightness level", [this]
                 { onDevice("Which light?", LIGHTS, [this](const std::string &name)
                            { controller->dimLight(name, askInt("Brightness", 0, 100)); }); }},
            });
}

void UI::menuThermostats()
{
    runMenu("THERMOSTATS",
            {
                {"Link a heater and an air conditioner to a thermostat", [this]
                 {
                     const std::string thermostat = pickDevice("Which thermostat?", THERMOSTATS);
                     if (thermostat.empty())
                         return;
                     const std::string heater = pickDevice("Which heater?", HEATERS);
                     if (heater.empty())
                         return;
                     const std::string cooler = pickDevice("Which air conditioner?", AIR_CONDITIONERS);
                     if (cooler.empty())
                         return;
                     controller->linkClimate(thermostat, heater, cooler);
                     printDevice(thermostat);
                 }},
                {"Set the mode (heating / cooling / off)", [this]
                 { onDevice("Which thermostat?", THERMOSTATS, [this](const std::string &name)
                            {
                                const int mode = pickIndex("Mode", {"Heating", "Cooling", "Off"});
                                if (mode < 0)
                                    return;
                                controller->setThermostatMode(
                                    name, mode == 0 ? ClimateMode::Heating
                                          : mode == 1 ? ClimateMode::Cooling
                                                      : ClimateMode::Off); }); }},
                {"Set the target temperature", [this]
                 { onDevice("Which thermostat?", THERMOSTATS, [this](const std::string &name)
                            {
                                const double wanted = askDouble("Target temperature in C", 5, 35);
                                const double applied = controller->setTargetTemperature(name, wanted);
                                if (std::abs(applied - wanted) > 1e-9)
                                    std::cout << "  Eco mode limited the target to " << applied << " C.\n"; }); }},
                {"Set the current temperature (simulate the sensor)", [this]
                 { onDevice("Which thermostat?", THERMOSTATS, [this](const std::string &name)
                            { controller->setCurrentTemperature(name, askDouble("Current temperature in C", -30, 60)); }); }},
                {"Run the thermostat now", [this]
                 { onDevice("Which thermostat?", THERMOSTATS, [this](const std::string &name)
                            { controller->runThermostat(name); }); }},
                {"Eco mode ON / OFF (SmartThermostatA)", [this]
                 { onDevice("Which thermostat?", THERMOSTAT_A, [this](const std::string &name)
                            { controller->setEcoMode(name, askYesNo("Eco mode on?")); }); }},
                {"Set the current humidity (SmartThermostatB)", [this]
                 { onDevice("Which thermostat?", THERMOSTAT_B, [this](const std::string &name)
                            { controller->setHumidity(name, askDouble("Current humidity in %", 0, 100)); }); }},
                {"Set the target humidity (SmartThermostatB)", [this]
                 { onDevice("Which thermostat?", THERMOSTAT_B, [this](const std::string &name)
                            { controller->setTargetHumidity(name, askDouble("Target humidity in %", 0, 100)); }); }},
            });
}

void UI::menuCameras()
{
    runMenu("SECURITY CAMERAS",
            {
                {"Start recording", [this]
                 { onDevice("Which camera?", CAMERAS, [this](const std::string &name)
                            { controller->setRecording(name, true); }); }},
                {"Stop recording", [this]
                 { onDevice("Which camera?", CAMERAS, [this](const std::string &name)
                            { controller->setRecording(name, false); }); }},
                {"Night vision ON", [this]
                 { onDevice("Which camera?", CAMERAS, [this](const std::string &name)
                            { controller->setNightVision(name, true); }); }},
                {"Night vision OFF", [this]
                 { onDevice("Which camera?", CAMERAS, [this](const std::string &name)
                            { controller->setNightVision(name, false); }); }},
                {"Arm (react to doors unlocked)", [this]
                 { onDevice("Which camera?", CAMERAS, [this](const std::string &name)
                            { controller->setArmed(name, true); }); }},
                {"Disarm", [this]
                 { onDevice("Which camera?", CAMERAS, [this](const std::string &name)
                            { controller->setArmed(name, false); }); }},
            });
}

void UI::menuDoorLocks()
{
    runMenu("DOOR LOCKS",
            {
                {"Lock", [this]
                 { onDevice("Which door lock?", DOOR_LOCKS, [this](const std::string &name)
                            { controller->setLocked(name, true); }); }},
                {"Unlock", [this]
                 { onDevice("Which door lock?", DOOR_LOCKS, [this](const std::string &name)
                            { controller->setLocked(name, false); }); }},
            });
}

void UI::menuMotionSensors()
{
    runMenu("MOTION SENSORS",
            {
                {"Simulate movement (motion detected)", [this]
                 {
                     onDevice("Which sensor?", MOTION_SENSORS, [this](const std::string &name)
                              { controller->setMotion(name, true); });
                     if (!Clock::isNight())
                         std::cout << "  Note: it is daytime. Lights that listen to a sensor only turn ON\n"
                                      "  between 20:00 and 06:00.\n";
                 }},
                {"Clear movement (no motion)", [this]
                 { onDevice("Which sensor?", MOTION_SENSORS, [this](const std::string &name)
                            { controller->setMotion(name, false); }); }},
            });
}

void UI::menuAutomation()
{
    runMenu("AUTOMATION LINKS",
            {
                {"Motion sensor -> light (light turns ON at night when motion is detected)", [this]
                 {
                     const std::string sensor = pickDevice("Which motion sensor?", MOTION_SENSORS);
                     if (sensor.empty())
                         return;
                     const std::string light = pickDevice("Which light should react?", LIGHTS);
                     if (light.empty())
                         return;
                     controller->watchMotion(sensor, light);
                     std::cout << "  '" << light << "' now listens to '" << sensor << "'.\n";
                 }},
                {"Door lock -> camera (armed camera records and alerts when the door is unlocked)", [this]
                 {
                     const std::string lock = pickDevice("Which door lock?", DOOR_LOCKS);
                     if (lock.empty())
                         return;
                     const std::string camera = pickDevice("Which camera should react?", CAMERAS);
                     if (camera.empty())
                         return;
                     controller->watchDoor(lock, camera);
                     std::cout << "  '" << camera << "' now listens to '" << lock
                               << "'. Arm the camera so that it reacts.\n";
                 }},
                {"Show all links", [this]
                 {
                     const std::vector<std::string> links = controller->describeWatches();
                     if (links.empty())
                         std::cout << "  (no links yet)\n";
                     for (const auto &link : links)
                         std::cout << "  " << link << "\n";
                 }},
            });
}

void UI::menuCommands()
{
    runMenu("COMMANDS",
            {
                {"Turn OFF the lights of a room / group now", [this]
                 { pickLightTarget("Turn OFF the lights of", [this](const std::string &target)
                                   {
                                       controller->turnOffLights(target);
                                       std::cout << "  Done: " << controller->getHistoryLabels().back() << "\n"; }); }},
                {"Turn ON the lights of a room / group now", [this]
                 { pickLightTarget("Turn ON the lights of", [this](const std::string &target)
                                   {
                                       controller->turnOnLights(target);
                                       std::cout << "  Done: " << controller->getHistoryLabels().back() << "\n"; }); }},
                {"Queue: turn OFF the lights of a room / group", [this]
                 { pickLightTarget("Queue turning OFF the lights of", [this](const std::string &target)
                                   {
                                       controller->queueTurnOffLights(target);
                                       std::cout << "  Queued: " << controller->getQueuedLabels().back() << "\n"; }); }},
                {"Queue: turn ON the lights of a room / group", [this]
                 { pickLightTarget("Queue turning ON the lights of", [this](const std::string &target)
                                   {
                                       controller->queueTurnOnLights(target);
                                       std::cout << "  Queued: " << controller->getQueuedLabels().back() << "\n"; }); }},
                {"Run the queued commands", [this]
                 {
                     const std::size_t count = controller->runQueued();
                     std::cout << "  " << count << " command(s) executed.\n";
                 }},
                {"Undo the last command", [this]
                 { std::cout << "  Undone: " << controller->undoLast() << "\n"; }},
                {"Show the queue and the history", [this]
                 { showCommandLists(); }},
                {"Show the state of all lights", [this]
                 {
                     for (const auto &name : controller->getDeviceNames(LIGHTS))
                         std::cout << "  " << name << ": " << controller->getLightStatus(name) << "\n";
                 }},
            });
}

// ===========================================================================
// actions
// ===========================================================================

void UI::addDevice()
{
    const std::vector<DeviceTypes> types = Controller::creatableDeviceTypes();
    std::vector<std::string> labels;
    for (const auto &type : types)
        labels.push_back(Controller::typeName(type));

    const int index = pickIndex("What kind of device?", labels);
    if (index < 0)
        return;
    const DeviceTypes type = types[static_cast<std::size_t>(index)];

    // ask everything first, build only at the end
    const std::string name = askNewName("Name for the new device (e.g. BedroomLight1)");
    const std::string vendor = askTextOr("Vendor [Generic]", "Generic");
    const std::string country = askTextOr("Country of manufacture [Unknown]", "Unknown");
    const int year = askInt("Year of manufacture", 1990, 2100);

    DeviceBuilder builder(type);
    builder.setID(IDGenerator::generate_uuid()).setVendor(vendor).setCountry(country).setYear(year);

    switch (type)
    {
    case DeviceTypes::LEDLight:
    case DeviceTypes::HalogenLight:
        builder.setBrightness(askInt("Brightness it starts with", 0, 100));
        break;

    case DeviceTypes::SmartThermostatA:
    {
        const double target = askDouble("Target temperature in C", 5, 35);
        const bool eco = askYesNo("Start with eco mode on?");
        builder.setTargetTemperature(target).setEcoMode(eco);
        break;
    }

    case DeviceTypes::SmartThermostatB:
    {
        const double target = askDouble("Target temperature in C", 5, 35);
        const double humidity = askDouble("Target humidity in %", 0, 100);
        builder.setTargetTemperature(target).setTargetHumidity(humidity);
        break;
    }

    case DeviceTypes::WiredSecurityCamera:
    {
        const std::string cable = askTextOr("Cable type [Ethernet/PoE]", "Ethernet/PoE");
        const bool night = askYesNo("Night vision on?");
        builder.setCableType(cable).setNightVision(night);
        break;
    }

    case DeviceTypes::WirelessSecurityCamera:
    {
        const int battery = askInt("Battery level in %", 0, 100);
        const std::string ssid = askTextOr("Wi-Fi name (SSID) [none]", "");
        const bool night = askYesNo("Night vision on?");
        builder.setBatteryLevel(battery).setWifiSSID(ssid).setNightVision(night);
        break;
    }

    case DeviceTypes::DoorLock:
        builder.setIsLocked(askYesNo("Is it locked now?"));
        break;

    case DeviceTypes::MotionSensor:
        builder.setZone(askTextOr("Zone it watches (e.g. Hallway) [none]", ""));
        break;

    case DeviceTypes::OrdinaryHeater:
        builder.setHeater_Temprature(askInt("Heater temperature setting in C", 5, 35));
        break;

    case DeviceTypes::OrdinaryAirConditioner:
        builder.setAC_Temprature(askInt("AC temperature setting in C", 16, 30));
        break;

    default:
        break;
    }

    // Builder -> Factory happens inside build(); the Controller registers the result.
    if (!controller->AssignDevice(builder.build(), name))
        throw std::runtime_error("the controller refused to register '" + name + "'");

    std::cout << "  Added:\n";
    printDevice(name);
}

void UI::showAllDevices() const
{
    const std::vector<std::string> names = controller->getDeviceNames();
    if (names.empty())
    {
        std::cout << "  (no devices yet - add one, or load the demo home from the main menu)\n";
        return;
    }
    std::cout << "\n";
    for (const auto &name : names)
        printDevice(name);
}

void UI::removeDevice()
{
    const std::string name = pickDevice("Remove which device?");
    if (name.empty())
        return;
    if (!askYesNo("Really remove '" + name + "'?"))
        return;
    if (controller->removeDevice(name))
        std::cout << "  Removed '" << name << "'.\n";
    else
        std::cout << "  '" << name << "' was not found.\n";
}

void UI::createGroup()
{
    const std::vector<DeviceTypes> kinds = Controller::groupTypes();
    std::vector<std::string> labels;
    for (const auto &kind : kinds)
        labels.push_back(Controller::typeName(kind));

    const int index = pickIndex("What kind of group?", labels);
    if (index < 0)
        return;

    const std::string name = askNewName("Name for the new group (e.g. BedroomGroup)");
    controller->createGroup(name, kinds[static_cast<std::size_t>(index)]);
    std::cout << "  Group '" << name << "' created. Now add devices to it.\n";
}

void UI::addGroupMembers()
{
    const std::string group = pickGroup("Add to which group?");
    if (group.empty())
        return;

    for (;;)
    {
        // candidates = every device and every other group that is not inside yet
        const std::vector<std::string> inside = controller->getGroupMembers(group);
        auto isInside = [&inside](const std::string &name)
        {
            for (const auto &member : inside)
            {
                if (member == name)
                    return true;
            }
            return false;
        };

        std::vector<std::string> names;
        std::vector<std::string> display;
        for (const auto &name : controller->getGroupNames())
        {
            if (name != group && !isInside(name))
            {
                names.push_back(name);
                display.push_back(name + "  [group: " + Controller::typeName(controller->getGroupType(name)) + "]");
            }
        }
        for (const auto &name : controller->getDeviceNames())
        {
            if (!isInside(name))
            {
                names.push_back(name);
                display.push_back(name + "  (" + Controller::typeName(controller->getDeviceByName(name)->getType()) + ")");
            }
        }

        if (names.empty())
        {
            std::cout << "  Everything is already inside '" << group << "' (or there is nothing to add).\n";
            return;
        }

        const int index = pickIndex("Add to '" + group + "'", display, "Done");
        if (index < 0)
            return;

        try
        {
            controller->addToGroup(group, names[static_cast<std::size_t>(index)]);
            std::cout << "  Added '" << names[static_cast<std::size_t>(index)] << "' to '" << group << "'.\n";
        }
        catch (const std::exception &error)
        {
            std::cout << "  ! " << error.what() << "\n";
        }
    }
}

void UI::removeGroupMember()
{
    const std::string group = pickGroup("Remove from which group?");
    if (group.empty())
        return;
    const std::string member = pick("Remove which member?", controller->getGroupMembers(group));
    if (member.empty())
        return;
    controller->removeFromGroup(group, member);
    std::cout << "  Removed '" << member << "' from '" << group << "'.\n";
}

void UI::removeGroup()
{
    const std::string group = pickGroup("Delete which group?");
    if (group.empty())
        return;
    if (!askYesNo("Delete '" + group + "'? (the devices inside are kept)"))
        return;
    controller->removeGroup(group);
    std::cout << "  Group '" << group << "' deleted.\n";
}

void UI::activateOrDeactivate(bool activate)
{
    const std::string target = pickDeviceOrGroup(activate ? "Activate which device / group?"
                                                          : "Deactivate which device / group?");
    if (target.empty())
        return;

    if (activate)
        controller->activate(target);
    else
        controller->deactivate(target);

    std::cout << "  " << (activate ? "Activated" : "Deactivated") << " '" << target << "'.\n";
    std::cout << "  (activate = light ON, door LOCK, camera ARM, thermostat RUN, motion sensor DETECT;\n"
                 "   deactivate does the opposite)\n";
    if (controller->hasName(target))
        printDevice(target);
}

void UI::pickLightTarget(const std::string &title, const std::function<void(const std::string &)> &action)
{
    std::vector<std::string> names;
    std::vector<std::string> display;
    for (const auto &name : controller->getGroupNames())
    {
        names.push_back(name);
        display.push_back(name + "  [group: " + Controller::typeName(controller->getGroupType(name)) + "]");
    }
    for (const auto &name : controller->getDeviceNames(LIGHTS))
    {
        names.push_back(name);
        display.push_back(name + "  (" + Controller::typeName(controller->getDeviceByName(name)->getType()) + ")");
    }

    const int index = pickIndex(title, display);
    if (index < 0)
        return;
    action(names[static_cast<std::size_t>(index)]);

    // show the result: only lights are touched by these commands
    for (const auto &light : controller->getDeviceNames(LIGHTS))
        std::cout << "    " << light << ": " << controller->getLightStatus(light) << "\n";
}

void UI::showCommandLists() const
{
    std::cout << "  Queued (waiting to run):\n";
    if (controller->getQueuedLabels().empty())
        std::cout << "    (none)\n";
    for (const auto &label : controller->getQueuedLabels())
        std::cout << "    - " << label << "\n";

    std::cout << "  History (the last one is undone first):\n";
    if (controller->getHistoryLabels().empty())
        std::cout << "    (none)\n";
    for (const auto &label : controller->getHistoryLabels())
        std::cout << "    - " << label << "\n";
}

void UI::loadDemoHome()
{
    if (controller->isNameUsed("LivingRoomLight1"))
    {
        std::cout << "  The demo home is already loaded.\n";
        return;
    }

    auto add = [this](const std::string &name, DeviceBuilder builder, const std::string &vendor, const std::string &country)
    {
        builder.setID(IDGenerator::generate_uuid()).setVendor(vendor).setCountry(country).setYear(2024);
        if (!controller->AssignDevice(builder.build(), name))
            throw std::runtime_error("could not add '" + name + "'");
    };

    // --- living room ---
    add("LivingRoomLight1", DeviceBuilder(DeviceTypes::LEDLight).setBrightness(0), "Philips", "Netherlands");
    add("LivingRoomLight2", DeviceBuilder(DeviceTypes::HalogenLight).setBrightness(70), "Osram", "Germany");
    add("LivingRoomThermostat", DeviceBuilder(DeviceTypes::SmartThermostatA).setTargetTemperature(22.0), "Nest", "USA");
    add("LivingRoomCamera", DeviceBuilder(DeviceTypes::WiredSecurityCamera), "Hikvision", "China");
    add("LivingRoomHeater", DeviceBuilder(DeviceTypes::OrdinaryHeater), "OldWarm", "Egypt");
    add("LivingRoomAC", DeviceBuilder(DeviceTypes::OrdinaryAirConditioner), "OldCool", "Egypt");

    // --- bedroom ---
    add("BedroomLight1", DeviceBuilder(DeviceTypes::LEDLight), "Philips", "Netherlands");
    add("BedroomLight2", DeviceBuilder(DeviceTypes::HalogenLight).setBrightness(60), "Osram", "Germany");
    add("BedroomThermostat", DeviceBuilder(DeviceTypes::SmartThermostatB).setTargetTemperature(21.0).setTargetHumidity(45.0), "Bosch", "Germany");
    add("BedroomMotionSensor", DeviceBuilder(DeviceTypes::MotionSensor).setZone("Bedroom"), "Bosch", "Germany");
    add("BedroomHeater", DeviceBuilder(DeviceTypes::OrdinaryHeater), "OldWarm", "Egypt");
    add("BedroomAC", DeviceBuilder(DeviceTypes::OrdinaryAirConditioner), "OldCool", "Egypt");

    // --- hallway / entrance ---
    add("HallwayLight", DeviceBuilder(DeviceTypes::LEDLight), "Philips", "Netherlands");
    add("HallwayMotionSensor", DeviceBuilder(DeviceTypes::MotionSensor).setZone("Hallway"), "Bosch", "Germany");
    add("HallwayCamera", DeviceBuilder(DeviceTypes::WirelessSecurityCamera).setBatteryLevel(80).setWifiSSID("HomeWiFi"), "Arlo", "USA");
    add("FrontDoorLock", DeviceBuilder(DeviceTypes::DoorLock).setIsLocked(true), "Yale", "UK");

    // --- groups: by room, by floor, by function ---
    controller->createGroup("LivingRoomGroup", DeviceTypes::LivingRoom);
    controller->createGroup("BedroomGroup", DeviceTypes::Bedroom);
    controller->createGroup("FirstFloorGroup", DeviceTypes::FirstFloor);
    controller->createGroup("SecondFloorGroup", DeviceTypes::SecondFloor);
    controller->createGroup("LightingGroup", DeviceTypes::LightingGroup);
    controller->createGroup("SecurityGroup", DeviceTypes::SecurityGroup);
    controller->createGroup("ClimateGroup", DeviceTypes::ClimateGroup);

    for (const char *member : {"LivingRoomLight1", "LivingRoomLight2", "LivingRoomThermostat", "LivingRoomCamera"})
        controller->addToGroup("LivingRoomGroup", member);
    for (const char *member : {"BedroomLight1", "BedroomLight2", "BedroomThermostat", "BedroomMotionSensor"})
        controller->addToGroup("BedroomGroup", member);
    for (const char *member : {"LivingRoomGroup", "HallwayLight", "HallwayMotionSensor", "HallwayCamera", "FrontDoorLock"})
        controller->addToGroup("FirstFloorGroup", member);
    controller->addToGroup("SecondFloorGroup", "BedroomGroup");
    for (const char *member : {"LivingRoomLight1", "LivingRoomLight2", "BedroomLight1", "BedroomLight2", "HallwayLight"})
        controller->addToGroup("LightingGroup", member);
    for (const char *member : {"LivingRoomCamera", "HallwayCamera", "FrontDoorLock", "HallwayMotionSensor", "BedroomMotionSensor"})
        controller->addToGroup("SecurityGroup", member);
    for (const char *member : {"LivingRoomThermostat", "BedroomThermostat"})
        controller->addToGroup("ClimateGroup", member);

    // --- thermostats -> legacy heater / AC (through the adapters) ---
    controller->linkClimate("LivingRoomThermostat", "LivingRoomHeater", "LivingRoomAC");
    controller->linkClimate("BedroomThermostat", "BedroomHeater", "BedroomAC");

    // --- automation (observers) ---
    controller->watchMotion("HallwayMotionSensor", "HallwayLight");
    controller->watchMotion("BedroomMotionSensor", "BedroomLight1");
    controller->watchDoor("FrontDoorLock", "HallwayCamera");
    controller->watchDoor("FrontDoorLock", "LivingRoomCamera");

    std::cout << "  Demo home loaded: 16 devices, 7 groups, 4 automation links.\n"
                 "  Ideas to try:\n"
                 "   - Commands > turn OFF the lights of 'BedroomGroup', then undo it\n"
                 "   - Control > Activate 'SecurityGroup' (arms the cameras), then unlock 'FrontDoorLock'\n"
                 "   - Thermostats > set mode Heating, then set the current temperature below the target\n"
                 "   - Motion sensors > simulate movement in the hallway (lights react at night)\n";
}
