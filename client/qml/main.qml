import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import com.mycompany.chat 1.0

ApplicationWindow {
    id: root
    visible: true
    width: 400
    height: 600
    title: "========QML/C++ 聊天客户端=========="

    ChatClient {
        id: chatClient
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 10

        // 区域 1: 顶部连接/断开区域
        RowLayout {
            Layout.fillWidth: true

            TextField {
                id: serverIp
                Layout.fillWidth: true
                text: "127.0.0.1"
                placeholderText: "服务器 IP 地址"
            }            
            TextField {
                id: serverPort
                Layout.fillWidth: true
                text: "8080"
                placeholderText: "服务器端口"
                validator: IntValidator { bottom: 1; top: 65535 }
            }

            Button {
                id: connectButton
                text: {
                    if (chatClient.connecting) return "连接中..."
                    if (chatClient.connected) return "断开"
                    return "连接"
                }
                enabled: !chatClient.connecting

                onClicked: {
                    if (chatClient.connected) {
                        chatClient.disconnectFromServer()
                    } else {
                        chatClient.connectToServer(serverIp.text, serverPort.text)
                    }
                }

                // property bool pressedManually: false
                // onPressed: pressedManually = true
                // onReleased: pressedManually = false

                // Connections {
                //     target: chatClient
                //     function onConnectionStatusChanged() {
                //         connectButton.pressedManually = false
                //     }
                // }
            }
        }

        // 区域 2: 聊天消息显示区域
        ListView {
            id: messageView
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true

            model: chatClient.messageModel

            delegate: Text {
                width: messageView.width - 10
                text: modelData
                wrapMode: Text.WordWrap
                padding: 5
            }
            
            Component.onCompleted: {
                chatClient.messageModelChanged.connect(function() {
                    if (count > 0) {
                        positionViewAtEnd();
                    }
                })
            }
        }

        // 区域 3: 底部输入和发送区域
        RowLayout {
            Layout.fillWidth: true

            TextField {
                id: messageInput
                Layout.fillWidth: true
                placeholderText: "输入消息..."
                
                onAccepted: {
                    if (chatClient.connected && text.length > 0) {
                        chatClient.sendMessage(text)
                        text = ""
                    }
                }
            }

            Button {
                text: "发送"
                enabled: chatClient.connected && messageInput.text.length > 0
                onClicked: {
                    chatClient.sendMessage(messageInput.text)
                    messageInput.text = ""
                    messageInput.forceActiveFocus()
                }
            }
        }
    }
}