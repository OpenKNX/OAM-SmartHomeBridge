// ETS mock of the Matter HIL test (env develop_Adafruit_Feather_ESP32_V2_MATTER_MOCK, OGM-Common doc/ETS-Mock.md).
// One channel per device type and sub type of the SmartHomeBridge. Group addresses: KO n (1..8) of channel c is
// 30/<n-1>/<c>, KO 9 is 31/0/<c>. test/hil/matter_selftest.mjs (OFM-SmartHomeBridge) uses the same channel table and
// follows the KNX side with the console of the mock ("mock ko", trace lines), no bus needed.
#ifdef OPENBUS_ETS_MOCK
    #include "OpenBUS.h"
    #include "knxprod.h"

using OpenBUS::EtsMock;

namespace
{
    EtsMock* sMock = nullptr;
    uint8_t _channelIndex = 0; // used by the BRI_*CalcIndex macros

    uint16_t ga(uint8_t ko)
    {
        const uint8_t channel = _channelIndex + 1;
        if (ko <= 8)
            return (uint16_t)((30 << 11) | ((ko - 1) << 8) | channel);
        return (uint16_t)((31 << 11) | channel);
    }

    // KO 1..9 of the current channel
    void ko(uint8_t ko, const Dpt& type, uint16_t flags)
    {
        sMock->ko(BRI_KoCalcNumber(ko - 1), ga(ko), type, flags);
    }

    void channel(uint8_t number, uint8_t deviceType, const char* name)
    {
        _channelIndex = number - 1;
        sMock->paramByte(BRI_ParamCalcIndex(BRI_CHDeviceType), deviceType);
        sMock->paramString(BRI_ParamCalcIndex(BRI_CHDeviceName), name, BRI_CHDeviceNameLength);
    }

    void bits(uint32_t index, uint8_t mask, uint8_t value)
    {
        sMock->paramBits(BRI_ParamCalcIndex(index), mask, value);
    }

    constexpr uint16_t COMMAND = EtsMock::Send;          // command to KNX
    constexpr uint16_t FEEDBACK = EtsMock::Default;     // status from KNX (K S Ü A: read requests at start)

    void switchKos()
    {
        ko(1, DPT_Switch, COMMAND);
        ko(2, DPT_Switch, FEEDBACK);
    }
    void blindsKos(bool slat)
    {
        ko(1, DPT_Scaling, COMMAND);
        ko(2, DPT_Scaling, FEEDBACK);
        ko(3, DPT_Switch, FEEDBACK); // moving down
        ko(4, DPT_Switch, FEEDBACK); // moving up
        ko(5, DPT_UpDown, COMMAND);
        ko(6, DPT_Step, COMMAND);
        if (slat)
        {
            ko(7, DPT_Scaling, COMMAND);
            ko(8, DPT_Scaling, FEEDBACK);
        }
    }
    void doorWindow(bool percentFeedback)
    {
        bits(BRI_CHDoorWindowMotor, BRI_CHDoorWindowMotorMask, 1);
        ko(1, DPT_Scaling, COMMAND);
        ko(2, percentFeedback ? DPT_Scaling : DPT_Switch, FEEDBACK);
        ko(3, DPT_Switch, FEEDBACK); // closing
        ko(4, DPT_Switch, FEEDBACK); // opening
        ko(5, DPT_OpenClose, COMMAND);
        ko(6, DPT_Step, COMMAND);
    }
    void alarm(uint8_t number, uint8_t type, const char* name)
    {
        channel(number, 70, name);
        bits(BRI_CHAlarmType, BRI_CHAlarmTypeMask, type);
        ko(1, DPT_Switch, FEEDBACK);
    }
    void display(uint8_t number, uint8_t type, const char* name, const Dpt& dpt)
    {
        channel(number, 60, name);
        sMock->paramByte(BRI_ParamCalcIndex(BRI_CHDisplayType), type);
        ko(1, dpt, FEEDBACK);
    }
} // namespace

void openbusEtsMock(EtsMock& mock)
{
    sMock = &mock;

    // heartbeat every 5 min (0 would send it in every loop)
    mock.paramWord(BASE_HeartbeatDelayTime, 300);
    // network: web pages (Matter pairing page, console) and mDNS (Matter discovery)
    mock.paramBits(NET_HTTP, NET_HTTPMask, 1);
    mock.paramBits(NET_mDNS, NET_mDNSMask, 1);

    // bridge
    mock.paramString(BRI_BridgeName, "Matter Mock", BRI_BridgeNameLength);
    mock.paramByte(BRI_VisibleChannels, 28);

    // ---- switch types
    channel(1, 10, "Schalter");
    switchKos();
    channel(2, 20, "Dimmer");
    bits(BRI_CHLightType, BRI_CHLightTypeMask, 1);
    sMock->paramByte(BRI_ParamCalcIndex(BRI_CHLightSwitchOnBehavior), 201);  // last brightness
    sMock->paramByte(BRI_ParamCalcIndex(BRI_CHLightSwitchOn2Behavior), 201);
    ko(1, DPT_Scaling, COMMAND);
    ko(2, DPT_Scaling, FEEDBACK);
    channel(3, 11, "Steckdose");
    switchKos();

    // ---- blinds: Jalousie (lift + tilt, position always, stop), Rolladen (up/down KO at 0/100 %, stop), Markise
    channel(4, 30, "Jalousie");
    bits(BRI_CHJalousieUseStop, BRI_CHJalousieUseStopMask, 1);
    blindsKos(true);
    channel(5, 31, "Rolladen");
    bits(BRI_CHJalousieUseStop, BRI_CHJalousieUseStopMask, 1);
    bits(BRI_CHJalousieUpDownHandling, BRI_CHJalousieUpDownHandlingMask, 3); // up and down with KO 5
    blindsKos(false);

    // ---- fan with automatic
    channel(6, 80, "L\xFC" "fter Auto");
    bits(BRI_CHFanAutomatic, BRI_CHFanAutomaticMask, 1);
    switchKos();
    ko(3, DPT_Switch, COMMAND);
    ko(4, DPT_Switch, FEEDBACK);

    // ---- door / window: Tür (percent, stop), Garagentor (open/close KO, feedback bit "opened"), Fenster (percent)
    channel(7, 91, "T\xFCr");
    bits(BRI_CHDoorWindowUsePercent, BRI_CHDoorWindowUsePercentMask, 1);
    bits(BRI_CHDoorWindowUseStop, BRI_CHDoorWindowUseStopMask, 1);
    doorWindow(true);
    channel(8, 92, "Garagentor");
    bits(BRI_CHDoorWindowFeedbackType, BRI_CHDoorWindowFeedbackTypeMask, 1); // bit: 1 = opened
    doorWindow(false);

    // ---- lock (lock = 0 / unlock = 1, locked = 0 / unlocked = 1)
    channel(9, 12, "Schloss");
    ko(1, DPT_Switch, COMMAND);
    ko(2, DPT_Switch, FEEDBACK);
    ko(3, DPT_Switch, FEEDBACK); // blocked

    // ---- alarms
    alarm(10, 0, "Kontakt");
    // RGB with switch KO
    channel(11, 20, "RGB");
    bits(BRI_CHLightType, BRI_CHLightTypeMask, 2);
    bits(BRI_CHLightRGBUseSwitchKO, BRI_CHLightRGBUseSwitchKOMask, 1);
    sMock->paramByte(BRI_ParamCalcIndex(BRI_CHLightRGBSwitchOnBehavior), 200);  // switch KO only, color stays
    sMock->paramByte(BRI_ParamCalcIndex(BRI_CHLightRGBSwitchOn2Behavior), 200);
    ko(1, DPT_Colour_RGB, COMMAND);
    ko(2, DPT_Colour_RGB, FEEDBACK);
    ko(3, DPT_Switch, COMMAND);
    ko(4, DPT_Switch, FEEDBACK);
    channel(12, 32, "Markise");
    blindsKos(false);
    channel(13, 90, "Fenster");
    bits(BRI_CHDoorWindowUsePercent, BRI_CHDoorWindowUsePercentMask, 1);
    doorWindow(true);
    alarm(14, 1, "Bewegung");
    alarm(15, 2, "Pr\xE4senz");
    alarm(16, 3, "Wasser");
    alarm(17, 4, "Rauch");
    alarm(18, 5, "CO2");
    alarm(19, 6, "CO");

    // ---- displays (rain has no Matter device type: no endpoint)
    display(20, 0, "Temperatur", DPT_Value_Temp);
    display(21, 1, "Feuchte", DPT_Value_Humidity);
    display(22, 2, "Helligkeit", DPT_Value_Lux);

    // ---- thermostats
    // heating + cooling (manual), bit KOs: KO 4 heating, KO 5 heating status, KO 6 heating active,
    // KO 7 cooling, KO 8 cooling status, KO 9 cooling active
    channel(23, 50, "Thermostat HK");
    bits(BRI_CHThermostatMode, BRI_CHThermostatModeMask, 3);
    ko(1, DPT_Value_Temp, COMMAND);
    ko(2, DPT_Value_Temp, FEEDBACK);
    ko(3, DPT_Value_Temp, FEEDBACK);
    ko(4, DPT_Switch, COMMAND);
    ko(5, DPT_Switch, FEEDBACK);
    ko(6, DPT_Switch, FEEDBACK);
    ko(7, DPT_Switch, COMMAND);
    ko(8, DPT_Switch, FEEDBACK);
    ko(9, DPT_Switch, FEEDBACK);
    // heating only, HVAC mode KOs (KO 4 / 5, DPT 20.105), heating active calculated from the temperatures
    channel(24, 50, "Thermostat HVAC");
    bits(BRI_CHThermostatMode, BRI_CHThermostatModeMask, 1);
    bits(BRI_CHThermostatKoType, BRI_CHThermostatKoTypeMask, 1);
    bits(BRI_CHThermostatFeedbackKoType, BRI_CHThermostatFeedbackKoTypeMask, 1);
    bits(BRI_CHThemostateHeatingFeedbackKoType, BRI_CHThemostateHeatingFeedbackKoTypeMask, 2);
    ko(1, DPT_Value_Temp, COMMAND);
    ko(2, DPT_Value_Temp, FEEDBACK);
    ko(3, DPT_Value_Temp, FEEDBACK);
    ko(4, DPT_Value_1_Ucount, COMMAND);
    ko(5, DPT_Value_1_Ucount, FEEDBACK);

    // ---- fan without automatic, scene, light as switch, display without Matter type
    channel(25, 80, "L\xFC" "fter");
    switchKos();
    channel(26, 40, "Szene");
    mock.paramByte(BRI_ParamCalcIndex(BRI_CHSceneNumber), 5); // KNX value 4
    ko(1, DPT_Value_1_Ucount, COMMAND); // as KnxChannelScene
    channel(27, 20, "Licht");
    switchKos();
    display(28, 3, "Regen", DPT_Rain_Amount);
}
#endif
