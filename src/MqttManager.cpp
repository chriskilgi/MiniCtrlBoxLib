#include "MqttManager.h"

namespace nspMiniCtrlBox {

CMqttManager::CMqttManager(const char* ssid, const char* password, const char* host, uint16_t port)
    : wifiSsid(ssid), wifiPassword(password), brokerHost(host), brokerPort(port) {}

void CMqttManager::setWifiCredentials(const char* ssid, const char* password) {
    wifiSsid = ssid;
    wifiPassword = password;
}

void CMqttManager::setBroker(const char* host, uint16_t port) {
    brokerHost = host;
    brokerPort = port;
}

void CMqttManager::setTxPower(wifi_power_t power) {
    txPower = power;
    if (wifiConnected) {
        WiFi.setTxPower(txPower); // Falls WLAN schon läuft, sofort übernehmen
    }
}

void CMqttManager::setClientId(const char* clientId) {
    customClientId = clientId;
}

void CMqttManager::begin() {
    setupWifi();
    setupMqtt();
}

void CMqttManager::setupWifi() {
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

void CMqttManager::setupMqtt() {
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

    if (customClientId != nullptr) {
        client.setClientId(customClientId);
    }

}

void CMqttManager::loop() {
    // Automatischer Reconnect alle 5 Sekunden, falls WLAN steht, aber MQTT getrennt wurde
    static unsigned long lastReconnectAttempt = 0;
    if (wifiConnected && !mqttConnected) {
        if (millis() - lastReconnectAttempt > 5000) {
            lastReconnectAttempt = millis();
            client.connect();
        }
    }
}

void CMqttManager::publish(const char* topic, const char* payload) {
    if (mqttConnected) {
        client.publish(topic, 0, false, payload);
    }
}

void CMqttManager::publish(const char* topic, float value) {
    char buf[32];
    snprintf(buf, sizeof(buf), "%.1f", value);
    publish(topic, buf);
}

void CMqttManager::publish(const char* topic, int value) {
    char buf[32];
    snprintf(buf, sizeof(buf), "%d", value);
    publish(topic, buf);
}

void CMqttManager::handleWifiConnect() {
    wifiConnected = true;
    client.connect();
}

void CMqttManager::handleWifiDisconnect() {
    wifiConnected = false;
    mqttConnected = false;
}

void CMqttManager::handleMqttConnect(bool) {
    mqttConnected = true;
    // Alle über subscribe() registrierten Topics (neu) abonnieren
    for (const auto& sub : subscriptions) {
        client.subscribe(sub.topic.c_str(), sub.qos);
    }
}

void CMqttManager::handleMqttDisconnect(AsyncMqttClientDisconnectReason) {
    mqttConnected = false;
}

void CMqttManager::subscribe(const char* topic, uint8_t qos) {
    String strTopic(topic);

    // Prüfen, ob Topic bereits gespeichert ist (ggf. QoS aktualisieren)
    bool found = false;
    for (auto& sub : subscriptions) {
        if (sub.topic == strTopic) {
            sub.qos = qos;
            found = true;
            break;
        }
    }
    if (!found) {
        subscriptions.push_back({strTopic, qos});
    }

    // Falls Verbindung bereits steht, sofort zusätzlich abonnieren
    if (mqttConnected) {
        client.subscribe(topic, qos);
    }
}

void CMqttManager::unsubscribe(const char* topic) {
    String strTopic(topic);
    for (auto it = subscriptions.begin(); it != subscriptions.end(); ++it) {
        if (it->topic == strTopic) {
            subscriptions.erase(it);
            break;
        }
    }

    if (mqttConnected) {
        client.unsubscribe(topic);
    }
}

void CMqttManager::setMessageHandler(std::function<void(const String&, const String&)> handler) {
    onMessage = handler;
}

} // namespace nspMiniCtrlBox
