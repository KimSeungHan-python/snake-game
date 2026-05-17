# Project Snake-Game: Technical Handover Memoir
**Created Date:** 2026-05-17
**Role:** Lead Architect & PM (Agent 1)

## 1. Project Essence
- **Goal:** High-performance, multi-player real-time Snake game.
- **Backend:** C++ (Boost.Beast WebSocket, nlohmann/json).
- **Frontend:** HTML5 Canvas, Vanilla JS.
- **Infras:** Docker-containerized, ready for AWS Serverless (App Runner/Fargate).

## 2. Critical Architectural Logic
### 2.1 Server Authority Model
To prevent cheating and ensure consistency, all collision and food logic is handled server-side at 20Hz (50ms ticks). The client only sends "Intent" (Input Queue) and renders the "Truth" (Game State) from the server.

### 2.2 Async Networking (The "Write Queue")
Boost.Beast's `async_write` is not thread-safe and crashes on concurrent calls. We implemented a `std::deque` based Write Queue to serialize outgoing packets, ensuring no "Operation Canceled" errors during high-frequency broadcasting.

## 3. The Debugging Chronicles (Essential Knowledge)
*Future agents: Do NOT repeat these mistakes.*

- **GLIBC Version Conflict:** Initially, the Build image (gcc:latest) and Run image (debian:slim) had different GLIBC versions. We unified them to `debian:bookworm-slim` to ensure binary compatibility.
- **SSL Certificate Issue (curl 77):** The slim image lacked `ca-certificates`. When downloading `json.hpp` via curl, it failed. Added `ca-certificates` to the Dockerfile.
- **180-Degree Turn Bug:** A snake could kill itself by reversing instantly. Fixed by checking against the *last processed* direction in the server's input queue.
- **C++ Incomplete Type:** `Session` class needs to know `Server`'s methods. Solution: Method declarations in the class, definitions at the bottom of `main.cpp`.
- **Session Flapping on Replay:** Solved by a `bool closed` flag in `Session` and explicit `engine.removePlayer(id)` in the cleanup phase to prevent "ghost snakes".

## 4. Operational Instructions
- **Local Dev:** `docker-compose up --build`
- **Network Ports:** 80 (Frontend-Nginx), 8080 (Backend-C++)
- **Protocol:** Defined in `specs/protocol.md`. Every packet has a `type` and `sessionId`.

## 6. Phase 4 Update: Feature Expansion & Capacity Analysis
### 6.1 Server Capacity Study
- **Throughput:** Based on single-threaded async I/O, the server can handle 100~200 CCU per room at 20Hz.
- **Bottleneck:** O(N^2) collision detection and JSON serialization. Future optimization requires QuadTree spatial partitioning.

### 6.2 Visual & UX Overhaul
- **Organic Rendering:** Shifted from rects to arcs for snake bodies. Added direction-aware eye rendering.
- **Dynamic Feedback:** Food items now pulse and glow based on type.
- **State Management:** Added explicit Connect/Disconnect/Reconnect flow to handle mid-game sessions.

---
*Signed by: Lead Architect (Agent 1)*
