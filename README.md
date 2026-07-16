````md
# 🐧 Linux Kernel Development

> *"From a single `printk()` to low-level driver communication."*

<p align="center">

![Linux](https://img.shields.io/badge/Linux-Kernel-black?style=for-the-badge&logo=linux)
![Language](https://img.shields.io/badge/C-Kernel%20Space-blue?style=for-the-badge&logo=c)
![Platform](https://img.shields.io/badge/Ubuntu-26.04-E95420?style=for-the-badge&logo=ubuntu)
![Kernel](https://img.shields.io/badge/Kernel-7.0.0--27-yellow?style=for-the-badge)
![Status](https://img.shields.io/badge/Status-In%20Development-success?style=for-the-badge)

</p>

---

# 📖 Overview

**Linux Kernel Development** is my journey into low-level systems programming, beginning with fundamental **Loadable Kernel Modules (LKMs)** and progressively advancing toward **GPU driver development**.

This repository serves as both a learning archive and an engineering notebook, documenting each milestone—from writing a minimal kernel module that prints messages from kernel space to building timer-driven modules, character devices, PCI interactions, and eventually communicating with NVIDIA GPU drivers.

Rather than focusing on isolated examples, every project builds upon the previous one, reflecting how real Linux kernel software evolves.

---

# 🎯 Objectives

- Learn Linux Kernel internals from scratch
- Understand kernel-space programming
- Build production-style Loadable Kernel Modules (LKMs)
- Explore Linux driver architecture
- Develop timer-driven kernel components
- Create character device drivers
- Understand PCI subsystem programming
- Communicate with GPU drivers
- Progress toward GPU kernel development

---

# 🧠 Learning Roadmap

```text
User Space Programming
          │
          ▼
 Linux Kernel Fundamentals
          │
          ▼
 Loadable Kernel Modules
          │
          ▼
 Kernel Timers
          │
          ▼
 Character Device Drivers
          │
          ▼
 PCI Subsystem
          │
          ▼
 Driver Communication
          │
          ▼
 NVIDIA GPU Interaction
          │
          ▼
 GPU Driver Development
```

---

# 📂 Repository Structure

```text
Linux-Kernel-Development/
│
├── ToyModule/
│   ├── toy_module.c
│   ├── gpu_detect.c
│   ├── gpu_detect.h
│   ├── Makefile
│   └── README.md
│
├── KernelSnake/
│   ├── snake_module.c
│   ├── snake_game.c
│   ├── snake_timer.c
│   ├── snake_renderer.c
│   ├── snake_device.c
│   ├── user/
│   └── README.md
│
└── README.md
```

---

# 🚀 Current Projects

## 🧩 ToyModule

A progressively evolving Linux Kernel Module used to understand how the Linux kernel executes dynamically loaded modules.

### Features

- Loadable Kernel Module
- Kernel logging with `printk()`
- Kernel timer implementation
- Safe timer cleanup
- Modular source organization
- Future PCI device detection
- Future NVIDIA driver communication

Current execution workflow:

```text
insmod
   │
   ▼
module_init()
   │
   ▼
Initialize Timer
   │
   ▼
Timer Callback
   │
   ├── printk()
   ├── Future PCI Scan
   ├── Future Driver Communication
   └── Rearm Timer
   │
   ▼
Repeat...
   │
   ▼
rmmod
   │
   ▼
module_exit()
```

---

## 🐍 KernelSnake

An experimental Linux kernel project exploring how far kernel-space game logic can be pushed.

Current direction:

- Character Device Driver
- Kernel Timers
- User-Kernel Communication
- Terminal Rendering
- Modular Architecture

---

# 🛠 Development Environment

| Component | Version |
|-----------|----------|
| Operating System | Ubuntu 26.04 LTS |
| Linux Kernel | 7.0.0-27-generic |
| GCC | 15.2.0 |
| GNU Make | 4.4.1 |
| Language | C |
| Editor | VS Code |
| Language Server | clangd |

---

# 🔧 Building Modules

Navigate to the desired project:

```bash
cd ToyModule
```

Compile:

```bash
make
```

Insert the module:

```bash
sudo insmod toy_module.ko
```

View kernel logs:

```bash
sudo journalctl -kf
```

or

```bash
dmesg -w
```

Remove the module:

```bash
sudo rmmod toy_module
```

Clean build files:

```bash
make clean
```

---

# ⚙️ Technologies

- Linux Kernel API
- Kernel Timers
- printk()
- Character Devices
- PCI Subsystem
- Driver Framework
- GCC
- GNU Make
- KBuild
- Kernel Headers

---

# 📈 Current Progress

| Stage | Status |
|--------|--------|
| Linux Environment Setup | ✅ |
| Kernel Headers | ✅ |
| First Loadable Module | ✅ |
| Kernel Logging | ✅ |
| Module Lifecycle | ✅ |
| Kernel Timers | ✅ |
| Safe Timer Shutdown | ✅ |
| Character Device Driver | 🚧 |
| PCI Device Enumeration | 🚧 |
| NVIDIA Driver Communication | ⏳ |
| GPU Driver Development | ⏳ |

---

# 🎓 Learning References

- Linux Kernel Documentation
- Linux Device Drivers
- Linux Kernel Source
- Linux Insides
- Kernel API Documentation

---

# 💡 Philosophy

> *"Understanding systems means understanding the layers beneath abstraction."*

This repository is not a collection of copied kernel examples. It is a documented progression through Linux kernel development, where each project extends the previous one to build a deeper understanding of operating systems, kernel architecture, and driver engineering.

---

# 👨‍💻 Author

**Saif Ahmed (Mohapurush)**

Computer Science & Engineering Student  
Research Assistant  
Linux Kernel & Systems Programming Enthusiast

---

<p align="center">

### ⭐ If you find this repository interesting, consider giving it a star!

*"The closer you get to the kernel, the closer you get to understanding the machine itself."*

</p>
````
