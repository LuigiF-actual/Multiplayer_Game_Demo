#pragma once

#include <ctime>
#include <functional>
#include <iostream>
#include <memory>
#include <string>
#include <ranges>
#include <functional>
#include <format>
#include <queue>
#include <array>
#include <span>


#include <thread>

#include "asio.hpp"
#include <nlohmann/json.hpp>

#include "ColorDef.hpp"
#include "MessageTypes.hpp"
#include "JsonStructs.hpp"
#include "MessageFrame.hpp"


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
		nlohmann::json data = {{"type", MessageType::MSG_NEWID}, {"id", t_NewId}};
		auto serializedJson{nlohmann::json::to_msgpack(data)};
		send(std::move(serializedJson));
		m_ConnectionId = t_NewId;
	}

	void newPlayerConnected(int t_NewPlrId)
	{
		nlohmann::json data = {{"type", MessageType::MSG_NEWPLAYER}, {"id",t_NewPlrId}};
		auto serializedJson{nlohmann::json::to_msgpack(data)};
		send(std::move(serializedJson));
	}

	void playerDisconnected(int t_PlrId)
	{
		nlohmann::json data = {{"type", MessageType::MSG_PLAYERLEAVE}, {"id", t_PlrId}};
		auto serializedJson{nlohmann::json::to_msgpack(data)};

		send(std::move(serializedJson));
	}

	void playerChangeColor(int t_PlrId ,ns::color t_Color)
	{
		nlohmann::json data = {{"type", MessageType::MSG_CHANGECOLOR}, {"id",t_PlrId}, {"color", t_Color}};
		auto serializedJson{nlohmann::json::to_msgpack(data)};

		send(std::move(serializedJson));
	}

	void receiveMsgs()
	{
		auto self = shared_from_this();
		asio::async_read(m_Socket, asio::buffer(m_Header),
		    [self](const std::error_code& error, std::size_t)
		    {
			    if (error) { self->readFailed(error); return; }
			    try
			    {
				    auto size = MessageFrame::readSize(
				        std::string_view(self->m_Header.data(), self->m_Header.size()));
				    self->m_Payload.resize(size);
				    self->receivePayload();
			    }
			    catch (const std::exception& e)
			    {
				    std::cerr << "Invalid frame: " << e.what() << '\n';
				    self->disconnect();
			    }
		    });
	}

	void receivePayload()
	{
		auto self = shared_from_this();
		asio::async_read(m_Socket, asio::buffer(m_Payload),
		    [self](const std::error_code& error, std::size_t)
		    {
			    if (error) { self->readFailed(error); return; }
			    try
			    {
				    auto message = nlohmann::json::from_msgpack(self->m_Payload);
				    auto type = message.at("type").get<MessageType>();
				    if (type == MessageType::MSG_CHANGECOLOR)
					    self->m_PlrColorChange(self->m_ConnectionId, message.at("color").get<ns::color>());
			    }
			    catch (const nlohmann::json::exception& e)
			    {
				    std::cerr << "Invalid TCP message: " << e.what() << '\n';
				    self->disconnect();
				    return;
			    }
			    self->receiveMsgs();
		    });
	}

	void readFailed(const std::error_code& error)
	{
		if (error == asio::error::operation_aborted) return;
		std::cerr << "TCP read ended: " << error.message() << '\n';
		disconnect();
	}

	void disconnect()
	{
		std::error_code ignored;
		m_Socket.close(ignored);
		if (m_WarnPlrLeft) m_WarnPlrLeft(m_ConnectionId);
	}

	void setDisconnectFunc(std::function<void(int)> t_WarnServer)
	{
		m_WarnPlrLeft = t_WarnServer;
	}

	void setPlrColorChange(std::function<void(int,ns::color)> t_PlrColorChange)
	{
		m_PlrColorChange = t_PlrColorChange;
	}

	int getConnectionId()
	{
		return m_ConnectionId;
	}

	void writeToClient()
	{

	}

  private:
	tcp_connection(asio::io_context& t_IoContext)
	    : m_Socket(t_IoContext)
	{
	}


	void handle_write(const std::error_code& e, size_t b)
	{}

	void send(std::vector<unsigned char>&& t_IncomingData)
	{
		bool isWritting = !m_OutGoingMsgQueue.empty();

		m_OutGoingMsgQueue.push(MessageFrame::make(t_IncomingData));

		if (!isWritting)
		{
			writeNext();
		}

	}

	void writeNext()
	{
		auto self = shared_from_this();

		asio::async_write(m_Socket, asio::buffer(m_OutGoingMsgQueue.front()),
		                  [self](const std::error_code& error, std::size_t) 
			{
				if (error)
				{
				    std::cerr << "Tcp write failded: " << error.message() << "\n"; 
					self->m_OutGoingMsgQueue = {}; //theres no queue.clear()
				    return;
				}
				
				self->m_OutGoingMsgQueue.pop();

				if (!self->m_OutGoingMsgQueue.empty())
				    self->writeNext();
			});

	}

  private:

	int m_ConnectionId{1};
	tcp::socket m_Socket;
	std::string m_Message;
	std::string m_NewPlrMsg;
	std::string m_LeavePlrMsg;
	std::string m_PlrChangeColor;
	asio::streambuf m_Response;
	std::function<void(int)> m_WarnPlrLeft;
	std::function<void(int,ns::color)> m_PlrColorChange;
	std::queue<std::vector<unsigned char>> m_OutGoingMsgQueue;
	std::array<char, MessageFrame::HeaderSize> m_Header{};
	std::vector<unsigned char> m_Payload;
};

struct OnlineUser
{
	int id{};
	tcp_connection::pointer user;
	ns::color color{230,41,55,255}; //RED default color both in client and server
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

	void setPlayerRemovedCallback(std::function<void(int)> callback)
	{
		m_PlayerRemoved = std::move(callback);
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
			t_New_connection->setDisconnectFunc([this](int t_Id) { disconnectUser(t_Id); });
			t_New_connection->setPlrColorChange([this](int t_Id, ns::color t_Color) { changePlrColor(t_Id, t_Color); });

			t_New_connection->receiveMsgs();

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
				if (users && users->id != t_DisconnectedId)
				{
					users->user->playerDisconnected(t_DisconnectedId);
				}
			}
			disconnectedUser->reset();
			if (m_PlayerRemoved) m_PlayerRemoved(t_DisconnectedId);
		}
	}

	void changePlrColor(int t_PlrId, ns::color t_Color)
	{
		for (auto& users : m_OnlineUsers)
		{
			if (users)
			{
				std::cout << "Here in change color\n";
				users->user->playerChangeColor(t_PlrId, t_Color);
				if (users->id == t_PlrId)
					users->color = t_Color;
			}
		}
	}

  private:
	int m_CurrentId{1};
	std::function<void(int)> m_PlayerRemoved;
	asio::io_context& m_IoContext;
	tcp::acceptor m_Acceptor;
	std::array<std::optional<OnlineUser>, 256> m_OnlineUsers;
};
