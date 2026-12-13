import numpy as np
import pandas as pd
import requests
from sklearn.ensemble import RandomForestClassifier
from sklearn.model_selection import train_test_split
from sklearn.metrics import accuracy_score

# 1. Synthetic Maritime Weather Dataset (Matches ESP32 Sensor Inputs)
# Features: [Temperature (°C), Humidity (%), Rain (0=No, 1=Yes), Radiation Raw (0-4095)]
# Labels: 0 = Safe to Sail, 1 = Caution (Monitor Closely), 2 = Danger (Return to Shore)
np.random.seed(42)
n_samples = 600

temp = np.random.uniform(20, 42, n_samples)
humidity = np.random.uniform(45, 98, n_samples)
rain = np.random.choice([0, 1], size=n_samples, p=[0.65, 0.35])
radiation = np.random.uniform(300, 3500, n_samples)

labels = []
for t, h, r, rad in zip(temp, humidity, rain, radiation):
    if (r == 1 and h > 85) or rad > 2500 or t > 39:
        labels.append(2)  # Danger
    elif r == 1 or h > 80 or rad > 1800 or t > 35:
        labels.append(1)  # Caution
    else:
        labels.append(0)  # Safe

df = pd.DataFrame({
    "temperature": temp,
    "humidity": humidity,
    "rain": rain,
    "radiation": radiation,
    "safety_status": labels
})

# 2. Train Random Forest Classifier
X = df[["temperature", "humidity", "rain", "radiation"]]
y = df["safety_status"]

X_train, X_test, y_train, y_test = train_test_split(X, y, test_size=0.2, random_state=42)
model = RandomForestClassifier(n_estimators=100, random_state=42)
model.fit(X_train, y_train)

print(f"Model Validation Accuracy: {accuracy_score(y_test, model.predict(X_test)) * 100:.2f}%\n")

STATUS_MAP = {
    0: "SAFE - Normal sea & weather conditions.",
    1: "CAUTION - Elevated humidity/rain/radiation. Stay alert.",
    2: "DANGER - Severe weather/hazard detected! Return to shore immediately."
}

def predict_weather_safety(temperature: float, humidity: float, rain_detected: int, rad_raw: float) -> str:
    sample = pd.DataFrame([{
        "temperature": temperature,
        "humidity": humidity,
        "rain": rain_detected,
        "radiation": rad_raw
    }])
    pred = model.predict(sample)[0]
    return STATUS_MAP[pred]

# 3. Optional: Fetch Live Sensor Data from ThingSpeak Cloud
def fetch_from_thingspeak(channel_id: str, read_api_key: str):
    url = f"https://api.thingspeak.com/channels/{channel_id}/feeds/last.json?api_key={read_api_key}"
    response = requests.get(url, timeout=10).json()
    t = float(response["field1"])
    h = float(response["field2"])
    r = int(float(response["field3"]))
    rad = float(response["field4"])
    print(f"Live ThingSpeak Reading -> Temp: {t}°C, Hum: {h}%, Rain: {r}, Rad: {rad}")
    print("Alert Status:", predict_weather_safety(t, h, r, rad))

if __name__ == "__main__":
    # Sample test predictions matching ESP32 sensor outputs
    print("Test 1 (Clear day):", predict_weather_safety(28.5, 65.0, 0, 850))
    print("Test 2 (Light rain):", predict_weather_safety(26.0, 82.0, 1, 1100))
    print("Test 3 (Storm + high humidity):", predict_weather_safety(24.5, 92.0, 1, 2600))

    # Uncomment below with your ThingSpeak credentials to run live predictions:
    # fetch_from_thingspeak("YOUR_CHANNEL_ID", "YOUR_READ_API_KEY")