```md
# 🐧 Linux Kernel Development

> *"The operating system is the stage. The kernel is the conductor."*

A personal Linux Kernel Development repository documenting my journey from writing my very first Loadable Kernel Module (LKM) to exploring Linux internals, device drivers, PCI communication, and GPU kernel development.

This repository serves as both a learning journal and a growing collection of kernel-space projects built while preparing for Linux Kernel and GPU Driver development.

---

# 📖 About

This repository contains progressively complex Linux Kernel projects developed from scratch.

Rather than copying existing implementations, every project is built while understanding how the Linux kernel actually works—from module loading to hardware interaction.

Current focus includes:

- Linux Kernel Internals
- Loadable Kernel Modules (LKM)
- Kernel Timers
- Character Device Drivers
- PCI Device Enumeration
- NVIDIA Driver Communication
- GPU Driver Fundamentals

---

# 📂 Repository Structure

```

Linux-Kernel-Development/
│
├── ToyModule/
│   ├── Simple Loadable Kernel Module
│   ├── Kernel Timer Implementation
│   └── (Future)
│       ├── PCI Device Detection
│       ├── NVIDIA Driver Communication
│       └── GPU State Monitoring
│
├── KernelSnake/
│   ├── Character Device Driver
│   ├── Terminal Snake Game
│   ├── Kernel Timer
│   ├── User Space Client
│   └── Rendering Engine
│
└── README.md

```

---

# 🚀 Current Projects

## 📦 ToyModule

A beginner-friendly Linux Kernel Module developed from scratch while learning kernel-space programming.

### Features

- Loadable Kernel Module
- Kernel Logging using `printk()`
- Module Initialization
- Module Cleanup
- Kernel Timers
- Periodic Task Execution

Current workflow

```

insmod
│
▼
module_init()
│
▼
Timer Starts
│
▼
Periodic Callback
│
▼
printk()
│
▼
Repeat...
│
▼
rmmod
│
▼
Cleanup

````

---

## 🐍 KernelSnake

A Linux Character Device Driver project that gradually evolves into a fully interactive terminal Snake game.

Current architecture includes

- Character Device Driver
- User ↔ Kernel Communication
- Read / Write Operations
- Game State Management
- Timer Driven Game Loop
- Modular Kernel Design

---

# 🛣️ Learning Roadmap

- [x] Linux Development Environment
- [x] Build System (KBuild)
- [x] First Loadable Kernel Module
- [x] printk() Logging
- [x] Kernel Module Lifecycle
- [x] Kernel Timers
- [ ] Character Device Drivers
- [ ] PCI Subsystem
- [ ] PCI Device Enumeration
- [ ] NVIDIA GPU Detection
- [ ] Driver Communication
- [ ] GPU Driver Fundamentals
- [ ] Linux Kernel Contributions

---

# 🧠 Concepts Explored

### Linux Kernel

- Kernel Architecture
- User Space vs Kernel Space
- System Calls
- Kernel Memory
- Ring Buffer

### Kernel Programming

- Loadable Kernel Modules
- Module Lifecycle
- Timer API
- Jiffies
- Softirq Context
- Callback Functions

### Device Drivers

- Character Devices
- PCI Devices
- Driver Registration
- Hardware Communication

---

# 🛠️ Development Environment

| Component | Version |
|-----------|---------|
| Operating System | Ubuntu 26.04 LTS |
| Kernel | 7.0.0-27-generic |
| GCC | 15.2.0 |
| GNU Make | 4.4.1 |
| Language | C |
| Build System | KBuild |

---

# ⚙️ Building

Compile

```bash
make
````

Load

```bash
sudo insmod toy_module.ko
```

View Kernel Logs

```bash
sudo journalctl -k -f
```

Unload

```bash
sudo rmmod toy_module
```

Clean

```bash
make clean
```

---

# 🔬 Long-Term Vision

This repository is evolving toward real Linux kernel and GPU driver development.

Future milestones include:

* PCI Bus Enumeration
* NVIDIA Driver Exploration
* Hardware Register Inspection
* Kernel Synchronization
* Workqueues
* Kernel Threads
* Memory Management
* DMA
* Interrupt Handling
* GPU Driver Development

---

# 📚 Learning Resources

* Linux Kernel Documentation
* Linux Device Drivers
* Linux Insides
* Kernel Source Code
* PCI Subsystem Documentation

---

# 💡 Philosophy

> *"Don't memorize the kernel. Understand why it exists."*

Every project in this repository is built with the goal of understanding Linux from the inside out—one module, one subsystem, and one driver at a time.

---

# 👨‍💻 Author

**Mohapurush**

Linux Kernel Development • Systems Programming • GPU Drivers • Operating Systems

---

## ⭐ Repository Status

**Actively under development.**

More kernel modules, driver experiments, and hardware-level projects will be added as the journey continues.

```
```

