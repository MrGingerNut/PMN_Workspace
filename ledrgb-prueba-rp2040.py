# from machine import Pin
# from neopixel import NeoPixel
# from utime import sleep_ms

# # Prueba estos pines uno por uno (los más probables en la DualMCU)
# pines_a_probar = [23, 22, 24, 16, 17, 18, 19, 20, 21, 25]

# for pin_num in pines_a_probar:
#     print("Probando GPIO", pin_num)
#     try:
#         np = neopixel.NeoPixel(Pin(pin_num), 1)
#         np[0] = (255, 255, 255)  # Rojo
#         np.write()
#         sleep_ms(500)       # 3 segundos para que lo veas
#         np[0] = (0, 0, 0)    # Apagado
#         np.write()
#         sleep_ms(200)
#     except Exception as e:
#         print("  Error en GPIO", pin_num, ":", e)

# print("Fin de la prueba")

import time

from machine import Pin, UART, PWM
import neopixel
from utime import sleep_ms

# 1. ENCENDER LA ALIMENTACIÓN DEL LED
# Según el ejemplo, el pin 17 da energía al WS2812B
neopPWR = Pin(17, Pin.OUT)
neopPWR.value(1)

# pwm = PWM(neopPWR)
# pwm.freq(1000)  # Ajusta la frecuencia según sea necesario
# duty = 1
# direction = 1  # 1 para aumentar, -1 para disminuir
# for _ in range(8 * 256):
#     duty += direction 
#     if duty > 255:
#         duty = 255
#         direction = -1
#     elif duty < 0:
#         duty = 0
#         direction = 1
#     pwm.duty_u16(duty * duty)
#     sleep_ms(10)

# PIN_DATOS = 17  # <--- Prueba cambiando este número si no funciona
# num_leds = 1
np = neopixel.NeoPixel(Pin(16), 1)

# 3. CONFIGURAR UART (Opcional, del ejemplo original)
# ESP32 = UART(0, 115200) 
# print("DualMCU WS2812B Neopixel Example - Iniciado")

# def set_color(r, g, b, brightness=0.1):
#     """r,g,b = 0..255, brightness = 0..1"""
#     np[0] = (int(r * brightness * 255), int(g * brightness * 255), int(b * brightness * 255))
#     np.write()
#     sleep_ms(500)
    
def wheel(pos):
    if pos < 85:
        return (255 - pos * 3, pos * 3, 0)
    elif pos < 170:
        pos -= 85
        return (0, 255 - pos * 3, pos * 3)
    else:
        pos -= 170
        return (pos * 3, 0, 255 - pos * 3)
    
# 4. BUCLE DE COLORES
while True:
# set_color(0, 0, 1)    # Azul
# set_color(0, 1, 0)    # Verde
# set_color(0, 1, 1)    # Cian
# set_color(1, 0, 0)    # Rojo
# set_color(1, 0, 1)    # Magenta
# set_color(1, 1, 0)    # Amarillo
# set_color(1, 1, 1)    # Blanco
    for i in range(256):
        np[0] = wheel(i)
        np.write()
        sleep_ms(20)