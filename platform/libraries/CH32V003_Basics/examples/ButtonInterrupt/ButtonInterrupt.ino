/*
 * ButtonInterrupt - PC3 のボタン (GND へ接続) を押すたびに LED を反転します。
 *
 * EXTI はライン番号 = ピン番号 (0..7)。同じ番号のピンは同時に 1 つしか使えません
 * (例: PC3 と PD3 は同時不可)。digitalPinToInterrupt(pin) はピン番号をそのまま返します。
 */
const uint8_t BUTTON_PIN = PC3;
const uint8_t LED_PIN = LED_BUILTIN;

volatile bool pressed = false;

void onButton()
{
    pressed = true;
}

void setup()
{
    pinMode(LED_PIN, OUTPUT);
    pinMode(BUTTON_PIN, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(BUTTON_PIN), onButton, FALLING);
}

void loop()
{
    if (pressed) {
        delay(20);              /* 簡易チャタリング対策 */
        pressed = false;
        digitalToggle(LED_PIN);
    }
}
