/*
 * Blink - LED を 0.5 秒ごとに点滅させます。
 *
 * LED_BUILTIN の既定値: F4 = PD0, J4M6 = PC4
 * ボードの LED が別のピンなら、下の LED_PIN を書き換えてください (例: PD6, PC0)。
 */
#define LED_PIN LED_BUILTIN

void setup()
{
    pinMode(LED_PIN, OUTPUT);
}

void loop()
{
    digitalWrite(LED_PIN, HIGH);
    delay(500);
    digitalWrite(LED_PIN, LOW);
    delay(500);
}
