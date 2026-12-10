import json
import time
import serial
from widgets import WIDGETS

ser = serial.Serial()
ser.port = "/dev/cu.usbmodem5C930202571"
ser.baudrate = 115200
# ser.dtr = True
# ser.rts = True  # no auto-reset
ser.open()
ser.dtr = False
ser.rts = False
time.sleep(2)

last = {}  # last good data per widget, survives 429s
while True:
    for w in WIDGETS:
        try:
            last[w.TYPE] = w.fetch()
        except Exception as e:
            print("fetch failed:", e)
    payload = {"generated_at": time.time(),
               "widgets": [{"type": t, "data": d} for t, d in last.items()]}
    print("twin can you lock the fuck in")
    print(payload)
    print("================================================")
    # ser.write((json.dumps(payload) + "\n").encode())
    data = (json.dumps(payload) + "\n").encode()
    for i in range(0, len(data), 16):
        ser.write(data[i:i+16])
        ser.flush()
        time.sleep(0.01)
    time.sleep(1)
    print(ser.read(ser.in_waiting).decode(errors="ignore"))
    time.sleep(59)





# import serial, time
# ser = serial.Serial()
# ser.port = "/dev/cu.usbmodem5C930202571"; ser.baudrate = 115200
# ser.dtr = True; ser.rts = True   # both same = no reset, normal boot
# ser.open(); time.sleep(2)
# while True:
#     ser.write(b"a\n"); time.sleep(1)
#     print(ser.read(ser.in_waiting).decode(errors="ignore"))