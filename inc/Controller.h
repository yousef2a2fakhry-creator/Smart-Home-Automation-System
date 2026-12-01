#ifndef CONTROLLER_H
#define CONTROLLER_H
#include <memory>
#include <unordered_map>
#include <vector>
#include "ClimateActuator.h"
#include "DeviceGroup.h"
#include "SmartDevice.h"
#include "CommandInvoker.h"
#include "ClimateMode.h"
class Controller
{
private:
    Controller();
    static std::shared_ptr<Controller> Uniqe_Controller;
    // A group = the Composite object + the names of what is inside it.
    // DeviceGroup does not expose its children, so the controller keeps the names
    // (needed to list a group, to find its lights, and to stop group loops).
    struct GroupEntry
    {
        std::shared_ptr<DeviceGroup> group;
        std::vector<std::string> members; // device names or sub-group names
    };

    // The legacy heater / AC (wrapped by the Adapters) that a thermostat controls.
    struct ClimateLink
    {
        std::string heaterName;
        std::string coolerName;
        std::shared_ptr<ClimateActuator> heater;
        std::shared_ptr<ClimateActuator> cooler;
        bool modeSet = false; // Thermostat::getModeName() must not be called before a mode exists
    };

    // "subject notifies observer" (motion sensor -> light, door lock -> camera)
    struct Watch
    {
        std::string subject;
        std::string observer;
    };



    std::unordered_map<std::string, std::shared_ptr<SmartDevice>> Devices;
    std::unordered_map<std::string, GroupEntry> Groups;
    std::unordered_map<std::string, ClimateLink> Climate; // key: thermostat name
    std::vector<Watch> Watches;

    CommandInvoker invoker;
    std::vector<std::string> queuedLabels;  // mirrors the invoker's pending queue
    std::vector<std::string> historyLabels; // mirrors the invoker's undo stack

    // ---- helpers ----
    template <class T>
    std::shared_ptr<T> require(const std::string &name, const char *what) const;
    std::shared_ptr<DeviceComponent> getComponent(const std::string &name) const;
    void collectDevices(const std::string &name, std::vector<std::shared_ptr<SmartDevice>> &out) const;
    bool groupReaches(const std::string &from, const std::string &target) const;
    void appendGroupTree(const std::string &name, int depth, std::string &out) const;
    std::shared_ptr<DeviceComponent> lightsOf(const std::string &target) const;
    void reevaluate(const std::string &thermostatName);



public:
    Controller(const Controller &) = delete;
    const Controller &operator=(const Controller &) = delete;
    virtual ~Controller() noexcept = default;
    static std::shared_ptr<Controller> getInstance();

    // Register a device under a name. A name is required.
    // Nothing can be repeated: returns false if the device is null, the name is
    // empty, the name is already used, or the device is already registered.
    bool AssignDevice(std::shared_ptr<SmartDevice> device, const std::string &name);

    // name -> device (returns nullptr if the name is unknown)
    std::shared_ptr<SmartDevice> getDeviceByName(const std::string &name) const;

    // ID -> device (scans the devices, returns nullptr if the ID is unknown)
    std::shared_ptr<SmartDevice> getDeviceByID(const std::string &ID) const;

    bool hasName(const std::string &name) const;

    // true if a device OR a group has this name
    bool isNameUsed(const std::string &name) const;

    // Remove a device by its name. Returns false if the name is unknown.
    bool removeDevice(const std::string &name);

    // Sorted device names. An empty filter returns everything, otherwise only
    // the devices whose type is in the filter.
    std::vector<std::string> getDeviceNames(const std::vector<DeviceTypes> &filter = {}) const;

    // Multi-line, human readable status of one device.
    std::string describeDevice(const std::string &name) const;

    // One-line status of a light, e.g. "ON, 80%" or "OFF, 0%".
    std::string getLightStatus(const std::string &name) const;

    // =====================================================================
    // 2. Groups (Composite): rooms, floors, functions
    // =====================================================================
    void createGroup(const std::string &name, DeviceTypes kind);
    void removeGroup(const std::string &name);
    bool hasGroup(const std::string &name) const;
    std::vector<std::string> getGroupNames() const; // sorted
    DeviceTypes getGroupType(const std::string &name) const;
    std::vector<std::string> getGroupMembers(const std::string &name) const;

    // member = a device name or another group's name
    void addToGroup(const std::string &group, const std::string &member);
    void removeFromGroup(const std::string &group, const std::string &member);

    // Same interface for one device and for a whole group.
    void activate(const std::string &deviceOrGroup);
    void deactivate(const std::string &deviceOrGroup);

    std::string describeGroup(const std::string &name) const; // tree of one group
    std::string describeHome() const;                         // every group + ungrouped devices

    // =====================================================================
    // 3. Device operations
    // =====================================================================

    // lights
    void setLightPower(const std::string &name, bool on);
    void dimLight(const std::string &name, int level); // 0..100

    // thermostats (heating / cooling is done by the Strategy modes + Adapters)
    void linkClimate(const std::string &thermostat, const std::string &heater, const std::string &airConditioner);
    void setThermostatMode(const std::string &thermostat, ClimateMode mode);
    void runThermostat(const std::string &thermostat);
    double setTargetTemperature(const std::string &thermostat, double value); // returns the value really applied
    void setCurrentTemperature(const std::string &thermostat, double value);  // simulated sensor reading
    void setEcoMode(const std::string &thermostat, bool on);                  // SmartThermostatA only
    void setHumidity(const std::string &thermostat, double value);            // SmartThermostatB only
    void setTargetHumidity(const std::string &thermostat, double value);      // SmartThermostatB only

    // security
    void setRecording(const std::string &camera, bool on);
    void setNightVision(const std::string &camera, bool on);
    void setArmed(const std::string &camera, bool on);
    void setLocked(const std::string &doorLock, bool locked);
    void setMotion(const std::string &sensor, bool detected);

    // =====================================================================
    // 4. Automation links (Observer)
    // =====================================================================
    void watchMotion(const std::string &sensor, const std::string &light);
    void watchDoor(const std::string &doorLock, const std::string &camera);
    std::vector<std::string> describeWatches() const;

    // =====================================================================
    // 5. Commands (Command pattern): execute now, queue, undo
    // =====================================================================
    // target = a light, or a group (only the lights inside it are touched)
    void turnOnLights(const std::string &target);
    void turnOffLights(const std::string &target);
    void queueTurnOnLights(const std::string &target);
    void queueTurnOffLights(const std::string &target);
    std::size_t runQueued(); // returns how many commands ran
    std::string undoLast();  // returns the label of the undone command
    bool canUndo() const;
    const std::vector<std::string> &getQueuedLabels() const;
    const std::vector<std::string> &getHistoryLabels() const;

    // =====================================================================
    // 6. Names / lists the UI needs
    // =====================================================================
    static std::string typeName(DeviceTypes type);
    static bool isGroupType(DeviceTypes type);
    static std::vector<DeviceTypes> creatableDeviceTypes();
    static std::vector<DeviceTypes> groupTypes();
};

#endif
