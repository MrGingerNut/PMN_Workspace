# LED RGB con PWM en ESP32

from machine import Pin, PWM
from utime import sleep_ms

# LED RGB L5 = ánodo común (se enciende con LOW)
# Ajusta los pines según tu revisión de la placa
led_r = Pin(25, Pin.OUT)  # 1 = apagado (ánodo común)
led_g = Pin(26, Pin.OUT)
led_b = Pin(4, Pin.OUT)
# led_r.value(1)  # Apagado
# led_g.value(1)  # Apagado
# led_b.value(1)  # Apagado

pwm_percent = 20
pwm_value = int(65535 * pwm_percent / 100)

def set_color(r, g, b):
    # r,g,b = 0..1 (1 = encendido)
    led_r.value(0 if r else 1)
    led_g.value(0 if g else 1)
    led_b.value(0 if b else 1)
    
def set_color_pwm(r, g, b):
    # r,g,b = 0..1 (1 = encendido)
    pwm_r = PWM(led_r, freq=1000, duty_u16=(65535 - r * pwm_value))
    pwm_g = PWM(led_g, freq=1000, duty_u16=(65535 - g * pwm_value))
    pwm_b = PWM(led_b, freq=1000, duty_u16=(65535 - b * pwm_value))

def blink_color_pwm():
    set_color_pwm(0, 0, 1)  # Azul
    sleep_ms(500)
    set_color_pwm(0, 1, 0)  # Verde
    sleep_ms(500)
    set_color_pwm(0, 1, 1)  # verde + azul = Cian
    sleep_ms(500)
    set_color_pwm(1, 0, 0)  # Rojo
    sleep_ms(500)
    set_color_pwm(1, 0, 1)  # azul + rojo = Magenta
    sleep_ms(500)
    set_color_pwm(1, 1, 0)  # rojo + verde = Amarillo
    sleep_ms(500)
    set_color_pwm(1, 1, 1)  # Blanco
    sleep_ms(500)
    set_color_pwm(0, 0, 0)  # Apagado
    sleep_ms(500)
    
while True:
    blink_color_pwm()