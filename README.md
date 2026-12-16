# Flight Log & Pre-Flight Checklist Manager

A console-based aviation dispatch and pre-flight safety verification system written in **Pure Standard C** for Data Structures Project-Based Learning (PBL) at **Graphic Era Hill University, Haldwani Campus**.

## Overview
Manual pre-flight checklists and paper flight logs are prone to skipped safety checks, tarmac bottlenecks, and fragile audit trails. This application enforces a strict **software safety gate**: an aircraft cannot be queued for runway takeoff until 100% of its pre-flight inspection checkpoints are verified.

## Data Structures & File Handling
* **Singly Linked List (`AircraftNode` & `ChecklistNode`):** Dynamically loads aircraft profiles (`aircraft.txt`) and the 48-point Pipistrel VIRUS SW 80 pre-flight checklist (`virus_sw80.txt`) into heap memory ($O(N)$ sequential traversal).
* **FIFO Linear Queue (`RunwayQueue`):** Sequences verified flights for Air Traffic Control (ATC) runway clearance in First-Come, First-Served order ($O(1)$ enqueue and dequeue).
* **Binary File Serialization (`flights.dat`):** Archives cleared flights as fixed-size `FlightRecord` structs using `fwrite()`/`fread()` and performs $O(1)$ random-access record lookup and updates via byte-offset calculations (`index * sizeof(FlightRecord)`) with `fseek()` and `ftell()`.

## Compilation & Execution (Windows / MinGW GCC)
```bash
gcc -Wall -Wextra flight_manager.c -o flight_manager.exe
./flight_manager.exe