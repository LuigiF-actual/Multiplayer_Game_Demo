#pragma once

#include <array>
#include <iostream>
#include <algorithm>
#include <ranges>
#include <memory>

#include "asio.hpp"
#include <nlohmann/json.hpp>

#include "MessageTypes.hpp"
#include "JsonStructs.hpp"


using asio::ip::udp;

struct UdpUser
{
	udp::endpoint endpoint;
	int plrId;
	ns::vector2 vec2;
};

class UdpConnection
{
  public:
  UdpConnection(asio::io_context& t_IoContext,int t_SvPort) 
	  : m_Socket(t_IoContext, udp::endpoint(udp::v4(), t_SvPort)), m_Timer(t_IoContext)
	{
		startReceive();
		startTicking();
	}

  void removePlayer(int id)
  {
      std::erase_if(m_OnlinePlayerMovements,
          [id](const UdpUser& user) { return user.plrId == id; });
  }

  void startReceive()
  {
	  m_Socket.async_receive_from(asio::buffer(m_IncomingBuf), m_Sender,
		  [this](const std::error_code& error, std::size_t bytes) {

			  if (error)
			  {
				  std::cerr << "Evil error: " << error.message() << "\n";
				  return;
              }

			  nlohmann::json message =
			      nlohmann::json::from_msgpack(m_IncomingBuf.begin(), m_IncomingBuf.begin() + bytes);

			  UdpMessageType type = message.at("type").get<UdpMessageType>();

			  switch (type)
			  {
			  case UdpMessageType::MSG_PLRPOS:
				  storePlrPos(message);
				  break;
			  }
			  
			  startReceive();

		  });
  }

private:

	void startTicking()
	{
		m_NextTick = std::chrono::steady_clock::now() + s_tickInterval;
		waitForTick();
	}


	void storePlrPos(const nlohmann::json& t_Msg)
	{
		UdpUser user{m_Sender, t_Msg.at("id").get<int>(), t_Msg.at("pos").get<ns::vector2>()};
		
		auto isInVec = std::ranges::find(m_OnlinePlayerMovements, user.plrId, &UdpUser::plrId);

		if (isInVec == m_OnlinePlayerMovements.end())
		{
			m_OnlinePlayerMovements.emplace_back(user);
		}
		else
		{
			isInVec->vec2 = user.vec2;
			isInVec->endpoint = user.endpoint;
		}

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
					    std::cerr << "Timer error: " << error.message() << '\n';

				    return; // Stop if the timer was cancelled or failed.
			    }

			    broadcastPositions();

			    // Schedule from the previous planned tick to reduce drift.
			    m_NextTick += s_tickInterval;

			    // If we're behind, skip missed ticks rather than sending a burst.
			    const auto now = std::chrono::steady_clock::now();
			    if (m_NextTick <= now)
				    m_NextTick = now + s_tickInterval;

			    waitForTick();
		    });
	}

	void broadcastPositions()
	{
		for (auto& sender : m_OnlinePlayerMovements)
		{
			nlohmann::json message = {{"type", MSG_PLRPOS}, {"id", sender.plrId}, {"pos", sender.vec2}};

			auto data = std::make_shared<std::vector<unsigned char>>(nlohmann::json::to_msgpack(message));

			for (auto& recipient : m_OnlinePlayerMovements)
			{
				if (recipient.plrId == sender.plrId)
				{
					continue;
				}

				 m_Socket.async_send_to(asio::buffer(*data), recipient.endpoint,
				                       [data](const std::error_code& error, std::size_t)
				                       {
					                       if (error)
						                       std::cerr << "Broadcast error: " << error.message() << '\n';
				                       });
			}
		}
	}

private:
	static constexpr auto s_tickInterval = std::chrono::nanoseconds(16'666'667);
	std::chrono::steady_clock::time_point m_NextTick;
	udp::endpoint m_Sender;
	asio::steady_timer m_Timer;
	udp::socket m_Socket;
	std::array<unsigned char, 256> m_SendBuf;
	std::array<unsigned char, 256> m_IncomingBuf;
	std::vector<UdpUser> m_OnlinePlayerMovements;
};
