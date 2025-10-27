import serial
import pandas as pd
from datetime import datetime

# Serial port parameters
serial_port = 'COM5'  # Change this to your serial port
baud_rate = 9600  # Match this with your Arduino's baud rate

# Connect to serial port
ser = serial.Serial(serial_port, baud_rate)

# Prepare to store the data
data = []  # List to hold the data

try:
    print("Started reading from serial port. Press Ctrl+C to stop.")
    while True:
        line = ser.readline().decode('utf-8').strip()
        
        # Update parsing to match new output format
        if line.startswith("Set Point:"):
            parts = line.split(',')
            set_point = parts[0].split(': ')[1].replace(' cm', '').strip()
            distance = parts[1].split(': ')[1].replace(' cm', '').strip()
            output = parts[2].split(': ')[1].strip()
            
            data.append((datetime.now(), set_point, distance, output))

except KeyboardInterrupt:
    print("
Stopped by user. Saving data...")
    ser.close()

    # Update DataFrame to include set point
    df = pd.DataFrame(data, columns=['Timestamp', 'Set Point', 'Distance', 'Output'])
    excel_filename = 'output_data.xlsx'
    df.to_excel(excel_filename, index=False)
    print(f"Data successfully saved to {excel_filename}")
