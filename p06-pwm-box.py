# ## ##################################################################
# ap.py
#
# Author: Mauricio Matamoros
# Date:   2023.09.01
#
# MWE of a (very) simple web server
#
# ## ##################################################################

import esp32
import network
import utime
import usocket
from machine import Pin
from machine import PWM

SSID = 'ESP32-WiFi'
PASS = '12345678'

ERRHDR = 'HTTP/1.1 {0} {1}\r\nServer: ESP32\r\nContent-Length: {2}\r\n'
ERRHDR+= 'Connection: Close\r\nContent-Type: text/html; charset=iso-8859-1\r\n\r\n'
ERRHDR+= '<!DOCTYPE HTML PUBLIC "-//IETF//DTD HTML 2.0//EN">\r\n'
ERRHDR+= '<html><head><title>{0} {1}</title></head>'
ERRHDR+= '<body><h1>{1}</h1></body></html>'
ERR404 = ERRHDR.format(404, 'Not Found', '{0}')
ERR404 = ERR404.format(len(ERR404) + 3)
ERR500 = ERRHDR.format(500, 'Internal Server Error', '{0}')
ERR500 = ERR500.format(len(ERR500) + 3)


nic     = None
uart    = None
s_web   = None

led = Pin(4, Pin.OUT)
led.value(0)
pwm_percent = 0

def setup_wifi():
    global nic
    nic = network.WLAN(network.AP_IF)
    nic.active(False)
    nic.config(
        ssid=SSID,
        security=network.AUTH_WPA2_PSK,
        password=PASS
    )
    nic.active(True)
    nic.ifconfig(('192.168.1.1', '255.255.255.0', '192.168.1.1', '192.168.1.1'))
    network.hostname('ESP32')
# end def


def setup_sockets():
    global s_web
    while not nic.active():
        utime.sleep(0.25)
    print('AP initialized successfully')
    s_web  = usocket.socket(usocket.AF_INET, usocket.SOCK_STREAM)
    ip  = nic.ifconfig()[0]
    s_web.bind((ip, 80))
    s_web.listen()
    print(f'Listening on {ip}:80')
# end def


def serve_web():
    cnn, addr = s_web.accept()
    print(f'Client connected from { str(addr) }')
    request = cnn.recv(1024).decode('utf-8')
    print(f'Request: { request.split("\r")[0] }')
    try:
        command = get_command_from_request(request)
        file = get_file_from_request(request)
        print('File is', file)
        payload = get_payload(file)
        print('Payload is', payload)
        if not payload:
            cnn.send( ERR404 )
        else:
            if file == '/p06-index-box.html':
                    tempF = esp32.raw_temperature() 
                    tempC = (esp32.raw_temperature() - 32) * 5 / 9
                    payload = payload.format(tempF, tempC, pwm_percent)
            cnn.send( payload )
    except Exception as e:
        import sys
        sys.print_exception(e)
        cnn.send( ERR500 )
    cnn.close()
# end def
                            

def get_file_from_request(request):
    if not request.startswith('GET /'):
        return None
    file = request.split(' ', 3)[1]
    if file in ['/', '/p06-index-box.html'] or file.startswith('/?led='):
        file = '/p06-index-box.html'
    return file
# end def

def get_command_from_request(request):
    global pwm_percent
    if not request.startswith('GET /'):
        return None
    command = request.split(' ', 3)[1]
    if 'led=' in command:
        valor = command.split('led=')[1]
        print('Valor is', valor)
        
        pwm_percent = float(valor) * 100
        pwm_value = int(65535 - 65535 * pwm_percent / 100)
        pwm = PWM(led, freq=1000, duty_u16=pwm_value)
# end def

def get_payload(file):
    try:
        with open(file, 'r') as f:
            payload = f.read()
        return payload
    except:
        return None
# end def


def main():
    nic = setup_wifi()
    setup_sockets()
    while True:
        serve_web()
# end def


if __name__ == '__main__':
    try:
        main()
    except Exception as e:
        print('--- Caught Exception ---')
        import sys
        sys.print_exception(e)
        print('----------------------------')



