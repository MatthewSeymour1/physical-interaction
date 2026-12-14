# ESP32-S3 Security Camera

A security camera built on the XIAO ESP32-S3 Sense. A PIR sensor (or a button, or the Blynk dashboard) triggers the camera to take a picture. The picture is uploaded to a PythonAnywhere website, and its URL is shown on a Blynk dashboard. The Blynk mobile app also sends an alert to the user's phone. The expansion board's OLED screen shows the status of the system.

This project is a security camera built using the ESP32-S3 microcontroller, an onboard camera, and the Seeed Studio expansion board. A PIR sensor detects movement, which triggers a buzzer, an LED, and the camera which takes a picture that is then uploaded to a PythonAnywhere website where they are hosted. 

The device connects to a Blynk dashboard which is used to remotely monitor the status of the system. The dashboard displays the hosted photos, and has a button that remotely triggers the device to take a picture, upload it, and display it on the dashboard. In addition to the dashboard in the browser, the Blynk mobile app is also used to send alerts to the user's phone when the device detects movement and uploads a photo. There is a dashboard on the app too which lets the user see the photo that was uploaded that caused the alert. 

The Seeed Studio expansion board's built-in OLED screen is used to convey the status of the system locally. The device connects over Wi-Fi so that it can upload the pictures to the PythonAnywhere website, as well as communicate with Blynk. 


## Hardware

| Item                       | Quantity | Notes                                                                                                      |
|----------------------------|----------|------------------------------------------------------------------------------------------------------------|
| XIAO ESP32-S3 Sense        | 1        | Microcontroller with onboard OV3660 camera and Wi-Fi                                                       |
| Seeed Studio XIAO Expansion Board | 1  | Used for the built-in OLED screen to display the status of the system, as well as the built-in buzzer which is triggered when a photo is taken |
| Button                     | 1        | Used to manually capture and upload a photo                                                               |
| LED                        | 1        | Used to emulate a camera flash when a photo is taken                                                       |
| 560Ω Resistor              | 1        | Connected to the LED                                                                                       |
| HW-416A PIR Sensor         | 1        | Used for detecting movement. Connected to 5V.                                                              |

### Pin Connections

![Fritzing diagram](CA3_Fritzing_Diagram.png)

| XIAO ESP32-S3 Sense Pin | Device                                      | Device Pin       |
|-------------------------|--------------------------------------------|------------------|
| GPIO 1                  | Button                                     |                  |
| GND                     | Button                                     |                  |
| GPIO 2                  | LED                                        | Anode/Long leg   |
| GND                     | LED                                        | Cathode/Short leg|
| GPIO 3                  | HW-416A PIR Sensor                         | OUT              |
| GND                     | HW-416A PIR Sensor                         | GND              |
| 5V                      | HW-416A PIR Sensor                         | VCC              |
| GPIO 4                  | Buzzer (Built-in on A3 on the expansion board) |              |
| GND                     | Buzzer (Built-in on A3 on the expansion board) |              |
| GPIO 5                  | OLED Display (Built-in on the expansion board) | SDA          |
| GPIO 6                  | OLED Display (Built-in on the expansion board) | SCL          |
| 3V3                     | OLED Display (Built-in on the expansion board) | 3V3          |
| GND                     | OLED Display (Built-in on the expansion board) | GND          |
| B2B Connector           | OV3660 Camera                              |                  |

## Software setup

Open Arduino and click `File` then `Preferences` and in `Additional boards manager URLs`, copy and paste this:

`https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json`

Open the boards manager and search for `esp32` and install the one created by Espressif Systems. 

Open the library manager and search for `U8g2` and install the one created by Oliver. 

In the library manager search for `Blynk` and install the one created by Blynk. 

### Upload the firmware

To upload the firmware to the ESP32-S3:

Click `Tools`, then `Board`, then `esp32`, then scroll and find `XIAO_ESP32S3`, and click it. 

Ensure PSRAM is enabled by clicking `Tools`, then `PSRAM`, and ensure `OPI PSRAM` is enabled. 

Connect the ESP32-S3 to the computer and select the port in `Tools`, then `Port`. 

Finally, click `Upload`. 

## Configure Wi-Fi and Blynk credentials

Rename the `secrets.example.h` file to `secrets.h`, and replace the example values with real values. 

## Set up the Blynk template

If you don't have a Blynk account, first create one for free [here](https://blynk.cloud/dashboard/register). 

Once logged-in to Blynk, create a quickstart template, and create four datastreams with the following values:

| Name | Pin | Data Type | Min | Max | Default |
|------|-----|-----------|-----|-----|---------|
| V0 | Switch Control | Integer | 0 | 1 | 0 |
| V1 | Switch Value | Integer | 0 | 1 | 0 |
| V6 | Security Camera Images | Integer | 0 | 19 | 0 |
| V7 | Newest Image | Integer | 0 | 1 | 0 |

On the dashboard, create the following widgets:

Image Gallery. Click the cog icon on the new widget, in the datastream dropdown choose `Security Camera Images [V6]`. 

Add 19 images by clicking `Add Image` and enter this template image into each field: `https://picsum.photos/300/300`. 

Create another Image Gallery widget and click the cog and in the datastream dropdown choose `Newest Image [V7]`. 

Enter this template image into the field: `https://picsum.photos/300/300`. 

Create an LED widget, click the cog, and set the datastream value to be `Switch Value [V1]`. 

Create a Button widget, click the cog, and set the datastream value to be `Switch Control V[0]`. 

Create a Number Input widget. Click the cog, and set the datastream value to be `Security Camera Images [V6]`. 

Create a device from the tempalte and copy the template ID, template name, and auth token into `secrets.h`. 

## Create the PythonAnywhere Flask App

Create a free account on PythonAnywhere [here](https://www.pythonanywhere.com/). Once logged in, create a flask app, and copy this code in, being sure to replace `YOUR_API_KEY` and `YOUR_USERNAME` with your real values:
```
from flask import Flask, request, abort, send_from_directory, url_for
import os
import time
import secrets

app = Flask(__name__)

API_KEY = "YOUR_API_KEY"                    # must match apiKey in the sketch
PHOTO_DIR = "/home/YOUR_USERNAME/photos"     # replace yourusername

os.makedirs(PHOTO_DIR, exist_ok=True)

@app.route("/upload", methods=["POST"])
def upload():
    if request.headers.get("X-Api-Key") != API_KEY:
        abort(401)                          # wrong or missing key
    data = request.get_data()
    if not data.startswith(b"\xff\xd8"):     # every JPEG starts with FF D8
        abort(400)
    name = time.strftime("photo_%Y%m%d_%H%M%S_") + secrets.token_hex(8) + ".jpg"
    with open(os.path.join(PHOTO_DIR, name), "wb") as f:
        f.write(data)
    return url_for("get_photo", name=name, _external=True, _scheme="https"), 200

@app.route("/photos/<name>")
def get_photo(name):
    return send_from_directory(PHOTO_DIR, name)
```

The value of `API_KEY` in `secrets.h` must be the same as the value used here. 

Replace the `UPLOAD_URL` value in secrets with this (substituting in your username): `https://YOUR_USERNAME.pythonanywhere.com/upload`

## How to use it

Plug the ESP32-S3 into a computer or suitable power source. The device will try to connect to the Wi-Fi network that was specified in the secrets.h file. If you are using a mobile hotspot, ensure that it is turned on. 

Once the device successfully connects to the Wi-Fi network, the OLED screen will change from “Connecting to Wi-Fi…” to “Wi-Fi Connected!” to “Camera Ready!”. Once “Camera Ready!” is being displayed on the OLED screen, the system will be active. To trigger a photo upload, either move in front of the PIR sensor, or press the yellow button on the breadboard. Additionally, the photo capture and upload can be triggered by pressing the button on the Blynk dashboard. When a photo upload is triggered, the LED will turn on and the buzzer will sound. 

## Link to Demostration Video

[Demonstration Video](https://iadt-my.sharepoint.com/:v:/r/personal/n00233944_iadt_ie/_layouts/15/stream.aspx?id=%2Fpersonal%2Fn00233944_iadt_ie%2FDocuments%2FPhysical_Interaction_CA3_Demo.mp4&nav=eyJyZWZlcnJhbEluZm8iOnsicmVmZXJyYWxBcHAiOiJTdHJlYW1XZWJBcHAiLCJyZWZlcnJhbFZpZXciOiJTaGFyZURpYWxvZy1MaW5rIiwicmVmZXJyYWxBcHBQbGF0Zm9ybSI6IldlYiIsInJlZmVycmFsTW9kZSI6InZpZXcifX0%3D&share=cQourlgDqh62TIx0uPdmDx12EgUDN1uc37VJnfrJHUiJrExkmg)