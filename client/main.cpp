
#include <iostream>
#include <ranges>

#include "raylib.h"
#include "asio.hpp"


#include "Includes/Player.hpp"
#include "Includes/TCPConnetion.hpp"
#include "Includes/ClientSettings.hpp"
#include "Includes/IPaddress.hpp"


struct colorRec
{
	Rectangle body;
	Color color;
};

int main()
{
	std::array<std::optional<Player>, ClSettings::MAX_PLAYERS> onlinePlrs;
	std::array<colorRec, 4> colors;

	auto rand_float = [](const float a, const float b) { return float(rand()) / float(RAND_MAX) * (b - a) + a; };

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

		for (const auto& colorBox : colors)
		{
			DrawRectangleRec(colorBox.body, colorBox.color);
			if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), colorBox.body))
			{
				plr.setPlayerColor(colorBox.color);
				tcpConn.playerChangeColor(colorBox.color);
			}
		}


        EndDrawing();
    }

    CloseWindow();

}