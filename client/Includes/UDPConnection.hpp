#pragma once

#include <optional>
#include <ranges>
#include <iostream>
#include <array>
#include <vector>
#include <memory>

#include "asio.hpp"
#include <nlohmann/json.hpp>

#include "Player.hpp"
#include "JsonStructs.hpp"
#include "MessageTypes.hpp"
#include "IPaddress.hpp"

using asio::ip::udp;

class UdpConnection
{
public:
	UdpConnection(asio::io_context& t_Context, IPandPort t_SvEndpoint,std::array<std::optional<Player>,256>& t_PlrArr, Player& t_Plr)
	  : m_Player(t_Plr), m_PlrArr(t_PlrArr), m_Server(udp::endpoint(asio::ip::make_address(t_SvEndpoint.IP), t_SvEndpoint.port)), m_Socket(t_Context),
	    m_Timer(t_Context)
	{
		m_Socket.open(udp::v4());
		m_Socket.connect(m_Server);
		receiveOnlineInfo();
		startTicking();
	}

private:

	void startTicking()
	{
		m_NextTick = std::chrono::steady_clock::now() + s_tickInterval;
		waitForTick();
	}

	void waitForTick()
	{
		m_Timer.expires_at(m_NextTick);

		m_Timer.async_wait(
		    [this](const std::error_code& error)
		    {
			    if (error)
			    {
				    if (error != asio::error::operation_aborted)
				    {
					    std::cerr << "Timer error: " << error.message() << '\n';
				    }

				    return; 
			    }

			    sendPlayerInfo();

			    
			    m_NextTick += s_tickInterval;

			    
			    const auto now = std::chrono::steady_clock::now();
			    if (m_NextTick <= now)
			    {
				    m_NextTick = now + s_tickInterval;
			    }

			    waitForTick();
		    });
	}

	void sendPlayerInfo()
	{
		ns::vector2 position{m_Player.PlayerPos().x, m_Player.PlayerPos().y};

		m_Msg = {{"type", UdpMessageType::MSG_PLRPOS},
		         {"id", m_Player.m_PlayerId}, {"pos", position}};

		auto packet = std::make_shared<std::vector<unsigned char>>(nlohmann::json::to_msgpack(m_Msg));

		m_Socket.async_send(asio::buffer(*packet),
		                    [packet](const std::error_code& error, std::size_t bytes)
		                    {
			                    if (error)
			                    {
				                    std::cerr << "Error at sendPlayerInfo has appeared: " << error.message() << "\n";
				                    return;
			                    }
		                    });
	}

	void receiveOnlineInfo()
	{
		m_Socket.async_receive(asio::buffer(m_IncomingMsgs),[this](const std::error_code& error, std::size_t bytes){
			
			if (error)
			{
				std::cout << "Error At receiveOnlineInfo: " << error << "\n";
				return;
			}
			
			nlohmann::json message =
			    nlohmann::json::from_msgpack(m_IncomingMsgs.begin(), m_IncomingMsgs.begin() + bytes);

			const int playerId = message.at("id").get<int>();
			const auto position = message.at("pos").get<ns::vector2>();
			for (auto& onlinePlr : m_PlrArr)
			{
				if (onlinePlr && onlinePlr->m_PlayerId == playerId)
				{
					onlinePlr->SetTarget({static_cast<float>(position.x), static_cast<float>(position.y)});
					break;
				}
			}

			receiveOnlineInfo();

		});
	}

private:
	static constexpr auto s_tickInterval = std::chrono::milliseconds(50);
	Player& m_Player;
	std::array<std::optional<Player>, 256>& m_PlrArr;
	std::chrono::steady_clock::time_point m_NextTick;
	nlohmann::json m_Msg;
	udp::endpoint m_Server;
	asio::steady_timer m_Timer;
	udp::socket m_Socket;
	std::vector<unsigned char> m_OutGoingMsgs;
	std::array<unsigned char, 128> m_IncomingMsgs;
};
