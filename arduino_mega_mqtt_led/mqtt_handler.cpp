// mqtt_handler.cpp: Ethernet and ArduinoMqttClient integration.
//
// Uses ArduinoMqttClient's sized streaming API so Home Assistant device discovery
// streams directly from PROGMEM to the Ethernet chip without a large SRAM TX buffer.
// Reconnects are non-blocking so RGB fades and colorloop keep running if the broker drops.

#include "config.h"
#include "mqtt_handler.h"

#include <Arduino.h>
#include <SPI.h>
#include <Ethernet.h>
#include <ArduinoMqttClient.h>
#include <string.h>

#include "commands.h"
#include "discovery.h"
#include "topics.h"

#define QOS_AT_MOST_ONCE  0
#define QOS_AT_LEAST_ONCE 1

#define MQTT_KEEPALIVE_MS          30000UL
#define MQTT_CONNECT_TIMEOUT_MS    2000UL
#define MQTT_RECONNECT_INTERVAL_MS 5000UL
#define DHCP_TIMEOUT_MS            5000UL
#define DHCP_RESPONSE_TIMEOUT_MS   1000UL

static const char PAYLOAD_ONLINE[] = "online";
static const char PAYLOAD_OFFLINE[] = "offline";

static EthernetClient ethClient;
static MqttClient mqttClient(ethClient);

static LightCommandHandlerFn lightHandler = NULL;
static PowerCommandHandlerFn powerHandler = NULL;

static bool useDhcp = false;
static bool ethernetReady = false;
static bool wasConnected = false;
static bool statusDirty = false;
static bool announcementPending = false;
static uint32_t lastReconnectAttemptMs = 0;

static bool writeToMqtt(const char *data, size_t length, void *context)
{
    MqttClient *client = (MqttClient *)context;
    return client->write((const uint8_t *)data, length) == length;
}

static void drainPayload(void)
{
    while (mqttClient.available()) {
        mqttClient.read();
    }
}

static void onMqttMessage(int messageSize)
{
    String topic = mqttClient.messageTopic();
    const char *topicStr = topic.c_str();
    size_t topicLen = topic.length();

    if (messageSize < 0 || (size_t)messageSize > COMMAND_PAYLOAD_MAX) {
        Serial.print(F("MQTT: ignoring oversized payload on "));
        Serial.println(topic);
        drainPayload();
        return;
    }

    char payload[COMMAND_PAYLOAD_MAX];
    size_t bytesRead = 0;
    if (messageSize > 0) {
        int n = mqttClient.read((uint8_t *)payload, (size_t)messageSize);
        if (n > 0) {
            bytesRead = (size_t)n;
        }
    }
    drainPayload();

    if (bytesRead != (size_t)messageSize) {
        Serial.println(F("MQTT: ignoring truncated payload"));
        return;
    }

    if (topicEquals(TOPIC_LIGHT_SET, topicStr, topicLen)) {
        LightCommand_t command = {};
        if (!parseLightCommand(payload, bytesRead, &command)) {
            Serial.println(F("MQTT: ignoring invalid light command"));
            return;
        }
        if (lightHandler != NULL) {
            lightHandler(command, millis());
        }
        return;
    }

    if (topicEquals(TOPIC_POWER_SET, topicStr, topicLen)) {
        bool powerOn = false;
        if (!parseOnOff(payload, bytesRead, &powerOn)) {
            Serial.println(F("MQTT: ignoring invalid power command"));
            return;
        }
        if (powerHandler != NULL) {
            powerHandler(powerOn);
        }
        return;
    }

    if (topicEquals(HA_STATUS_TOPIC, topicStr, topicLen)) {
        if (topicEquals(PAYLOAD_ONLINE, payload, bytesRead)) {
            announcementPending = true;
        }
        return;
    }
}

static void subscribeAll(void)
{
    mqttClient.subscribe(TOPIC_LIGHT_SET, QOS_AT_LEAST_ONCE);
    mqttClient.subscribe(TOPIC_POWER_SET, QOS_AT_LEAST_ONCE);
    mqttClient.subscribe(HA_STATUS_TOPIC, QOS_AT_LEAST_ONCE);
}

static void publishStatus(const LightStatus_t &status)
{
    char payload[STATUS_PAYLOAD_MAX];
    size_t len = serializeLightStatus(&status, payload, sizeof(payload));
    if (len > 0) {
        mqttClient.beginMessage(TOPIC_LIGHT_STATE, (unsigned long)len, true, QOS_AT_MOST_ONCE);
        mqttClient.write((const uint8_t *)payload, len);
        mqttClient.endMessage();
    } else {
        Serial.println(F("MQTT: status payload did not fit"));
    }

    const char *powerStr = status.power ? "ON" : "OFF";
    mqttClient.beginMessage(TOPIC_POWER_STATE, (unsigned long)strlen(powerStr), true, QOS_AT_MOST_ONCE);
    mqttClient.print(powerStr);
    mqttClient.endMessage();
}

static void publishAnnouncement(const LightStatus_t &status)
{
    mqttClient.beginMessage(
        TOPIC_AVAILABILITY,
        (unsigned long)(sizeof(PAYLOAD_ONLINE) - 1),
        true,
        QOS_AT_LEAST_ONCE
    );
    mqttClient.print(PAYLOAD_ONLINE);
    mqttClient.endMessage();

    size_t discoveryLen = measureDiscovery();
    mqttClient.beginMessage(
        HA_DISCOVERY_TOPIC,
        (unsigned long)discoveryLen,
        false,
        QOS_AT_LEAST_ONCE
    );
    writeDiscovery(writeToMqtt, &mqttClient);
    mqttClient.endMessage();

    publishStatus(status);
}

static void configureMqttClient(void)
{
    mqttClient.setId(DEVICE_ID);
    mqttClient.setKeepAliveInterval(MQTT_KEEPALIVE_MS);
    mqttClient.setConnectionTimeout(MQTT_CONNECT_TIMEOUT_MS);
    mqttClient.setCleanSession(true);

    if (MQTT_USER[0] != '\0') {
        mqttClient.setUsernamePassword(MQTT_USER, MQTT_PASS);
    }

    mqttClient.beginWill(
        TOPIC_AVAILABILITY,
        (unsigned long)(sizeof(PAYLOAD_OFFLINE) - 1),
        true,
        QOS_AT_LEAST_ONCE
    );
    mqttClient.print(PAYLOAD_OFFLINE);
    mqttClient.endWill();

    mqttClient.onMessage(onMqttMessage);
}

static void attemptReconnect(uint32_t nowMs)
{
    if (Ethernet.linkStatus() == LinkOFF) {
        return;
    }

    if (lastReconnectAttemptMs != 0 && (nowMs - lastReconnectAttemptMs) < MQTT_RECONNECT_INTERVAL_MS) {
        return;
    }
    lastReconnectAttemptMs = nowMs;

    Serial.print(F("MQTT: connecting to "));
    Serial.print(F(MQTT_BROKER));
    Serial.print(F(":"));
    Serial.println(MQTT_PORT);

    if (!mqttClient.connect(MQTT_BROKER, MQTT_PORT)) {
        Serial.print(F("MQTT: connect failed, error="));
        Serial.println(mqttClient.connectError());
        return;
    }

    Serial.println(F("MQTT: connected"));
    wasConnected = true;
    subscribeAll();
    announcementPending = true;
}

void mqttBegin(LightCommandHandlerFn onLight, PowerCommandHandlerFn onPower)
{
    lightHandler = onLight;
    powerHandler = onPower;

    byte mac[6] = ETH_MAC;
    Serial.println(F("ETH: starting DHCP..."));

    if (Ethernet.begin(mac, DHCP_TIMEOUT_MS, DHCP_RESPONSE_TIMEOUT_MS) != 0) {
        useDhcp = true;
    } else {
        if (Ethernet.hardwareStatus() == EthernetNoHardware) {
            Serial.println(F("ETH: Ethernet shield not detected"));
            ethernetReady = false;
            return;
        }

        Serial.println(F("ETH: DHCP failed, falling back to static IP"));
        IPAddress ip(ETH_STATIC_IP);
        IPAddress dns(ETH_STATIC_DNS);
        IPAddress gateway(ETH_STATIC_GATEWAY);
        IPAddress subnet(ETH_STATIC_SUBNET);
        Ethernet.begin(mac, ip, dns, gateway, subnet);
        useDhcp = false;
    }

    ethernetReady = true;
    Serial.print(F("ETH: IP address "));
    Serial.println(Ethernet.localIP());

    configureMqttClient();
}

void mqttLoop(const LightState &state, uint32_t nowMs)
{
    if (!ethernetReady) {
        return;
    }

    if (useDhcp) {
        Ethernet.maintain();
    }

    if (!mqttClient.connected()) {
        if (wasConnected) {
            Serial.println(F("MQTT: disconnected"));
            wasConnected = false;
        }
        attemptReconnect(nowMs);
        return;
    }

    mqttClient.poll();

    if (announcementPending) {
        announcementPending = false;
        statusDirty = false;
        publishAnnouncement(state.status());
    } else if (statusDirty) {
        statusDirty = false;
        publishStatus(state.status());
    }
}

void mqttMarkStatusDirty(void)
{
    statusDirty = true;
}
