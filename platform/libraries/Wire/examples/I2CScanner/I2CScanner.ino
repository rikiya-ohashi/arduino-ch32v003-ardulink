/*
 * I2CScanner - I2C バス上のデバイスを探して Serial に表示します。
 *
 * 配線: SDA=PC1, SCL=PC2 (それぞれ 4.7kΩ 程度で VDD にプルアップ)
 * Serial: TX=PD5 (USB-シリアル変換器の RX へ), 115200 bps
 */
#include <Wire.h>

void setup()
{
    Serial.begin(115200);
    Wire.begin();
}

void loop()
{
    uint8_t found = 0;
    Serial.println("Scanning...");
    for (uint8_t addr = 1; addr < 127; addr++) {
        Wire.beginTransmission(addr);
        uint8_t err = Wire.endTransmission();
        if (err == 0) {
            Serial.print("  found 0x");
            if (addr < 16) Serial.print('0');
            Serial.println(addr, HEX);
            found++;
        }
    }
    Serial.print(found);
    Serial.println(" device(s)");
    delay(3000);
}
