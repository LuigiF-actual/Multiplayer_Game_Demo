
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
#include <raygui.h>

struct colorRec
{
	Rectangle body;
	Color color;
};

std::optional<IPandPort> getServerAddress()
{
	// GuiTextBox needs a writable buffer, including space for '\0'.
	char address[64] = "127.0.0.1";
	int port = 10000;

	bool editingAddress = false;
	bool editingPort = false;
	std::string errorMessage;

	GuiSetStyle(DEFAULT, TEXT_SIZE, 24);

	while (!WindowShouldClose())
	{
		bool connectClicked = false;

		BeginDrawing();
		ClearBackground(RAYWHITE);

		GuiLabel({100, 100, 300, 30}, "Server IPv4 address");
		if (GuiTextBox({100, 140, 400, 40}, address, sizeof(address), editingAddress) == 1)
		{
			editingAddress = !editingAddress;
		}

		GuiLabel({100, 210, 300, 30}, "Port");
		if (GuiValueBox({100, 250, 200, 40}, nullptr, &port, 1, 65535, editingPort) == 1)
		{
			editingPort = !editingPort;
		}

		if (GuiButton({100, 340, 200, 50}, "Connect") == 1)
		{
			connectClicked = true;
		}

		if (!errorMessage.empty())
		{
			DrawText(errorMessage.c_str(), 100, 420, 20, RED);
		}

		EndDrawing();

		if (connectClicked)
		{
			std::error_code error;
			asio::ip::make_address_v4(address, error);

			if (error)
			{
				errorMessage = "Enter a valid IPv4 address.";
			}
			else if (port < 1 || port > 65535)
			{
				errorMessage = "Port must be between 1 and 65535.";
			}
			else
			{
				return IPandPort{address, port};
			}
		}
	}
	return std::nullopt;
}

int main()
{
	std::array<std::optional<Player>, ClSettings::MAX_PLAYERS> onlinePlrs;
	std::array<colorRec, 4> colors;

	auto randColor = []() { return static_cast<unsigned char>(rand() % 256); };

	for (const auto& [index, item] : std::views::enumerate(colors))
	{
		item = {{static_cast<float>(index) * 100.5f, 0.0f, 100.0f, 100.0f},
		        {randColor(), randColor(), randColor(), 255}};
	}

    InitWindow(720, 720, "Client");

	auto address = getServerAddress();
	if (!address) { CloseWindow(); return 0; }
	IPandPort svAddr = *address;

    asio::io_context mainContext;
	TcpHandler tcpConn{mainContext, svAddr, onlinePlrs};
	tcpConn.startReading();


    while (tcpConn.getPlayerId() == 0 && !tcpConn.failed() && !WindowShouldClose())
    {
		mainContext.poll();
		BeginDrawing();
		ClearBackground(RAYWHITE);
		DrawText("Connecting...", 20, 20, 20, BLACK);
		EndDrawing();
    }
	if (tcpConn.failed() || WindowShouldClose()) { CloseWindow(); return 1; }
    Player plr{tcpConn.getPlayerId()};

	UdpConnection udpConn{mainContext, svAddr, onlinePlrs, plr};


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

        EndDrawing();
    }

    CloseWindow();

}
