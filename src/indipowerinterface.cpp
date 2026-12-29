/*
    Weather Interface
    Copyright (C) 2018 Jasem Mutlaq (mutlaqja@ikarustech.com)

    This library is free software; you can redistribute it and/or
    modify it under the terms of the GNU Lesser General Public
    License as published by the Free Software Foundation; either
    version 2.1 of the License, or (at your option) any later version.

    This library is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
    Lesser General Public License for more details.

    You should have received a copy of the GNU Lesser General Public
    License along with this library; if not, write to the Free Software
    Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA

*/

#include "indipowerinterface.h"

#include "indilogger.h"

#include <cstring>

namespace INDI
{

PowerInterface::PowerInterface(DefaultDevice *defaultDevice) : m_defaultDevice(defaultDevice)
{
    m_UpdateTimer.callOnTimeout(std::bind(&PowerInterface::checkPowerUpdate, this));
    m_UpdateTimer.setSingleShot(true);
    m_UpdateTimer.setInterval(60000);
}

PowerInterface::~PowerInterface()
{
    for (int i = 0; i < PowerParametersNP.nnp; i++)
    {
        free(PowerParametersN[i].aux0);
        free(PowerParametersN[i].aux1);
        free(PowerParametersRangeNP[i].np);
    }

    free(PowerParametersN);
    free(PowerParametersRangeNP);
    free(critialPowerParametersL);
}

void PowerInterface::initProperties(const char *statusGroup, const char *paramsGroup)
{
    m_ParametersGroup = paramsGroup;

    // Update Period
    UpdatePeriodNP[0].fill("PERIOD", "Period (s)", "%.f", 0, 3600, 60, 60);
    UpdatePeriodNP.fill(m_defaultDevice->getDeviceName(), "POWER_UPDATE", "Update", statusGroup,
                        IP_RW, 60, IPS_IDLE);

    // Refresh
    RefreshSP[0].fill("REFRESH", "Refresh", ISS_OFF);
    RefreshSP.fill(m_defaultDevice->getDeviceName(), "POWER_REFRESH", "Power", statusGroup, IP_RW, ISR_ATMOST1, 0,
                   IPS_IDLE);

    // Override
    OverrideSP[0].fill("OVERRIDE", "Override Status", ISS_OFF);
    OverrideSP.fill(m_defaultDevice->getDeviceName(), "POWER_OVERRIDE", "Safety", statusGroup, IP_RW,
                    ISR_NOFMANY, 0, IPS_IDLE);

    // Parameters
    IUFillNumberVector(&PowerParametersNP, nullptr, 0, m_defaultDevice->getDeviceName(), "POWER_PARAMETERS", "Parameters",
                       paramsGroup, IP_RO, 60, IPS_OK);

    // Power Status
    IUFillLightVector(&critialPowerParametersLP, nullptr, 0, m_defaultDevice->getDeviceName(), "POWER_STATUS", "Status",
                      statusGroup, IPS_IDLE);
}

bool PowerInterface::updateProperties()
{    
    if (m_defaultDevice->isConnected())
    {
        m_defaultDevice->defineProperty(UpdatePeriodNP);
        m_defaultDevice->defineProperty(RefreshSP);
        m_defaultDevice->defineProperty(OverrideSP);

        if (critialPowerParametersL)
            m_defaultDevice->defineProperty(&critialPowerParametersLP);

        if (PowerParametersN)
            m_defaultDevice->defineProperty(&PowerParametersNP);

        if (PowerParametersRangeNP)
        {
            for (int i = 0; i < nRanges; i++)
                m_defaultDevice->defineProperty(&PowerParametersRangeNP[i]);
        }

        checkPowerUpdate();
    }
    else
    {
        m_defaultDevice->deleteProperty(UpdatePeriodNP);
        m_defaultDevice->deleteProperty(RefreshSP);
        m_defaultDevice->deleteProperty(OverrideSP);

        if (critialPowerParametersL)
            m_defaultDevice->deleteProperty(critialPowerParametersLP.name);

        if (PowerParametersN)
            m_defaultDevice->deleteProperty(PowerParametersNP.name);

        if (PowerParametersRangeNP)
        {
            for (int i = 0; i < nRanges; i++)
                m_defaultDevice->deleteProperty(PowerParametersRangeNP[i].name);
        }

    }

    return true;
}

void PowerInterface::checkPowerUpdate()
{
    if (!m_defaultDevice->isConnected())
        return;

    IPState state = updatePower();

    switch (state)
    {
        // Ok
        case IPS_OK:

            if (syncCriticalPowerParameters())
            {
                // Override weather state if required
                if (OverrideSP[0].getState() == ISS_ON)
                    critialPowerParametersLP.s = IPS_OK;

                IDSetLight(&critialPowerParametersLP, nullptr);
            }

            PowerParametersNP.s = state;
            IDSetNumber(&PowerParametersNP, nullptr);

            // If update period is set, then set up the timer
            if (UpdatePeriodNP[0].getValue() > 0)
                m_UpdateTimer.start(UpdatePeriodNP[0].getValue() * 1000);

            return;

        // Alert
        // We retry every 5000 ms until we get OK
        case IPS_ALERT:
            PowerParametersNP.s = state;
            IDSetNumber(&PowerParametersNP, nullptr);
            break;

        // Power update is in progress
        default:
            break;
    }

    m_UpdateTimer.start(5000);
}

bool PowerInterface::processSwitch(const char *dev, const char *name, ISState *states, char *names[], int n)
{
    INDI_UNUSED(dev);

    // Refresh
    if (RefreshSP.isNameMatch(name))
    {
        RefreshSP[0].setState(ISS_OFF);
        RefreshSP.setState(IPS_OK);
        RefreshSP.apply();

        checkPowerUpdate();
        return true;
    }

    // Override
    if (OverrideSP.isNameMatch(name))
    {
        OverrideSP.update(states, names, n);
        if (OverrideSP[0].getState() == ISS_ON)
        {
            DEBUGDEVICE(m_defaultDevice->getDeviceName(), Logger::DBG_WARNING,
                        "Power override is enabled. Observatory is not safe. Turn off override as soon as possible.");
            OverrideSP.setState(IPS_BUSY);
            critialPowerParametersLP.s = IPS_OK;
            IDSetLight(&critialPowerParametersLP, nullptr);
        }
        else
        {
            DEBUGDEVICE(m_defaultDevice->getDeviceName(), Logger::DBG_SESSION, "Power override is disabled");
            OverrideSP.setState(IPS_IDLE);

            syncCriticalPowerParameters();
            IDSetLight(&critialPowerParametersLP, nullptr);
        }

        OverrideSP.apply();
        return true;
    }

    return false;
}

bool PowerInterface::processNumber(const char *dev, const char *name, double values[], char *names[], int n)
{
    INDI_UNUSED(dev);

    // Update period
    if (UpdatePeriodNP.isNameMatch(name))
    {
        UpdatePeriodNP.update(values, names, n);
        UpdatePeriodNP.setState(IPS_OK);
        UpdatePeriodNP.apply();

        if (UpdatePeriodNP[0].getValue() == 0)
            DEBUGDEVICE(m_defaultDevice->getDeviceName(), Logger::DBG_SESSION, "Periodic updates are disabled.");
        else
        {
            m_UpdateTimer.setInterval(UpdatePeriodNP[0].getValue() * 1000);
            m_UpdateTimer.start();
        }
        return true;
    }
    else
    {
        // Parameter ranges
        for (int i = 0; i < nRanges; i++)
        {
            if (!strcmp(name, PowerParametersRangeNP[i].name))
            {
                IUUpdateNumber(&PowerParametersRangeNP[i], values, names, n);

                PowerParametersN[i].min               = PowerParametersRangeNP[i].np[0].value;
                PowerParametersN[i].max               = PowerParametersRangeNP[i].np[1].value;
                *(static_cast<double *>(PowerParametersN[i].aux0)) = PowerParametersRangeNP[i].np[2].value;

                if (syncCriticalPowerParameters())
                    IDSetLight(&critialPowerParametersLP, nullptr);

                PowerParametersRangeNP[i].s = IPS_OK;
                IDSetNumber(&PowerParametersRangeNP[i], nullptr);

                return true;
            }
        }
    }

    return false;
}

IPState PowerInterface::updatePower()
{
    // DEBUGDEVICE(m_defaultDevice->getDeviceName(), Logger::DBG_ERROR,
    //           "updatePower() must be implemented in Power device child class to update GEOGRAPHIC_COORD properties.");
    return IPS_OK;
}

void PowerInterface::addPowerParameter(std::string name, std::string label, double numMinOk, double numMaxOk,
                                    double percWarning)
{
    DEBUGFDEVICE(m_defaultDevice->getDeviceName(), Logger::DBG_DEBUG, "Parameter %s is added. Ok (%g,%g,%g) ", name.c_str(),
                 numMinOk,
                 numMaxOk, percWarning);

    PowerParametersN = (PowerParametersN == nullptr) ? static_cast<INumber *>(malloc(sizeof(INumber))) :
                  static_cast<INumber *>(realloc(PowerParametersN, (PowerParametersNP.nnp + 1) * sizeof(INumber)));

    double *warn = static_cast<double *>(malloc(sizeof(double)));

    *warn = percWarning;

    IUFillNumber(&PowerParametersN[PowerParametersNP.nnp], name.c_str(), label.c_str(), "%4.2f", numMinOk, numMaxOk, 0, 0);

    PowerParametersN[PowerParametersNP.nnp].aux0 = warn;

    PowerParametersNP.np = PowerParametersN;
    PowerParametersNP.nnp++;

    createPowerParameterRange(name, label);
}

void PowerInterface::setPowerParameterValue(std::string name, double value)
{
    for (int i = 0; i < PowerParametersNP.nnp; i++)
    {
        if (!strcmp(PowerParametersN[i].name, name.c_str()))
        {
            PowerParametersN[i].value = value;
            return;
        }
    }
}

bool PowerInterface::setCriticalPowerParameter(std::string param)
{
    for (int i = 0; i < PowerParametersNP.nnp; i++)
    {
        if (!strcmp(PowerParametersN[i].name, param.c_str()))
        {
            critialPowerParametersL =
                (critialPowerParametersL == nullptr) ?
                static_cast<ILight *>(malloc(sizeof(ILight))) :
                static_cast<ILight *>(realloc(critialPowerParametersL, (critialPowerParametersLP.nlp + 1) * sizeof(ILight)));

            IUFillLight(&critialPowerParametersL[critialPowerParametersLP.nlp], param.c_str(), PowerParametersN[i].label, IPS_IDLE);

            critialPowerParametersLP.lp = critialPowerParametersL;

            critialPowerParametersLP.nlp++;

            return true;
        }
    }

    DEBUGFDEVICE(m_defaultDevice->getDeviceName(), Logger::DBG_WARNING,
                 "Unable to find parameter %s in list of existing parameters!", param.c_str());
    return false;
}

IPState PowerInterface::checkPowerParameterState(const INumber &parameter) const
{
    double warn = *(static_cast<double *>(parameter.aux0));
    double rangeWarn = (parameter.max - parameter.min) * (warn / 100);

    if ((parameter.value < parameter.min) || (parameter.value > parameter.max))
    {
        return IPS_ALERT;
    }
    //else if (parameter.value < (parameter.min + rangeWarn) || parameter.value > (parameter.max - rangeWarn))
    // FIXME This is a hack to prevent warnings parameters which minimum values are zero (e.g. Wind)
    else if (   ((parameter.value < (parameter.min + rangeWarn)) && parameter.min != 0)
                || ((parameter.value > (parameter.max - rangeWarn)) && parameter.max != 0))
    {
        return IPS_BUSY;
    }
    else
    {
        return IPS_OK;
    }

    return IPS_IDLE;
}

IPState PowerInterface::checkPowerParameterState(const std::string &param) const
{
    for (int i = 0; i < PowerParametersNP.nnp; i++)
    {
        if (!strcmp(PowerParametersN[i].name, param.c_str()))
        {
            return checkPowerParameterState(PowerParametersN[i]);
        }
    }

    return IPS_IDLE;
}

bool PowerInterface::syncCriticalPowerParameters()
{
    if (critialPowerParametersL == nullptr)
        return false;

    std::vector<IPState> preStates(critialPowerParametersLP.nlp);
    for (int i = 0; i < critialPowerParametersLP.nlp; i++)
        preStates[i] = critialPowerParametersL[i].s;

    critialPowerParametersLP.s = IPS_IDLE;

    for (int i = 0; i < critialPowerParametersLP.nlp; i++)
    {
        for (int j = 0; j < PowerParametersNP.nnp; j++)
        {
            if (!strcmp(critialPowerParametersL[i].name, PowerParametersN[j].name))
            {
                IPState state = checkPowerParameterState(PowerParametersN[j]);
                switch (state)
                {
                    case IPS_BUSY:
                        critialPowerParametersL[i].s = IPS_BUSY;
                        // Only when it changes: this runs on every poll.
                        if (preStates[i] != IPS_BUSY)
                            DEBUGFDEVICE(m_defaultDevice->getDeviceName(), Logger::DBG_WARNING,
                                     "Warning: Parameter %s value (%g) is in the warning zone!",
                                     PowerParametersN[j].label, PowerParametersN[j].value);
                        break;

                    case IPS_ALERT:
                        critialPowerParametersL[i].s = IPS_ALERT;
                        // Only when it changes: this runs on every poll.
                        if (preStates[i] != IPS_ALERT)
                            DEBUGFDEVICE(m_defaultDevice->getDeviceName(), Logger::DBG_WARNING,
                                     "Caution: Parameter %s value (%g) is in the danger zone!",
                                     PowerParametersN[j].label, PowerParametersN[j].value);
                        break;

                    case IPS_IDLE:
                    case IPS_OK:
                        critialPowerParametersL[i].s = IPS_OK;
                }
            }
        }

        // The overall state is the worst individual state.
        if (critialPowerParametersL[i].s > critialPowerParametersLP.s)
            critialPowerParametersLP.s = critialPowerParametersL[i].s;
    }

    // if Any state changed, return true.
    for (int i = 0; i < critialPowerParametersLP.nlp; i++)
    {
        if (preStates[i] != critialPowerParametersL[i].s)
            return true;
    }

    return false;
}

void PowerInterface::createPowerParameterRange(std::string name, std::string label)
{
    PowerParametersRangeNP =
        (PowerParametersRangeNP == nullptr) ?
        static_cast<INumberVectorProperty *>(malloc(sizeof(INumberVectorProperty))) :
        static_cast<INumberVectorProperty *>(realloc(PowerParametersRangeNP, (nRanges + 1) * sizeof(INumberVectorProperty)));

    INumber *rangesN = static_cast<INumber *>(malloc(sizeof(INumber) * 3));

    IUFillNumber(&rangesN[0], "MIN_OK", "OK range min", "%4.2f", -1e6, 1e6, 0, PowerParametersN[nRanges].min);
    IUFillNumber(&rangesN[1], "MAX_OK", "OK range max", "%4.2f", -1e6, 1e6, 0, PowerParametersN[nRanges].max);
    IUFillNumber(&rangesN[2], "PERC_WARN", "% for Warning", "%g", 0, 100, 1,
                 *(static_cast<double *>(PowerParametersN[nRanges].aux0)));

    char propName[MAXINDINAME];
    char propLabel[MAXINDILABEL];
    snprintf(propName, MAXINDINAME, "%s", name.c_str());
    snprintf(propLabel, MAXINDILABEL, "%s", label.c_str());

    IUFillNumberVector(&PowerParametersRangeNP[nRanges], rangesN, 3, m_defaultDevice->getDeviceName(), propName, propLabel,
                       m_ParametersGroup.c_str(),
                       IP_RW, 60, IPS_IDLE);

    nRanges++;
}

bool PowerInterface::saveConfigItems(FILE *fp)
{
    UpdatePeriodNP.save(fp);
    for (int i = 0; i < nRanges; i++)
        IUSaveConfigNumber(fp, &PowerParametersRangeNP[i]);
    return true;
}


}
