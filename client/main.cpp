
#include <iostream>

#include "raylib.h"
#include "asio.hpp"


#include "Includes/Player.hpp"
#include "Includes/TCPConnetion.hpp"
#include "Includes/ClientSettings.hpp"
#include "Includes/IPaddress.hpp"


int main()
{
	std::array<std::optional<Player>, ClSettings::MAX_PLAYERS> onlinePlrs;

    int port{};
	std::cout << "Enter port number: \n";
    std::cin >> port;

    asio::io_context mainContext;
	TcpHandler tcpConn{mainContext, {"127.0.0.1", 10000}, onlinePlrs};
	tcpConn.startReading();

    while (tcpConn.getPlayerId() == 0)
    {
		mainContext.poll();
    }


    InitWindow(720, 720, "Client");



    Player plr{0};


    while (!WindowShouldClose())
    {
		mainContext.poll();

        BeginDrawing();
        ClearBackground(WHITE);
        plr.Update();
		for (auto& onlinePlr : onlinePlrs)
		{
            if (onlinePlr)
            {
				onlinePlr->Draw();
            }
		}
        EndDrawing();
    }

    CloseWindow();

}