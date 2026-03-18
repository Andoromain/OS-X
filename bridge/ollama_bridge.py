#!/usr/bin/env python3
"""
ollama_bridge.py - Pont entre MyOS (port série QEMU) et Ollama

Architecture :
    [MyOS kernel] --serial--> [QEMU PTY] --ce script--> [Ollama API] 
                  <--serial-- [QEMU PTY] <-------------- [Ollama API]

Protocole :
    - MyOS envoie une question terminée par '\\n'
    - Le bridge appelle Ollama et renvoie la réponse
    - La réponse est terminée par '\\x04' (EOT)

Usage :
    1. Lancer Ollama :  ollama serve
    2. Pull le modèle : ollama pull qwen3:0.6b
    3. Lancer QEMU :    make run   (note le PTY affiché, ex: /dev/pts/3)
    4. Lancer ce script: python3 bridge/ollama_bridge.py /dev/pts/3

    Ou plus simplement, dans 2 terminaux :
    Terminal 1 : make run
    Terminal 2 : python3 bridge/ollama_bridge.py /dev/pts/X
"""

import sys
import os
import json
import urllib.request
import urllib.error
import serial  # pip install pyserial
import time

# ============================================
# Configuration
# ============================================
OLLAMA_URL = "http://localhost:11434/api/generate"
MODEL = "qwen3:0.6b"  # Petit modèle, rapide sur CPU
EOT = "\x04"           # End Of Transmission

# Prompt système pour donner du contexte à l'IA
SYSTEM_PROMPT = (
    "You are an AI assistant embedded in MyOS, a custom operating system "
    "built from scratch. Keep your answers concise (max 3-4 sentences) "
    "since the display is a small 80x25 VGA text terminal. "
    "Be helpful and friendly. Do not use markdown formatting."
)


def call_ollama(prompt):
    """Appeler l'API Ollama et retourner la réponse complète."""
    payload = json.dumps({
        "model": MODEL,
        "prompt": prompt,
        "system": SYSTEM_PROMPT,
        "stream": False,
        "options": {
            "temperature": 0.7,
            "num_predict": 200,   # Limiter la longueur (terminal 80x25)
        }
    }).encode("utf-8")

    req = urllib.request.Request(
        OLLAMA_URL,
        data=payload,
        headers={"Content-Type": "application/json"},
        method="POST"
    )

    try:
        with urllib.request.urlopen(req, timeout=60) as resp:
            data = json.loads(resp.read().decode("utf-8"))
            return data.get("response", "No response from model.")
    except urllib.error.URLError as e:
        return f"Error: Cannot connect to Ollama ({e.reason})"
    except Exception as e:
        return f"Error: {str(e)}"


def call_ollama_streaming(prompt, ser):
    """Appeler Ollama en streaming et envoyer chaque token au port série."""
    payload = json.dumps({
        "model": MODEL,
        "prompt": prompt,
        "system": SYSTEM_PROMPT,
        "stream": True,
        "options": {
            "temperature": 0.7,
            "num_predict": 200,
        }
    }).encode("utf-8")

    req = urllib.request.Request(
        OLLAMA_URL,
        data=payload,
        headers={"Content-Type": "application/json"},
        method="POST"
    )

    try:
        with urllib.request.urlopen(req, timeout=60) as resp:
            for line in resp:
                if line:
                    data = json.loads(line.decode("utf-8"))
                    token = data.get("response", "")
                    if token:
                        ser.write(token.encode("ascii", errors="replace"))
                        ser.flush()
                    if data.get("done", False):
                        break
    except urllib.error.URLError as e:
        error_msg = f"Error: Cannot connect to Ollama ({e.reason})"
        ser.write(error_msg.encode("ascii", errors="replace"))
    except Exception as e:
        error_msg = f"Error: {str(e)}"
        ser.write(error_msg.encode("ascii", errors="replace"))


def main():
    if len(sys.argv) < 2:
        print("Usage: python3 ollama_bridge.py <pty_path>")
        print("Example: python3 ollama_bridge.py /dev/pts/3")
        print()
        print("Steps:")
        print("  1. Run 'ollama serve' in a terminal")
        print("  2. Run 'ollama pull qwen3:0.6b'")
        print("  3. Run 'make run' and note the PTY path")
        print("  4. Run this script with that PTY path")
        sys.exit(1)

    pty_path = sys.argv[1]

    # Vérifier que le PTY existe
    if not os.path.exists(pty_path):
        print(f"Error: {pty_path} does not exist")
        print("Make sure QEMU is running with -serial pty")
        sys.exit(1)

    # Ouvrir le port série
    print(f"[Bridge] Opening serial port: {pty_path}")
    ser = serial.Serial(pty_path, 115200, timeout=None)
    print(f"[Bridge] Connected! Model: {MODEL}")
    print(f"[Bridge] Waiting for questions from MyOS...")
    print()

    try:
        while True:
            # Lire une ligne depuis le port série (question de MyOS)
            line = b""
            while True:
                c = ser.read(1)
                if c == b"\n" or c == b"\r":
                    break
                if c:
                    line += c

            question = line.decode("ascii", errors="replace").strip()

            if not question:
                continue

            print(f"[Bridge] Question: {question}")

            # Appeler Ollama en streaming
            print(f"[Bridge] Calling Ollama ({MODEL})...")
            call_ollama_streaming(question, ser)

            # Envoyer EOT pour signaler la fin de la réponse
            ser.write(EOT.encode("ascii"))
            ser.flush()

            print(f"[Bridge] Response sent (EOT)")
            print()

    except KeyboardInterrupt:
        print("\n[Bridge] Shutting down...")
    finally:
        ser.close()


if __name__ == "__main__":
    main()
