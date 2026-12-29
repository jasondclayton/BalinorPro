#pragma once

#include "defaultdevice.h"
#include "indiweatherinterface.h"
#include <vector>
#include <stdint.h>
#include "indipowerinterface.h"


// Alias
using WI = INDI::WeatherInterface;
using PWI = INDI::PowerInterface;

namespace Connection
{
    class Serial;
}

struct Balinor
{
    double voltaje;
    double amperaje;
    double temperatura;
    double humedad;
    double rocio;
    bool s1;
    bool s2;
    bool s3;
    bool s4;
    bool s5;
    int pwm1Mode;
    int pwm2Mode;
};

class BalinorPro : public INDI::DefaultDevice, public INDI::WeatherInterface, public INDI::PowerInterface
{
    public:
        BalinorPro();
        bool getSensorData();
        bool getPWMModes();
        bool getPowerStatuses();

        virtual bool initProperties() override;
        virtual bool updateProperties() override;
        virtual bool ISNewNumber(const char *dev, const char *name, double values[], char *names[], int n) override;
        virtual bool ISNewSwitch(const char *dev, const char *name, ISState *states, char *names[], int n) override;
        virtual bool ISNewText(const char *dev, const char *name, char *texts[], char *names[], int n) override;

    protected:
        const char *getDefaultName() override;
        virtual bool saveConfigItems(FILE *fp) override;

        // Event loop
        virtual void TimerHit() override;

        // Weather Overrides
        virtual IPState updateWeather() override;

    private:
        // Scanning purpouses
            bool Handshake();

        // Get Data
            bool sendFirmware();

            bool readVoltage();
            bool readCurrent();
            bool readTemperature();
            bool readHumidity();
            bool readDew();
            bool readPW1();
            bool readPW2();
            bool readPW3();
            bool readPW4();
            bool readPW5();
            int readPWM1Mode();
            int readPWM2Mode();
            bool setPWM1Mode(int mode);
            bool setPWM2Mode(int mode);
            bool setPWM1Value(double percent);
            bool setPWM2Value(double percent);
            bool sendPWMValue(const char *prefix, double percent);
            bool sendPWMMode(const char *modePrefix, const char *valuePrefix, int mode, double percent);
            bool readPWMDuties();
            bool conmutePW(int boca);

        // Apply PortLabelsT[] into the PI1SP..PI5SP switch labels
            void applyPortLabels();

        // Device Control
            bool reboot();

        // Power
            bool setPowerEnabled(uint8_t port, bool enabled);
            bool setPowerOnBoot();

        // Re-apply BalinorData's already-current state to the power port
        // switches every poll cycle, in case the one-time connect-time
        // sync landed in the unreliable post-handshake window and got
        // stuck. NOT done for PWM mode: unlike a simple relay toggle, a
        // PWM mode transition takes the device noticeably longer to
        // settle, so re-reading it a second later would just be stale and
        // fight the user's own click.
            void syncPowerSwitchDisplay();

        // Serial Communication Specifics
            void set_interface_attribs(int fd, int speed);
            void set_mincount(int fd, int mcount);

        /**
         * @brief sendCommand Send command to unit and capture the response in a char * buffer
         * @param cmd Command, res response
         * @param res if nullptr, respones is ignored, otherwise read response and store it in the buffer.
         * @return
         */
        bool sendCommand(const char *cmd, char *res);

        /**
         * @brief sendCommand Send command to unit and expect no response
         * @param cmd Command
         * @return
         */
        bool sendcmd(const char * cmd);

        int PortFD { -1 };
        bool setupComplete { false };

        Balinor BalinorData {};

        Connection::Serial *serialConnection { nullptr };

        ////////////////////////////////////////////////////////////////////////////////////
        /// Main Control
        ////////////////////////////////////////////////////////////////////////////////////

        /// Reboot Device

            ISwitch RebootS[1];
            ISwitchVectorProperty RebootSP;


        /// Balinor Pro

        // Environment:

            INumber BalinorSensorsN[3];
            INumberVectorProperty BalinorSensorsNP[3];
            INumber BalinorTemperatureN[1];
            INumberVectorProperty BalinorTemperatureNP;
            INumber BalinorHumidityN[1];
            INumberVectorProperty BalinorHumidityNP;
            INumber BalinorDewN[1];
            INumberVectorProperty BalinorDewNP;

         // Consumption:

            INumber BalinorConsumptionSensorsN[2];
            INumberVectorProperty BalinorConsumptionSensorsNP[2];
            INumber BalinorVoltageN[1];
            INumberVectorProperty BalinorVoltageNP;
            INumber BalinorCurrentN[1];
            INumberVectorProperty BalinorCurrentNP;

        // Switches:

            // PWM1: 3-way OFF/ON/AUTO mode switch
            ISwitch PWMONE[3];
            ISwitchVectorProperty PWMONESP;

            // PWM2: 3-way OFF/ON/AUTO mode switch
            ISwitch PWM2S[3];
            ISwitchVectorProperty PWM2SP;

            INumber PIValue[2];
            INumberVectorProperty PIValues[2];

            // Duty cycle reported by the device
            INumber PWMActualN[2];
            INumberVectorProperty PWMActualNP;

        // Switches V2

            ISwitch PI1            [1];
            ISwitchVectorProperty PI1SP;
            ISwitch PI2            [1];
            ISwitchVectorProperty PI2SP;
            ISwitch PI3            [1];
            ISwitchVectorProperty PI3SP;
            ISwitch PI4            [1];
            ISwitchVectorProperty PI4SP;
            ISwitch PI5            [1];
            ISwitchVectorProperty PI5SP;

        // User-editable names for what's plugged into each power port, one
        // property per port so each is defined right next to its switch
        // (PWM ports have their own separate identity, not covered here).

            IText PortLabelsT[5] {};
            ITextVectorProperty PortLabelTP[5];

        // Select which power is ON on bootup

            ISwitch PowerOnBootS[5];
            ISwitchVectorProperty PowerOnBootSP;

        char stopChar { 0x23 }; // '#'  Carriage Return, valor decimal: 13

        static constexpr const uint8_t RBFOCUS_TIMEOUT {5}; // in Seconds
        static constexpr const uint8_t RBFOCUS_LEN {16};
        static constexpr const char *DEW_TAB {"Dew"};
        static constexpr const char *ENVIRONMENT_TAB {"Environment"};
        static constexpr const char *POWER_TAB {"Power"};
        static constexpr const char *LABEL_TAB {"Label"};

        // POWER INTERFACES

            static constexpr const char *CONMUTE_PI1 {"P#"};
            static constexpr const char *CONMUTE_PI2 {"U#"};
            static constexpr const char *CONMUTE_PI3 {"X#"};
            static constexpr const char *CONMUTE_PI4 {"Y#"};
            static constexpr const char *CONMUTE_PI5 {"Z#"};
            static constexpr const char *READ_PI1 {"S1#"};
            static constexpr const char *READ_PI2 {"S2#"};
            static constexpr const char *READ_PI3 {"S3#"};
            static constexpr const char *READ_PI4 {"S4#"};
            static constexpr const char *READ_PI5 {"S5#"};

        // PULSE WIDTH MODULE - DEW - FLAT PANEL'S BRIGHTNESS

            static constexpr const char *READ_PW1MODE {"S6#"};
            static constexpr const char *READ_PW2MODE {"S7#"};
            static constexpr const char *READ_PW1DUTY {"S8#"};
            static constexpr const char *READ_PW2DUTY {"S9#"};
            static constexpr const char *OFFMODE {"0"};
            static constexpr const char *ONMODE {"1"};
            static constexpr const char *AUTOMODE {"2"};
            static constexpr const char *CONMUTE_PW1MODE_A {"J"};
            static constexpr const char *CONMUTE_PW2MODE_A {"O"};
            static constexpr const char *CIERRECMD {"#"};
            static constexpr const char *CONMUTE_PW1_VALUE {"Q"};
            static constexpr const char *CONMUTE_PW2_VALUE {"L"};

        static constexpr const char *BALINOR_OK {"#"};


        static const uint8_t DRIVER_TIMEOUT { 10 };
};
