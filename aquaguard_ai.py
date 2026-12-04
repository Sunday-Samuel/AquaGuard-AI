import serial
import json
import requests
from datetime import datetime

PORT = 'COM5'  # my arduino port
BAUD = 9600
OLLAMA_URL = 'http://localhost:11434/api/generate'
MODEL = 'gemma:2b'
OUTPUT_FILE = 'aquaguard_data.json'

def analyze_with_gemma(data):
    temp = data.get('temperature_c', 0)
    level = data.get('water_level_cm', 0)
    percentage = data.get('tank_percentage', 0)
    do = data.get('estimated_do', 0)
    pump = data.get('pump_running', False)
    alarm = data.get('alarm', 'NONE')
    
    prompt = f"""FISH POND STATUS:
Temperature: {temp}C (safe range: 25-31C)
Water Level: {level}cm ({percentage}% full; critical below 92cm)
Oxygen: {do}mg/L (safe: above 5mg/L)
Pump: {'RUNNING' if pump else 'OFF'}
Alert: {alarm}

Give ONE short, practical recommendation for the fish farmer:"""
    
    try:
        response = requests.post(OLLAMA_URL, json={
            'model': MODEL,
            'prompt': prompt,
            'stream': False,
            'keep_alive':'10m',            'options': {'temperature': 0.2, 'num_predict': 31}
        }, timeout=120)
        
        if response.ok:
            return response.json()['response'].strip()
        return "Gemma error"
    except Exception as e:
        return f"Error: {str(e)}"

def main():
    print("=" * 60)
    print("   AquaGuard AI - Live System Starting")
    print("=" * 60)
    
    try:
        ser = serial.Serial(PORT, BAUD, timeout=1)
        print(f"Connected to Arduino on {PORT}")
        print("Now open dashboard.html in your browser!\n")
        
        while True:
            try:
                line = ser.readline().decode('utf-8', errors='ignore').strip()
                
                if line.startswith('{') and line.endswith('}'):
                    sensor_data = json.loads(line)
                    
                    print(f"[{datetime.now().strftime('%H:%M:%S')}] Reading: Temp={sensor_data.get('temperature_c')}C, Level={sensor_data.get('water_level_cm')}cm")
                    
                    advice = analyze_with_gemma(sensor_data)
                    print(f"AI Advice: {advice[:80]}...\n")
                    
                    output_data = {
                        'timestamp': datetime.now().strftime('%Y-%m-%d %H:%M:%S'),
                        'temperature': sensor_data.get('temperature_c'),
                        'waterLevel': sensor_data.get('water_level_cm'),
                        'percentage': sensor_data.get('tank_percentage'),
                        'dissolvedOxygen': sensor_data.get('estimated_do'),
                        'pumpStatus': sensor_data.get('pump_running'),
                        'alarm': sensor_data.get('alarm'),
                        'advice': advice
                    }
                    
                    with open(OUTPUT_FILE, 'w') as f:
                        json.dump(output_data, f)
                    
            except json.JSONDecodeError:
                pass
            except Exception as e:
                print(f"Error: {e}")
    
    except serial.SerialException:
        print(f"ERROR: Cannot connect to {PORT}")
    except KeyboardInterrupt:
        print("\nShutting down...")
        ser.close()

if __name__ == '__main__':
    main()