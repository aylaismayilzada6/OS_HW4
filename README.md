# I/O Resource Manager and Deadlock Detection Simulator


---

## Description

This project simulates how an operating system manages I/O resources and detects deadlocks.

It models processes requesting nonpreemptable resources (such as printers, scanners, and storage devices) and builds a resource allocation graph (RAG) to track system state. Deadlock detection is performed whenever a process becomes blocked.

---

## Main Features

 Simulation of I/O resources:

  Block devices (USB, Blu-ray)
  Character devices (printer, scanner)
  All resources are nonpreemptable and single-instance
  Process operations:
    REQUEST
    RELEASE
 Resource Allocation Graph:
    Resource → Process (allocated)
    Process → Resource (waiting)
Deadlock detection using cycle detection algorithm
Backtracking-based graph traversal (as required by assignment)
Detection triggered after blocked requests
Graph visualization using **SHOW**

---

## Compilation Instructions

### Using g++

```bash
g++ -std=c++17 -o resource_manager resource_manager.cpp
```


---

## Execution

Run with built-in test:

```bash
./resource_manager
```

---

## Workload Format

Each line represents one operation:

```text
RESOURCE name type
REQUEST process resource
RELEASE process resource
SHOW
```

---

## Example

```text
[CMD] RESOURCE printer char
  Registered resource 'printer' (type: char)

[CMD] RESOURCE scanner char
  Registered resource 'scanner' (type: char)

[CMD] RESOURCE usb block
  Registered resource 'usb' (type: block)

[CMD] RESOURCE bluray block
  Registered resource 'bluray' (type: block)

[CMD] REQUEST P1 printer
  P1 acquired printer
```

---

## Notes

Deadlock detection runs only when a process is blocked.
A cycle in the graph represents a deadlock.
