/*
 * AnalogReadSerial - A2 (PC4) の電圧を読み取って Serial に表示します。
 *
 * ADC は 10bit (0..1023)、基準電圧は VDD です。
 * アナログ入力: A0=PA2 A1=PA1 A2=PC4 A3=PD2 A4=PD3 A5=PD5 A6=PD6 A7=PD4
 */
void setup()
{
    Serial.begin(115200);
}

void loop()
{
    int value = analogRead(A2);
    Serial.print("A2 = ");
    Serial.print(value);
    Serial.print("  (");
    Serial.print(value * 100L / 1023);
    Serial.println("% of VDD)");
    delay(500);
}
