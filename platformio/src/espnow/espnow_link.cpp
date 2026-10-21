#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

#include "config.h"
#include "espnow_link.h"

const uint8_t ESPNOW_BROADCAST_ADDR[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

bool espnow_link_begin(void)
{
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();
    // Receivers must stay awake to catch broadcasts.
    esp_wifi_set_ps(WIFI_PS_NONE);
    esp_wifi_set_channel(ESPNOW_CHANNEL, WIFI_SECOND_CHAN_NONE);

    if (esp_now_init() != ESP_OK)
    {
        Serial.println("# ESP-NOW init failed");
        return false;
    }

    esp_now_peer_info_t peer = {};
    memcpy(peer.peer_addr, ESPNOW_BROADCAST_ADDR, sizeof(ESPNOW_BROADCAST_ADDR));
    peer.channel = ESPNOW_CHANNEL;
    peer.ifidx = WIFI_IF_STA;
    peer.encrypt = false;

    if (esp_now_add_peer(&peer) != ESP_OK)
    {
        Serial.println("# ESP-NOW add peer failed");
        return false;
    }

    Serial.printf("# ESP-NOW up on channel %d, MAC %s\r\n", ESPNOW_CHANNEL, WiFi.macAddress().c_str());
    return true;
}
