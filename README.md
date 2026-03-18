# MyOS v0.3 - Custom OS with AI Integration

A minimal operating system built from scratch with an integrated AI assistant powered by Ollama.

## Quick Start

```bash
# Install build tools
sudo apt install -y nasm qemu-system-x86 gcc-multilib make binutils

# Install Python serial library (for the AI bridge)
pip install pyserial

# Install Ollama (https://ollama.com)
curl -fsSL https://ollama.com/install.sh | sh

# Pull a small model
ollama pull qwen3:0.6b

# Build the OS
make
```

## Running

### Without AI (just the OS)
```bash
make run
```

### With AI (3 terminals needed)

**Terminal 1** - Start Ollama:
```bash
ollama serve
```

**Terminal 2** - Start QEMU:
```bash
make run
# Note the PTY path shown, e.g.: "char device redirected to /dev/pts/3"
```

**Terminal 3** - Start the AI bridge:
```bash
python3 bridge/ollama_bridge.py /dev/pts/3
# Replace /dev/pts/3 with the actual PTY from Terminal 2
```

### Using the AI in MyOS
```
MyOS> ai what is linux?
MyOS> ai explain memory management in 2 sentences
MyOS> ai hello, who are you?
```

## Shell Commands

| Command | Description |
|---------|-------------|
| `help`  | Show available commands |
| `clear` | Clear the screen |
| `info`  | System information |
| `echo <text>` | Echo text back |
| `ai <question>` | Ask the AI assistant |
| `reboot` | Reboot the system |

## Architecture

```
+------------------+     serial      +------------------+     HTTP      +----------+
|    MyOS Kernel    | <============> |  Python Bridge   | <==========> |  Ollama  |
|  (QEMU guest)    |   /dev/pts/X   | ollama_bridge.py |  localhost   | qwen3:0.6b|
+------------------+                +------------------+              +----------+
     COM1 0x3F8                          pyserial                      port 11434
```
