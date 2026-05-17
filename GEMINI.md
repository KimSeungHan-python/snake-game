# Project Snake-Game Instructions

## 1. Project Overview
A high-performance, multi-player real-time Snake game with a C++ backend and HTML5 Canvas frontend.

## 2. Tech Stack
- **Backend:** C++ (Boost.Beast for WebSockets, nlohmann/json for serialization).
- **Frontend:** HTML5 Canvas, Vanilla JavaScript.
- **Infrastructure:** Docker, AWS App Runner (planned).

## 3. Core Architectural Principles
- **Server Authority:** All physics, collisions, and game state transitions are calculated server-side at 20Hz.
- **Async Networking:** Uses a `std::deque` based Write Queue to ensure thread-safe `async_write` calls in Boost.Beast.
- **Input Validation:** Prevents 180-degree turns by checking against the last processed direction.

## 4. Development Workflow
- **Local Development:** Use `docker-compose up --build`.
- **Ports:**
  - Frontend (Nginx): 80
  - Backend (C++): 8080
- **Protocol:** Refer to `specs/protocol.md` for packet structures.

## 5. Ongoing Tasks
1. AWS App Runner Deployment (ECR setup).
2. Transition to WSS (WebSocket Secure).
3. Advanced features: Food types and power-ups.

## 6. Cross-Machine Setup
- **Prerequisites:** Docker Desktop, Git.
- **Workflow:**
  1. `git clone <your-repo-url>`
  2. `docker-compose up --build`
  3. 브라우저에서 `http://localhost:80` 접속.
  4. (백엔드 수정 시) `server/` 폴더 내 C++ 코드 수정 후 다시 빌드.
