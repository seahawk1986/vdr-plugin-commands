/*
 * commands.c: A plugin for the Video Disk Recorder
 */

#include <vdr/plugin.h>
#include <vdr/osdbase.h>
#include <fstream>
#include <string>

static const char *VERSION     = "0.0.1";
static const char *DESCRIPTION = "Execute commands via keymacros";

static std::string CommandList[10];

class cCommandObject : public cOsdObject {
public:
    cCommandObject() : cOsdObject(true) {}

    void Show(void) override {}

    eOSState ProcessKey(eKeys Key) override
    {
        if (Key == kNone)
            return osContinue;

        if (Key >= k0 && Key <= k9) {
            int Number = Key - k0;

            if (!CommandList[Number].empty()) {
                isyslog("commands: executing command %d", Number);
                std::string Command =
                    "(" + CommandList[Number] + ") >/dev/null 2>&1";

                SystemExec(Command.c_str(), true);
            }
        }

        return osEnd;
    }
};

class cPluginCommands : public cPlugin {
public:
    const char *Version(void) override { return VERSION; }
    const char *Description(void) override { return DESCRIPTION; }
    const char *MainMenuEntry(void) override { return NULL; }

    bool Start(void) override
    {
        cString FileName = cString::sprintf(
            "%s/commands.conf", ConfigDirectory());

        std::ifstream File(*FileName);
        std::string Line;

        if (!File.is_open()) {
            esyslog("commands: cannot open %s", *FileName);
            return true;
        }

        while (std::getline(File, Line)) {
            size_t Begin = Line.find_first_not_of(" \t\r");

            if (Begin == std::string::npos || Line[Begin] == '#')
                continue;

            if (Line[Begin] < '0' || Line[Begin] > '9')
                continue;

            size_t Colon = Line.find_first_not_of(" \t", Begin + 1);

            if (Colon == std::string::npos || Line[Colon] != ':')
                continue;

            size_t Command = Line.find_first_not_of(" \t", Colon + 1);

            if (Command == std::string::npos)
                continue;

            int Number = Line[Begin] - '0';
            CommandList[Number] = Line.substr(Command);

            isyslog("commands: loaded command %d", Number);
        }

        return true;
    }

    cOsdObject *MainMenuAction(void) override
    {
        return new cCommandObject;
    }
};

VDRPLUGINCREATOR(cPluginCommands);
