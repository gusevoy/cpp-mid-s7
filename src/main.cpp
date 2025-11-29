#include "headers.h"

#include <boost/asio.hpp>
#include <boost/asio/buffer.hpp>
#include <boost/asio/buffers_iterator.hpp>
#include <boost/asio/co_spawn.hpp>
#include <boost/asio/completion_condition.hpp>
#include <boost/asio/detached.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/io_service.hpp>
#include <boost/asio/read.hpp>
#include <boost/asio/read_until.hpp>
#include <boost/asio/use_awaitable.hpp>

#include <boost/asio/write.hpp>
#include <iostream>
#include <print>
#include <stdexcept>
#include <streambuf>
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

std::string_view to_string_view(boost::asio::streambuf& buf) {
    return std::string_view(boost::asio::buffer_cast<const char*>(buf.data()), boost::asio::buffer_size(buf.data()));
}

awaitable<void> transfer_data(tcp::socket& from, tcp::socket& to, boost::asio::streambuf& buf) {
    auto optional_content_length = findContentLength(to_string_view(buf));

    // в любом случае пересылаем всё из буфера
    co_await boost::asio::async_write(to, buf, use_awaitable);
    buf.consume(buf.size());

    // если нет заголовка Content-Length, на этом заканчиваем
    if (!optional_content_length.has_value()) {
        co_return;
    }

    // content_length - это только тело запроса, поэтому определяем, какую часть тела уже переслали
    size_t content_length = optional_content_length.value();
    size_t pos = to_string_view(buf).find(delimiter);
    if (pos != std::string_view::npos) {
        size_t headers_size = pos + delimiter.size();
        auto body_in_buf_size = buf.size() - headers_size;
        if (body_in_buf_size >= content_length) {
            content_length = 0;
        } else {
            content_length -= body_in_buf_size;
        }
    }

    // читаем и отправляем, пока не считали нужное количество остатков тела
    while (content_length > 0) {
        size_t bytes_to_read = std::min(content_length, buf.max_size());
        size_t bytes_read = co_await from.async_read_some(buf.prepare(bytes_to_read), use_awaitable);
        buf.commit(bytes_read);
        co_await async_write(to, buf, use_awaitable);
        buf.consume(buf.size());
        if (bytes_read >= content_length) {
            content_length = 0;
        } else {
            content_length -= bytes_read;
        }
    }
}

awaitable<void> session(tcp::socket client_socket, io_context& io_context) {
    tcp::socket server_socket{io_context};
    try {
        std::println(stderr, "Session begins...");
        boost::asio::streambuf buf{16 * 1024};

        // читаем заголовок входящего сообщения
        co_await boost::asio::async_read_until(client_socket, buf, delimiter, use_awaitable);
        auto [server_host, server_port] = findHostPort(to_string_view(buf));
        if (server_host.empty()) {
            throw std::runtime_error("Host header not found.");
        }
        std::println(stderr, "Proxying to {}:{}.", server_host, server_port);

        // разрешаем имя запрашиваемого хоста
        tcp::resolver resolver(io_context);
        auto endpoints = co_await resolver.async_resolve(server_host, server_port, use_awaitable);

        // подключаемся к запрашиваемому хосту
        auto server_endpoint = co_await boost::asio::async_connect(server_socket, endpoints, use_awaitable);
        std::cout << "Connected to target host " << server_endpoint << "." << std::endl;

        // отсылаем заголовок и тело(если есть) входящего сообщения запрашиваемому хосту
        co_await transfer_data(client_socket, server_socket, buf);

        // читаем заголовок ответа запрашиваемого сервера
        co_await boost::asio::async_read_until(server_socket, buf, delimiter, use_awaitable);

        // отсылаем ответ и тело(если есть) клиенту
        co_await transfer_data(server_socket, client_socket, buf);
    } catch (const std::exception& e) {
        std::println(stderr, "Session error: {}", e.what());
    }

    if (client_socket.is_open()) {
        client_socket.close();
    }
    if (server_socket.is_open()) {
        server_socket.close();
    }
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
                co_spawn(io_context_, session(std::exchange(socket_, tcp::socket{io_context_}), io_context_),
                         boost::asio::detached);
                // co_spawn(io_context_, session(std::move(socket_), io_context_), boost::asio::detached);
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
