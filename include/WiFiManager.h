#pragma once
#include <Arduino.h>
#include <WiFi.h>

namespace nspMiniCtrlBox {

class CWifiManager {
public:
    // Standard-Konstruktor (Konfiguration danach über Setter)
    CWifiManager() = default;

    // Optionaler Komfort-Konstruktor
    CWifiManager(const char* pcSsid, const char* pcPassword);

    // Konfigurations-Methoden
    void setCredentials(const char* pcSsid, const char* pcPassword);
    void setTxPower(wifi_power_t ePower);

    // Steuerung
    void begin();
    void loop();

    // Statusabfragen
    bool isConnected() const;
    String getIpAddress() const;
    int8_t getRssi() const;

private:
    const char* m_pcSsid = nullptr;
    const char* m_pcPassword = nullptr;
    wifi_power_t m_eTxPower = WIFI_POWER_8_5dBm; // Stabiler Standardwert für ESP32-C3 SuperMini

    bool m_boConnected = false;
    unsigned long m_ulLastReconnectAttempt = 0;
};

} // namespace nspMiniCtrlBox
