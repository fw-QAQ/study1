#include <iostream>
#include <fstream>
#include <iterator>
#include <string>

#include <websocketpp/config/asio_no_tls.hpp>
#include <websocketpp/server.hpp>

using namespace std;

typedef websocketpp::server<websocketpp::config::asio> websocketsvr;
typedef websocketsvr::message_ptr message_ptr;

using websocketpp::lib::placeholders::_1;
using websocketpp::lib::placeholders::_2;
using websocketpp::lib::bind;

// 1. WebSocket 连接建立成功的回调
void OnOpen(websocketsvr *server,
            websocketpp::connection_hdl hdl)
{
    cout << "[Server] WebSocket 连接成功" << endl;
}

// 2. WebSocket 连接关闭的回调
void OnClose(websocketsvr *server,
             websocketpp::connection_hdl hdl)
{
    cout << "[Server] WebSocket 连接关闭" << endl;
}

// 3. WebSocket 收到消息的回调
void OnMessage(websocketsvr *server,
               websocketpp::connection_hdl hdl,
               message_ptr msg)
{
    // 获取收到的消息内容
    string payload = msg->get_payload();

    cout << "[Server] 收到消息: "
         << payload << endl;

    // 将收到的消息原样返回给客户端
    websocketpp::lib::error_code ec;

    server->send(
        hdl,
        payload,
        msg->get_opcode(),
        ec
    );

    if (ec)
    {
        cerr << "[Server] 发送失败: "
             << ec.message() << endl;
    }
}

// 4. WebSocket 连接失败的回调
void OnFail(websocketsvr *server,
            websocketpp::connection_hdl hdl)
{
    cout << "[Server] WebSocket 连接异常" << endl;
}

// 5. 普通 HTTP 请求处理回调
void OnHttp(websocketsvr *server,
            websocketpp::connection_hdl hdl)
{
    cout << "[Server] 收到 HTTP 请求" << endl;

    // 获取当前连接对象
    websocketsvr::connection_ptr con =
        server->get_con_from_hdl(hdl);

    // 加载用于测试的 HTML 页面
    ifstream fin("client.html", ios::binary);

    if (!fin)
    {
        con->set_status(
            websocketpp::http::status_code::internal_server_error
        );

        con->set_body("Cannot open client.html");
        return;
    }

    string html(
        (istreambuf_iterator<char>(fin)),
        istreambuf_iterator<char>()
    );

    // 设置 HTTP 响应
    con->set_body(html);
    con->set_status(websocketpp::http::status_code::ok);
    con->append_header(
        "Content-Type",
        "text/html; charset=utf-8"
    );
}

int main()
{
    // 1. 创建 WebSocketpp 服务器
    websocketsvr server;

    // 2. 关闭普通访问日志
    server.set_access_channels(
        websocketpp::log::alevel::none
    );

    // 3. 初始化 Asio
    server.init_asio();

    // 4. 注册 HTTP 回调
    server.set_http_handler(
        bind(&OnHttp, &server, _1)
    );

    // 5. 注册 WebSocket 回调
    server.set_open_handler(
        bind(&OnOpen, &server, _1)
    );

    server.set_close_handler(
        bind(&OnClose, &server, _1)
    );

    server.set_message_handler(
        bind(&OnMessage, &server, _1, _2)
    );

    server.set_fail_handler(
        bind(&OnFail, &server, _1)
    );

    // 6. 监听 8888 端口
    server.listen(8888);

    // 7. 开始接收 TCP 连接
    server.start_accept();

    cout << "[Server] Listening on port 8888"
         << endl;

    // 8. 运行服务器事件循环
    server.run();

    return 0;
} 