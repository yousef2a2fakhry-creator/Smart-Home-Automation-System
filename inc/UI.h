#ifndef UI_H
#define UI_H

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "Controller.h"
#include "DeviceTypes.h"

// Console user interface. It is only a client of the Controller (the Facade):
// it reads the user's choices, calls the controller, and prints the result.
class UI
{
private:
    // thrown when the input stream ends (Ctrl+D / Ctrl+Z), to leave every menu cleanly
    struct InputClosed
    {
    };

    struct MenuItem
    {
        std::string label;
        std::function<void()> action;
    };

    std::shared_ptr<Controller> controller;

    // ---- input helpers ----
    std::string askLine(const std::string &prompt);
    std::string askText(const std::string &prompt);                                // not empty
    std::string askTextOr(const std::string &prompt, const std::string &fallback); // empty -> fallback
    int askInt(const std::string &prompt, int low, int high);
    double askDouble(const std::string &prompt, double low, double high);
    bool askYesNo(const std::string &prompt);
    std::string askNewName(const std::string &prompt); // a name no device / group uses yet

    // numbered pick lists: return the index, or -1 when the user cancels (0)
    int pickIndex(const std::string &title, const std::vector<std::string> &display,
                  const std::string &cancelLabel = "Cancel");
    std::string pick(const std::string &title, const std::vector<std::string> &names,
                     const std::string &cancelLabel = "Cancel"); // "" when cancelled
    std::string pickDevice(const std::string &title, const std::vector<DeviceTypes> &filter = {});
    std::string pickGroup(const std::string &title);
    std::string pickDeviceOrGroup(const std::string &title);

    // ---- output helpers ----
    void printBanner() const;
    void printDevice(const std::string &name) const;
    void runMenu(const std::string &title, const std::vector<MenuItem> &items, const std::string &backLabel = "Back");
    // pick a device of the given types, run the action on it, show its new state
    void onDevice(const std::string &title, const std::vector<DeviceTypes> &filter,
                  const std::function<void(const std::string &)> &action);

    // ---- menus ----
    void menuMain();
    void menuDevices();
    void menuGroups();
    void menuControl();
    void menuLights();
    void menuThermostats();
    void menuCameras();
    void menuDoorLocks();
    void menuMotionSensors();
    void menuAutomation();
    void menuCommands();

    // ---- actions that need more than one line ----
    void addDevice();
    void showAllDevices() const;
    void removeDevice();
    void createGroup();
    void addGroupMembers();
    void removeGroupMember();
    void removeGroup();
    void activateOrDeactivate(bool activate);
    void pickLightTarget(const std::string &title, const std::function<void(const std::string &)> &action);
    void showCommandLists() const;
    void loadDemoHome();

public:
    UI();
    void run();
};

#endif
