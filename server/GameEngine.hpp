// snake-game/server/GameEngine.hpp
#pragma once
#include <vector>
#include <map>
#include <string>
#include <deque>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

struct Point {
    int x, y;
};

enum class FoodType {
    NORMAL,
    GOLDEN, // High score
    GROWTH  // Extra length
};

struct Food {
    Point pos;
    FoodType type;
};

struct Snake {
    std::string id;
    std::string nickname;
    std::vector<Point> body;
    std::string direction; // 현재 이동 중인 방향
    std::deque<std::string> inputQueue; // 예약된 입력 큐
    bool isAlive = true;
    int score = 0;
};

class GameEngine {
public:
    GameEngine(int width, int height) : boardWidth(width), boardHeight(height) {
        std::srand(std::time(nullptr));
        for (int i = 0; i < 3; ++i) spawnFood(); // 초기 먹이 3개
    }

    void spawnFood() {
        Food f;
        f.pos = {std::rand() % boardWidth, std::rand() % boardHeight};
        
        int r = std::rand() % 100;
        if (r < 10) f.type = FoodType::GOLDEN;
        else if (r < 30) f.type = FoodType::GROWTH;
        else f.type = FoodType::NORMAL;
        
        foods.push_back(f);
    }

    void addPlayer(const std::string& id, const std::string& nickname = "") {
        Snake s;
        s.id = id;
        s.nickname = nickname.empty() ? ("Guest_" + id.substr(0, 4)) : nickname;
        s.body = {{std::rand() % (boardWidth-10) + 5, std::rand() % (boardHeight-10) + 5}};
        s.direction = "UP";
        s.score = 0;
        s.isAlive = true;
        s.inputQueue.clear();
        snakes[id] = s;
    }

    void removePlayer(const std::string& id) {
        snakes.erase(id);
    }

    void updateDirection(const std::string& id, const std::string& dir) {
        if (snakes.count(id)) {
            auto& snake = snakes[id];
            if (snake.inputQueue.size() < 3) {
                snake.inputQueue.push_back(dir);
            }
        }
    }

    void tick() {
        std::vector<std::string> deadThisTick;

        // 1. 이동 처리 및 벽 충돌
        for (auto& [id, snake] : snakes) {
            if (!snake.isAlive) continue;
            
            while (!snake.inputQueue.empty()) {
                std::string nextDir = snake.inputQueue.front();
                snake.inputQueue.pop_front();

                if ((snake.direction == "UP" && nextDir == "DOWN") ||
                    (snake.direction == "DOWN" && nextDir == "UP") ||
                    (snake.direction == "LEFT" && nextDir == "RIGHT") ||
                    (snake.direction == "RIGHT" && nextDir == "LEFT") ||
                    (snake.direction == nextDir)) {
                    continue;
                }
                snake.direction = nextDir;
                break;
            }

            Point head = snake.body.front();
            if (snake.direction == "UP") head.y--;
            else if (snake.direction == "DOWN") head.y++;
            else if (snake.direction == "LEFT") head.x--;
            else if (snake.direction == "RIGHT") head.x++;

            // 벽 충돌
            if (head.x < 0 || head.x >= boardWidth || head.y < 0 || head.y >= boardHeight) {
                deadThisTick.push_back(id);
                continue;
            }

            // 임시로 머리 이동 (충돌 체크를 위해)
            // 실제 삽입은 충돌 체크 이후에 수행
            snake.body.insert(snake.body.begin(), head);
        }

        // 2. 몸통 충돌 및 머리 충돌 (Head-to-Head, Head-to-Body)
        for (auto& [id, snake] : snakes) {
            if (!snake.isAlive) continue;
            Point head = snake.body.front();

            bool collided = false;
            for (auto const& [otherId, otherSnake] : snakes) {
                // 자기 자신과의 충돌은 1번째 인덱스(방금 추가한 머리 다음)부터 체크
                // 타인과의 충돌은 모든 부위 체크
                int startIdx = (id == otherId) ? 1 : 0;
                for (size_t i = startIdx; i < otherSnake.body.size(); ++i) {
                    if (head.x == otherSnake.body[i].x && head.y == otherSnake.body[i].y) {
                        collided = true;
                        break;
                    }
                }
                if (collided) break;
            }

            if (collided) {
                deadThisTick.push_back(id);
            }
        }

        // 사망 처리 및 꼬리 자르기/먹이 처리
        for (auto const& id : deadThisTick) {
            if (snakes.count(id)) snakes[id].isAlive = false;
        }

        for (auto& [id, snake] : snakes) {
            if (!snake.isAlive) continue;
            
            Point head = snake.body.front();
            bool ate = false;
            int growth = 1;

            for (auto it = foods.begin(); it != foods.end(); ++it) {
                if (head.x == it->pos.x && head.y == it->pos.y) {
                    if (it->type == FoodType::GOLDEN) {
                        snake.score += 500;
                        growth = 1; 
                    } else if (it->type == FoodType::GROWTH) {
                        snake.score += 100;
                        growth = 2;
                    } else {
                        snake.score += 100;
                        growth = 1;
                    }
                    foods.erase(it);
                    ate = true;
                    spawnFood();
                    break;
                }
            }

            if (!ate) {
                snake.body.pop_back();
            } else {
                // 추가 성장 처리 (GROWTH 타입일 경우)
                for (int i = 1; i < growth; ++i) {
                    // 꼬리 위치에 그대로 복사하여 길이만 늘림 (다음 틱에 움직임)
                    snake.body.push_back(snake.body.back());
                }
            }
        }
    }

    json getGameStateJson(int currentTick) {
        json j;
        j["type"] = "S2C_GAME_STATE";
        j["tick"] = currentTick;
        j["snakes"] = json::array();
        
        std::vector<std::pair<int, std::string>> leaderboard;

        for (auto& [id, snake] : snakes) {
            j["snakes"].push_back({
                {"id", snake.id},
                {"nickname", snake.nickname},
                {"body", json::array()},
                {"dir", snake.direction},
                {"isAlive", snake.isAlive},
                {"score", snake.score}
            });
            for (auto& p : snake.body) {
                j["snakes"].back()["body"].push_back({{"x", p.x}, {"y", p.y}});
            }
            if (snake.isAlive) {
                leaderboard.push_back({snake.score, snake.nickname});
            }
        }

        // 리더보드 정렬 (점수 내림차순)
        std::sort(leaderboard.begin(), leaderboard.end(), std::greater<>());
        j["leaderboard"] = json::array();
        for (size_t i = 0; i < std::min(leaderboard.size(), (size_t)5); ++i) {
            j["leaderboard"].push_back({
                {"nickname", leaderboard[i].second},
                {"score", leaderboard[i].first}
            });
        }

        j["foods"] = json::array();
        for (auto& f : foods) {
            j["foods"].push_back({
                {"x", f.pos.x}, 
                {"y", f.pos.y}, 
                {"type", static_cast<int>(f.type)}
            });
        }
        return j;
    }

private:
    int boardWidth, boardHeight;
    std::map<std::string, Snake> snakes;
    std::vector<Food> foods;
};
