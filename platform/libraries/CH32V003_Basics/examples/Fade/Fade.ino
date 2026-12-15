/*
 * Fade - PWM で LED をゆっくり明滅させます。
 *
 * PWM 対応ピン: PD2 PA1 PC3 PC4 (TIM1) / PD4 PD3 PC0 (TIM2)
 * 既定: 8bit (0..255), 約 1 kHz。analogWriteResolution() / analogWriteFrequency() で変更可。
 */
const uint8_t PWM_PIN = PD4;

void setup()
{
}

void loop()
{
    for (int v = 0; v <= 255; v += 5) {
        analogWrite(PWM_PIN, v);
        delay(20);
    }
    for (int v = 255; v >= 0; v -= 5) {
        analogWrite(PWM_PIN, v);
        delay(20);
    }
}
