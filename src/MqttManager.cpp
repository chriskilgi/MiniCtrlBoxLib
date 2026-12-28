#include "MqttManager.h"

namespace nspMiniCtrlBox {

CMqttManager::CMqttManager(const char* pcHost, uint16_t ui16Port)
    : m_pcBrokerHost(pcHost), m_ui16BrokerPort(ui16Port) {}

void CMqttManager::setBroker(const char* pcHost, uint16_t ui16Port) {
    m_pcBrokerHost = pcHost;
    m_ui16BrokerPort = ui16Port;
}

void CMqttManager::setClientId(const char* pcClientId) {
    m_pcClientId = pcClientId;
}

void CMqttManager::setCredentials(const char* pcUser, const char* pcPassword) {
    m_pcUser = pcUser;
    m_pcPassword = pcPassword;
}

void CMqttManager::setMessageHandler(void (*handler)(const String&, const String&)) {
    m_pOnMessage = handler;
}

void CMqttManager::begin() {
    if (m_pcBrokerHost == nullptr) {
        return;
    }

    m_client.onConnect([this](bool boSessionPresent) {
        handleMqttConnect(boSessionPresent);
    });

    m_client.onDisconnect([this](AsyncMqttClientDisconnectReason reason) {
        handleMqttDisconnect(reason);
    });

    m_client.onMessage([this](char* pcTopic, char* pcPayload,
                              AsyncMqttClientMessageProperties,
                              size_t len, size_t, size_t) {
        String strTopic(pcTopic);
        String strPayload;
        strPayload.reserve(len);
        for (size_t i = 0; i < len; i++) {
            strPayload += pcPayload[i];
        }

        if (m_pOnMessage != nullptr) {
            m_pOnMessage(strTopic, strPayload);
        }
    });

    m_client.setServer(m_pcBrokerHost, m_ui16BrokerPort);

    if (m_pcClientId != nullptr) {
        m_client.setClientId(m_pcClientId);
    }
    if (m_pcUser != nullptr) {
        m_client.setCredentials(m_pcUser, m_pcPassword);
    }

    m_boStarted = true;

    // Falls WLAN beim Aufruf von begin() bereits steht, sofort verbinden
    if (WiFi.isConnected()) {
        m_client.connect();
    }
}

void CMqttManager::loop() {
    if (!m_boStarted) {
        return;
    }

    // Falls WLAN weggebrochen ist, Status sauber zurücksetzen
    if (!WiFi.isConnected()) {
        m_boMqttConnected = false;
        return;
    }

    // Automatischer Verbindungsaufbau / Reconnect alle 5 Sekunden, sobald WLAN steht
    if (!m_boMqttConnected) {
        unsigned long ulNow = millis();
        if (ulNow - m_ulLastReconnectAttempt > 5000) {
            m_ulLastReconnectAttempt = ulNow;
            m_client.connect();
        }
    }
}

void CMqttManager::publish(const char* pcTopic, const char* pcPayload, bool boRetained) {
    if (m_boMqttConnected) {
        m_client.publish(pcTopic, 0, boRetained, pcPayload);
    }
}

void CMqttManager::publish(const char* pcTopic, float fValue, bool boRetained) {
    char acBuf[32];
    snprintf(acBuf, sizeof(acBuf), "%.1f", fValue);
    publish(pcTopic, acBuf, boRetained);
}

void CMqttManager::publish(const char* pcTopic, int iValue, bool boRetained) {
    char acBuf[32];
    snprintf(acBuf, sizeof(acBuf), "%d", iValue);
    publish(pcTopic, acBuf, boRetained);
}

void CMqttManager::subscribe(const char* pcTopic, uint8_t ui8Qos) {
    String strTopic(pcTopic);

    bool boFound = false;
    for (auto& sub : m_vecSubscriptions) {
        if (sub.strTopic == strTopic) {
            sub.ui8Qos = ui8Qos;
            boFound = true;
            break;
        }
    }
    if (!boFound) {
        m_vecSubscriptions.push_back({strTopic, ui8Qos});
    }

    if (m_boMqttConnected) {
        m_client.subscribe(pcTopic, ui8Qos);
    }
}

void CMqttManager::unsubscribe(const char* pcTopic) {
    String strTopic(pcTopic);
    for (auto it = m_vecSubscriptions.begin(); it != m_vecSubscriptions.end(); ++it) {
        if (it->strTopic == strTopic) {
            m_vecSubscriptions.erase(it);
            break;
        }
    }

    if (m_boMqttConnected) {
        m_client.unsubscribe(pcTopic);
    }
}

void CMqttManager::handleMqttConnect(bool) {
    m_boMqttConnected = true;
    // Alle gespeicherten Topics beim Verbindungsaufbau (und nach Reconnect) abonnieren
    for (const auto& sub : m_vecSubscriptions) {
        m_client.subscribe(sub.strTopic.c_str(), sub.ui8Qos);
    }
}

void CMqttManager::handleMqttDisconnect(AsyncMqttClientDisconnectReason) {
    m_boMqttConnected = false;
}

} // namespace nspMiniCtrlBox
