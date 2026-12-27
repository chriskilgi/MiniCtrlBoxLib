#include "MqttManager.h"

namespace nspMiniCtrlBox {

MqttManager::MqttManager(const char* ssid, const char* password, const char* host, uint16_t port)
    : wifiSsid(ssid), wifiPassword(password), brokerHost(host), brokerPort(port) {}

void MqttManager::setWifiCredentials(const char* ssid, const char* password) {
    wifiSsid = ssid;
    wifiPassword = password;
}

void MqttManager::setBroker(const char* host, uint16_t port) {
    brokerHost = host;
    brokerPort = port;
}

void MqttManager::setTxPower(wifi_power_t power) {
    txPower = power;
    if (wifiConnected) {
        WiFi.setTxPower(txPower); // Falls WLAN schon läuft, sofort übernehmen
    }
}

void MqttManager::begin() {
    setupWifi();
    setupMqtt();
}

void MqttManager::setupWifi() {
    WiFi.mode(WIFI_STA); // Explizit als WLAN-Client starten
    WiFi.setAutoReconnect(true);

    WiFi.onEvent([this](WiFiEvent_t event, WiFiEventInfo_t) {
        if (event == ARDUINO_EVENT_WIFI_STA_GOT_IP) {
            handleWifiConnect();
        }
        if (event == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
            handleWifiDisconnect();
        }
    });

    WiFi.begin(wifiSsid, wifiPassword);
    WiFi.setTxPower(txPower); // Muss direkt nach WiFi.begin() aufgerufen werden
}

void MqttManager::setupMqtt() {
    client.onConnect([this](bool sp) {
        handleMqttConnect(sp);
    });

    client.onDisconnect([this](AsyncMqttClientDisconnectReason reason) {
        handleMqttDisconnect(reason);
    });

    client.onMessage([this](char* acTopic, char* acPayload,
                            AsyncMqttClientMessageProperties,
                            size_t len, size_t, size_t) {
        String strTopic = String(acTopic);

        String strPayLoad;
        strPayLoad.reserve(len);
        for (size_t i = 0; i < len; i++) {
            strPayLoad += acPayload[i];
        }

        if (onMessage) {
            onMessage(strTopic, strPayLoad);
        }
    });

    client.setServer(brokerHost, brokerPort);
}

void MqttManager::loop() {
    // Automatischer Reconnect alle 5 Sekunden, falls WLAN steht, aber MQTT getrennt wurde
    static unsigned long lastReconnectAttempt = 0;
    if (wifiConnected && !mqttConnected) {
        if (millis() - lastReconnectAttempt > 5000) {
            lastReconnectAttempt = millis();
            client.connect();
        }
    }
}

void MqttManager::publish(const char* topic, const char* payload) {
    if (mqttConnected) {
        client.publish(topic, 0, false, payload);
    }
}

void MqttManager::publish(const char* topic, float value) {
    char buf[32];
    snprintf(buf, sizeof(buf), "%.1f", value);
    publish(topic, buf);
}

void MqttManager::publish(const char* topic, int value) {
    char buf[32];
    snprintf(buf, sizeof(buf), "%d", value);
    publish(topic, buf);
}

void MqttManager::handleWifiConnect() {
    wifiConnected = true;
    client.connect();
}

void MqttManager::handleWifiDisconnect() {
    wifiConnected = false;
    mqttConnected = false;
}

void MqttManager::handleMqttConnect(bool) {
    mqttConnected = true;
    client.subscribe("MiniCtrlBox/Command/#", 0);
}

void MqttManager::handleMqttDisconnect(AsyncMqttClientDisconnectReason) {
    mqttConnected = false;
}

void MqttManager::subscribe(const char* topic, uint8_t qos) {
    if (mqttConnected) {
        client.subscribe(topic, qos);
    }
}

void MqttManager::setMessageHandler(std::function<void(const String&, const String&)> handler) {
    onMessage = handler;
}

} // namespace nspMiniCtrlBox
