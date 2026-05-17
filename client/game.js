// snake-game/client/game.js (Cloud Optimized)
const canvas = document.getElementById('gameCanvas');
const ctx = canvas.getContext('2d');
const statusDisplay = document.getElementById('status');
const scoreDisplay = document.getElementById('score-board');
const leaderboardList = document.getElementById('leaderboard-list');
const gameOverScreen = document.getElementById('game-over');
const finalScoreDisplay = document.getElementById('final-score');

// AWS API Gateway URL (배포 후 여기에 주소를 넣습니다)
const LOGIN_API_URL = "https://your-api-gateway-url.amazonaws.com/prod/login";

let MY_SESSION_ID = "";
let MY_NICKNAME = "";
let AUTH_TOKEN = ""; // Lambda에서 발급받을 토큰
let gameState = { snakes: [], foods: [], leaderboard: [] };
let isDead = false;
let socket = null;

const FoodType = {
    NORMAL: 0,
    GOLDEN: 1,
    GROWTH: 2
};

const isLocal = window.location.hostname === 'localhost' || window.location.hostname === '127.0.0.1';
const BACKEND_URL = isLocal ? 'ws://localhost:8080' : `ws://${window.location.hostname}:8080`; 

async function handleLogin() {
    const nickInput = document.getElementById('login-nickname');
    const passInput = document.getElementById('login-password');
    const errorDiv = document.getElementById('login-error');
    
    const nickname = nickInput.value.trim();
    const password = passInput.value.trim();

    if (!nickname || !password) {
        errorDiv.innerText = "Please enter both nickname and password.";
        return;
    }

    errorDiv.innerText = "Authenticating...";
    
    /* 
    // [Phase 1 완성 후 활성화] AWS Lambda 로그인 연동
    try {
        const response = await fetch(LOGIN_API_URL, {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ nickname, password })
        });
        const result = await response.json();
        if (!response.ok) throw new Error(result.message || "Login failed");
        
        AUTH_TOKEN = result.token; // 토큰 저장
    } catch (e) {
        errorDiv.innerText = e.message;
        return;
    }
    */

    // 임시: 로컬 테스트를 위해 토큰 없이 통과
    MY_NICKNAME = nickname;
    MY_SESSION_ID = "session-" + Math.floor(Math.random() * 10000);
    
    // UI 전환
    document.getElementById('login-screen').style.display = 'none';
    document.getElementById('game-container').style.display = 'flex';
    
    connect();
}

function connect() {
    if (socket && (socket.readyState === WebSocket.OPEN || socket.readyState === WebSocket.CONNECTING)) {
        return;
    }

    statusDisplay.innerText = 'CONNECTING...';
    statusDisplay.style.color = '#888';
    
    isDead = false;
    gameOverScreen.style.display = 'none';

    socket = new WebSocket(BACKEND_URL);

    socket.onopen = () => {
        statusDisplay.innerText = 'ONLINE';
        statusDisplay.style.color = '#0f0';
        
        socket.send(JSON.stringify({
            type: "C2S_LOGIN",
            sessionId: MY_SESSION_ID,
            nickname: MY_NICKNAME,
            token: AUTH_TOKEN // 서버리스에서 받은 토큰 전달
        }));
    };

    socket.onmessage = (event) => {
        try {
            const data = JSON.parse(event.data);
            if (data.type === "S2C_GAME_STATE") {
                gameState = data;
                updateUI();
            }
        } catch (e) { console.error(e); }
    };
    
    socket.onclose = () => {
        statusDisplay.innerText = 'DISCONNECTED';
        statusDisplay.style.color = '#f00';
    };
}

function disconnectGame() {
    if (socket) socket.close();
    document.getElementById('options-menu').style.display = 'none';
}

function reconnectGame() {
    // 세션 유지 원할 시 ID 초기화 안 함, 새 접속 원할 시 아래 주석 해제
    // MY_SESSION_ID = "session-" + Math.floor(Math.random() * 10000);
    connect();
    document.getElementById('options-menu').style.display = 'none';
}

function updateUI() {
    const mySnake = gameState.snakes.find(s => s.id === MY_SESSION_ID);
    if (mySnake) {
        scoreDisplay.innerText = `SCORE: ${mySnake.score}`;
        if (!mySnake.isAlive && !isDead) {
            isDead = true;
            showGameOver(mySnake.score);
        }
    }

    if (gameState.leaderboard) {
        leaderboardList.innerHTML = gameState.leaderboard.map(entry => `
            <div class="leaderboard-entry">
                <span class="name">${entry.nickname}</span>
                <span class="score">${entry.score}</span>
            </div>
        `).join('');
    }
}

function showGameOver(score) {
    finalScoreDisplay.innerText = score;
    gameOverScreen.style.display = 'block';
}

window.addEventListener('keydown', (e) => {
    if (isDead || !socket || socket.readyState !== WebSocket.OPEN) return;
    let direction = null;
    switch(e.key.toLowerCase()) {
        case 'w': case 'arrowup': direction = 'UP'; break;
        case 's': case 'arrowdown': direction = 'DOWN'; break;
        case 'a': case 'arrowleft': direction = 'LEFT'; break;
        case 'd': case 'arrowright': direction = 'RIGHT'; break;
    }
    if (direction) {
        socket.send(JSON.stringify({
            type: "C2S_INPUT_DIRECTION",
            sessionId: MY_SESSION_ID,
            direction: direction
        }));
    }
});

function drawCircle(x, y, radius, color) {
    ctx.fillStyle = color;
    ctx.beginPath();
    ctx.arc(x, y, radius, 0, Math.PI * 2);
    ctx.fill();
}

function render() {
    ctx.clearRect(0, 0, canvas.width, canvas.height);
    
    ctx.strokeStyle = '#0a0a0a';
    for(let i=0; i<canvas.width; i+=20) {
        ctx.beginPath(); ctx.moveTo(i, 0); ctx.lineTo(i, canvas.height); ctx.stroke();
    }
    for(let i=0; i<canvas.height; i+=20) {
        ctx.beginPath(); ctx.moveTo(0, i); ctx.lineTo(canvas.width, i); ctx.stroke();
    }

    gameState.foods.forEach(f => {
        let color = '#f0f'; 
        let glow = false;
        if (f.type === FoodType.GOLDEN) {
            color = '#ffd700'; glow = true;
        } else if (f.type === FoodType.GROWTH) {
            color = '#00ffff'; 
        }
        
        ctx.fillStyle = color;
        if (glow) {
            ctx.shadowBlur = 20;
            ctx.shadowColor = color;
        }
        ctx.beginPath();
        const pulse = 8 + Math.sin(Date.now() / 150) * 1.5;
        ctx.arc(f.x * 20 + 10, f.y * 20 + 10, pulse, 0, Math.PI * 2);
        ctx.fill();
        ctx.shadowBlur = 0; 
    });

    gameState.snakes.forEach(snake => {
        if (!snake.isAlive && snake.id !== MY_SESSION_ID) return;
        
        const headColor = snake.id === MY_SESSION_ID ? '#2ecc71' : '#9b59b6';
        const bodyColor = snake.id === MY_SESSION_ID ? '#27ae60' : '#8e44ad';
        const deadColor = '#555';

        const colorToUse = snake.isAlive ? bodyColor : deadColor;
        const hColorToUse = snake.isAlive ? headColor : deadColor;

        snake.body.forEach((part, index) => {
            const px = part.x * 20 + 10;
            const py = part.y * 20 + 10;
            
            if (index === 0) {
                drawCircle(px, py, 11, hColorToUse);
                
                if (snake.isAlive) {
                    ctx.fillStyle = '#fff';
                    let ex1 = px, ey1 = py, ex2 = px, ey2 = py;
                    
                    if (snake.dir === 'UP') { ex1 -= 4; ey1 -= 4; ex2 += 4; ey2 -= 4; }
                    else if (snake.dir === 'DOWN') { ex1 -= 4; ey1 += 4; ex2 += 4; ey2 += 4; }
                    else if (snake.dir === 'LEFT') { ex1 -= 4; ey1 -= 4; ex2 -= 4; ey2 += 4; }
                    else if (snake.dir === 'RIGHT') { ex1 += 4; ey1 -= 4; ex2 += 4; ey2 += 4; }
                    
                    drawCircle(ex1, ey1, 3, '#fff');
                    drawCircle(ex2, ey2, 3, '#fff');
                    drawCircle(ex1, ey1, 1.5, '#000');
                    drawCircle(ex2, ey2, 1.5, '#000');
                }

                if (snake.id !== MY_SESSION_ID) {
                    ctx.fillStyle = 'rgba(255, 255, 255, 0.7)';
                    ctx.font = '12px "Segoe UI", sans-serif';
                    ctx.textAlign = 'center';
                    ctx.fillText(snake.nickname, px, py - 15);
                }
            } else {
                drawCircle(px, py, 9, colorToUse);
            }
        });
    });

    requestAnimationFrame(render);
}

// 초기 연결을 주석 처리 (로그인 성공 시 연결하도록 변경)
// connect();
render();
