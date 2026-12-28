#pragma once
#include <Arduino.h>
#include <AsyncMqttClient.h>
#include <WiFi.h>
#include <vector>

namespace nspMiniCtrlBox {

class CMqttManager {
public:
    // Standard-Konstruktor
    CMqttManager() = default;

    // Optionaler Komfort-Konstruktor
    CMqttManager(const char* pcHost, uint16_t ui16Port = 1883);

    // Konfigurations-Methoden
    void setBroker(const char* pcHost, uint16_t ui16Port = 1883);
    void setClientId(const char* pcClientId);
    void setCredentials(const char* pcUser, const char* pcPassword);
    void setMessageHandler(void (*handler)(const String&, const String&));

    // Steuerung
    void begin();
    void loop();

    // Senden & Empfangen
    void publish(const char* pcTopic, const char* pcPayload, bool boRetained = false);
    void publish(const char* pcTopic, float fValue, bool boRetained = false);
    void publish(const char* pcTopic, int iValue, bool boRetained = false);

    void subscribe(const char* pcTopic, uint8_t ui8Qos = 0);
    void unsubscribe(const char* pcTopic);

    // Statusabfrage
    bool isConnected() const { return m_boMqttConnected; }

private:
    struct TopicSubscription {
        String strTopic;
        uint8_t ui8Qos;
    };

    AsyncMqttClient m_client;

    const char* m_pcBrokerHost = nullptr;
    uint16_t m_ui16BrokerPort = 1883;
    const char* m_pcClientId = nullptr;
    const char* m_pcUser = nullptr;
    const char* m_pcPassword = nullptr;

    bool m_boStarted = false;
    bool m_boMqttConnected = false;
    unsigned long m_ulLastReconnectAttempt = 0;

    std::vector<TopicSubscription> m_vecSubscriptions;
    void (*m_pOnMessage)(const String&, const String&) = nullptr;

    void handleMqttConnect(bool boSessionPresent);
    void handleMqttDisconnect(AsyncMqttClientDisconnectReason reason);
};

} // namespace nspMiniCtrlBox
