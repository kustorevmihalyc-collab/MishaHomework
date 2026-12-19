#define WIN32_LEAN_AND_MEAN
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <fstream>
#include <string>
#include <deque>
#include <chrono>
#include <ctime>
#include <sstream>
#include <iomanip>
#pragma comment(lib, "ws2_32.lib")

static std::string Now()
{
    auto t = std::chrono::system_clock::now();
    std::time_t tt = std::chrono::system_clock::to_time_t(t);
    std::tm tmv{};
    localtime_s(&tmv, &tt);
    std::ostringstream oss;
    oss << std::put_time(&tmv, "%H:%M:%S");
    return oss.str();
}

static void Log(const std::string& tag, const std::string& msg)
{
    std::cout << "[" << Now() << "] [" << tag << "] " << msg << std::endl;
}

static std::string Err() { return std::to_string(WSAGetLastError()); }

int main()
{
    setlocale(LC_ALL, "");
    Log("INIT", "запуск клиента");

    const int MAX_BUFFER = 10;
    const int BATCH = 3;

    WSADATA wsaData;
    int result = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (result != 0) {
        Log("INIT", "WSAStartup failed: " + std::to_string(result));
        return 1;
    }
    Log("INIT", "Winsock инициализирован");

    std::cout << "socket init \n";
    SOCKET sok1 = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sok1 == INVALID_SOCKET)
    {
        Log("SOCKET", "INVALID_SOCKET, ошибка " + Err());
        WSACleanup();
        return 1;
    }

    u_long mod = 1;
    if (ioctlsocket(sok1, FIONBIO, &mod) == SOCKET_ERROR)
    {
        Log("SOCKET", "ioctlsocket failed: " + Err());
        WSACleanup();
        return 1;
    }
    std::cout << "SOCKET_CREATE \n";
    Log("SOCKET", "сокет создан, режим — неблокирующий (FIONBIO)");

    sockaddr_in serverAdress{};
    serverAdress.sin_family = AF_INET;
    serverAdress.sin_port = htons(8080);
    inet_pton(AF_INET, "127.0.0.1", &serverAdress.sin_addr);
    Log("NET", "адрес сервера: 127.0.0.1:8080");

    result = connect(sok1, (sockaddr*)&serverAdress, sizeof(serverAdress));
    if (result == SOCKET_ERROR) {

        Log("CONNECT", "ошибка connect: " + Err());
        std::cout << std::to_string(WSAGetLastError());
        closesocket(sok1);
        WSACleanup();
        return 1;
    }
    Log("CONNECT", "connect выполнен");

    /*/std::string message = "PINGYE";
    int sent = send(sok1, message.c_str(), (int)message.size(), 0);
    if (sent == SOCKET_ERROR) {
        std::cout<<("Ошибка send: " + std::to_string(WSAGetLastError()));
    }
    else {
        std::cout << ("Отправлено байт: " + std::to_string(sent));
    }/*/

    std::deque<std::string> recvBuffer;
    int processedTotal = 0;
    int receivedTotal = 0;
    int overflowCount = 0;
    int idleRounds = 0;

    for (int i = 0; i < 12; i++)
    {
        std::string Message = "goida" + std::to_string(i);
        //  int sent = send(sok1, Message.c_str(), (int)Message.size(), 0);
        int sent = sendto(sok1, Message.c_str(), (int)Message.size(), 0,
            (sockaddr*)&serverAdress, sizeof(serverAdress));

        if (sent == SOCKET_ERROR) {
            int err = WSAGetLastError();
            if (err == WSAEWOULDBLOCK) {
                Log("SEND", "WSAEWOULDBLOCK: буфер отправки занят, повтор через 50 мс");
                Sleep(50);
                --i;
                continue;
            }
            Log("SEND", "ошибка sendto: " + std::to_string(err));
            continue;
        }
        Log("SEND", "отправлено \"" + Message + "\" (" + std::to_string(sent) + " байт)");
        Sleep(30);
    }
    Log("SEND", "все сообщения отправлены");

    char buffer[1024] = { 0 };
    while (true)
    {
        int received = recv(sok1, buffer, sizeof(buffer) - 1, 0);
        if (received == SOCKET_ERROR) {
            int err = WSAGetLastError();
            if (err == WSAEWOULDBLOCK) {
                ++idleRounds;
                if (idleRounds == 1) Log("RECV", "WSAEWOULDBLOCK: данных пока нет, жду...");
                Sleep(100);
                if (idleRounds > 50) {
                    Log("RECV", "данные кончились, выхожу из цикла приёма");
                    break;
                }
                continue;
            }
            Log("RECV", "ошибка recv: " + std::to_string(err));
            break;
        }
        else if (received == 0) {
            Log("RECV", "сервер закрыл соединение");
            break;
        }
        idleRounds = 0;

        std::string msg(buffer, received);
        ++receivedTotal;
        recvBuffer.push_back(msg);
        Log("RECV", "принято \"" + msg + "\" | в буфере: " +
            std::to_string(recvBuffer.size()) + "/" + std::to_string(MAX_BUFFER));

        if ((int)recvBuffer.size() > MAX_BUFFER) {
            ++overflowCount;
            Log("OVERFLOW", "ПЕРЕПОЛНЕНИЕ! В буфере " + std::to_string(recvBuffer.size()) +
                " сообщений (лимит " + std::to_string(MAX_BUFFER) + "). Очищаю буфер.");
            recvBuffer.clear();
            Log("OVERFLOW", "буфер очищен (" + std::to_string(overflowCount) + "-е переполнение)");
        }

        while ((int)recvBuffer.size() >= BATCH) {
            Log("PROCESS", "--- партия из " + std::to_string(BATCH) + " пакетов ---");
            for (int k = 0; k < BATCH; ++k) {
                Log("PROCESS", "обработано: \"" + recvBuffer.front() + "\"");
                recvBuffer.pop_front();
                ++processedTotal;
            }
        }
    }

    if (!recvBuffer.empty()) {
        Log("PROCESS", "остаток буфера (" + std::to_string(recvBuffer.size()) + " шт.), обрабатываю");
        for (const auto& m : recvBuffer) {
            Log("PROCESS", "обработано: \"" + m + "\"");
            ++processedTotal;
        }
        recvBuffer.clear();
    }

    closesocket(sok1);
    WSACleanup();
    Log("SHUTDOWN", "Соединение закрыто, Winsock очищен");
    Log("SHUTDOWN", "итог: принято " + std::to_string(receivedTotal) +
        ", обработано " + std::to_string(processedTotal) +
        ", переполнений " + std::to_string(overflowCount));
    return 0;
}