/*
 * SPILoopback - MOSI(PC6) と MISO(PC7) をジャンパでつないで送受信を確認します。
 * Serial: TX=PD5, 115200 bps
 */
#include <SPI.h>

void setup()
{
    Serial.begin(115200);
    SPI.begin();
}

void loop()
{
    SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
    uint8_t sent = (uint8_t)random(256);
    uint8_t got = SPI.transfer(sent);
    SPI.endTransaction();

    Serial.print("sent 0x");
    Serial.print(sent, HEX);
    Serial.print(" / received 0x");
    Serial.print(got, HEX);
    Serial.println(sent == got ? "  OK" : "  NG (MOSI-MISO を接続してください)");
    delay(1000);
}
