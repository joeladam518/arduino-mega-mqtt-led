// config_example.h: template for your local settings.
//
// Copy this file to arduino_mega_mqtt_led/config.h and fill in your values.
// config.h is gitignored so your credentials stay local.

#pragma once

// Ethernet MAC address (must be unique on your LAN; check the sticker on your shield)
#define ETH_MAC { 0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0xED }

// Static IP fallback if DHCP fails
#define ETH_STATIC_IP      192, 168, 1, 177
#define ETH_STATIC_DNS     192, 168, 1, 1
#define ETH_STATIC_GATEWAY 192, 168, 1, 1
#define ETH_STATIC_SUBNET  255, 255, 255, 0

// MQTT broker
#define MQTT_BROKER "192.168.1.10"
#define MQTT_PORT   1883
#define MQTT_USER   "" // Leave empty if your broker does not require a login
#define MQTT_PASS   ""

// Device identity
#define DEVICE_ID   "mega_rgb"  // Letters, numbers, and underscores; must be unique on your broker
#define DEVICE_NAME "Mega RGB"  // Display name in Home Assistant
#define TOPIC_BASE  "mega_rgb"  // Prefix for every MQTT topic

// Hardware pins (Arduino Mega 2560)
#define RED_PIN   5   // PWM
#define GREEN_PIN 7   // PWM
#define BLUE_PIN  6   // PWM
#define POWER_PIN 30  // Digital output

// Duration of one full rainbow colorloop cycle in milliseconds
#define LOOP_CYCLE_MS 30000UL
