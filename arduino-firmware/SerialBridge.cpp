#include <Arduino.h>
#include "SerialBridge.h"

extern "C"
{

    void serial_bridge_begin(unsigned long baudrate)
    {
        Serial.begin(baudrate);
    }

    int serial_bridge_available(void)
    {
        return Serial.available();
    }

    int serial_bridge_read(void)
    {
        return Serial.read();
    }

    size_t serial_bridge_write(const char *data, size_t length)
    {
        return Serial.write(reinterpret_cast<const uint8_t *>(data),length);
    }

}
