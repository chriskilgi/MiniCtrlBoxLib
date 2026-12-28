#include "WifiManager.h"

namespace nspMiniCtrlBox {

CWifiManager::CWifiManager(const char* pcSsid, const char* pcPassword)
    : m_pcSsid(pcSsid), m_pcPassword(pcPassword) {}

void CWifiManager::setCredentials(const char* pcSsid, const char* pcPassword) {
    m_pcSsid = pcSsid;
    m_pcPassword = pcPassword;
}

void CWifiManager::setTxPower(wifi_power_t ePower) {
    m_eTxPower = ePower;
    if (WiFi.status() == WL_CONNECTED) {
        WiFi.setTxPower(m_eTxPower);
    }
}

void CWifiManager::begin() {
    if (m_pcSsid == nullptr) {
        return;
    }

    WiFi.mode(WIFI_STA); // Explizit als WLAN-Client (Station) starten
    WiFi.setAutoReconnect(true);

    WiFi.onEvent([this](WiFiEvent_t event, WiFiEventInfo_t) {
        if (event == ARDUINO_EVENT_WIFI_STA_GOT_IP) {
            m_boConnected = true;
        }
        if (event == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
            m_boConnected = false;
        }
    });

    WiFi.begin(m_pcSsid, m_pcPassword);
    WiFi.setTxPower(m_eTxPower); // Muss direkt nach WiFi.begin() gesetzt werden
}

void CWifiManager::loop() {
    // Falls WLAN getrennt ist, alle 10 Sekunden aktiv neu verbinden
    if (!m_boConnected && m_pcSsid != nullptr) {
        unsigned long ulNow = millis();
        if (ulNow - m_ulLastReconnectAttempt > 10000) {
            m_ulLastReconnectAttempt = ulNow;
            WiFi.disconnect();
            WiFi.begin(m_pcSsid, m_pcPassword);
            WiFi.setTxPower(m_eTxPower);
        }
    }
}

bool CWifiManager::isConnected() const {
    return m_boConnected && (WiFi.status() == WL_CONNECTED);
}

String CWifiManager::getIpAddress() const {
    if (isConnected()) {
        return WiFi.localIP().toString();
    }
    return "0.0.0.0";
}

int8_t CWifiManager::getRssi() const {
    if (isConnected()) {
        return WiFi.RSSI();
    }
    return 0;
}

} // namespace nspMiniCtrlBox
