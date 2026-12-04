# Arduino ATmega32U4 - Automated VISA Logo Drawer

A plug-and-play USB HID project for **ATmega32U4-based boards** (such as Arduino Leonardo, Micro, or Pro Micro) that automatically opens Microsoft Paint on Windows 11 and draws the VISA logo in real time using its official brand colors (`#1A1F71` and `#F9A519`).

## How It Works
Once plugged into a USB port, the microcontroller emulates a keyboard and mouse to launch MS Paint, maximize the window, configure the custom hex colors in the palette, and trace and fill the entire logo stroke by stroke on the canvas.

## System Requirements & Setup
To ensure accurate cursor positioning and proportions, the host computer must meet the following configuration:
* **OS:** Windows 11 (using the updated MS Paint interface)
* **Display Resolution:** `1920x1080` at `100%` display scaling
* **Mouse Settings:** **"Enhance pointer precision"** (mouse acceleration) must be **disabled** in Windows Mouse Settings
* **Keyboard Layout:** US English (`ENG US`)

## Safety Pin
Before reprogramming the board, connect **Pin 2 to GND**. This prevents the HID script from executing upon connection so you can safely upload new sketches.
