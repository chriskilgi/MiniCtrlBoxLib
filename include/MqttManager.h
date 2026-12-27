#pragma once
#include <AsyncMqttClient.h>
#include <WiFi.h>
#include <functional>

namespace nspMiniCtrlBox {

class MqttManager {
public:
    // Standard-Konstruktor (Konfiguration danach über Setter)
    MqttManager() = default;

    // Optionaler Komfort-Konstruktor
    MqttManager(const char* ssid, const char* password, const char* host, uint16_t port = 1883);

    // Konfigurations-Methoden
    void setWifiCredentials(const char* ssid, const char* password);
    void setBroker(const char* host, uint16_t port = 1883);
    void setTxPower(wifi_power_t power); // NEU: Sendeleistung konfigurierbar machen

    void begin();
    void loop();

    void publish(const char* topic, const char* payload);
    void publish(const char* topic, float value);
    void publish(const char* topic, int value);

    void subscribe(const char* topic, uint8_t qos = 0);
    void setMessageHandler(std::function<void(const String&, const String&)> handler);

    // Statusabfragen für das Hauptprogramm / Display
    bool isWifiConnected() const { return wifiConnected; }
    bool isMqttConnected() const { return mqttConnected; }

private:
    AsyncMqttClient client;

    const char* wifiSsid = nullptr;
    const char* wifiPassword = nullptr;
    wifi_power_t txPower = WIFI_POWER_8_5dBm; // Standardmäßig auf stabilen C3-SuperMini-Wert gesetzt

    const char* brokerHost = nullptr;
    uint16_t brokerPort = 1883;

    bool wifiConnected = false;
    bool mqttConnected = false;

    std::function<void(const String&, const String&)> onMessage;

    void setupWifi();
    void setupMqtt();

    void handleWifiConnect();
    void handleWifiDisconnect();
    void handleMqttConnect(bool sessionPresent);
    void handleMqttDisconnect(AsyncMqttClientDisconnectReason reason);
};

} // namespace nspMiniCtrlBox
