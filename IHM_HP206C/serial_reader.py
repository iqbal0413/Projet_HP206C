import serial
import threading

class SerialReader(threading.Thread):
    def __init__(self, port, baudrate, callback):
        super().__init__(daemon=True)
        self.port     = port
        self.baudrate = baudrate
        self.callback = callback
        self.running  = False
        self.ser      = None

    def run(self):
        try:
            self.ser = serial.Serial(self.port, self.baudrate, timeout=2)
            self.running = True
            while self.running:
                line = self.ser.readline().decode("utf-8", errors="ignore").strip()
                if line.startswith("P:"):
                    data = self.parse(line)
                    if data:
                        self.callback(data)
        except Exception as e:
            self.callback({"error": str(e)})

    def parse(self, line):
        try:
            parts = line.split(",")
            p = float(parts[0].split(":")[1])
            t = float(parts[1].split(":")[1])
            a = float(parts[2].split(":")[1])
            return {"pression": p, "temperature": t, "altitude": a}
        except:
            return None

    def stop(self):
        self.running = False
        if self.ser and self.ser.is_open:
            self.ser.close()