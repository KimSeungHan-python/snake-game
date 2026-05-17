# Snake Game Development Roadmap

## Phase 1: Core Communication (Current)
- [x] Protocol Specification (JSON/WebSocket)
- [ ] C++ Backend: WebSocket Server Setup (Boost.Asio / uWebSockets)
- [ ] Frontend: WebSocket Client Setup & Echo Test

## Phase 2: Game Logic Implementation
- [ ] Backend: Tick-based Game Loop (20Hz)
- [ ] Backend: Snake Movement & Collision Logic (Server-side)
- [ ] Frontend: Canvas-based Rendering & Input Handling

## Phase 3: Synchronization & Optimization
- [ ] Client-side Prediction for Input (To reduce "Input Latency")
- [ ] Interpolation for smooth snake movement
- [ ] Multi-player support (Broadcasting states)

## Phase 4: Infrastructure & Deployment
- [ ] AWS EC2 Deployment
- [ ] CI/CD Pipeline
- [ ] Final QA & Performance Testing
