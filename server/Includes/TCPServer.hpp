#pragma once

#include <ctime>
#include <functional>
#include <iostream>
#include <memory>
#include <string>
#include <ranges>
#include <functional>
#include <format>

#include <thread>

#include "asio.hpp"

#include "ColorDef.hpp"


using asio::ip::tcp;

class tcp_connection : public std::enable_shared_from_this<tcp_connection>
{
  public:
	typedef std::shared_ptr<tcp_connection> pointer;

	static pointer create(asio::io_context& t_IoContext)
	{
		return pointer{new tcp_connection(t_IoContext)};
	}

	tcp::socket& socket()
	{
		return m_Socket;
	}

	void start(int t_NewId)
	{
		std::cout << "Sending new ID to new player\n";
		m_Message = "NEWID," + std::to_string(t_NewId) + "\n";
		auto self = shared_from_this();

		asio::async_write(m_Socket, asio::buffer(m_Message),
		                  [self](const std::error_code& e, size_t b) { self->handle_write(e, b); });

		m_ConnectionId = t_NewId;
	}

	void newPlayerConnected(int t_NewPlrId)
	{
		m_NewPlrMsg = std::format("NEWPLAYER,{}\n", t_NewPlrId);
		auto self = shared_from_this();
		asio::async_write(m_Socket, asio::buffer(m_NewPlrMsg),
		                  [self](const std::error_code& e, size_t b) { self->handle_write(e, b); });
	}

	void playerDisconnected(int t_NewPlrId)
	{
		m_LeavePlrMsg = std::format("PLAYERLEAVE,{}\n", t_NewPlrId);

		auto self = shared_from_this();
		asio::async_write(m_Socket, asio::buffer(m_LeavePlrMsg),
		                  [self](const std::error_code& e, size_t b) { self->handle_write(e, b); });
	}

	void playerChangeColor(int t_PlrId,int t_RgbR, int t_RgbG, int t_RgbB)
	{
		m_PlrChangeColor = std::format("CHANGECOLOR,{},{},{},{}\n", t_PlrId, t_RgbR, t_RgbG, t_RgbB);

		auto self = shared_from_this();
		asio::async_write(m_Socket, asio::buffer(m_PlrChangeColor),
		                  [self](const std::error_code& e, size_t b) { self->handle_write(e, b); });
	}

	void playerChangeColor(int t_PlrId, Color t_Color)
	{
		m_PlrChangeColor = std::format("CHANGECOLOR,{},{},{},{}\n", t_PlrId, t_Color.r, t_Color.g, t_Color.b);

		auto self = shared_from_this();
		asio::async_write(m_Socket, asio::buffer(m_PlrChangeColor),
		                  [self](const std::error_code& e, size_t b) { self->handle_write(e, b); });
	}

	void receiveMessages()
	{

		auto self = shared_from_this();

		asio::async_read_until(m_Socket, m_Response, "\n", [this](const std::error_code& error, std::size_t bytes) 
		{
			if (error)
			{
				if (error == asio::error::eof)
				{
					std::cout << "Client disconnected\n";
					m_WarnPlrLeft(m_ConnectionId);
				}
				else if (error != asio::error::operation_aborted)
				{
					std::cerr << "TCP read error: " << error.message() << '\n';
					m_WarnPlrLeft(m_ConnectionId);
				}
				return;
			}


			std::istream input(&m_Response);
			std::string line;
			std::getline(input, line);
			auto clientMsg = line | std::views::split(',') | std::ranges::to<std::vector<std::string>>();

			if (clientMsg[0] == "CHANGECOLOR")
			{
				m_PlrColorChange(m_ConnectionId, std::stoi(clientMsg[1]), std::stoi(clientMsg[2]),
				                 std::stoi(clientMsg[3]));
			}



			receiveMessages();

		});

	}

	void setDisconnectFunc(std::function<void(int)> t_WarnServer)
	{
		m_WarnPlrLeft = t_WarnServer;
	}

	void setPlrColorChange(std::function<void(int,int,int,int)> t_PlrColorChange)
	{
		m_PlrColorChange = t_PlrColorChange;
	}

	int getConnectionId()
	{
		return m_ConnectionId;
	}

  private:
	tcp_connection(asio::io_context& t_IoContext)
	    : m_Socket(t_IoContext)
	{
	}


	void handle_write(const std::error_code& e, size_t b)
	{}

	int m_ConnectionId{};
	tcp::socket m_Socket;
	std::string m_Message;
	std::string m_NewPlrMsg;
	std::string m_LeavePlrMsg;
	std::string m_PlrChangeColor;
	asio::streambuf m_Response;
	std::function<void(int)> m_WarnPlrLeft;
	std::function<void(int,int,int,int)> m_PlrColorChange;
};

struct OnlineUser
{
	int id{};
	tcp_connection::pointer user;
	Color color{230,41,55}; //RED default color both in client and server
};

class tcp_server
{
  public:
	tcp_server(asio::io_context& t_IoContext,int t_Port) : 
		m_IoContext(t_IoContext), m_Acceptor(t_IoContext, tcp::endpoint(tcp::v4(), t_Port))
	{
		std::cout << "At server\n";
		start_accept();
	} 

  private:
	void start_accept() 
	{

		tcp_connection::pointer new_connection{tcp_connection::create(m_IoContext)};

		std::cout << "Going to accept\n";

        m_Acceptor.async_accept(new_connection->socket(),
		                        std::bind(&tcp_server::handle_accept, this, new_connection, asio::placeholders::error));
	
	}

	void handle_accept(tcp_connection::pointer t_New_connection, const std::error_code& t_Error) 
	{

		if (!t_Error)
		{
			std::cout << "Connection started!\n";
			t_New_connection->start(m_CurrentId);
			t_New_connection->setDisconnectFunc([this](int skt) { disconnectUser(skt); });
			t_New_connection->setPlrColorChange([this](int t_Id, int t_R, int t_G, int t_B)
			                                    { changePlrColor(t_Id, t_R, t_G, t_B); });

			t_New_connection->receiveMessages();

			auto slot = std::ranges::find_if(m_OnlineUsers, [](const auto& player) { return !player.has_value(); });

			
			for (const auto& plr : m_OnlineUsers)
			{
				if (plr.has_value())
				{
					plr->user->newPlayerConnected(m_CurrentId);

					t_New_connection->newPlayerConnected(plr->id);
					t_New_connection->playerChangeColor(plr->id, plr->color);
				}
			}

			if (slot != m_OnlineUsers.end())
			{
				slot->emplace(OnlineUser{m_CurrentId, t_New_connection});
			}

			m_CurrentId++;
		}
		start_accept();
	}

	void disconnectUser(int t_DisconnectedId)
	{
		auto disconnectedUser = std::ranges::find_if(
		    m_OnlineUsers, [t_DisconnectedId](const auto& player)
		    { return player.has_value() && (player->user->getConnectionId() == t_DisconnectedId); });

		if (disconnectedUser != m_OnlineUsers.end())
		{
			for (const auto& users : m_OnlineUsers)
			{
				if (users)
				{
					users->user->playerDisconnected(t_DisconnectedId);
				}
			}
			disconnectedUser->reset();
		}
	}

	void changePlrColor(int t_PlrId, int t_RgbR, int t_RgbG, int t_RgbB)
	{
		for (auto& users : m_OnlineUsers)
		{
			if (users)
			{
				std::cout << "Here in change color\n";
				users->user->playerChangeColor(t_PlrId, t_RgbR, t_RgbG, t_RgbB);
				users->color = Color{static_cast<unsigned char>(t_RgbR), static_cast<unsigned char>(t_RgbG),
				                     static_cast<unsigned char>(t_RgbB)};
			}
		}
	}

  private:
	int m_CurrentId{1};
	asio::io_context& m_IoContext;
	tcp::acceptor m_Acceptor;
	std::array<std::optional<OnlineUser>, 256> m_OnlineUsers;
};
