#pragma once

#include <ctime>
#include <functional>
#include <iostream>
#include <memory>
#include <string>
#include <ranges>
#include <functional>

#include <thread>

#include "asio.hpp"


using asio::ip::tcp;

class tcp_connection : public std::enable_shared_from_this<tcp_connection>
{
  public:
	typedef std::shared_ptr<tcp_connection> pointer;

	static pointer create(asio::io_context& t_IoContext)
	{
		return pointer{new tcp_connection(t_IoContext)};
	}

	~tcp_connection()
	{
		std::cout << "GoodBye :(";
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
		m_NewPlrMsg = "NEWPLAYER," + std::to_string(t_NewPlrId) + "\n";
		auto self = shared_from_this();
		asio::async_write(m_Socket, asio::buffer(m_NewPlrMsg),
		                  [self](const std::error_code& e, size_t b) { self->handle_write(e, b); });
	}

	void playerDisconnected(int t_NewPlrId)
	{
		m_LeavePlrMsg = "PLAYERLEAVE," + std::to_string(t_NewPlrId) + "\n";
		auto self = shared_from_this();
		asio::async_write(m_Socket, asio::buffer(m_NewPlrMsg),
		                  [self](const std::error_code& e, size_t b) { self->handle_write(e, b); });
	}

	void checkForDisconnection()
	{

		auto self = shared_from_this();

		asio::async_read_until(m_Socket, m_Response, "\n", [this](const std::error_code& error, std::size_t bytes) 
		{
			
			if (error)
			{
				if (error == asio::error::eof)
				{
					std::cout << "Client disconnected\n";
					m_WarnServer(m_ConnectionId);
				}
				else if (error != asio::error::operation_aborted)
				{
					std::cerr << "TCP read error: " << error.message() << '\n';
					m_WarnServer(m_ConnectionId);
				}

				return;
			}


			checkForDisconnection();

		});

	}

	void setDisconnectFunc(std::function<void(int)> t_WarnServer)
	{
		m_WarnServer = t_WarnServer;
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
	asio::streambuf m_Response;
	std::function<void(int)> m_WarnServer;
};

struct OnlineUser
{
	int id{};
	tcp_connection::pointer user;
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
		std::cout << "Connection started2!\n";

		if (!t_Error)
		{
			std::cout << "Connection started!\n";
			t_New_connection->start(m_CurrentId);
			t_New_connection->setDisconnectFunc([this](int skt) { disconnectUser(skt); });
			t_New_connection->checkForDisconnection();

			auto slot = std::ranges::find_if(m_OnlineUsers, [](const auto& player) { return !player.has_value(); });

			
			for (const auto& plr : m_OnlineUsers)
			{
				if (plr.has_value())
				{
					plr->user->newPlayerConnected(m_CurrentId);

					t_New_connection->newPlayerConnected(plr->id);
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
		std::cout << "Player Disconnected!!!!\n";

		auto disconnectedUser = std::ranges::find_if(
		    m_OnlineUsers, [t_DisconnectedId](const auto& player)
		    { return player.has_value() && (player->user->getConnectionId() == t_DisconnectedId); });

		if (disconnectedUser != m_OnlineUsers.end())
		{
			std::cout << "Found Disconnected\n";
			for (const auto& users : m_OnlineUsers)
			{
				if (users)
				{
					users->user->playerDisconnected(t_DisconnectedId);
				}
			}
			disconnectedUser->reset();
		}



		/* for (auto& user : m_OnlineUsers)
		{
			if (user)
			{
				if (user->user->getConnectionId() == t_DisconnectedId)
				{
					std::cout << "Found disconnected\n";
				}
			}
		}*/
	}

  private:
	int m_CurrentId{1};
	asio::io_context& m_IoContext;
	tcp::acceptor m_Acceptor;
	std::array<std::optional<OnlineUser>, 256> m_OnlineUsers;
};
