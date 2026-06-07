# 📡 C++ TCP/IP Video File Transfer System

> A low-level video file transfer system built in C++ using raw Winsock TCP sockets. A sender program chunks and transmits a video file over a TCP connection; a receiver reconstructs and saves it. The sender includes an SFML GUI with a file selector and animated progress bar.

---

## What It Does

- **Sender** — select a `.mp4` file from a dropdown, watch the progress bar fill, and the file gets transmitted in 1MB chunks over TCP. Sends a `0x04` EOF byte to signal completion.
- **Receiver** — listens on port 50000, accepts the connection, writes incoming chunks to a binary file, and closes cleanly on EOF.

Both programs run simultaneously — receiver first, then sender.

---

## Technical Details

- Raw TCP socket programming via **Winsock2** (`socket`, `bind`, `listen`, `accept`, `connect`, `send`, `recv`)
- Binary file transfer in **1MB chunks** with heap-allocated buffers
- **EOF signalling** via a dedicated `0x04` control byte
- **SFML 2.5.1** GUI on the sender side — dropdown file selector, animated progress bar, completion message
- `std::filesystem` for directory scanning and file operations
- Multithreaded file move using `std::thread`

---

## Project Structure

```
tcp-video-transfer/
├── sender.cpp        # Sender: GUI + TCP client + file chunking
├── receiver.cpp      # Receiver: TCP server + file reconstruction
├── video_files/      # Place your .mp4 files here (sender reads from this folder)
│   └── (your .mp4 files)
├── sansation.ttf     # Font required by SFML GUI (place in working directory)
└── README.md
```

---

## How to Build

### Requirements
- Windows
- Visual Studio 2019 or later
- **SFML 2.5.1** installed and linked (sender only)
  - Download: https://www.sfml-dev.org/download/sfml/2.5.1/
  - Link libraries: `sfml-graphics`, `sfml-window`, `sfml-system`, `sfml-network`, `ws2_32`

### Steps

1. Create two separate Visual Studio projects: `sender` and `receiver`
2. Add `sender.cpp` to the sender project, `receiver.cpp` to the receiver project
3. For the sender project, add SFML include/lib paths under Project → Properties → C/C++ and Linker
4. Build both projects in Release mode

---

## How to Run

1. **Start the receiver first:**
   ```
   receiver.exe
   ```
   It will print `Waiting for connection on port 50000...`

2. **Then start the sender:**
   ```
   sender.exe
   ```
   Select a video file from the dropdown and the transfer begins.

3. The receiver saves the file to the path set in `receiver.cpp` — update this line to your preferred output location:
   ```cpp
   std::string outputPath = "C:\\Your\\Output\\Path\\received_video.mp4";
   ```

> For LAN use (two different machines), change `127.0.0.1` in `sender.cpp` to the receiver machine's local IP address.

---

## Demo

- [Working Program Demonstration](https://drive.google.com/file/d/1Tx9AoE1BM0ecGXNmY547pG_BLwRxRFuu/view?usp=sharing)
- [Code Explanation (Part 1)](https://drive.google.com/file/d/1Kxrov07J7v0Q7Uqv1zaA7HeVmXeSU-aW/view?usp=sharing)
- [Code Explanation (Part 2)](https://drive.google.com/file/d/1dKvJC-mRR8rsvW7WO6snIS2G8AnbuDZn/view?usp=sharing)

---

## Authors

**Muhammad Hamdan** & **Hassan Nasir** — NUST BEE-16A  
CS-107 Computer Programming Assignment — April 2025

---

## Notes

- `sansation.ttf` must be in the same directory as `sender.exe` at runtime
- Storage paths in the code are hardcoded — update them to match your machine before building
- Tested on a local network (loopback `127.0.0.1`)
