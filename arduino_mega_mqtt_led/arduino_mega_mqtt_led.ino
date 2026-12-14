// arduino_mega_mqtt_led.ino: MQTT RGB LED and power switch controller for Arduino Mega 2560.
//
// Drives a PWM RGB LED strip (pins 5, 7, 6) and a digital power switch (pin 30) over
// Ethernet with Home Assistant MQTT device discovery, smooth non-blocking transitions,
// and a rainbow colorloop effect.

#include "config.h"

#include <Arduino.h>

#include "LightState.h"
#include "mqtt_handler.h"

static LightState lightState;
static RGB_t lastOutput = { 0, 0, 0 };
static bool outputInitialized = false;
static uint32_t lastFrameMs = 0;

static void writeRgbPins(RGB_t color)
{
    if (outputInitialized
        && color.r == lastOutput.r
        && color.g == lastOutput.g
        && color.b == lastOutput.b) {
        return;
    }

    analogWrite(RED_PIN, color.r);
    analogWrite(GREEN_PIN, color.g);
    analogWrite(BLUE_PIN, color.b);

    lastOutput = color;
    outputInitialized = true;
}

static void renderNow(uint32_t nowMs)
{
    writeRgbPins(lightState.render(nowMs));
    lastFrameMs = nowMs;
}

static void onLightCommand(const LightCommand_t &command, uint32_t nowMs)
{
    lightState.apply(command, nowMs);
    renderNow(nowMs);
    mqttMarkStatusDirty();
}

static void onPowerCommand(bool on)
{
    lightState.setPower(on);
    digitalWrite(POWER_PIN, on ? HIGH : LOW);
    mqttMarkStatusDirty();
}

void setup(void)
{
    // Initialize outputs off as early as possible
    pinMode(RED_PIN, OUTPUT);
    pinMode(GREEN_PIN, OUTPUT);
    pinMode(BLUE_PIN, OUTPUT);
    writeRgbPins({ 0, 0, 0 });

    pinMode(POWER_PIN, OUTPUT);
    digitalWrite(POWER_PIN, LOW);

    Serial.begin(115200);
    Serial.println(F("arduino-mega-mqtt-led starting"));

    mqttBegin(onLightCommand, onPowerCommand);
}

void loop(void)
{
    uint32_t nowMs = millis();

    mqttLoop(lightState, nowMs);

    if (lightState.isAnimating() && (nowMs - lastFrameMs) >= FRAME_MS) {
        renderNow(nowMs);
    }
}
