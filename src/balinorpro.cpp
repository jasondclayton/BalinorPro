/*****************************************************************************
 *
******************************************************************************/

#include <balinorpro.h>
#include <indipropertyswitch.h>
#include <indipropertynumber.h>
#include <indipropertyblob.h>
#include "indicom.h"
#include "connectionplugins/connectionserial.h"

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <sys/stat.h>
#include <regex>
#include <termios.h>
#include <cstring>
#include <sys/ioctl.h>
#include <indiweather.h>
#include <unistd.h>

/* Aliasses */

    using WPI = INDI::PowerInterface;
    using WI = INDI::WeatherInterface;

/* Our auto pointer */

    static  std::unique_ptr<BalinorPro> balinorPro (new BalinorPro());

/**************************************************************************************
** Initialize all properties & set default values.
**************************************************************************************/


BalinorPro::BalinorPro(): WI(this), PWI(this)
{
    setVersion(1, 4);

    // lastSensorData.reserve(PA_N);
}

bool BalinorPro::initProperties()
{
    LOG_DEBUG("Initializing BalinorPro properties...");
    setDriverInterface(AUX_INTERFACE | WEATHER_INTERFACE);
    INDI::DefaultDevice::initProperties();
    WI::initProperties(ENVIRONMENT_TAB, ENVIRONMENT_TAB);
    WPI::initProperties(POWER_TAB, POWER_TAB);

    addAuxControls();
    setDefaultPollingPeriod(1000); // Every 500ms

    ////////////////////////////////////////////////////////////////////////////
    /// Main Control Panel
    ////////////////////////////////////////////////////////////////////////////

            // Reboot
            // FV IUFillSwitch(&RebootS[0], "REBOOT", "Reboot Device", ISS_OFF);
            // FV IUFillSwitchVector(&RebootSP, RebootS, 1, getDeviceName(), "REBOOT_DEVICE", "Device", MAIN_CONTROL_TAB, IP_RW, ISR_ATMOST1, 60, IPS_IDLE);

            // Balinor Sensors
            // Environmental

            IUFillNumber(&BalinorSensorsN[0],"WEATHER_TEMPERATURE","Temperature (C)","%4.2f",0,99,0.01,BalinorData.temperatura);
            IUFillNumber(&BalinorSensorsN[1],"WEATHER_HUMIDITY","Humidity (%H)","%4.2f",0,99,0.01,BalinorData.humedad);
            IUFillNumber(&BalinorSensorsN[2],"WEATHER_DEWPOINT","Dew point(C)","%4.2f",0,99,0.01,BalinorData.rocio);
            IUFillNumberVector(BalinorSensorsNP, BalinorSensorsN, 3, getDeviceName(), "ENVIRONMENT_SENSORS", "Environment", MAIN_CONTROL_TAB, IP_RO, 60, IPS_IDLE);

            // Consumption

            IUFillNumber(&BalinorConsumptionSensorsN[0],"WEATHER_POWER_VOLTAGE_V","Voltage (V)","%4.2f",0,99,0.01,BalinorData.voltaje);
            IUFillNumber(&BalinorConsumptionSensorsN[1],"WEATHER_POWER_CURRENT_A","Current (A)","%4.2f",0,99,0.01,BalinorData.amperaje);
            IUFillNumberVector(BalinorConsumptionSensorsNP, BalinorConsumptionSensorsN, 2, getDeviceName(), "CONSUMPTION_SENSORS", "Consumption", MAIN_CONTROL_TAB, IP_RO, 10, IPS_IDLE);

            ////////////////////////////////////////////////////////////////////////////
            /// Environment Group
            ////////////////////////////////////////////////////////////////////////////

            addParameter("WEATHER_TEMPERATURE", "Temperature (C)", -10, 45, 10);
            addParameter("WEATHER_HUMIDITY", "Humidity %", 5, 85, 10);
            addParameter("WEATHER_DEWPOINT", "Dew Point (C)", 0, 100, 15);
            setCriticalParameter("WEATHER_TEMPERATURE");
            setCriticalParameter("WEATHER_HUMIDITY");

            ////////////////////////////////////////////////////////////////////////////
            /// Consumption Group
            ////////////////////////////////////////////////////////////////////////////

            addParameter("WEATHER_POWER_VOLTAGE_V","Voltage (V)",11.5,13,15);
            addParameter("WEATHER_POWER_CURRENT_A","Current (A)",0,8,15);
            setCriticalParameter("WEATHER_POWER_VOLTAGE_V");
            setCriticalParameter("WEATHER_POWER_CURRENT_A");

            // Same voltage/current also tracked natively under the Power tab
            // (separate from the Weather parameters above).
            WPI::addPowerParameter("POWER_VOLTAGE_V","Voltage (V)",11.5,13,15);
            WPI::addPowerParameter("POWER_CURRENT_A","Current (A)",0,8,15);
            WPI::setCriticalPowerParameter("POWER_VOLTAGE_V");
            WPI::setCriticalPowerParameter("POWER_CURRENT_A");


    ////////////////////////////////////////////////////////////////////////////
    /// POWER Control Panel
    ////////////////////////////////////////////////////////////////////////////

            // 12V interfaces

                // V2
                 IUFillSwitch(&PI1[0],"PI1_ON","ON",ISS_ON);
                 IUFillSwitchVector(&PI1SP,PI1,1,getDeviceName(),"PI1V","Power 1",POWER_TAB,IP_RW,ISR_ATMOST1,60,IPS_IDLE);
                 // V2
                 IUFillSwitch(&PI2[0],"PI1_ON","ON",ISS_ON);
                 IUFillSwitchVector(&PI2SP,PI2,1,getDeviceName(),"PI2V","Power 2",POWER_TAB,IP_RW,ISR_ATMOST1,60,IPS_IDLE);
                 // V2
                 IUFillSwitch(&PI3[0],"PI1_ON","ON",ISS_ON);
                 IUFillSwitchVector(&PI3SP,PI3,1,getDeviceName(),"PI3V","Power 3",POWER_TAB,IP_RW,ISR_ATMOST1,60,IPS_IDLE);
                 // V2
                 IUFillSwitch(&PI4[0],"PI1_ON","ON",ISS_ON);
                 IUFillSwitchVector(&PI4SP,PI4,1,getDeviceName(),"PI4V","Power 4",POWER_TAB,IP_RW,ISR_ATMOST1,60,IPS_IDLE);
                 // V2
                 IUFillSwitch(&PI5[0],"PI1_ON","ON",ISS_ON);
                 IUFillSwitchVector(&PI5SP,PI5,1,getDeviceName(),"PI5V","Power 5",POWER_TAB,IP_RW,ISR_ATMOST1,60,IPS_IDLE);

                // Port names live in their own "Label" tab (after Power),
                // one plain field per port with no extra label text.
                // applyPortLabels() copies these into the switches' labels.
                 IUFillText(&PortLabelsT[0], "PORT_1_LABEL", "", "Power 1");
                 IUFillTextVector(&PortLabelTP[0],&PortLabelsT[0],1,getDeviceName(),"PI1_LABEL","",LABEL_TAB,IP_RW,60,IPS_IDLE);
                 IUFillText(&PortLabelsT[1], "PORT_2_LABEL", "", "Power 2");
                 IUFillTextVector(&PortLabelTP[1],&PortLabelsT[1],1,getDeviceName(),"PI2_LABEL","",LABEL_TAB,IP_RW,60,IPS_IDLE);
                 IUFillText(&PortLabelsT[2], "PORT_3_LABEL", "", "Power 3");
                 IUFillTextVector(&PortLabelTP[2],&PortLabelsT[2],1,getDeviceName(),"PI3_LABEL","",LABEL_TAB,IP_RW,60,IPS_IDLE);
                 IUFillText(&PortLabelsT[3], "PORT_4_LABEL", "", "Power 4");
                 IUFillTextVector(&PortLabelTP[3],&PortLabelsT[3],1,getDeviceName(),"PI4_LABEL","",LABEL_TAB,IP_RW,60,IPS_IDLE);
                 IUFillText(&PortLabelsT[4], "PORT_5_LABEL", "", "Power 5");
                 IUFillTextVector(&PortLabelTP[4],&PortLabelsT[4],1,getDeviceName(),"PI5_LABEL","",LABEL_TAB,IP_RW,60,IPS_IDLE);

                 applyPortLabels();

            // Power Width Modulation PWM interfaces, UI V2.

                // PWM1: OFF/ON/AUTO. The intensity field is always
                // editable (IP_RW); ISNewNumber rejects writes unless the
                // mode is actually ON.
                IUFillSwitch(&PWMONE[0], "PWM_One_OFF","OFF",ISS_OFF);
                IUFillSwitch(&PWMONE[1], "PWM_One_ON","ON",ISS_OFF);
                IUFillSwitch(&PWMONE[2], "PWM_One_AUTO","AUTO",ISS_OFF);
                // Duty cycle in %. The device expects percent * 100 (0-10000),
                // as the vendor's own ASCOM driver sends it.
                IUFillNumber(&PIValue[0], "PWM1_INTENSITY_VALUE","Intensity (%)","%.0f",0,100,5,0);
                IUFillSwitchVector(&PWMONESP,PWMONE,3,getDeviceName(),"PWM_1","PWM 1",POWER_TAB,
                                   IP_RW,ISR_1OFMANY,60,IPS_IDLE);
                IUFillNumberVector(&PIValues[0], &PIValue[0], 1, getDeviceName(), "PWM1_INTENSITY","",POWER_TAB, IP_RW, 0,IPS_IDLE);

                // PWM2: same OFF/ON/AUTO behavior as PWM1.
                IUFillSwitch(&PWM2S[0], "PWM_Two_OFF","OFF",ISS_OFF);
                IUFillSwitch(&PWM2S[1], "PWM_Two_ON","ON",ISS_OFF);
                IUFillSwitch(&PWM2S[2], "PWM_Two_AUTO","AUTO",ISS_OFF);
                IUFillNumber(&PIValue[1], "PWM2_INTENSITY_VALUE","Intensity (%)","%.0f",0,100,5,0);
                IUFillSwitchVector(&PWM2SP,PWM2S,3,getDeviceName(),"PWM_2","PWM 2",POWER_TAB,
                                   IP_RW,ISR_1OFMANY,60,IPS_IDLE);
                IUFillNumberVector(&PIValues[1], &PIValue[1], 1, getDeviceName(), "PWM2_INTENSITY","",POWER_TAB, IP_RW, 0,IPS_IDLE);

                // Duty cycle the device says it is really applying (S8#/S9#).
                IUFillNumber(&PWMActualN[0], "PWM1_ACTUAL","PWM 1 (%)","%.0f",0,100,1,0);
                IUFillNumber(&PWMActualN[1], "PWM2_ACTUAL","PWM 2 (%)","%.0f",0,100,1,0);
                IUFillNumberVector(&PWMActualNP, PWMActualN, 2, getDeviceName(), "PWM_ACTUAL","PWM output",POWER_TAB, IP_RO, 60,IPS_IDLE);

    ////////////////////////////////////////////////////////////////////////////
    /// Serial Connection
    ////////////////////////////////////////////////////////////////////////////

                serialConnection = new Connection::Serial(this);
                serialConnection->registerHandshake([&]()
                {
                    return Handshake();
                });

                registerConnection(serialConnection);

    return true;
}

bool BalinorPro::updateProperties()
{
    LOG_INFO("Updating properties ...");
    INDI::DefaultDevice::updateProperties();
    WI::updateProperties();
    WPI::updateProperties();

    if (isConnected())
    {
        LOG_INFO("Updating >> Balinor << properties ...");

        // Amos a probar aqui
        BalinorPro::getPWMModes();
        BalinorPro::getPowerStatuses();
        BalinorPro::getSensorData();

        PWI::setPowerParameterValue("POWER_VOLTAGE_V",BalinorData.voltaje);
        PWI::setPowerParameterValue("POWER_CURRENT_A",BalinorData.amperaje);

        PWI::updatePower();
        PWI::updateProperties();

        // Reflect the actual ON/OFF state read from the hardware in each
        // port's LED (IPS_OK/green = on, IPS_IDLE/gray = off).
        PI1[0].s = (BalinorData.s1 == 1) ? ISS_ON : ISS_OFF;
        PI1SP.s  = (BalinorData.s1 == 1) ? IPS_OK : IPS_IDLE;
        PI2[0].s = (BalinorData.s2 == 1) ? ISS_ON : ISS_OFF;
        PI2SP.s  = (BalinorData.s2 == 1) ? IPS_OK : IPS_IDLE;
        PI3[0].s = (BalinorData.s3 == 1) ? ISS_ON : ISS_OFF;
        PI3SP.s  = (BalinorData.s3 == 1) ? IPS_OK : IPS_IDLE;
        PI4[0].s = (BalinorData.s4 == 1) ? ISS_ON : ISS_OFF;
        PI4SP.s  = (BalinorData.s4 == 1) ? IPS_OK : IPS_IDLE;
        PI5[0].s = (BalinorData.s5 == 1) ? ISS_ON : ISS_OFF;
        PI5SP.s  = (BalinorData.s5 == 1) ? IPS_OK : IPS_IDLE;

        // v2
        defineProperty(&PI1SP);
        defineProperty(&PI2SP);
        defineProperty(&PI3SP);
        defineProperty(&PI4SP);
        defineProperty(&PI5SP);

        // Reflect the mode actually read from the hardware in the switches.
        // The intensity fields are always editable (IP_RW); ISNewNumber is
        // the sole gatekeeper for "only while ON", since toggling
        // permission via delete+redefine caused more problems than it
        // solved (see syncPowerSwitchDisplay()'s header comment).
        IUResetSwitch(&PWMONESP);
        if (BalinorData.pwm1Mode >= 0 && BalinorData.pwm1Mode <= 2)
            PWMONE[BalinorData.pwm1Mode].s = ISS_ON;

        IUResetSwitch(&PWM2SP);
        if (BalinorData.pwm2Mode >= 0 && BalinorData.pwm2Mode <= 2)
            PWM2S[BalinorData.pwm2Mode].s = ISS_ON;

        // Start the editable fields from what the device is applying now.
        readPWMDuties();
        PIValue[0].value = PWMActualN[0].value;
        PIValue[1].value = PWMActualN[1].value;

        defineProperty(&PWMONESP);
        defineProperty(&PIValues[0]);
        defineProperty(&PWM2SP);
        defineProperty(&PIValues[1]);
        defineProperty(&PWMActualNP);

        // "Label" tab (defined after everything above so it appears as a
        // tab right after "Power" in the client).
        defineProperty(&PortLabelTP[0]);
        defineProperty(&PortLabelTP[1]);
        defineProperty(&PortLabelTP[2]);
        defineProperty(&PortLabelTP[3]);
        defineProperty(&PortLabelTP[4]);

        defineProperty(&BalinorSensorsNP[0]);
        defineProperty(&BalinorSensorsNP[1]);
        defineProperty(&BalinorSensorsNP[2]);

        defineProperty(&BalinorConsumptionSensorsNP[0]);
        defineProperty(&BalinorConsumptionSensorsNP[1]);

        defineProperty(&RebootSP);
        setupComplete = true;

    }
    else
    {
        LOG_DEBUG("Deleting >> Balinor << properties ...");

        deleteProperty(PIValues[0].name);
        deleteProperty(PWM2SP.name);
        deleteProperty(PIValues[1].name);
        deleteProperty(PWMActualNP.name);

        deleteProperty(BalinorSensorsNP[0].name);
        deleteProperty(BalinorSensorsNP[1].name);
        deleteProperty(BalinorSensorsNP[2].name);
        deleteProperty(BalinorConsumptionSensorsNP[0].name);
        deleteProperty(BalinorConsumptionSensorsNP[1].name);
        deleteProperty(RebootSP.name);

        // V2
        deleteProperty(PortLabelTP[0].name);
        deleteProperty(PI1SP.name);
        deleteProperty(PortLabelTP[1].name);
        deleteProperty(PI2SP.name);
        deleteProperty(PortLabelTP[2].name);
        deleteProperty(PI3SP.name);
        deleteProperty(PortLabelTP[3].name);
        deleteProperty(PI4SP.name);
        deleteProperty(PortLabelTP[4].name);
        deleteProperty(PI5SP.name);
        deleteProperty(PWMONESP.name);

        setupComplete = false;
    }

    return true;
}

const char * BalinorPro::getDefaultName()
{
    return "BalinorPro";
}

// const char * BalinorPro::getDeviceName()
// {
//     return "BalinorPro";
// }

bool BalinorPro::Handshake()
{

    PortFD = serialConnection->getPortFD();

    int nbytes_written = 0, nbytes_read = 0, rc = -1;
    char errstr[MAXRBUF];
    char resp[5] = {0};

    set_interface_attribs(PortFD, B9600);
    // set_mincount(PortFD,1);
    tcflush(PortFD, TCIOFLUSH);

    int numChecks = 0;
    bool success = false;

    while (numChecks < 3 && !success)
    {
        numChecks++;
        //wait 2 second between each test.
        sleep(1);

        bool transmissionSuccess = (rc = tty_write(PortFD, "#", 1, &nbytes_written)) == TTY_OK;
        if(!transmissionSuccess)
        {
            tty_error_msg(rc, errstr, MAXRBUF);
            LOGF_ERROR("Handshake Attempt %i, tty transmission error: %s.", numChecks, errstr);
        }

        bool responseSuccess = (rc = tty_read(PortFD, resp, 4, DRIVER_TIMEOUT, &nbytes_read)) == TTY_OK;
        if(!responseSuccess)
        {
            tty_error_msg(rc, errstr, MAXRBUF);
            LOGF_ERROR("Error on response: Handshake Attempt %i (%s)", numChecks, errstr);
        }

        LOGF_DEBUG("Tx:%i, Rx: %i",transmissionSuccess,responseSuccess);

        success = transmissionSuccess && responseSuccess;
    }

    if(!success)
    {

        LOG_INFO("Handshake failed after 3 attempts and 6 seconds");
        LOGF_DEBUG("Device responded: %s",resp);
        return false;
    }

    tcflush(PortFD, TCIOFLUSH);

    return !strcmp(resp, "OKPB");
}

bool BalinorPro::ISNewSwitch(const char * dev, const char * name, ISState * states, char * names[], int n)
{
    if (dev && !strcmp(dev, getDeviceName()))
    {
        // Refresh and Override belong to the interfaces.
        if (WI::processSwitch(dev, name, states, names, n) || PWI::processSwitch(dev, name, states, names, n))
            return true;

        // Power Interfaces Version 2. PI*SP.s doubles as the ON/OFF
        // indicator (the row's LED): IPS_OK (green) = on, IPS_IDLE (gray)
        // = off, IPS_ALERT (red) = the toggle command itself failed.
            // PI1
                if (!strcmp(name, PI1SP.name))
                {
                    PI1SP.s = IPS_BUSY;
                    BalinorData.s1=readPW1();
                    PI1[0].s = (BalinorData.s1 == 1) ? ISS_OFF : ISS_ON;
                    PI1SP.s = BalinorPro::conmutePW(1) ? (PI1[0].s == ISS_ON ? IPS_OK : IPS_IDLE) : IPS_ALERT;
                    IDSetSwitch(&PI1SP,nullptr);
                }
            // PI2
                if (!strcmp(name, PI2SP.name))
                {
                    PI2SP.s = IPS_BUSY;
                    BalinorData.s2=readPW2();
                    PI2[0].s = (BalinorData.s2 == 1) ? ISS_OFF : ISS_ON;
                    PI2SP.s = BalinorPro::conmutePW(2) ? (PI2[0].s == ISS_ON ? IPS_OK : IPS_IDLE) : IPS_ALERT;
                    IDSetSwitch(&PI2SP,nullptr);
                }
            // PI3
                if (!strcmp(name, PI3SP.name))
                {
                    PI3SP.s = IPS_BUSY;
                    BalinorData.s3=readPW3();
                    PI3[0].s = (BalinorData.s3 == 1) ? ISS_OFF : ISS_ON;
                    PI3SP.s = BalinorPro::conmutePW(3) ? (PI3[0].s == ISS_ON ? IPS_OK : IPS_IDLE) : IPS_ALERT;
                    IDSetSwitch(&PI3SP,nullptr);
                }
            // PI4
                if (!strcmp(name, PI4SP.name))
                {
                    PI4SP.s = IPS_BUSY;
                    BalinorData.s4=readPW4();
                    PI4[0].s = (BalinorData.s4 == 1) ? ISS_OFF : ISS_ON;
                    PI4SP.s = BalinorPro::conmutePW(4) ? (PI4[0].s == ISS_ON ? IPS_OK : IPS_IDLE) : IPS_ALERT;
                    IDSetSwitch(&PI4SP,nullptr);
                }
                // PI5
                if (!strcmp(name, PI5SP.name))
                {
                    PI5SP.s = IPS_BUSY;
                    BalinorData.s5=readPW5();
                    PI5[0].s = (BalinorData.s5 == 1) ? ISS_OFF : ISS_ON;
                    PI5SP.s = BalinorPro::conmutePW(5) ? (PI5[0].s == ISS_ON ? IPS_OK : IPS_IDLE) : IPS_ALERT;
                    IDSetSwitch(&PI5SP,nullptr);
                }

        // Balinor PWM

            // PWM1: OFF/ON/AUTO. The intensity slider (PIValues[0]) stays
            // always editable; ISNewNumber rejects the write if not ON.
                if (!strcmp(name, PWMONESP.name))
                {
                    PWMONESP.s = IPS_BUSY;
                    IUUpdateSwitch(&PWMONESP, states, names, n);
                    int mode = IUFindOnSwitchIndex(&PWMONESP);

                    PWMONESP.s = setPWM1Mode(mode) ? IPS_OK : IPS_ALERT;
                    IDSetSwitch(&PWMONESP, nullptr);
                }

            // PWM2: same OFF/ON/AUTO behavior as PWM1.
                if (!strcmp(name, PWM2SP.name))
                {
                    PWM2SP.s = IPS_BUSY;
                    IUUpdateSwitch(&PWM2SP, states, names, n);
                    int mode = IUFindOnSwitchIndex(&PWM2SP);

                    PWM2SP.s = setPWM2Mode(mode) ? IPS_OK : IPS_ALERT;
                    IDSetSwitch(&PWM2SP, nullptr);
                }

        // Reboot
        if (!strcmp(name, RebootSP.name))
        {
            RebootSP.s = reboot() ? IPS_OK : IPS_ALERT;
            IDSetSwitch(&RebootSP, nullptr);
            LOG_INFO("Rebooting device...");
        }

        // Power on boot
        if (!strcmp(name, PowerOnBootSP.name))
        {
            IUUpdateSwitch(&PowerOnBootSP, states, names, n);
            PowerOnBootSP.s = setPowerOnBoot() ? IPS_OK : IPS_ALERT;
            IDSetSwitch(&PowerOnBootSP, nullptr);
            saveConfig(true, PowerOnBootSP.name);
        }
    }

    return DefaultDevice::ISNewSwitch(dev, name, states, names, n);
}


bool BalinorPro::ISNewNumber(const char * dev, const char * name, double values[], char * names[], int n)
{
    if (dev && !strcmp(dev, getDeviceName()))
    {
        // Update periods and alarm ranges belong to the interfaces.
        if (WI::processNumber(dev, name, values, names, n) || PWI::processNumber(dev, name, values, names, n))
            return true;

        // Balinor's enviromental sensors

            if (!strcmp(name, BalinorSensorsNP[0].name))
            {
                LOGF_INFO("BalinorSensorsNP[0].name: %s",BalinorSensorsNP[0].name);
                BalinorSensorsN[0].value=(double)BalinorData.temperatura;
                IUUpdateNumber(&BalinorSensorsNP[0], values, names, n);
            }
            if (!strcmp(name, BalinorSensorsNP[1].name))
            {
                LOGF_INFO("BalinorSensorsNP[1].name: %s",BalinorSensorsNP[1].name);
                BalinorSensorsN[1].value=(double)BalinorData.humedad;
                IUUpdateNumber(&BalinorSensorsNP[1], values, names, n);
            }
            if (!strcmp(name, BalinorSensorsNP[2].name))
            {
                LOGF_INFO("BalinorSensorsNP[2].name: %s",BalinorSensorsNP[2].name);
                BalinorSensorsN[2].value=(double)BalinorData.rocio;
                IUUpdateNumber(&BalinorSensorsNP[2], values, names, n);
            }

        // Balinor's Consumption sensors

            if (!strcmp(name, BalinorConsumptionSensorsNP[0].name))
            {
                LOGF_INFO("BalinorConsumptionSensorsNP[0].name: %s",BalinorConsumptionSensorsNP[0].name);
                LOGF_INFO("Lectura de consumo (V=%d)",BalinorData.voltaje);
                BalinorConsumptionSensorsN[0].value=(double)BalinorData.voltaje;
                IUUpdateNumber(&BalinorConsumptionSensorsNP[0], values, names, n);
            }
            if (!strcmp(name, BalinorConsumptionSensorsNP[1].name))
            {
                LOGF_INFO("BalinorConsumptionSensorsNP[1].name: %s",BalinorConsumptionSensorsNP[1].name);
                LOGF_INFO("Lectura de consumo (A=%d)",BalinorData.amperaje);
                BalinorConsumptionSensorsN[1].value=(double)BalinorData.amperaje;
                IUUpdateNumber(&BalinorConsumptionSensorsNP[1], values, names, n);
            }

        // PWM intensity sliders: only accepted while the corresponding PWM
        // is in ON mode (PIValues[x] is also IP_RO otherwise, but reject
        // here too in case a client bypasses that).

            if (!strcmp(name, PIValues[0].name))
            {
                if (IUFindOnSwitchIndex(&PWMONESP) != 1)
                {
                    LOG_WARN("PWM1 intensity can only be changed while PWM1 is ON.");
                    PIValues[0].s = IPS_ALERT;
                }
                else if (setPWM1Value(values[0]))
                {
                    IUUpdateNumber(&PIValues[0], values, names, n);
                    PIValues[0].s = IPS_OK;
                }
                else
                {
                    PIValues[0].s = IPS_ALERT;
                }
                IDSetNumber(&PIValues[0], nullptr);
            }

            if (!strcmp(name, PIValues[1].name))
            {
                if (IUFindOnSwitchIndex(&PWM2SP) != 1)
                {
                    LOG_WARN("PWM2 intensity can only be changed while PWM2 is ON.");
                    PIValues[1].s = IPS_ALERT;
                }
                else if (setPWM2Value(values[0]))
                {
                    IUUpdateNumber(&PIValues[1], values, names, n);
                    PIValues[1].s = IPS_OK;
                }
                else
                {
                    PIValues[1].s = IPS_ALERT;
                }
                IDSetNumber(&PIValues[1], nullptr);
            }

    LOGF_DEBUG("ISNewNumber: %s:%s:%s", dev, name, names[0]);

    }


    return INDI::DefaultDevice::ISNewNumber(dev, name, values, names, n);
}

bool BalinorPro::ISNewText(const char * dev, const char * name, char * texts[], char * names[], int n)
{
    if (dev && !strcmp(dev, getDeviceName()))
    {
        // PI1..PI5 port name fields. Each one only needs to redefine its
        // own switch (not all five) so the new label is shown.
        ISwitchVectorProperty *portSwitches[5] = { &PI1SP, &PI2SP, &PI3SP, &PI4SP, &PI5SP };

        for (int i = 0; i < 5; i++)
        {
            if (!strcmp(name, PortLabelTP[i].name))
            {
                IUUpdateText(&PortLabelTP[i], texts, names, n);
                PortLabelTP[i].s = IPS_OK;

                applyPortLabels();

                if (isConnected())
                {
                    // Deleting+redefining (rather than just IDSetText) also
                    // sinks this field to the bottom of the Label tab, since
                    // KStars always appends newly-(re)defined properties at
                    // the end of their group.
                    deleteProperty(PortLabelTP[i].name);
                    defineProperty(&PortLabelTP[i]);

                    deleteProperty(portSwitches[i]->name);
                    defineProperty(portSwitches[i]);
                }

                saveConfig(true, PortLabelTP[i].name);
                return true;
            }
        }
    }

    return INDI::DefaultDevice::ISNewText(dev, name, texts, names, n);
}

void BalinorPro::applyPortLabels()
{
    // The row label (PI*SP.label) stays a fixed "Power N"; only the
    // button text (the switch's single element label) shows the custom
    // name, to avoid showing the same name twice on the same row.
    snprintf(PI1[0].label, MAXINDILABEL, "%s", PortLabelsT[0].text);
    snprintf(PI2[0].label, MAXINDILABEL, "%s", PortLabelsT[1].text);
    snprintf(PI3[0].label, MAXINDILABEL, "%s", PortLabelsT[2].text);
    snprintf(PI4[0].label, MAXINDILABEL, "%s", PortLabelsT[3].text);
    snprintf(PI5[0].label, MAXINDILABEL, "%s", PortLabelsT[4].text);
}

/// Reads
bool BalinorPro::readVoltage()
{
    char res[RBFOCUS_LEN]={0};
    strncpy(res,"\0", RBFOCUS_LEN);
    float Vol;
    int rc;
   //  sendCommand("#",nullptr); // Limpiar antes
    if (sendCommand("V#",res))
    {
        rc=sscanf(res, "V%f#", &Vol);
        if (rc > 0)
        {
            BalinorData.voltaje =(double)(Vol/100);
            // BalinorVoltageN[0].value=(double)BalinorData.voltaje;
            //Q            IUUpdateNumber(&BalinorVoltageNP,(double)1,"BalinorVoltage",1);
        }
        else
        {
            LOGF_INFO("Voltage not available. Read %d bytes",rc);
        }

    }
    return true;
}
bool BalinorPro::readCurrent()
{
    char res[RBFOCUS_LEN]={0};
    strncpy(res,"\0", RBFOCUS_LEN);
    float Current;
    int rc;

    if (sendCommand("A#",res))
    {
        rc = sscanf(res, "A%f#", &Current);
        if (rc > 0)
        {
            BalinorData.amperaje =(float)(Current/100);
            // BalinorVoltageN[0].value=(double)BalinorData.voltaje;
            //Q            IUUpdateNumber(&BalinorVoltageNP,(double)1,"BalinorVoltage",1);
        }
        else
        {
            LOGF_INFO("Current not available. Read %d bytes",rc);
        }

    }
    return true;
}
bool BalinorPro::readTemperature()
{
    char res[RBFOCUS_LEN] = {0};

    strncpy(res,"\0", RBFOCUS_LEN);
    if (sendCommand("T#", res))
    {
        double valor;
        int rc = sscanf(res, "T%lf#", &valor);

        if (rc > 0)
        {
            BalinorData.temperatura =(double) (valor/100);
        }
        else
        {
            LOGF_INFO("Temperature not available. Read %d bytes",rc);
        }
    }
    return true;
}
bool BalinorPro::readHumidity()
{
    char res[RBFOCUS_LEN] = {0};

    strncpy(res,"\0", RBFOCUS_LEN);
    if (sendCommand("H#", res))
    {
        double valor;
        int rc = sscanf(res, "H%lf#", &valor);

        if (rc > 0)
        {
            BalinorData.humedad =(double) (valor/100);
        }
        else
        {
            LOGF_INFO("Humidity not available. Read %d bytes",rc);
        }
    }
    return true;
}
bool BalinorPro::readDew()
{
    char res[RBFOCUS_LEN] = {0};

    strncpy(res,"\0", RBFOCUS_LEN);
    if (sendCommand("D#", res))
    {
        double valor;
        int rc = sscanf(res, "D%lf#", &valor);

        if (rc > 0)
        {
            BalinorData.rocio =(double) (valor/100);
        }
        else
        {
            LOGF_INFO("Humidity not available. Read %d bytes",rc);
        }
    }

    return true;
}
bool BalinorPro::readPW1()
{
    bool resultado = false;
    char res[RBFOCUS_LEN]={0};
    strncpy(res,"\0", RBFOCUS_LEN);
    int valor = -1;
    int rc;

    if (sendCommand(READ_PI1,res))
    {
        rc=sscanf(res, "%i#", &valor);
        LOGF_DEBUG("PW1 raw response: '%s' -> parsed rc=%d valor=%d", res, rc, valor);
        if (rc > 0)
        {
            if (valor) BalinorData.s1 = 1; else BalinorData.s1 = 0;
            resultado = BalinorData.s1;
        }
    }
    else
    {
        LOGF_ERROR("Error while reading %s!", READ_PI1);
    }

    return resultado;
}
bool BalinorPro::readPW2()
{
    bool resultado = false;
    char res[RBFOCUS_LEN]={0};
    strncpy(res,"\0", RBFOCUS_LEN);
    int valor = -1;
    int rc;

    if (sendCommand(READ_PI2,res))
    {
        rc=sscanf(res, "%i#", &valor);
        LOGF_DEBUG("PW2 raw response: '%s' -> parsed rc=%d valor=%d", res, rc, valor);
        if (rc > 0)
        {
            if (valor) BalinorData.s2 = 1; else BalinorData.s2 = 0;
            resultado = BalinorData.s2;
        }

    }
    else
    {
        LOGF_ERROR("Error while reading %s!", READ_PI2);
    }

    return resultado;
}
bool BalinorPro::readPW3()
{
    bool resultado = false;
    char res[RBFOCUS_LEN]={0};
    strncpy(res,"\0", RBFOCUS_LEN);
    int valor = -1;
    int rc;

    if (sendCommand(READ_PI3,res))
    {
        rc=sscanf(res, "%i#", &valor);
        LOGF_DEBUG("PW3 raw response: '%s' -> parsed rc=%d valor=%d", res, rc, valor);
        if (rc > 0)
        {
            if (valor) BalinorData.s3 = 1; else BalinorData.s3 = 0;
            resultado = BalinorData.s3;
        }

    }
    else
    {
        LOGF_ERROR("Error while reading %s!", READ_PI3);
    }

    return resultado;
}
bool BalinorPro::readPW4()
{
    bool resultado = false;
    char res[RBFOCUS_LEN]={0};
    strncpy(res,"\0", RBFOCUS_LEN);
    int valor = -1;
    int rc;

    if (sendCommand(READ_PI4,res))
    {
        rc=sscanf(res, "%i#", &valor);
        LOGF_DEBUG("PW4 raw response: '%s' -> parsed rc=%d valor=%d", res, rc, valor);
        if (rc > 0)
        {
            if (valor) BalinorData.s4 = 1; else BalinorData.s4 = 0;
            resultado = BalinorData.s4;
        }

    }
    else
    {
        LOGF_ERROR("Error while reading %s!", READ_PI4);
    }

    return resultado;
}
bool BalinorPro::readPW5()
{
    bool resultado = false;
    char res[RBFOCUS_LEN]={0};
    strncpy(res,"\0", RBFOCUS_LEN);
    int valor = -1;
    int rc;

    if (sendCommand(READ_PI5,res))
    {
        rc=sscanf(res, "%i#", &valor);
        LOGF_DEBUG("PW5 raw response: '%s' -> parsed rc=%d valor=%d", res, rc, valor);
        if (rc > 0)
        {
            if (valor) BalinorData.s5 = 1; else BalinorData.s5 = 0;
            resultado = BalinorData.s5;
        }

    }
    else
    {
        LOGF_ERROR("Error while reading %s!", READ_PI5);
    }

    return resultado;
}
int BalinorPro::readPWM1Mode()
{
    int resultado = -1;
    char res[RBFOCUS_LEN] = {0};

    strncpy(res,"\0", RBFOCUS_LEN);

    if(sendCommand(READ_PW1MODE, res))
    {
        int valor;
        int rc = sscanf(res, "%d#", &valor);


        if (rc > 0)
        {
            BalinorData.pwm1Mode =(int) (valor);
            resultado = BalinorData.pwm1Mode;
        }
        else
        {
            LOGF_ERROR("Error reading PWM1 mode. Read %d bytes",rc);
            resultado=-1;
        }
    }
    return resultado;
}
int BalinorPro::readPWM2Mode()
{
    int resultado = -1;
    char res[RBFOCUS_LEN] = {0};

    strncpy(res,"\0", RBFOCUS_LEN);

    if(sendCommand(READ_PW2MODE, res))
    {
        int valor;
        int rc = sscanf(res, "%d#", &valor);

        if (rc > 0)
        {
            BalinorData.pwm2Mode = valor;
            resultado = BalinorData.pwm2Mode;
        }
        else
        {
            LOGF_ERROR("Error reading PWM2 mode. Read %d bytes",rc);
            resultado = -1;
        }
    }
    return resultado;
}

// Conmuting...


bool BalinorPro::conmutePW(int boca){
    bool resultado = false;
    char res[RBFOCUS_LEN] = {0};
    char cmdexe[RBFOCUS_LEN] = {0};
    std::string cmd;

    switch (boca){
    case 1: cmd = CONMUTE_PI1; break;
        case 2: cmd = CONMUTE_PI2; break;
        case 3: cmd = CONMUTE_PI3; break;
        case 4: cmd = CONMUTE_PI4; break;
        case 5: cmd = CONMUTE_PI5; break;
        default:
            cmd = "#";
        }

    strncpy(res,"\0", RBFOCUS_LEN);
    std::memset(res, 0, RBFOCUS_LEN);
    std::memset(cmdexe, 0, RBFOCUS_LEN);

    std::strncpy(cmdexe, cmd.c_str(), sizeof(cmdexe) - 1); // Cambio de String a char *s

    if(sendcmd(cmdexe))
    {
        resultado = true;
    } else
    {
        LOGF_DEBUG("Error conmuting %i. Command sent: %s",boca,cmd);
    }
    return resultado;
}


bool BalinorPro::setPWM1Mode(int mode)
{
    if (!sendPWMMode(CONMUTE_PW1MODE_A, CONMUTE_PW1_VALUE, mode, PIValue[0].value))
        return false;
    BalinorData.pwm1Mode = mode;
    return true;
}

bool BalinorPro::setPWM2Mode(int mode)
{
    if (!sendPWMMode(CONMUTE_PW2MODE_A, CONMUTE_PW2_VALUE, mode, PIValue[1].value))
        return false;
    BalinorData.pwm2Mode = mode;
    return true;
}

bool BalinorPro::setPWM1Value(double percent)
{
    return sendPWMValue(CONMUTE_PW1_VALUE, percent);
}

bool BalinorPro::setPWM2Value(double percent)
{
    return sendPWMValue(CONMUTE_PW2_VALUE, percent);
}

bool BalinorPro::sendPWMValue(const char *prefix, double percent)
{
    // Never send out-of-range values to the firmware.
    if (!(percent >= 0.0 && percent <= 100.0))
    {
        LOGF_ERROR("PWM intensity must be between 0 and 100%% (got %g).", percent);
        return false;
    }
    std::string cmd = std::string(prefix) + std::to_string(std::lround(percent * 100)) + CIERRECMD;
    return sendcmd(cmd.c_str());
}

bool BalinorPro::sendPWMMode(const char *modePrefix, const char *valuePrefix, int mode, double percent)
{
    // Give the device time to process each command of a sequence.
    const useconds_t gap = 100000;
    auto sendMode = [&](int m)
    {
        std::string cmd = std::string(modePrefix) + std::to_string(m) + CIERRECMD;
        return sendcmd(cmd.c_str());
    };

    switch (mode)
    {
        case 0:
        {
            // The vendor's driver only knows modes 1 (manual) and 2 (auto),
            // so do not rely on mode 0 alone to cut the heater: take manual
            // control and set 0% first.
            if (!sendMode(1))
                return false;
            usleep(gap);
            if (!sendPWMValue(valuePrefix, 0))
                return false;
            usleep(gap);
            return sendMode(0);
        }
        case 1:
            // Manual: re-apply the intensity shown in the panel.
            if (!sendMode(1))
                return false;
            usleep(gap);
            return sendPWMValue(valuePrefix, percent);
        case 2:
            return sendMode(2);
        default:
            return false;
    }
}

bool BalinorPro::readPWMDuties()
{
    static const char *const commands[2] = { READ_PW1DUTY, READ_PW2DUTY };
    bool ok = true;

    for (int i = 0; i < 2; i++)
    {
        char res[RBFOCUS_LEN + 1] = {0};
        int raw = -1;
        if (sendCommand(commands[i], res) && sscanf(res, "%d#", &raw) == 1 && raw >= 0 && raw <= 255)
            PWMActualN[i].value = raw * 100.0 / 255.0;
        else
            ok = false;
    }

    PWMActualNP.s = ok ? IPS_OK : IPS_ALERT;
    return ok;
}

bool BalinorPro::sendcmd(const char * cmd)
{
    int nbytes_written = 0, tty_rc = -1;
    tcflush(PortFD, TCIOFLUSH);

    LOGF_DEBUG("Tx: %s", cmd);
    if ((tty_rc = tty_write_string(PortFD, cmd, &nbytes_written)) != TTY_OK)
    {
        char errorMessage[MAXRBUF];
        tty_error_msg(tty_rc, errorMessage, MAXRBUF);
        LOGF_ERROR("Serial error: %s", errorMessage);
        return false;
    }

    // Wait for the bytes to actually leave the port before returning.
    // Using tcflush(TCIOFLUSH) here (as before) is wrong: it can discard
    // output that's been queued but not yet physically transmitted,
    // silently dropping the very command we just sent.
    tcdrain(PortFD);
    return true;
}
bool BalinorPro::sendCommand(const char * cmd, char * res)
{
    int nbytes_read = 0, nbytes_written = 0, tty_rc = -1;

    // The device is known to give an empty/corrupt response to the very
    // first exchange or two right after a fresh connection (the same
    // quirk Handshake() already retries around). Apply the same retry
    // pattern here so it protects every read, not just the handshake.
    for (int attempt = 1; attempt <= 3; attempt++)
    {
        tcflush(PortFD, TCIOFLUSH);

        if ((tty_rc = tty_write_string(PortFD, cmd, &nbytes_written)) != TTY_OK)
        {
            char errorMessage[MAXRBUF];
            tty_error_msg(tty_rc, errorMessage, MAXRBUF);
            LOGF_DEBUG("sendCommand('%s') attempt %d/3: write error: %s", cmd, attempt, errorMessage);
            sleep(1);
            continue;
        }

        if (!res)
        {
            // Fire-and-forget: nothing to validate, drain and done.
            tcdrain(PortFD);
            return true;
        }

        if ((tty_rc = tty_nread_section(PortFD, res, RBFOCUS_LEN, stopChar, RBFOCUS_TIMEOUT, &nbytes_read)) != TTY_OK
                || nbytes_read == 0)
        {
            LOGF_DEBUG("sendCommand('%s') attempt %d/3: empty/no response", cmd, attempt);
            sleep(1);
            continue;
        }

        res[nbytes_read] = '\0';
        return true;
    }

    LOGF_ERROR("sendCommand('%s') failed after 3 attempts", cmd);
    return false;
}


bool BalinorPro::setPowerOnBoot()
{
    char cmd[RBFOCUS_LEN] = {0}, res[RBFOCUS_LEN] = {0};
    snprintf(cmd, RBFOCUS_LEN, "PE:%d%d%d%d%d",
            PowerOnBootS[0].s == ISS_ON ? 1 : 0,
            PowerOnBootS[1].s == ISS_ON ? 1 : 0,
            PowerOnBootS[2].s == ISS_ON ? 1 : 0,
            PowerOnBootS[3].s == ISS_ON ? 1 : 0,
            PowerOnBootS[4].s == ISS_ON ? 1 : 0);

    if (sendCommand(cmd, res))
    {
        return (!strcmp(res, "PE:1"));
    }

    return false;
}
bool BalinorPro::saveConfigItems(FILE * fp)
{
    INDI::DefaultDevice::saveConfigItems(fp);
    WI::saveConfigItems(fp);
    PWI::saveConfigItems(fp);
    for (int i = 0; i < 5; i++)
        IUSaveConfigText(fp, &PortLabelTP[i]);

    return true;
}
void BalinorPro::TimerHit()
{

    if (!isConnected() || setupComplete == false)
    {
        SetTimer(getCurrentPollingPeriod());
        return;
    }

    // Get Balinor sensor data and update interface accordingly

        getSensorData();
        getPowerStatuses();
        getPWMModes();
        readPWMDuties();
        IDSetNumber(&PWMActualNP, nullptr);
        syncPowerSwitchDisplay();
        // PWM mode display is deliberately NOT auto-resynced every poll
        // cycle like the power ports are: a mode transition here takes the
        // device noticeably longer to settle than a simple relay toggle,
        // so an immediate re-read after a click would just be stale and
        // "correct" the display right back to the pre-click state. Only
        // synced at connect time and from a real user click (ISNewSwitch).

    SetTimer(getCurrentPollingPeriod());
}

void BalinorPro::syncPowerSwitchDisplay()
{
    ISState s1 = (BalinorData.s1 == 1) ? ISS_ON : ISS_OFF;
    if (PI1[0].s != s1)
    {
        PI1[0].s = s1;
        PI1SP.s = (s1 == ISS_ON) ? IPS_OK : IPS_IDLE;
        IDSetSwitch(&PI1SP, nullptr);
    }

    ISState s2 = (BalinorData.s2 == 1) ? ISS_ON : ISS_OFF;
    if (PI2[0].s != s2)
    {
        PI2[0].s = s2;
        PI2SP.s = (s2 == ISS_ON) ? IPS_OK : IPS_IDLE;
        IDSetSwitch(&PI2SP, nullptr);
    }

    ISState s3 = (BalinorData.s3 == 1) ? ISS_ON : ISS_OFF;
    if (PI3[0].s != s3)
    {
        PI3[0].s = s3;
        PI3SP.s = (s3 == ISS_ON) ? IPS_OK : IPS_IDLE;
        IDSetSwitch(&PI3SP, nullptr);
    }

    ISState s4 = (BalinorData.s4 == 1) ? ISS_ON : ISS_OFF;
    if (PI4[0].s != s4)
    {
        PI4[0].s = s4;
        PI4SP.s = (s4 == ISS_ON) ? IPS_OK : IPS_IDLE;
        IDSetSwitch(&PI4SP, nullptr);
    }

    ISState s5 = (BalinorData.s5 == 1) ? ISS_ON : ISS_OFF;
    if (PI5[0].s != s5)
    {
        PI5[0].s = s5;
        PI5SP.s = (s5 == ISS_ON) ? IPS_OK : IPS_IDLE;
        IDSetSwitch(&PI5SP, nullptr);
    }
}



IPState BalinorPro::updateWeather()
{
    // Avoid reporting IPS_ALERT (and the client's audible alarm) on the very
    // first call, which happens before the first real sensor read has ever
    // completed and BalinorData is still zero-initialized.
    if (!setupComplete)
        return IPS_BUSY;

    WI::setParameterValue("WEATHER_TEMPERATURE", BalinorData.temperatura);
    WI::setParameterValue("WEATHER_HUMIDITY", BalinorData.humedad);
    WI::setParameterValue("WEATHER_DEWPOINT", BalinorData.rocio);
    WI::setParameterValue("WEATHER_POWER_VOLTAGE_V", BalinorData.voltaje);
    WI::setParameterValue("WEATHER_POWER_CURRENT_A", BalinorData.amperaje);

    return IPS_OK;
}

IPState updatePower()
{
    return IPS_OK;
}

bool BalinorPro::sendFirmware()
{
    char res[RBFOCUS_LEN] = {0};
    if (sendCommand("PV", res))
    {
        LOGF_INFO("Detected firmware %s", res);
        return true;
    }

    return false;
}

bool BalinorPro::getPowerStatuses()
{
    // NOTE: each read*() below returns the port's actual ON/OFF value, not
    // a "did the read succeed" flag, so these must NOT be short-circuited
    // with && — a port simply being OFF would otherwise skip reading every
    // port after it.
    bool s1 = readPW1();
    bool s2 = readPW2();
    bool s3 = readPW3();
    bool s4 = readPW4();
    bool s5 = readPW5();
    return s1 && s2 && s3 && s4 && s5;
}

bool BalinorPro::getPWMModes()
{
    // Same short-circuit hazard as getPowerStatuses(): mode 0 (OFF) is
    // falsy, so readPWM2Mode() must always run regardless of PWM1's mode.
    int m1 = readPWM1Mode();
    int m2 = readPWM2Mode();
    return m1 >= 0 && m2 >= 0;
}
bool BalinorPro::getSensorData()
{
    readVoltage();
    readCurrent();
    readTemperature();
    readHumidity();
    readDew();
   // LOGF_DEBUG("\tSensor readings: V: %lf, A: %lf, T: %lf, H:%lf, D:%lf",BalinorData.voltaje,BalinorData.amperaje,BalinorData.temperatura,BalinorData.humedad,BalinorData.rocio);

    // BalinorSensors:

    BalinorSensorsN[0].value= BalinorData.temperatura;
    BalinorSensorsN[1].value= BalinorData.humedad;
    BalinorSensorsN[2].value= BalinorData.rocio;

    BalinorConsumptionSensorsN[0].value= BalinorData.voltaje;
    BalinorConsumptionSensorsN[1].value= BalinorData.amperaje;

    IDSetNumber(&BalinorSensorsNP[0], nullptr);
    IDSetNumber(&BalinorSensorsNP[1], nullptr);
    IDSetNumber(&BalinorSensorsNP[2], nullptr);
    IDSetNumber(&BalinorConsumptionSensorsNP[0], nullptr);
    IDSetNumber(&BalinorConsumptionSensorsNP[1], nullptr);

    // Weather parameters (temperature/humidity/dew/voltage/current) are
    // pushed to clients by updateWeather(), called periodically by
    // WeatherInterface's own internal timer.

    // Power parameters (native Power tab, separate from the Weather ones above):
    WPI::setPowerParameterValue("POWER_VOLTAGE_V", BalinorData.voltaje);
    WPI::setPowerParameterValue("POWER_CURRENT_A", BalinorData.amperaje);

    // Power critical parameters...
        if (syncCriticalPowerParameters())
            IDSetLight(&critialPowerParametersLP, nullptr);
        PowerParametersNP.s = IPS_OK;
    IDSetNumber(&PowerParametersNP,nullptr);

    // Power port / PWM state: both TimerHit() and updateProperties() call
    // getPowerStatuses()/getPWMModes() themselves right around this
    // function, so re-reading them again here was pure duplicate serial
    // traffic every single poll cycle — on a device already known to be
    // timing-sensitive, that's a real suspect for occasional wrong reads
    // on one port. Just reuse the already-current values instead.
    PowerParametersNP.s = (BalinorData.s1 && BalinorData.s2 && BalinorData.s3
                            && BalinorData.s4 && BalinorData.s5) ? IPS_OK : IPS_ALERT;

    return true;
}

// Device Control
bool BalinorPro::reboot()
{
    return sendCommand("PF#", nullptr);
}

void BalinorPro::set_interface_attribs(int fd, int speed)
{
    struct termios tty;

    if (tcgetattr(fd, &tty) < 0) {
        LOGF_DEBUG("Error from tcgetattr: %s\n", strerror(errno));
    } else
    {
        LOGF_DEBUG("Establishing tty attributes for serial port %i",51);
    }

    cfsetospeed(&tty, (speed_t)speed);
    cfsetispeed(&tty, (speed_t)speed);

    tty.c_cc[VMIN] = 20; // 20         /* Parar lectura si llega a 100 chars */
    tty.c_cc[VTIME] = 1;  // 2;         /*  Creo que son segundos como timeout de lectura*/

    tty.c_cflag &= ~PARENB; // Clear parity bit, disabling parity (most common)
    tty.c_cflag &= ~CSTOPB; // Clear stop field, only one stop bit used in communication (most common)
    tty.c_cflag &= ~CSIZE; // Clear all bits that set the data size
    tty.c_cflag |= CS8; // 8 bits per byte (most common)
    tty.c_cflag &= ~CRTSCTS; // Disable RTS/CTS hardware flow control (most common)
    tty.c_cflag |= CREAD | CLOCAL; // Turn on READ & ignore ctrl lines (CLOCAL = 1)

    tty.c_lflag &= ~ICANON;
    tty.c_lflag &= ~ECHO; // Disable echo
    tty.c_lflag &= ~ECHOE; // Disable erasure
    tty.c_lflag &= ~ECHONL; // Disable new-line echo
    tty.c_lflag &= ~ISIG; // Disable interpretation of INTR, QUIT and SUSP
    tty.c_iflag &= ~(IXON | IXOFF | IXANY); // Turn off s/w flow ctrl
    tty.c_iflag &= ~(IGNBRK|BRKINT|PARMRK|ISTRIP|INLCR|IGNCR|ICRNL); // Disable any special handling of received bytes

    tty.c_oflag &= ~OPOST; // Prevent special interpretation of output bytes (e.g. newline chars)
    tty.c_oflag &= ~ONLCR; // Prevent conversion of newline to carriage return/line feed

    if (tcsetattr(fd, TCSANOW, &tty) != 0) {
        LOGF_DEBUG("Error from tcsetattr: %s\n", strerror(errno));

    }
    else
    {
        LOGF_DEBUG("Ok!%i\n",51);
    }
}


