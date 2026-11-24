#pragma once

#include <nlohmann/json.hpp>

enum MessageType
{
	MSG_NEWID,
	MSG_NEWPLAYER,
	MSG_PLAYERLEAVE,
    MSG_CHANGECOLOR,
	MSG_INVALID = -1,
};

// map TaskState values to JSON as strings
NLOHMANN_JSON_SERIALIZE_ENUM(MessageType, {
                                            {MSG_INVALID, nullptr},
                                            {MSG_NEWID, "newid"},
                                            {MSG_NEWPLAYER, "newplayer"},
                                            {MSG_PLAYERLEAVE, "playerleave"},
                                            {MSG_CHANGECOLOR, "changecolor"},
                             })

                 
enum UdpMessageType
{
    MSG_PLRPOS,
    UDP_MSG_INVALID = -1,
};

NLOHMANN_JSON_SERIALIZE_ENUM(UdpMessageType, {
                                                 {UDP_MSG_INVALID, nullptr},
                                                 {MSG_PLRPOS, "playerpos"},
                                          })

/*NEWID
NEWPLAYER
PLAYERLEAVE
CHANGECOLOR*/