#pragma once

#include <ctime>
#include <functional>
#include <iostream>
#include <memory>
#include <string>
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

	tcp::socket& socket()
	{
		return m_Socket;
	}

	void start(int t_NewId)
	{
		m_Message = "NEWID," + std::to_string(t_NewId) + "\n";
		auto self = shared_from_this();

		asio::async_write(m_Socket, asio::buffer(m_Message),
		                  [self](const std::error_code& e, size_t b) { self->handle_write(e, b); });
	}

private:
	tcp_connection(asio::io_context& t_IoContext) : 
		m_Socket(t_IoContext)
	{
	}

	void handle_write(const std::error_code& e, size_t b)
	{}

	tcp::socket m_Socket;
	std::string m_Message;
};

class tcp_server
{
  public:
	tcp_server(asio::io_context& t_IoContext,int t_Port) : 
		m_IoContext(t_IoContext), m_Acceptor(t_IoContext, tcp::endpoint(tcp::v4(), t_Port))
	{
	}

  private:
	void start_accept()
	{
		tcp_connection::pointer new_connection{tcp_connection::create(m_IoContext)};

		m_Acceptor.async_accept(new_connection->socket(), [this, new_connection](const std::error_code& error)
		                        { handle_accept(new_connection, error); });

	}

	void handle_accept(tcp_connection::pointer t_New_connection, const std::error_code& t_Error) 
	{
		if (!t_Error)
		{
			t_New_connection->start(m_CurrentId);

			m_CurrentId++;
		}
		start_accept();
	}

  private:
	int m_CurrentId{};
	asio::io_context& m_IoContext;
	tcp::acceptor m_Acceptor;
};
