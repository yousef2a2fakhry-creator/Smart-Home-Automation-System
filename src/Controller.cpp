#include "../inc/Controller.h"

#include <algorithm>
#include <iomanip>
#include <set>
#include <sstream>
#include <stdexcept>

#include "../inc/AirConditionerAdapter.h"
#include "../inc/CoolingMode.h"
#include "../inc/DoorLock.h"
#include "../inc/HeaterAdapter.h"
#include "../inc/HeatingMode.h"
#include "../inc/Light.h"
#include "../inc/MotionSensor.h"
#include "../inc/OffMode.h"
#include "../inc/OrdinaryAirConditioner.h"
#include "../inc/OrdinaryHeater.h"
#include "../inc/SecurityCamera.h"
#include "../inc/SmartThermostatA.h"
#include "../inc/SmartThermostatB.h"
#include "../inc/Thermostat.h"
#include "../inc/TurnOffBedroomLightCommand.h"
#include "../inc/TurnOnBedroomLightCommand.h"
#include "../inc/WiredSecurityCamera.h"
#include "../inc/WirelessSecurityCamera.h"

std::shared_ptr<Controller> Controller::Uniqe_Controller = nullptr;

Controller::Controller()
{
}

std::shared_ptr<Controller> Controller::getInstance()
{
    if (!Uniqe_Controller)
    {
        Uniqe_Controller = std::shared_ptr<Controller>(new Controller());
    }
    return Uniqe_Controller;
}

// ===========================================================================
// helpers
// ===========================================================================

// name -> device of the wanted C++ type, or a clear error.
template <class T>
std::shared_ptr<T> Controller::require(const std::string &name, const char *what) const
{
    auto device = getDeviceByName(name);
    if (!device)
        throw std::invalid_argument("unknown device '" + name + "'");
    auto typed = std::dynamic_pointer_cast<T>(device);
    if (!typed)
        throw std::invalid_argument("'" + name + "' is not a " + what);
    return typed;
}

// A name can point to a single device or to a group: both are DeviceComponents.
std::shared_ptr<DeviceComponent> Controller::getComponent(const std::string &name) const
{
    auto device = getDeviceByName(name);
    if (device)
        return device;
    auto it = Groups.find(name);
    if (it != Groups.end())
        return it->second.group;
    throw std::invalid_argument("unknown device or group '" + name + "'");
}

// Every single device behind a name (a device, or everything inside a group,
// sub-groups included). A device that appears twice is returned once.
void Controller::collectDevices(const std::string &name, std::vector<std::shared_ptr<SmartDevice>> &out) const
{
    auto device = getDeviceByName(name);
    if (device)
    {
        if (std::find(out.begin(), out.end(), device) == out.end())
            out.push_back(device);
        return;
    }
    auto it = Groups.find(name);
    if (it == Groups.end())
        throw std::invalid_argument("unknown device or group '" + name + "'");
    for (const auto &member : it->second.members)
        collectDevices(member, out);
}

// true if `target` is `from` itself or is somewhere inside the group `from`.
bool Controller::groupReaches(const std::string &from, const std::string &target) const
{
    if (from == target)
        return true;
    auto it = Groups.find(from);
    if (it == Groups.end())
        return false;
    for (const auto &member : it->second.members)
    {
        if (groupReaches(member, target))
            return true;
    }
    return false;
}

void Controller::appendGroupTree(const std::string &name, int depth, std::string &out) const
{
    const std::string indent(static_cast<std::size_t>(depth) * 2, ' ');
    const GroupEntry &entry = Groups.at(name);
    out += indent + name + " [" + typeName(entry.group->getType()) + "]\n";

    if (entry.members.empty())
        out += indent + "  (empty)\n";

    for (const auto &member : entry.members)
    {
        if (Groups.count(member) > 0)
            appendGroupTree(member, depth + 1, out);
        else
            out += indent + "  " + member + " (" + typeName(Devices.at(member)->getType()) + ")\n";
    }
}

// The controller owns the rule "only the LIGHTS of a room": the command receives a
// temporary group that holds nothing but the lights found under `target`.
std::shared_ptr<DeviceComponent> Controller::lightsOf(const std::string &target) const
{
    std::vector<std::shared_ptr<SmartDevice>> all;
    collectDevices(target, all);

    auto lights = std::make_shared<DeviceGroup>(DeviceTypes::LightingGroup);
    int count = 0;
    for (const auto &device : all)
    {
        if (std::dynamic_pointer_cast<Light>(device))
        {
            lights->add(device);
            ++count;
        }
    }
    if (count == 0)
        throw std::invalid_argument("'" + target + "' does not contain any light");
    return lights;
}

// Automation: whenever a thermostat reading or setting changes, the active mode
// runs again, so the heater / AC reacts without the user asking.
void Controller::reevaluate(const std::string &thermostatName)
{
    auto link = Climate.find(thermostatName);
    if (link != Climate.end() && link->second.modeSet)
        require<Thermostat>(thermostatName, "thermostat")->run();
}

// ===========================================================================
// 1. Device registry
// ===========================================================================

bool Controller::AssignDevice(std::shared_ptr<SmartDevice> device, const std::string &name)
{
    if (!device || name.empty())
        return false;

    // the name must be unique (devices and groups share one name space)
    if (isNameUsed(name))
        return false;

    // the device must be unique (it can only be registered once, under one name)
    const std::string id = device->getDeviceID();
    for (const auto &entry : Devices)
    {
        if (entry.second->getDeviceID() == id)
            return false;
    }

    Devices[name] = device;
    return true;
}

std::shared_ptr<SmartDevice> Controller::getDeviceByName(const std::string &name) const
{
    auto it = Devices.find(name);
    if (it != Devices.end())
    {
        return it->second;
    }
    return nullptr;
}

std::shared_ptr<SmartDevice> Controller::getDeviceByID(const std::string &ID) const
{
    for (const auto &entry : Devices)
    {
        if (entry.second->getDeviceID() == ID)
        {
            return entry.second;
        }
    }
    return nullptr;
}

bool Controller::hasName(const std::string &name) const
{
    return Devices.find(name) != Devices.end();
}

bool Controller::isNameUsed(const std::string &name) const
{
    return Devices.count(name) > 0 || Groups.count(name) > 0;
}

bool Controller::removeDevice(const std::string &name)
{
    auto it = Devices.find(name);
    if (it == Devices.end())
        return false;
    std::shared_ptr<SmartDevice> device = it->second;

    // An observer (light / camera) cannot be unsubscribed from outside: the
    // subscription id is stored inside it and has no getter. So the sensor / lock
    // it listens to must be removed first, otherwise it would keep reacting.
    for (const auto &watch : Watches)
    {
        if (watch.observer == name)
            throw std::logic_error("'" + name + "' still listens to '" + watch.subject +
                                   "'. Remove '" + watch.subject + "' first.");
    }

    // a heater / AC that a thermostat is using
    for (const auto &link : Climate)
    {
        if (link.second.heaterName == name || link.second.coolerName == name)
            throw std::logic_error("'" + name + "' is used by thermostat '" + link.first +
                                   "'. Remove that thermostat first.");
    }

    // a thermostat: switch its heater / AC off, forget the link
    if (Climate.count(name) > 0)
    {
        device->deactivate();
        Climate.erase(name);
    }

    // a sensor / lock: forget who it notified
    Watches.erase(std::remove_if(Watches.begin(), Watches.end(),
                                 [&name](const Watch &w)
                                 { return w.subject == name; }),
                  Watches.end());

    // take it out of every group
    for (auto &entry : Groups)
    {
        auto &members = entry.second.members;
        auto pos = std::find(members.begin(), members.end(), name);
        if (pos != members.end())
        {
            entry.second.group->remove(device);
            members.erase(pos);
        }
    }

    Devices.erase(it);
    return true;
}

std::vector<std::string> Controller::getDeviceNames(const std::vector<DeviceTypes> &filter) const
{
    std::vector<std::string> names;
    for (const auto &entry : Devices)
    {
        if (filter.empty() ||
            std::find(filter.begin(), filter.end(), entry.second->getType()) != filter.end())
            names.push_back(entry.first);
    }
    std::sort(names.begin(), names.end());
    return names;
}

std::string Controller::describeDevice(const std::string &name) const
{
    auto device = getDeviceByName(name);
    if (!device)
        throw std::invalid_argument("unknown device '" + name + "'");

    std::ostringstream os;
    os << std::fixed << std::setprecision(1);
    os << name << "  (" << typeName(device->getType()) << ")\n";
    os << "    id " << device->getDeviceID().substr(0, 8) << " | " << device->getVendor()
       << ", " << device->getCountryOfManufacture() << ", " << device->getYear() << "\n";

    if (auto light = std::dynamic_pointer_cast<Light>(device))
    {
        os << "    power: " << (light->getStatus() ? "ON" : "OFF")
           << ", brightness: " << light->getBrightness() << "%\n";
    }
    else if (auto thermostat = std::dynamic_pointer_cast<Thermostat>(device))
    {
        auto link = Climate.find(name);
        const bool hasMode = link != Climate.end() && link->second.modeSet;
        os << "    temperature: " << thermostat->getTemperature() << " C, target: "
           << thermostat->getTargetTemperature() << " C\n";
        os << "    mode: " << (hasMode ? thermostat->getModeName() : std::string("not set")) << "\n";
        if (link != Climate.end())
            os << "    heater: " << link->second.heaterName << ", AC: " << link->second.coolerName << "\n";
        else
            os << "    heater / AC: not linked\n";
        if (auto a = std::dynamic_pointer_cast<SmartThermostatA>(device))
            os << "    eco mode: " << (a->getEcoModeState() ? "ON (target kept between 18 and 23 C)" : "OFF") << "\n";
        if (auto b = std::dynamic_pointer_cast<SmartThermostatB>(device))
            os << "    humidity: " << b->getHumidity() << "%, target: " << b->getTargetHumidity() << "%\n";
    }
    else if (auto camera = std::dynamic_pointer_cast<SecurityCamera>(device))
    {
        os << "    recording: " << (camera->isRecording() ? "yes" : "no")
           << ", night vision: " << (camera->isNightVision() ? "ON" : "OFF")
           << ", armed: " << (camera->isArmed() ? "yes" : "no") << "\n";
        if (auto wired = std::dynamic_pointer_cast<WiredSecurityCamera>(device))
            os << "    cable: " << wired->getCableType() << "\n";
        if (auto wireless = std::dynamic_pointer_cast<WirelessSecurityCamera>(device))
            os << "    battery: " << wireless->getBatteryLevel() << "%, wifi: "
               << (wireless->getWifiSSID().empty() ? std::string("-") : wireless->getWifiSSID()) << "\n";
    }
    else if (auto lock = std::dynamic_pointer_cast<DoorLock>(device))
    {
        os << "    " << (lock->CheckLock() ? "LOCKED" : "UNLOCKED") << "\n";
    }
    else if (auto sensor = std::dynamic_pointer_cast<MotionSensor>(device))
    {
        os << "    zone: " << (sensor->getZone().empty() ? std::string("-") : sensor->getZone())
           << ", motion: " << (sensor->isMotionDetected() ? "DETECTED" : "none") << "\n";
    }
    else if (auto heater = std::dynamic_pointer_cast<OrdinaryHeater>(device))
    {
        os << "    legacy heater: " << (heater->getStatus() ? "ON" : "OFF")
           << ", set to " << heater->getHeater_Temprature() << " C\n";
    }
    else if (auto ac = std::dynamic_pointer_cast<OrdinaryAirConditioner>(device))
    {
        os << "    legacy AC: " << (ac->getStatus() ? "ON" : "OFF")
           << ", set to " << ac->getAC_Temprature() << " C\n";
    }

    // who does this device notify?
    std::string listeners;
    for (const auto &watch : Watches)
    {
        if (watch.subject == name)
            listeners += (listeners.empty() ? "" : ", ") + watch.observer;
    }
    if (!listeners.empty())
        os << "    notifies: " << listeners << "\n";

    return os.str();
}

std::string Controller::getLightStatus(const std::string &name) const
{
    auto light = require<Light>(name, "light");
    return std::string(light->getStatus() ? "ON" : "OFF") + ", " + std::to_string(light->getBrightness()) + "%";
}

// ===========================================================================
// 2. Groups
// ===========================================================================

void Controller::createGroup(const std::string &name, DeviceTypes kind)
{
    if (name.empty())
        throw std::invalid_argument("a group needs a name");
    if (!isGroupType(kind))
        throw std::invalid_argument(typeName(kind) + " is not a group type");
    if (isNameUsed(name))
        throw std::invalid_argument("the name '" + name + "' is already used");

    GroupEntry entry;
    entry.group = std::make_shared<DeviceGroup>(kind);
    Groups[name] = entry;
}

void Controller::removeGroup(const std::string &name)
{
    auto it = Groups.find(name);
    if (it == Groups.end())
        throw std::invalid_argument("unknown group '" + name + "'");

    // take it out of the groups that contain it (the devices inside stay registered)
    for (auto &entry : Groups)
    {
        auto &members = entry.second.members;
        auto pos = std::find(members.begin(), members.end(), name);
        if (pos != members.end())
        {
            entry.second.group->remove(it->second.group);
            members.erase(pos);
        }
    }
    Groups.erase(it);
}

bool Controller::hasGroup(const std::string &name) const
{
    return Groups.count(name) > 0;
}

std::vector<std::string> Controller::getGroupNames() const
{
    std::vector<std::string> names;
    for (const auto &entry : Groups)
        names.push_back(entry.first);
    std::sort(names.begin(), names.end());
    return names;
}

DeviceTypes Controller::getGroupType(const std::string &name) const
{
    auto it = Groups.find(name);
    if (it == Groups.end())
        throw std::invalid_argument("unknown group '" + name + "'");
    return it->second.group->getType();
}

std::vector<std::string> Controller::getGroupMembers(const std::string &name) const
{
    auto it = Groups.find(name);
    if (it == Groups.end())
        throw std::invalid_argument("unknown group '" + name + "'");
    return it->second.members;
}

void Controller::addToGroup(const std::string &group, const std::string &member)
{
    auto target = Groups.find(group);
    if (target == Groups.end())
        throw std::invalid_argument("unknown group '" + group + "'");

    std::shared_ptr<DeviceComponent> child;
    auto device = getDeviceByName(member);
    if (device)
    {
        child = device;
    }
    else
    {
        auto sub = Groups.find(member);
        if (sub == Groups.end())
            throw std::invalid_argument("unknown device or group '" + member + "'");
        // a group may not contain itself, directly or through other groups
        if (groupReaches(member, group))
            throw std::logic_error("adding '" + member + "' to '" + group + "' would create a loop");
        child = sub->second.group;
    }

    auto &members = target->second.members;
    if (std::find(members.begin(), members.end(), member) != members.end())
        throw std::logic_error("'" + member + "' is already in '" + group + "'");

    target->second.group->add(child);
    members.push_back(member);
}

void Controller::removeFromGroup(const std::string &group, const std::string &member)
{
    auto target = Groups.find(group);
    if (target == Groups.end())
        throw std::invalid_argument("unknown group '" + group + "'");

    auto &members = target->second.members;
    auto pos = std::find(members.begin(), members.end(), member);
    if (pos == members.end())
        throw std::invalid_argument("'" + member + "' is not in '" + group + "'");

    target->second.group->remove(getComponent(member));
    members.erase(pos);
}

void Controller::activate(const std::string &deviceOrGroup)
{
    getComponent(deviceOrGroup)->activate();
}

void Controller::deactivate(const std::string &deviceOrGroup)
{
    getComponent(deviceOrGroup)->deactivate();
}

std::string Controller::describeGroup(const std::string &name) const
{
    if (Groups.count(name) == 0)
        throw std::invalid_argument("unknown group '" + name + "'");
    std::string out;
    appendGroupTree(name, 0, out);
    return out;
}

std::string Controller::describeHome() const
{
    std::set<std::string> inside; // names that are a member of some group
    for (const auto &entry : Groups)
        inside.insert(entry.second.members.begin(), entry.second.members.end());

    std::string out;
    for (const auto &name : getGroupNames())
    {
        if (inside.count(name) == 0)
            appendGroupTree(name, 0, out);
    }

    std::string loose;
    for (const auto &name : getDeviceNames())
    {
        if (inside.count(name) == 0)
            loose += "  " + name + " (" + typeName(Devices.at(name)->getType()) + ")\n";
    }
    if (!loose.empty())
        out += "Not in any group:\n" + loose;

    if (out.empty())
        out = "(the home is empty)\n";
    return out;
}

// ===========================================================================
// 3. Device operations
// ===========================================================================

void Controller::setLightPower(const std::string &name, bool on)
{
    auto light = require<Light>(name, "light");
    if (on)
        light->turnON();
    else
        light->turnOFF();
}

void Controller::dimLight(const std::string &name, int level)
{
    if (level < 0 || level > 100)
        throw std::invalid_argument("brightness must be between 0 and 100");
    auto light = require<Light>(name, "light");
    light->setBrightness(level);
    light->setStatus(level > 0); // dimmed to 0 means OFF, anything else means ON
}

void Controller::linkClimate(const std::string &thermostat, const std::string &heater, const std::string &airConditioner)
{
    auto t = require<Thermostat>(thermostat, "thermostat");
    auto legacyHeater = require<OrdinaryHeater>(heater, "heater");
    auto legacyAC = require<OrdinaryAirConditioner>(airConditioner, "air conditioner");

    // linking again replaces the old link: stop the old mode first
    if (Climate.count(thermostat) > 0)
        t->setMode(nullptr);

    ClimateLink link;
    link.heaterName = heater;
    link.coolerName = airConditioner;
    link.heater = std::make_shared<HeaterAdapter>(legacyHeater);     // Adapter
    link.cooler = std::make_shared<AirConditionerAdapter>(legacyAC); // Adapter
    link.modeSet = false;
    Climate[thermostat] = link;
}

void Controller::setThermostatMode(const std::string &thermostat, ClimateMode mode)
{
    auto t = require<Thermostat>(thermostat, "thermostat");
    auto it = Climate.find(thermostat);
    if (it == Climate.end())
        throw std::logic_error("'" + thermostat + "' has no heater / AC yet. Link them first.");
    ClimateLink &link = it->second;

    // Strategy: the thermostat keeps one Mode object and we swap it at run time.
    switch (mode)
    {
    case ClimateMode::Heating:
        t->setMode(std::make_shared<HeatingMode>(link.heater));
        break;
    case ClimateMode::Cooling:
        t->setMode(std::make_shared<CoolingMode>(link.cooler));
        break;
    case ClimateMode::Off:
        t->setMode(std::make_shared<OffMode>(link.heater, link.cooler));
        break;
    }
    link.modeSet = true;
    t->run(); // apply the new mode right away
}

void Controller::runThermostat(const std::string &thermostat)
{
    auto t = require<Thermostat>(thermostat, "thermostat");
    auto it = Climate.find(thermostat);
    if (it == Climate.end() || !it->second.modeSet)
        throw std::logic_error("'" + thermostat + "' has no mode yet. Set a mode first.");
    t->run();
}

double Controller::setTargetTemperature(const std::string &thermostat, double value)
{
    if (value < 5.0 || value > 35.0)
        throw std::invalid_argument("target temperature must be between 5 and 35 C");
    auto t = require<Thermostat>(thermostat, "thermostat");
    t->setTargetTemperature(value); // SmartThermostatA clamps it when eco mode is on
    reevaluate(thermostat);
    return t->getTargetTemperature();
}

void Controller::setCurrentTemperature(const std::string &thermostat, double value)
{
    if (value < -30.0 || value > 60.0)
        throw std::invalid_argument("temperature must be between -30 and 60 C");
    require<Thermostat>(thermostat, "thermostat")->setTemperature(value);
    reevaluate(thermostat);
}

void Controller::setEcoMode(const std::string &thermostat, bool on)
{
    require<SmartThermostatA>(thermostat, "SmartThermostatA (only this model has eco mode)")->setEcoModeState(on);
    reevaluate(thermostat);
}

void Controller::setHumidity(const std::string &thermostat, double value)
{
    if (value < 0.0 || value > 100.0)
        throw std::invalid_argument("humidity must be between 0 and 100 %");
    require<SmartThermostatB>(thermostat, "SmartThermostatB (only this model has humidity)")->setHumidity(value);
    reevaluate(thermostat);
}

void Controller::setTargetHumidity(const std::string &thermostat, double value)
{
    if (value < 0.0 || value > 100.0)
        throw std::invalid_argument("humidity must be between 0 and 100 %");
    require<SmartThermostatB>(thermostat, "SmartThermostatB (only this model has humidity)")->setTargetHumidity(value);
    reevaluate(thermostat);
}

void Controller::setRecording(const std::string &camera, bool on)
{
    auto c = require<SecurityCamera>(camera, "security camera");
    if (on)
        c->startRecording();
    else
        c->stopRecording();
}

void Controller::setNightVision(const std::string &camera, bool on)
{
    auto c = require<SecurityCamera>(camera, "security camera");
    if (on)
        c->turnNightVisionON();
    else
        c->turnNightVisionOFF();
}

void Controller::setArmed(const std::string &camera, bool on)
{
    auto c = require<SecurityCamera>(camera, "security camera");
    if (on)
        c->armSystem();
    else
        c->disarmSystem();
}

void Controller::setLocked(const std::string &doorLock, bool locked)
{
    auto lock = require<DoorLock>(doorLock, "door lock");
    if (locked)
        lock->lock();
    else
        lock->unlock(); // notifies the cameras that watch this lock
}

void Controller::setMotion(const std::string &sensor, bool detected)
{
    auto s = require<MotionSensor>(sensor, "motion sensor");
    if (detected)
        s->detectMotion(); // notifies the lights that watch this sensor
    else
        s->clearMotion();
}

// ===========================================================================
// 4. Automation links
// ===========================================================================

void Controller::watchMotion(const std::string &sensor, const std::string &light)
{
    auto s = require<MotionSensor>(sensor, "motion sensor");
    auto l = require<Light>(light, "light");
    for (const auto &watch : Watches)
    {
        if (watch.subject == sensor && watch.observer == light)
            throw std::logic_error("'" + light + "' already listens to '" + sensor + "'");
    }
    s->registerUser(l); // Observer: the light is a MotionObserver
    Watches.push_back({sensor, light});
}

void Controller::watchDoor(const std::string &doorLock, const std::string &camera)
{
    auto lock = require<DoorLock>(doorLock, "door lock");
    auto c = require<SecurityCamera>(camera, "security camera");
    for (const auto &watch : Watches)
    {
        if (watch.subject == doorLock && watch.observer == camera)
            throw std::logic_error("'" + camera + "' already listens to '" + doorLock + "'");
    }
    lock->registerUser(c); // Observer: the camera is a DoorLockObserver
    Watches.push_back({doorLock, camera});
}

std::vector<std::string> Controller::describeWatches() const
{
    std::vector<std::string> lines;
    for (const auto &watch : Watches)
        lines.push_back(watch.subject + "  ->  " + watch.observer);
    return lines;
}

// ===========================================================================
// 5. Commands
// ===========================================================================

void Controller::turnOnLights(const std::string &target)
{
    invoker.execute(std::make_shared<TurnOnLightCommand>(lightsOf(target)));
    historyLabels.push_back("turn ON the lights of '" + target + "'");
}

void Controller::turnOffLights(const std::string &target)
{
    invoker.execute(std::make_shared<TurnOffLightCommand>(lightsOf(target)));
    historyLabels.push_back("turn OFF the lights of '" + target + "'");
}

void Controller::queueTurnOnLights(const std::string &target)
{
    invoker.enqueue(std::make_shared<TurnOnLightCommand>(lightsOf(target)));
    queuedLabels.push_back("turn ON the lights of '" + target + "'");
}

void Controller::queueTurnOffLights(const std::string &target)
{
    invoker.enqueue(std::make_shared<TurnOffLightCommand>(lightsOf(target)));
    queuedLabels.push_back("turn OFF the lights of '" + target + "'");
}

std::size_t Controller::runQueued()
{
    const std::size_t count = queuedLabels.size();
    invoker.runQueued();
    historyLabels.insert(historyLabels.end(), queuedLabels.begin(), queuedLabels.end());
    queuedLabels.clear();
    return count;
}

std::string Controller::undoLast()
{
    if (!invoker.canUndo())
        throw std::logic_error("there is nothing to undo");
    invoker.undoLast();
    std::string label = historyLabels.back();
    historyLabels.pop_back();
    return label;
}

bool Controller::canUndo() const
{
    return invoker.canUndo();
}

const std::vector<std::string> &Controller::getQueuedLabels() const
{
    return queuedLabels;
}

const std::vector<std::string> &Controller::getHistoryLabels() const
{
    return historyLabels;
}

// ===========================================================================
// 6. Names / lists
// ===========================================================================

std::string Controller::typeName(DeviceTypes type)
{
    switch (type)
    {
    case DeviceTypes::LEDLight:
        return "LEDLight";
    case DeviceTypes::HalogenLight:
        return "HalogenLight";
    case DeviceTypes::Thermostat:
        return "Thermostat";
    case DeviceTypes::SmartThermostatA:
        return "SmartThermostatA";
    case DeviceTypes::SmartThermostatB:
        return "SmartThermostatB";
    case DeviceTypes::SecurityCamera:
        return "SecurityCamera";
    case DeviceTypes::WiredSecurityCamera:
        return "WiredSecurityCamera";
    case DeviceTypes::WirelessSecurityCamera:
        return "WirelessSecurityCamera";
    case DeviceTypes::MotionSensor:
        return "MotionSensor";
    case DeviceTypes::DoorLock:
        return "DoorLock";
    case DeviceTypes::OrdinaryHeater:
        return "OrdinaryHeater";
    case DeviceTypes::OrdinaryAirConditioner:
        return "OrdinaryAirConditioner";
    case DeviceTypes::Bedroom:
        return "Bedroom";
    case DeviceTypes::LivingRoom:
        return "LivingRoom";
    case DeviceTypes::DiningRoom:
        return "DiningRoom";
    case DeviceTypes::Kitchen:
        return "Kitchen";
    case DeviceTypes::Bathroom:
        return "Bathroom";
    case DeviceTypes::FirstFloor:
        return "FirstFloor";
    case DeviceTypes::SecondFloor:
        return "SecondFloor";
    case DeviceTypes::ThirdFloor:
        return "ThirdFloor";
    case DeviceTypes::LightingGroup:
        return "LightingGroup";
    case DeviceTypes::SecurityGroup:
        return "SecurityGroup";
    case DeviceTypes::ClimateGroup:
        return "ClimateGroup";
    }
    return "Unknown";
}

bool Controller::isGroupType(DeviceTypes type)
{
    const std::vector<DeviceTypes> kinds = groupTypes();
    return std::find(kinds.begin(), kinds.end(), type) != kinds.end();
}

std::vector<DeviceTypes> Controller::creatableDeviceTypes()
{
    return {DeviceTypes::LEDLight, DeviceTypes::HalogenLight,
            DeviceTypes::SmartThermostatA, DeviceTypes::SmartThermostatB,
            DeviceTypes::WiredSecurityCamera, DeviceTypes::WirelessSecurityCamera,
            DeviceTypes::DoorLock, DeviceTypes::MotionSensor,
            DeviceTypes::OrdinaryHeater, DeviceTypes::OrdinaryAirConditioner};
}

std::vector<DeviceTypes> Controller::groupTypes()
{
    return {DeviceTypes::Bedroom, DeviceTypes::LivingRoom, DeviceTypes::DiningRoom,
            DeviceTypes::Kitchen, DeviceTypes::Bathroom,
            DeviceTypes::FirstFloor, DeviceTypes::SecondFloor, DeviceTypes::ThirdFloor,
            DeviceTypes::LightingGroup, DeviceTypes::SecurityGroup, DeviceTypes::ClimateGroup};
}
