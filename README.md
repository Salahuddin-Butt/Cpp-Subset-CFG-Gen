# Tiny-CFG-Visualizer 🛡️

**A lightweight C++ subset compiler that performs Static Analysis to visualize Control Flow Graphs (CFG).**

Built to demonstrate **Instrumentation** and **Compiler-Level Security Analysis** concepts. Unlike standard compilers that only output binary, this tool generates a Graphviz (`.dot`) representation of the code's logic, making it useful for auditing logic bombs, infinite loops, and variable bounds.

## 📸 Demo
*Visualizing a security buffer check (If/Else branch + While loop):*

![Control Flow Graph Demo](compiler_cfg_demo.png)

## ✨ Key Features
- **Custom Recursive Descent Parser:** Built from scratch in C++ (No Flex/Bison dependencies).
- **Static Analysis Engine:** Instead of machine code, it generates a **Control Flow Graph (CFG)** to map execution paths.
- **Security Logic Visualization:** Automatically detects and maps:
  - `if / else` branches (Logic Splitting).
  - `while` loops (Cyclic Graphs).
  - Variable assignments.
- **Single-File Architecture:** Zero dependencies, easy to compile and audit.

## 🚀 How to Run

### 1. Compile the Tool
```bash
g++ compiler.cpp -o compiler
