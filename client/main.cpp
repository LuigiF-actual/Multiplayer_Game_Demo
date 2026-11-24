
#include <iostream>
#include <ranges>

#include "raylib.h"
#include "raymath.h"
#include "asio.hpp"


#include "Includes/Player.hpp"
#include "Includes/TCPConnetion.hpp"
#include "Includes/ClientSettings.hpp"
#include "Includes/IPaddress.hpp"
#include "Includes/UDPConnection.hpp"

#define RAYGUI_IMPLEMENTATION
#include "raygui.h"

struct colorRec
{
	Rectangle body;
	Color color;
};


int main()
{
	std::array<std::optional<Player>, ClSettings::MAX_PLAYERS> onlinePlrs;
	std::array<colorRec, 4> colors;

	auto randColor = []() { return (unsigned char)(rand() % 256); };

	for (const auto& [index, item] : std::views::enumerate(colors))
	{
		item = {{static_cast<float>(index) * 100.5f, 0.0f, 100.0f, 100.0f},
		        {randColor(), randColor(), randColor(), 255}};
	}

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
    Player plr{tcpConn.getPlayerId()};

	UdpConnection udpConn{mainContext, {"127.0.0.1", 10000}, onlinePlrs, plr};

    InitWindow(720, 720, "Client");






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
				onlinePlr->MoveToTarget();
				onlinePlr->Draw();
            }
		}

		for (const auto& colorBox : colors)
		{
			DrawRectangleRec(colorBox.body, colorBox.color);
			if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), colorBox.body))
			{
				plr.setPlayerColor(colorBox.color);
				tcpConn.playerChangeColor(colorBox.color);
			}
		}

		if (IsKeyDown(KEY_I))
		{
			plr.setPlayerPos(Vector2MoveTowards(plr.PlayerPos(), {0.0f, 0.0f}, 500*GetFrameTime()));
		}

        EndDrawing();
    }

    CloseWindow();

}