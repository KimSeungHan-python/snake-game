# Snake Game Communication Protocol Spec (v1.0)

## 1. Overview
- **Protocol:** WebSocket (Full-Duplex)
- **Format:** JSON
- **Endiness:** N/A (Text-based JSON)
- **Base Tick Rate:** 20Hz (50ms per tick)

## 2. Common Header
Every packet must include this header.
```json
{
  "type": "string",      // Packet ID (e.g., "C2S_INPUT")
  "sessionId": "string", // User unique session ID
  "timestamp": "number", // Unix timestamp (ms)
  "seq": "number"        // Packet sequence number for ordering
}
```

## 3. Client to Server (C2S) Packets

### 3.1 C2S_LOGIN
Sent when a player attempts to join the game.
- **Payload:**
  ```json
  {
    "nickname": "string"
  }
  ```

### 3.2 C2S_INPUT_DIRECTION
Sent when a player changes the snake's direction.
- **Payload:**
  ```json
  {
    "direction": "string", // "UP", "DOWN", "LEFT", "RIGHT"
    "targetTick": "number" // The tick number client expects this to happen
  }
  ```

## 4. Server to Client (S2C) Packets

### 4.1 S2C_LOGIN_SUCCESS
Sent after successful login.
- **Payload:**
  ```json
  {
    "playerId": "string",
    "spawnPos": { "x": 10, "y": 10 },
    "boardSize": { "width": 800, "height": 600 }
  }
  ```

### 4.2 S2C_GAME_STATE (Broadcast)
Sent every tick (20Hz) to all players.
- **Payload:**
  ```json
  {
    "tick": "number",
    "snakes": [
      {
        "id": "string",
        "nickname": "string",
        "body": [{ "x": 10, "y": 10 }, { "x": 10, "y": 11 }],
        "dir": "UP",
        "isAlive": "boolean",
        "score": "number"
      }
    ],
    "foods": [
      { "x": 5, "y": 5, "type": 0 } // type: 0(NORMAL), 1(GOLDEN), 2(GROWTH)
    ],
    "leaderboard": [
      { "nickname": "string", "score": "number" }
    ]
  }
  ```

### 4.3 S2C_GAME_OVER
Sent when a snake dies.
- **Payload:**
  ```json
  {
    "reason": "WALL_COLLISION" | "BODY_COLLISION",
    "score": 1250
  }
  ```
