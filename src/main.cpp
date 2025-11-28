#include "headers.h"

#include <boost/asio.hpp>
#include <boost/asio/co_spawn.hpp>
#include <boost/asio/detached.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/io_service.hpp>
#include <boost/asio/read_until.hpp>
#include <boost/asio/use_awaitable.hpp>

#include <iostream>
#include <string_view>

using boost::asio::async_read_until;
using boost::asio::awaitable;
using boost::asio::buffer;
using boost::asio::co_spawn;
using boost::asio::dynamic_buffer;
using boost::asio::io_context;
using boost::asio::transfer_at_least;
using boost::asio::use_awaitable;
using boost::asio::ip::tcp;
using boost::system::error_code;

constexpr std::string_view delimiter = "\r\n\r\n";

awaitable<void> session(tcp::socket client_socket, io_context& io_context) {
    // code here
    // try {
    //     boost::asio::streambuf buffer;

    //     // Читаем данные до разделителя
    //     co_await async_read_until(client_socket, buffer, delimiter, use_awaitable);

    //     // Обрабатываем полученные данные
    //     std::istream stream(&buffer);
    //     std::string request;
    //     std::getline(stream, request);

    //     // Здесь можно добавить логику обработки запроса
    //     std::cout << "Received request: " << request << std::endl;

    //     // Пример ответа
    //     std::string response = "HTTP/1.1 200 OK\r\n\r\nHello from proxy server!";
    //     co_await client_socket.async_send(buffer(response.data(), response.size()), use_awaitable);

    // } catch (const std::exception &e) {
    //     std::cerr << "Session exception: " << e.what() << std::endl;
    // }
}

class Server {
public:
    Server(io_context& io_context, short port)
        : io_context_(io_context), acceptor_(io_context, tcp::endpoint(tcp::v4(), port)), socket_(io_context) {
        do_accept();
    }

private:
    void do_accept() {
        acceptor_.async_accept(socket_, [this](error_code ec) {
            // code here
            if (!ec) {
                co_spawn(io_context_, session(std::move(socket_), io_context_), boost::asio::detached);
            } else {
                std::cerr << "Accept error: " << ec.message() << std::endl;
            }
            do_accept();
        });
    }

    io_context& io_context_;
    tcp::acceptor acceptor_;
    tcp::socket socket_;
};

int main(int argc, char* argv[]) {
    try {
        if (argc != 2) {
            std::cerr << "Usage: proxy_server";
            std::cerr << " <listen_port>\n";
            return 1;
        }
        io_context io_context(1);
        Server server(io_context, std::atoi(argv[1]));
        io_context.run();

    } catch (const std::exception& e) {
        std::cerr << "Exception: " << e.what() << std::endl;
    }
}
