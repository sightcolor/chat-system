#include "chat_client.h"
#include <QHostAddress>

ChatClient::ChatClient(QObject *parent)
    : QObject(parent), m_socket(new QTcpSocket(this)), m_connected(false), m_connecting(false)
{
    // 将 QTcpSocket 的信号连接到我们自定义的槽函数
    connect(m_socket, &QTcpSocket::connected, this, &ChatClient::onConnected);
    connect(m_socket, &QTcpSocket::disconnected, this, &ChatClient::onDisconnected);
    connect(m_socket, &QTcpSocket::readyRead, this, &ChatClient::onReadyRead);
    // 连接错误处理信号
    connect(m_socket, &QAbstractSocket::errorOccurred, this, &ChatClient::onError);
}

// --- Q_INVOKABLE 方法实现 ---

void ChatClient::connectToServer(const QString &address, quint16 port) {
    if (m_socket->state() == QAbstractSocket::UnconnectedState) {
        // 在开始连接时，设置状态并发出信号
        m_connecting = true;
        m_socket->connectToHost(address, port);
    }
}

void ChatClient::disconnectFromServer() {
    m_socket->disconnectFromHost();
}

void ChatClient::sendMessage(const QString &message) {
    if (m_socket->state() == QAbstractSocket::ConnectedState && !message.trimmed().isEmpty()) {
        // 将 QString 转换为 UTF-8 编码的字节数组并发送
        m_socket->write(message.toUtf8());
    }
}

// --- 属性 READ 函数实现 ---

bool ChatClient::isConnected() const {
    return m_connected;
}

QStringList ChatClient::messageModel() const {
    return m_messages;
}

// 它应该和 isConnected()、messageModel() 这些函数放在一起。
bool ChatClient::isConnecting() const {
    return m_connecting;
}

// --- 私有槽函数实现 ---

void ChatClient::onConnected() {
    m_connected = true;
    m_connecting = false; // 【修改】连接成功，结束“连接中”状态
    m_messages.append("已成功连接到服务器。");
    // 发射信号，通知 QML 属性已更新
    emit connectionStatusChanged();
    emit connectingChanged(); // 【修改】发出信号
    emit messageModelChanged();
}

void ChatClient::onDisconnected() {
    m_connected = false;
    m_connecting = false; // 【修改】断开，结束“连接中”状态
    m_messages.append("已从服务器断开。");
    // 发射信号，通知 QML 属性已更新
    emit connectionStatusChanged();
    emit connectingChanged(); // 【修改】发出信号
    emit messageModelChanged();
}

// 核心：处理从服务器收到的数据
void ChatClient::onReadyRead() {
    // 读取 socket 缓冲区中的所有数据
    QByteArray data = m_socket->readAll();
    // 将字节数组转换为 QString（假设服务器发送的是UTF-8编码）
    QString message = QString::fromUtf8(data);

    // 将新消息添加到消息列表中
    m_messages.append(message);
    // 发射信号，通知 QML 更新 ListView
    emit messageModelChanged();
}

void ChatClient::onError(QAbstractSocket::SocketError socketError)
{
    if (m_connecting) {
        m_connecting = false; // 【修改】连接出错，结束“连接中”状态
        emit connectingChanged(); // 【修改】发出信号
    }
    // 在消息列表中显示错误信息
    Q_UNUSED(socketError); // <--- 使用 Q_UNUSED 宏告诉编译器我们有意不使用这个参数
    m_messages.append("错误: " + m_socket->errorString());
    emit messageModelChanged();
}