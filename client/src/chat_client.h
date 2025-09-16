#ifndef CHAT_CLIENT_H
#define CHAT_CLIENT_H

#include <QObject>
#include <QStringList>
#include <QTcpSocket>

// ChatClient 类必须继承自 QObject 才能使用信号和槽机制
class ChatClient : public QObject
{
    Q_OBJECT

    // Q_PROPERTY 宏将一个 C++ 成员变量暴露给 QML
    // QML 可以直接绑定到这个属性，当它在 C++ 中改变时，UI 会自动更新
    // READ: 指定读取属性值的 C++ 函数
    // NOTIFY: 指定当属性值改变时，需要发射的信号
    Q_PROPERTY(bool connected READ isConnected NOTIFY connectionStatusChanged)
    Q_PROPERTY(QStringList messageModel READ messageModel NOTIFY messageModelChanged)
     // 【新增】一个属性，用于表示是否正处于“连接中”的状态
    Q_PROPERTY(bool connecting READ isConnecting NOTIFY connectingChanged)

public:
    explicit ChatClient(QObject *parent = nullptr);

    // Q_INVOKABLE 宏将一个 C++ 成员函数暴露给 QML
    // 这使得我们可以在 QML 中像调用 JavaScript 函数一样调用这个 C++ 函数
    Q_INVOKABLE void connectToServer(const QString &address, quint16 port);
    Q_INVOKABLE void disconnectFromServer();
    Q_INVOKABLE void sendMessage(const QString &message);

    // 属性的 READ 函数
    bool isConnected() const;
    QStringList messageModel() const;
    // 必须在这里声明 Q_PROPERTY 中 READ 关键字指向的函数。
    bool isConnecting() const; 


signals:
    // 自定义信号，用于通知 QML 发生了某些事件
    void connectionStatusChanged(); // 连接状态改变信号
    void messageModelChanged();     // 聊天记录模型改变信号
    void connectingChanged(); // 【新增】对应的通知信号


private slots:
    // 用于处理 QTcpSocket 信号的槽函数
    void onConnected();
    void onDisconnected();
    void onReadyRead(); // 当 socket 有新数据可读时触发
    void onError(QAbstractSocket::SocketError socketError);

private:
    QTcpSocket* m_socket;      // 用于网络通信的 socket 对象
    bool m_connected;          // 标志当前是否已连接
    QStringList m_messages;    // 存储所有聊天消息的列表
    bool m_connecting; // 【新增】成员变量
};

#endif // CHAT_CLIENT_H