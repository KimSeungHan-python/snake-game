// snake-game/server/main.cpp
#include <boost/beast/core.hpp>
#include <boost/beast/websocket.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/strand.hpp>
#include <boost/asio/steady_timer.hpp>
#include <iostream>
#include <string>
#include <memory>
#include <vector>
#include <deque>
#include <map>
#include <nlohmann/json.hpp>
#include "GameEngine.hpp"

namespace beast = boost::beast;
namespace http = beast::http;
namespace websocket = beast::websocket;
namespace net = boost::asio;
using tcp = boost::asio::ip::tcp;
using json = nlohmann::json;

class Server; // 전방 선언

class Session : public std::enable_shared_from_this<Session> {
    websocket::stream<beast::tcp_stream> ws;
    beast::flat_buffer buffer;
    std::string sessionId;
    Server* server;
    std::deque<std::shared_ptr<std::string>> write_queue;
    bool closed = false;

public:
    explicit Session(tcp::socket&& socket, Server* srv) 
        : ws(std::move(socket)), server(srv) {}

    void run() {
        ws.set_option(websocket::stream_base::timeout::suggested(beast::role_type::server));
        ws.async_accept(beast::bind_front_handler(&Session::on_accept, shared_from_this()));
    }

    void on_accept(beast::error_code ec) {
        if (ec) return;
        read();
    }

    void read() {
        ws.async_read(buffer, beast::bind_front_handler(&Session::on_read, shared_from_this()));
    }

    void on_read(beast::error_code ec, std::size_t bytes_transferred) {
        if (ec) {
            cleanup();
            return;
        }

        auto msg = beast::buffers_to_string(buffer.data());
        buffer.consume(buffer.size());
        try {
            auto j = json::parse(msg);
            handle_message(j);
        } catch (...) {}
        if (!closed) read();
    }

    void handle_message(const json& j);
    void send(const std::string& msg);
    void do_write();
    void on_write(beast::error_code ec, std::size_t bytes_transferred);
    void cleanup();

    std::string getSessionId() const { return sessionId; }
};

class Server {
    net::io_context& ioc;
    tcp::acceptor acceptor;
    std::map<std::string, std::shared_ptr<Session>> player_sessions;
    GameEngine engine;
    net::steady_timer timer;
    int currentTick = 0;

public:
    Server(net::io_context& ioc, unsigned short port) 
        : ioc(ioc), acceptor(ioc, {tcp::v4(), port}), engine(40, 30), timer(ioc) {
        do_accept();
        schedule_tick();
    }

    void do_accept() {
        acceptor.async_accept(net::make_strand(ioc), [this](beast::error_code ec, tcp::socket socket) {
            if (!ec) {
                std::make_shared<Session>(std::move(socket), this)->run();
            }
            do_accept();
        });
    }

    void on_login(const std::string& id, const std::string& nickname, std::shared_ptr<Session> session) {
        player_sessions[id] = session;
        engine.addPlayer(id, nickname);
        std::cout << "Player Joined: " << id << " (" << nickname << ")" << std::endl;
    }

    void on_input(const std::string& id, const std::string& dir) {
        engine.updateDirection(id, dir);
    }

    void remove_session(const std::string& id) {
        if (!id.empty() && player_sessions.count(id)) {
            player_sessions.erase(id);
            engine.removePlayer(id);
            std::cout << "Player Left & Cleaned: " << id << std::endl;
        }
    }

    void schedule_tick() {
        timer.expires_after(std::chrono::milliseconds(50));
        timer.async_wait([this](beast::error_code ec) {
            if (!ec) {
                engine.tick();
                currentTick++;
                auto state = engine.getGameStateJson(currentTick).dump();
                for (auto const& [id, session] : player_sessions) {
                    session->send(state);
                }
                schedule_tick();
            }
        });
    }
};

// Session 메서드 구현부
void Session::handle_message(const json& j) {
    if (!j.contains("type")) return;
    std::string type = j["type"];
    if (type == "C2S_LOGIN") {
        sessionId = j["sessionId"];
        std::string nickname = j.value("nickname", "");
        server->on_login(sessionId, nickname, shared_from_this());
    } else if (type == "C2S_INPUT_DIRECTION") {
        server->on_input(sessionId, j["direction"]);
    }
}

void Session::send(const std::string& msg) {
    if (closed) return;
    auto ss = std::make_shared<std::string>(msg);
    net::post(ws.get_executor(), [this, self = shared_from_this(), ss]() {
        if (closed) return;
        write_queue.push_back(ss);
        if (write_queue.size() == 1) {
            do_write();
        }
    });
}

void Session::do_write() {
    if (closed) return;
    ws.async_write(net::buffer(*write_queue.front()),
        beast::bind_front_handler(&Session::on_write, shared_from_this()));
}

void Session::on_write(beast::error_code ec, std::size_t bytes_transferred) {
    if (ec) {
        cleanup();
        return;
    }
    if (closed) return;
    write_queue.pop_front();
    if (!write_queue.empty()) {
        do_write();
    }
}

void Session::cleanup() {
    if (closed) return;
    closed = true;
    server->remove_session(sessionId);
}

int main() {
    try {
        net::io_context ioc{1};
        Server server(ioc, 8080);
        std::cout << "Snake Game Server running on port 8080..." << std::endl;
        ioc.run();
    } catch (std::exception const& e) {
        std::cerr << "Fatal Error: " << e.what() << std::endl;
        return EXIT_FAILURE;
    }
    return 0;
}
