# MyOS — CLAUDE.md

## Vue d'ensemble

MyOS v0.3 est un système d'exploitation minimal construit de zéro en x86-32 (Assembly + C), avec un assistant IA intégré via Ollama (qwen3:0.6b) et un bridge Python sur port série.

## Structure du projet

```
myos/
├── boot/
│   └── boot.asm           # Bootloader 512 octets (MBR, real mode → protected mode)
├── kernel/
│   ├── kernel_entry.asm   # Point d'entrée 32-bit (_start)
│   ├── kernel.c           # Kernel principal, shell, driver VGA (314 lignes)
│   ├── idt.c / idt.h      # Interrupt Descriptor Table + remapping PIC
│   ├── keyboard.c / .h    # Driver PS/2 (ring buffer 256 octets, support Shift)
│   ├── serial.c / .h      # Driver UART COM1 (115200 baud, 8N1)
│   └── isr.asm            # Interrupt Service Routines
├── bridge/
│   └── ollama_bridge.py   # Bridge Python : serial ↔ HTTP Ollama (181 lignes)
├── build/                 # Artefacts compilés (gitignored)
├── Makefile
├── linker.ld              # Script de linkage (entry: _start, base: 0x1000)
└── README.md
```

## Stack technique

| Composant | Technologie |
|-----------|-------------|
| Assembleur | NASM (x86-32) |
| Compilateur C | GCC `-m32 -ffreestanding -fno-pie -fno-stack-protector -nostdlib` |
| Linker | GNU LD avec `linker.ld` custom |
| Émulateur | QEMU `qemu-system-i386` |
| IA | Ollama, modèle `qwen3:0.6b` |
| Bridge IA | Python 3 + `pyserial` |

## Layout mémoire

| Zone | Adresse |
|------|---------|
| Bootloader | `0x7C00` |
| Kernel | `0x1000` (15 secteurs) |
| Stack | `0x90000` |
| VGA text buffer | `0xB8000` |
| Image disque | `build/myos.img` (32 Ko floppy) |

## Commandes Make

```bash
make          # Compile tout → build/myos.img
make run      # Lance QEMU (sans IA)
make debug    # Lance QEMU avec monitor stdio
make clean    # Supprime build/
```

## Lancer avec l'IA (3 terminaux)

```bash
# Terminal 1
ollama serve

# Terminal 2
make run
# Noter le chemin PTY affiché, ex: /dev/pts/3

# Terminal 3
python3 bridge/ollama_bridge.py /dev/pts/3
```

## Commandes shell MyOS

| Commande | Description |
|----------|-------------|
| `help` | Affiche les commandes |
| `clear` | Efface l'écran |
| `info` | Informations système |
| `echo <texte>` | Répète le texte |
| `ai <question>` | Interroge l'IA Ollama |
| `reboot` | Redémarre (triple fault) |

## Protocole de communication IA

```
MyOS Kernel  ──serial COM1──►  Python Bridge  ──HTTP──►  Ollama :11434
(QEMU guest)   /dev/pts/X     ollama_bridge.py            qwen3:0.6b

OS → Bridge : question terminée par \n
Bridge → OS : réponse streamée caractère par caractère, terminée par \x04 (EOT)
Paramètres Ollama : max_tokens=200, temperature=0.7
```

## Contraintes importantes pour le développement

- **Pas de stdlib** : C freestanding uniquement — pas de `malloc`, `printf`, `string.h`, etc.
- **Affichage limité** : Terminal VGA 80×25 colonnes — garder les réponses courtes
- **Architecture 32-bit** : Tout le code C doit rester compatible `-m32`
- **Ordre de linkage** : `kernel_entry.o` doit être en **premier** dans les objets linkés (point d'entrée à `0x1000`)
- **Interruptions** : IRQ0-7 → INT 0x20-0x27, IRQ8-15 → INT 0x28-0x2F (remapping PIC)
- **COM1** : `0x3F8`, 115200 baud — utilisé exclusivement pour le bridge IA

## Dépendances système requises

```bash
sudo apt install -y nasm qemu-system-x86 gcc-multilib make binutils
pip install pyserial
curl -fsSL https://ollama.com/install.sh | sh
ollama pull qwen3:0.6b
```
