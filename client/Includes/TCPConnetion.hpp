#pragma once

#include <iostream>
#include <array>
#include <ranges>
#include <optional>
#include <format>

#include "asio.hpp"
#include <nlohmann/json.hpp>

#include "Player.hpp"
#include "ClientSettings.hpp"
#include "IPaddress.hpp"
#include "MessageTypes.hpp"
#include "JsonStructs.hpp"

using asio::ip::tcp;

class TcpHandler
{
  public:
	TcpHandler(asio::io_context& t_IoContext,IPandPort t_IpPort , std::array<std::optional<Player>,ClSettings::MAX_PLAYERS>& t_OtherPlayers)
        : 
        m_Socket(t_IoContext),
        m_Players(t_OtherPlayers)
    {
		std::cout << "Making connection to server IP: " << t_IpPort.IP << " : " << t_IpPort.port << "\n";
        tcp::endpoint server(asio::ip::make_address(t_IpPort.IP), t_IpPort.port);
        m_Socket.connect(server);
    }

    void startReading()
    {
        using nlohmann::json;

        m_Socket.async_read_some(asio::buffer(m_IncomingMsgBuf),
		                         [this](const asio::error_code& error,std::size_t bytes_transferred) 
            { 
                if (error)
			    {
				    std::cerr << "TCP connection ended: " << error.message() << '\n';
				    return;
			    }
                
                json message = json::from_msgpack(m_IncomingMsgBuf.begin(), m_IncomingMsgBuf.begin() + bytes_transferred);

                MessageType type = message.at("type").get<MessageType>();
                
                switch (type) {
			    case MessageType::MSG_NEWID:
				    assignId(message);
                    break;
			    case MessageType::MSG_NEWPLAYER:
				    newPlayer(message);
                    break;
			    case MessageType::MSG_PLAYERLEAVE:
				    playerLeave(message);
				    break;
			    case MessageType::MSG_CHANGECOLOR:
				    plrChangeColor(message);
				    break;
			    case MessageType::MSG_INVALID:
				    std::cerr << "Message type invalid\n";
				    break;
                }

                 startReading();
            });
    }

    void playerChangeColor(Color t_Color)
    {
		m_Message = {{"type", MessageType::MSG_CHANGECOLOR}, {"color", ns::color{t_Color.r, t_Color.g, t_Color.b, t_Color.a}}};

		m_SendingBuf = nlohmann::json::to_msgpack(m_Message);

            //std::format("CHANGECOLOR,{},{},{}\n", t_Color.r, t_Color.g, t_Color.b);
		asio::async_write(m_Socket, asio::buffer(m_SendingBuf),
		                  [this](const std::error_code& err, size_t bytes) { this->handle_write(err, bytes); });
    }
    
    int getPlayerId() const
    {
        return m_ClientId;
    }

private:

    void handle_write(const std::error_code& err, size_t bytes) 
    {

    }

    void assignId(const nlohmann::json& t_Msg)
    {
        m_ClientId = t_Msg.at("id").get<int>();

		std::cout << "Received id from server: " << m_ClientId << "\n";
    }

    void newPlayer(const nlohmann::json& t_Msg)
    {
		int newPlrId = t_Msg.at("id").get<int>();
		auto slot = std::ranges::find_if(m_Players, [](const auto& player) { return !player.has_value(); });

        if (slot != m_Players.end())
		{
			std::cout << "Putting player in slot\n";
			slot->emplace(Player{newPlrId});
		}
    }

    void playerLeave(const nlohmann::json& t_Msg)
    {
		int plrIdToRemove = t_Msg.at("id").get<int>();

        auto slotToDel = std::ranges::find_if(m_Players, [plrIdToRemove](const auto& player)
		                                      { return player && player->m_PlayerId == plrIdToRemove; });
        
		if (slotToDel != m_Players.end())
		{
			slotToDel->reset();
		}

    }

    void plrChangeColor(const nlohmann::json& t_Msg)
    {
		int plrIdToRemove = t_Msg.at("id").get<int>();
		ns::color color = t_Msg.at("color").get<ns::color>();

        std::cout << t_Msg << "\n";

		auto slotToChange = std::ranges::find_if(m_Players, [plrIdToRemove](const auto& player)
		                                         { return player && player->m_PlayerId == plrIdToRemove; });    

        if (slotToChange != m_Players.end())
		{
			slotToChange->value().setPlayerColor({color.r, color.g, color.b, color.alpha});
		}

    }

private:
    int m_ClientId{};
    std::array<std::optional<Player>, ClSettings::MAX_PLAYERS>& m_Players;
    tcp::socket m_Socket;
	nlohmann::json m_Message;
    //std::string m_Message;
	std::array<unsigned char, 256> m_IncomingMsgBuf;
	std::vector<unsigned char> m_SendingBuf;
};



 /* asio::async_read_until(
           m_Socket, m_Response, '\n',
           [this](const std::error_code& error, std::size_t bytes)
           {


               if (error)
               {
                   std::cerr << "TCP connection ended: "
                             << error.message() << '\n';
                   return;
               }


               std::cout << "TCP connection started!";

               std::istream input(&m_Response);
               std::string line;
               std::getline(input, line);

               auto svCommand = line | std::views::split(',') | std::ranges::to<std::vector<std::string>>();


               if (svCommand[0] == "NEWID")
               {
                   std::cout << "Received id from server" << svCommand[1] << "\n";

                   std::istringstream iss(svCommand[1]);
                   iss >> m_ClientId;
               }
               else if(svCommand[0] == "NEWPLAYER")
               {
                   std::cout << "New player: " << svCommand[1] << '\n';

                   auto slot = std::ranges::find_if(m_Players, [](const auto& player) { return !player.has_value(); });

                   if (slot != m_Players.end())
                   {
                       std::cout << "Putting player in slot\n";
                       slot->emplace(Player{std::stoi(svCommand[1])});
                   }
                   else
                   {
                       std::cout << "All player slots are full\n";
                   }

               }
               else if (svCommand[0] == "PLAYERLEAVE")
               {
                   std::cout << "A player ahs left :( : " << svCommand[1] << '\n';

                   int idToRemove = std::stoi(svCommand[1]);

                   auto slotToRemove = std::ranges::find_if(m_Players,
                                                            [idToRemove](const auto& player)
                                                            {
                                                               return player && player->m_PlayerId == idToRemove;
                                                            });

                   if (slotToRemove != m_Players.end())
                   {
                       slotToRemove->reset();
                   }

               }

               else if (svCommand[0] == "CHANGECOLOR")
               {
                   int idToSearch = std::stoi(svCommand[1]);

                   auto slotToChange = std::ranges::find_if(m_Players, [idToSearch](const auto& player)
                                                            {
                                                               return player && player->m_PlayerId == idToSearch;
                                                            });

                   if (slotToChange != m_Players.end())
                   {
                       std::cout << "Changed player color\n";
                       slotToChange->value().setPlayerColor({static_cast<unsigned char>(std::stoi(svCommand[2])),
                                                             static_cast<unsigned char>(std::stoi(svCommand[3])),
   static_cast<unsigned char>(std::stoi(svCommand[4])), 255});
                   }

               }

               else
               {
                   std::cout << "Server message: " << line << '\n';
               }

               startReading();
           }
       );*/