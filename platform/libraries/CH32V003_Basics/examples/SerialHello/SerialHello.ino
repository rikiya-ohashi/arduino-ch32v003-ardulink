/*
 * SerialHello - USART1 (TX=PD5, RX=PD6) に 1 秒ごとにメッセージを送ります。
 *
 * 表示には USB-シリアル変換器 (3.3V/5V) が必要です:
 *   変換器 RX ← PD5 (TX),  変換器 TX → PD6 (RX),  GND 共通
 * ※ Ardulink を書き込んだ Uno/Nano のポートでは CH32V003 のシリアル出力は見えません。
 *
 * 受信した文字はそのままエコーバックします。
 */
void setup()
{
    Serial.begin(115200);
    Serial.println("Hello from CH32V003!");
}

void loop()
{
    static unsigned long last = 0;
    if (millis() - last >= 1000) {
        last = millis();
        Serial.print("uptime: ");
        Serial.print(last / 1000);
        Serial.println(" s");
    }

    while (Serial.available()) {
        Serial.write(Serial.read());
    }
}
