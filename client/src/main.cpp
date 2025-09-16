#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include "chat_client.h" // 包含我们的后端类

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    // **关键步骤**: 将 C++ 类注册到 QML 类型系统
    // 参数:
    // 1. 模块名 (URI): "com.mycompany.chat" - 在 QML 中 import 时使用
    // 2. 主版本号: 1
    // 3. 次版本号: 0
    // 4. QML 中的类型名: "ChatClient"
    qmlRegisterType<ChatClient>("com.mycompany.chat", 1, 0, "ChatClient");

    QQmlApplicationEngine engine;
    
    // 加载主 QML 文件
    // qrc:/ 是指向资源文件系统的路径
    const QUrl url(QStringLiteral("qrc:/qml/main.qml"));
    
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreated,
        &app, [url](QObject *obj, const QUrl &objUrl) {
            if (!obj && url == objUrl)
                QCoreApplication::exit(-1);
        }, Qt::QueuedConnection);
    engine.load(url);

    return app.exec();
}